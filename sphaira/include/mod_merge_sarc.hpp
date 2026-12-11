// SARC parse/write for the Kefir Hub mod merge (std only, no exceptions).
//
// Primary sources read when this was written:
//  - oead src/sarc.cpp  https://github.com/zeldamods/oead/blob/master/src/sarc.cpp
//    (layout: 0x14 header, SFAT 0xC + 16-byte entries sorted by name hash, SFNT 8 + names each
//     NUL-terminated and padded to 4, file data at data_offset; hash = h*mult + c; SarcWriter
//     data_offset = align_up(end of names, lcm of file alignments), each file data_begin =
//     align_up(previous end, its alignment); alignment sources: min 4, extension table
//     (ksky/bksky 8, gtx 0x2000, sharc/sharcb 0x1000, baglmf 0x80, bffnt 0x2000 BE / 0x1000 LE),
//     nn::util::BinaryFileHeader (1 << byte at 0xE, when the file size at 0x1C matches),
//     and oead's GuessMinAlignment/gcd of the data offsets when it re-writes a Sarc)
//  - oead src/include/oead/sarc.h (SarcWriter modes; max alignment in its tables is 0x2000)
// NOT taken from oead: its aglenv extension table (~400 rows, JSON). Instead each file keeps the
// alignment derived from where it sat in its source archive (largest power of two dividing its
// absolute data offset, capped at kMaxAlign), which is always >= the alignment that was applied.
// Names with bytes >= 0x80 are refused (oead hashes a signed char; we do not guess).
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "mod_merge_yaz0.hpp"

namespace sphaira::mods::merge {

constexpr uint32_t kMaxAlign = 0x2000;

struct SarcFile {
    std::string name;
    Bytes data;
    uint32_t align = 4; // power of two
    uint64_t src_begin = 0; // offset in the parsed buffer (set by SarcParse)
};

struct Sarc {
    bool big = false;
    uint32_t mult = 0x65;
    uint32_t min_data_align = 1; // power of two: data_offset is a multiple of it
    std::vector<SarcFile> files;
};

inline auto SarcHash(uint32_t mult, std::string_view name) -> uint32_t {
    uint32_t h = 0;
    for (const unsigned char c : name) h = h * mult + c;
    return h;
}

namespace detail {
inline auto LowBit(uint64_t v, uint32_t cap) -> uint32_t {
    if (v == 0) return cap;
    return uint32_t(std::min<uint64_t>(v & (~v + 1), cap));
}
inline auto AlignUp64(uint64_t v, uint64_t a) -> uint64_t { return (v + a - 1) / a * a; }
inline auto IsPow2(uint32_t v) -> bool { return v != 0 && (v & (v - 1)) == 0; }
inline auto Rd(View s, size_t o, bool big, int n) -> uint32_t {
    uint32_t v = 0;
    for (int i = 0; i < n; ++i) {
        const uint32_t b = s[o + size_t(big ? i : n - 1 - i)];
        v = (v << 8) | b;
    }
    return v;
}
inline void Wr(Bytes& b, uint32_t v, bool big, int n) {
    for (int i = 0; i < n; ++i) {
        const int sh = 8 * (big ? n - 1 - i : i);
        b.push_back(uint8_t(v >> sh));
    }
}
} // namespace detail

// Defensive: every offset is checked against the buffer. Anything unusual gives nullopt.
inline auto SarcParse(View s) -> std::optional<Sarc> {
    using namespace detail;
    if (s.size() < 0x28 || std::memcmp(s.data(), "SARC", 4) != 0) return std::nullopt;
    bool big;
    if (s[6] == 0xFE && s[7] == 0xFF) big = true;
    else if (s[6] == 0xFF && s[7] == 0xFE) big = false;
    else return std::nullopt;
    if (Rd(s, 4, big, 2) != 0x14 || Rd(s, 8, big, 4) != s.size()) return std::nullopt;
    const uint64_t data_offset = Rd(s, 12, big, 4);
    if (Rd(s, 16, big, 2) != 0x0100 || Rd(s, 18, big, 2) != 0) return std::nullopt;
    if (std::memcmp(s.data() + 0x14, "SFAT", 4) != 0 || Rd(s, 0x18, big, 2) != 0xC) return std::nullopt;
    const uint32_t count = Rd(s, 0x1A, big, 2);
    if (count >> 14) return std::nullopt;
    Sarc out;
    out.big = big;
    out.mult = Rd(s, 0x1C, big, 4);
    const uint64_t fnt = 0x20 + uint64_t(count) * 16;
    if (fnt + 8 > s.size()) return std::nullopt;
    if (std::memcmp(s.data() + fnt, "SFNT", 4) != 0 || Rd(s, size_t(fnt) + 4, big, 2) != 8 ||
        Rd(s, size_t(fnt) + 6, big, 2) != 0) {
        return std::nullopt;
    }
    const uint64_t names = fnt + 8;
    if (data_offset < names || data_offset > s.size()) return std::nullopt;
    out.min_data_align = LowBit(data_offset, kMaxAlign);
    out.files.reserve(count);
    uint64_t prev_hash = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const size_t e = 0x20 + size_t(i) * 16;
        const uint32_t hash = Rd(s, e, big, 4), nf = Rd(s, e + 4, big, 4);
        const uint64_t b = Rd(s, e + 8, big, 4), en = Rd(s, e + 12, big, 4);
        if ((nf >> 24) != 1) return std::nullopt;
        if (i > 0 && hash <= prev_hash) return std::nullopt; // sorted, unique
        prev_hash = hash;
        const uint64_t np = names + uint64_t(nf & 0xFFFFFF) * 4;
        if (np >= data_offset) return std::nullopt;
        size_t q = size_t(np);
        while (q < data_offset && s[q] != 0) {
            if (s[q] >= 0x80) return std::nullopt;
            ++q;
        }
        if (q >= data_offset) return std::nullopt; // no terminator
        SarcFile f;
        f.name.assign(reinterpret_cast<const char*>(s.data() + np), q - size_t(np));
        if (SarcHash(out.mult, f.name) != hash) return std::nullopt;
        if (b > en || data_offset + en > s.size()) return std::nullopt;
        f.data.assign(s.begin() + ptrdiff_t(data_offset + b), s.begin() + ptrdiff_t(data_offset + en));
        f.align = LowBit(data_offset + b, out.min_data_align); // never above the data_offset alignment
        f.src_begin = data_offset + b;
        out.files.push_back(std::move(f));
    }
    return out;
}

