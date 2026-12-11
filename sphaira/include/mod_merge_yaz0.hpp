// Yaz0 codec for the Kefir Hub mod merge (std only, no exceptions).
//
// Primary sources read when this was written:
//  - oead src/yaz0.cpp  https://github.com/zeldamods/oead/blob/master/src/yaz0.cpp
//    (header = "Yaz0", u32 BE raw size, u32 BE data alignment, 4 reserved bytes = 16 bytes;
//     groups of 8 chunks, MSB first, bit set = literal; match = 2 bytes
//     (len-2)<<12 | (dist-1), or when the high nibble is 0 a 3rd byte = len-0x12;
//     distance 1..4096, length 3..0x111, copies may overlap)
// The encoder is our own greedy hash-chain matcher (oead uses zlib-ng matches); any valid
// stream is accepted by the game, and every stream we write round-trips through Yaz0Decode.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace sphaira::mods::merge {
using Bytes = std::vector<uint8_t>;
using View = std::span<const uint8_t>;

struct Limits {
    size_t max_raw = 256u << 20;
    int max_depth = 3;
};

struct Yaz0Header {
    uint32_t raw_size{};
    uint32_t alignment{};
};

inline auto Yaz0Peek(View s) -> std::optional<Yaz0Header> {
    if (s.size() < 16 || s[0] != 'Y' || s[1] != 'a' || s[2] != 'z' || s[3] != '0') {
        return std::nullopt;
    }
    auto be = [&](size_t o) { return (uint32_t(s[o]) << 24) | (uint32_t(s[o + 1]) << 16) | (uint32_t(s[o + 2]) << 8) | s[o + 3]; };
    return Yaz0Header{be(4), be(8)};
}

// Strict: bad magic, a raw size over `max_raw`, a truncated stream, or a copy that leaves
// the output (or points before its start) gives nullopt. The size field is checked before
// anything is allocated. Bytes after the stream end are ignored.
inline auto Yaz0Decode(View src, size_t max_raw, uint32_t* alignment = nullptr) -> std::optional<Bytes> {
    const auto h = Yaz0Peek(src);
    if (!h || h->raw_size > max_raw) {
        return std::nullopt;
    }
    // one 3-byte match yields at most 0x111 bytes: a larger claim cannot be true
    if (uint64_t(h->raw_size) > uint64_t(src.size()) * 0x111) {
        return std::nullopt;
    }
    Bytes out(h->raw_size);
    size_t ip = 16, op = 0;
    unsigned group = 0, left = 0;
    while (op < out.size()) {
        if (left == 0) {
            if (ip >= src.size()) return std::nullopt;
            group = src[ip++];
            left = 8;
        }
        if (group & 0x80) {
            if (ip >= src.size()) return std::nullopt;
            out[op++] = src[ip++];
        } else {
            if (ip + 2 > src.size()) return std::nullopt;
            const unsigned pair = (unsigned(src[ip]) << 8) | src[ip + 1];
            ip += 2;
            const size_t dist = (pair & 0x0FFF) + 1;
            size_t len = pair >> 12;
            if (len == 0) {
                if (ip >= src.size()) return std::nullopt;
                len = size_t(src[ip++]) + 0x12;
            } else {
                len += 2;
            }
            if (dist > op || len > out.size() - op) return std::nullopt;
            for (size_t i = 0; i < len; ++i, ++op) out[op] = out[op - dist];
        }
        group = (group << 1) & 0xFF;
        --left;
    }
    if (alignment) *alignment = h->alignment;
    return out;
}

inline auto Yaz0Encode(View raw, uint32_t alignment) -> Bytes {
    constexpr size_t kWin = 4096, kMaxLen = 0x111, kHashN = 1u << 15;
    Bytes out;
    out.reserve(16 + raw.size() + raw.size() / 8 + 8);
    const uint8_t hdr[16] = {'Y', 'a', 'z', '0',
        uint8_t(raw.size() >> 24), uint8_t(raw.size() >> 16), uint8_t(raw.size() >> 8), uint8_t(raw.size()),
        uint8_t(alignment >> 24), uint8_t(alignment >> 16), uint8_t(alignment >> 8), uint8_t(alignment), 0, 0, 0, 0};
    out.insert(out.end(), hdr, hdr + 16);

    std::vector<int64_t> head(kHashN, -1);
    std::vector<int64_t> prev(kWin, -1);
    const size_t n = raw.size();
    auto hash = [&](size_t p) { return ((size_t(raw[p]) << 10) ^ (size_t(raw[p + 1]) << 5) ^ raw[p + 2]) & (kHashN - 1); };
    auto insert = [&](size_t p) {
        if (p + 2 < n) {
            const size_t h = hash(p);
            prev[p % kWin] = head[h];
            head[h] = int64_t(p);
        }
    };

    size_t gh = 0, chunks = 0;
    uint8_t bits = 0;
    auto begin_group = [&] { gh = out.size(); out.push_back(0); bits = 0; chunks = 0; };
    auto end_chunk = [&] {
        if (++chunks == 8) { out[gh] = bits; chunks = 0; }
    };
    size_t pos = 0;
    bool open = false;
    while (pos < n) {
        if (chunks == 0) { begin_group(); open = true; }
        size_t best_len = 0, best_dist = 0;
        if (pos + 2 < n) {
            const size_t limit = std::min(kMaxLen, n - pos);
            int64_t cand = head[hash(pos)];
            for (int depth = 0; cand >= 0 && depth < 48; ++depth) {
                const size_t c = size_t(cand);
                if (c >= pos || pos - c > kWin) break;
                size_t l = 0;
                while (l < limit && raw[c + l] == raw[pos + l]) ++l;
                if (l > best_len) { best_len = l; best_dist = pos - c; if (l == limit) break; }
                const int64_t nx = prev[c % kWin];
                if (nx >= cand) break; // slot overwritten by a newer position
                cand = nx;
            }
        }
        if (best_len >= 3) {
            const size_t d = best_dist - 1;
            if (best_len < 0x12) {
                out.push_back(uint8_t(((best_len - 2) << 4) | (d >> 8)));
                out.push_back(uint8_t(d));
            } else {
                out.push_back(uint8_t(d >> 8));
                out.push_back(uint8_t(d));
                out.push_back(uint8_t(best_len - 0x12));
            }
            for (size_t i = 0; i < best_len; ++i) insert(pos + i);
            pos += best_len;
        } else {
            bits = uint8_t(bits | (0x80u >> chunks));
            out.push_back(raw[pos]);
            insert(pos);
            ++pos;
        }
        end_chunk();
    }
    if (open && chunks != 0) out[gh] = bits;
    return out;
}
} // namespace sphaira::mods::merge