// Files are sorted by name hash (required by the loader's binary search). Returns nullopt for
// duplicate hashes, non-ASCII names, bad alignments or a result over `max_size`.
inline auto SarcWrite(const Sarc& a, size_t max_size) -> std::optional<Bytes> {
    using namespace detail;
    if (a.files.size() >> 14) return std::nullopt;
    struct Ref { uint32_t hash; const SarcFile* f; };
    std::vector<Ref> v;
    v.reserve(a.files.size());
    uint64_t names_len = 0, data_len = 0;
    uint32_t req = IsPow2(a.min_data_align) ? a.min_data_align : 0;
    if (req == 0) return std::nullopt;
    for (const auto& f : a.files) {
        if (!IsPow2(f.align)) return std::nullopt;
        for (const unsigned char c : f.name) if (c >= 0x80 || c == 0) return std::nullopt;
        v.push_back({SarcHash(a.mult, f.name), &f});
        names_len += AlignUp64(f.name.size() + 1, 4);
        data_len += f.data.size();
        req = std::max(req, f.align);
    }
    std::sort(v.begin(), v.end(), [](const Ref& x, const Ref& y) { return x.hash < y.hash; });
    for (size_t i = 1; i < v.size(); ++i) if (v[i].hash == v[i - 1].hash) return std::nullopt;
    const uint64_t names_off = 0x20 + uint64_t(v.size()) * 16 + 8;
    const uint64_t data_offset = AlignUp64(names_off + names_len, req);
    if (data_offset + data_len > std::min<uint64_t>(max_size, 0xFFFFFFFFull)) return std::nullopt;

    Bytes o;
    o.reserve(size_t(data_offset + data_len));
    o.insert(o.end(), {'S', 'A', 'R', 'C'});
    Wr(o, 0x14, a.big, 2);
    Wr(o, 0xFEFF, true, 2); // BOM bytes FE FF = big, FF FE = little
    if (!a.big) { o[6] = 0xFF; o[7] = 0xFE; }
    Wr(o, 0, a.big, 4); // file size, patched below
    Wr(o, uint32_t(data_offset), a.big, 4);
    Wr(o, 0x0100, a.big, 2);
    Wr(o, 0, a.big, 2);
    o.insert(o.end(), {'S', 'F', 'A', 'T'});
    Wr(o, 0xC, a.big, 2);
    Wr(o, uint32_t(v.size()), a.big, 2);
    Wr(o, a.mult, a.big, 4);
    uint64_t rel_name = 0, rel_data = 0;
    for (const auto& r : v) {
        const uint64_t begin = AlignUp64(rel_data, r.f->align);
        const uint64_t end = begin + r.f->data.size();
        Wr(o, r.hash, a.big, 4);
        Wr(o, (1u << 24) | uint32_t(rel_name / 4), a.big, 4);
        Wr(o, uint32_t(begin), a.big, 4);
        Wr(o, uint32_t(end), a.big, 4);
        rel_data = end;
        rel_name += AlignUp64(r.f->name.size() + 1, 4);
    }
    o.insert(o.end(), {'S', 'F', 'N', 'T'});
    Wr(o, 8, a.big, 2);
    Wr(o, 0, a.big, 2);
    for (const auto& r : v) {
        o.insert(o.end(), r.f->name.begin(), r.f->name.end());
        o.resize(size_t(AlignUp64(o.size() + 1, 4))); // NUL + pad
    }
    o.resize(size_t(data_offset));
    for (const auto& r : v) {
        o.resize(size_t(data_offset + AlignUp64(o.size() - data_offset, r.f->align)));
        o.insert(o.end(), r.f->data.begin(), r.f->data.end());
    }
    if (o.size() > max_size) return std::nullopt;
    for (int i = 0; i < 4; ++i) { // patch file size at 8
        const int sh = 8 * (a.big ? 3 - i : i);
        o[8 + size_t(i)] = uint8_t(o.size() >> sh);
    }
    return o;
}

// Plain read access for outside callers: names and views into `raw`.
struct SarcEntry {
    std::string name;
    View data;
};
inline auto ListSarc(View raw, const Limits& limits = {}) -> std::optional<std::vector<SarcEntry>> {
    if (raw.size() > limits.max_raw) return std::nullopt;
    const auto a = SarcParse(raw);
    if (!a) return std::nullopt;
    std::vector<SarcEntry> r;
    r.reserve(a->files.size());
    for (const auto& f : a->files) r.push_back({f.name, raw.subspan(size_t(f.src_begin), f.data.size())});
    return r;
}

// True when parse -> write reproduces the input byte for byte.
inline auto SarcRoundTrips(View s) -> bool {
    const auto a = SarcParse(s);
    if (!a) return false;
    const auto w = SarcWrite(*a, s.size());
    return w && w->size() == s.size() && std::memcmp(w->data(), s.data(), s.size()) == 0;
}

// Alignment oead would force for a (new) file, on top of what it had in its source archive.
inline auto SarcRuleAlignment(std::string_view name, View data, bool big) -> uint32_t {
    uint32_t a = 4;
    const auto dot = name.rfind('.');
    if (dot != std::string_view::npos) {
        const auto ext = name.substr(dot + 1);
        if (ext == "ksky" || ext == "bksky") a = std::max(a, 8u);
        else if (ext == "gtx") a = std::max(a, 0x2000u);
        else if (ext == "sharc" || ext == "sharcb") a = std::max(a, 0x1000u);
        else if (ext == "baglmf") a = std::max(a, 0x80u);
        else if (ext == "bffnt") a = std::max(a, big ? 0x2000u : 0x1000u);
    }
    if (data.size() > 0x20) { // nn::util::BinaryFileHeader
        const bool fb = data[0xC] == 0xFE && data[0xD] == 0xFF, fl = data[0xC] == 0xFF && data[0xD] == 0xFE;
        if ((fb || fl) && detail::Rd(data, 0x1C, fb, 4) == data.size() && data[0xE] <= 13) {
            a = std::max(a, 1u << data[0xE]);
        }
    }
    return a;
}
} // namespace sphaira::mods::merge
