#pragma once

// What the NUP list shows about one game, read the way NX2 BreRun's nup_preview() does (src/nup.c):
// the 0x80 header, the package table at the start of the TOC, then each package's meta block of
// "facts" (npdm, nacp, icon, version, title, publisher). The facts are stored raw, so no zstd and no
// full TOC parse is needed. libnx-free so it has a host test (tests/test_nup_preview.cpp).

#include "npdm_memory.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace sphaira::nup_preview {

// reads `size` bytes at `offset`; false when the requested bytes are not available.
using ReadFn = std::function<bool(uint64_t offset, void* out, size_t size)>;

struct Preview {
    bool ok{};
    uint64_t title_id{};
    std::string title;    // empty when the NUP has no plain-text title
    std::string version;  // display version, e.g. "1.0.2"
    uint64_t icon_at{};   // jpeg or png, 0 when none
    uint32_t icon_size{};
    uint64_t nacp_at{};   // the raw NACP, 0 when none
    uint32_t nacp_size{};
    npdm::Memory memory{};
    bool has_base{};
    uint32_t update_version{}; // newest update inside the NUP, 0 when none (an update can have version 0 only by mistake)
    bool has_update{};
    uint32_t dlc_count{};      // add-on packages inside the NUP
    std::string publisher;
    struct Part {
        uint8_t kind{}; // 0 base, 1 update, 2 add-on, 3 add-on update
        uint64_t id{};
        uint32_t version{};
        // only for a Switch 1 dump (nup_games_icon.cpp): of the packages of a NUP these are not read
        uint64_t size{};
        std::string display{}; // "1.0.2"
        std::string file{};    // the file that holds the package
    };
    std::vector<Part> parts;   // the packages in TOC order
};

namespace detail {

inline uint64_t Le64(const uint8_t* p) {
    return uint64_t(npdm::Le32(p)) | uint64_t(npdm::Le32(p + 4)) << 32;
}

inline bool Span(uint64_t at, uint64_t n, uint64_t size) {
    return at <= size && n <= size - at;
}

struct Fact {
    uint64_t at{};
    uint32_t size{};
};

struct Package {
    uint64_t id{}, meta_at{};
    uint32_t version{}, meta_size{};
    uint8_t kind{};
};

enum { NPDM, NACP, ICON, VERSION, TITLE, PUBLISHER, COUNT };

inline bool HasMagic(const ReadFn& read, Fact f, const char* magic, size_t n) {
    uint8_t b[8]{};
    return f.size >= n && read(f.at, b, n) && !std::memcmp(b, magic, n);
}

inline bool IsIcon(const ReadFn& read, Fact f) {
    return f.size <= (1u << 20) && (HasMagic(read, f, "\xff\xd8\xff", 3) || HasMagic(read, f, "\x89PNG\r\n\x1a\n", 8));
}

inline bool IsNacp(Fact f) {
    return f.size >= 0x3070 && f.size <= 0x4000;
}

// fills facts[0..COUNT] and returns the index of the npdm fact: older BreRun builds numbered them from 1.
inline unsigned Facts(const ReadFn& read, uint64_t data_at, const Package& p, Fact facts[COUNT + 1]) {
    if (p.meta_at >= data_at && p.meta_size) {
        uint64_t at = p.meta_at;
        const uint64_t end = p.meta_at + p.meta_size;
        for (unsigned i = 0; i < 128 && Span(at, 8, end); i++) {
            uint8_t rec[8];
            if (!read(at, rec, sizeof(rec))) {
                break;
            }
            const unsigned kind = rec[0] | unsigned(rec[1]) << 8;
            const uint32_t size = npdm::Le32(rec + 4);
            at += sizeof(rec);
            if (!Span(at, size, end)) {
                break;
            }
            if (size && kind <= COUNT) {
                facts[kind] = {at, size};
            }
            at += size;
        }
    }
    if (HasMagic(read, facts[0], "META", 4)) return 0;
    if (HasMagic(read, facts[1], "META", 4)) return 1;
    if (IsNacp(facts[1]) || IsIcon(read, facts[2])) return 0;
    if (IsNacp(facts[2]) || IsIcon(read, facts[3]) || facts[COUNT].size) return 1;
    if (facts[3].size && facts[3].size <= 16) return 0;
    return facts[5].size != 0;
}

// printable text up to the first control byte, cut back to a whole utf-8 character
inline std::string Text(const ReadFn& read, Fact f, size_t cap) {
    std::vector<uint8_t> b(std::min<size_t>(f.size, cap));
    if (b.empty() || !read(f.at, b.data(), b.size())) {
        return {};
    }
    size_t n = 0;
    while (n < b.size() && b[n] >= 32 && b[n] != 127) n++;
    while (n && n < b.size() && (b[n] & 0xc0) == 0x80) n--;
    return {reinterpret_cast<const char*>(b.data()), n};
}

} // namespace detail

inline Preview Read(const ReadFn& read, uint64_t size) {
    using namespace detail;
    uint8_t h[0x80];
    if (size < sizeof(h) || !read(0, h, sizeof(h)) || std::memcmp(h, "NUP\1", 4)) {
        return {};
    }
    const uint64_t toc = Le64(h + 8), toc_size = Le64(h + 16), data_at = Le64(h + 56);
    const uint32_t count = npdm::Le32(h + 72);
    if (!count || count > 128 || toc < sizeof(h) || 48 + 64ull * count > toc_size) {
        return {};
    }
    std::vector<uint8_t> t(48 + 64 * count);
    if (!read(toc, t.data(), t.size()) || std::memcmp(t.data(), "TOC\1", 4) || npdm::Le32(t.data() + 4) != count) {
        return {};
    }
    // base (kind 0) and its updates (kind 1), lowest version first: the newest layer's facts win
    std::vector<Package> layers;
    Preview out{};
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* p = t.data() + 48 + 64 * i;
        const Package pack{Le64(p), Le64(p + 32), npdm::Le32(p + 20), npdm::Le32(p + 40), p[24]};
        if (pack.kind <= 1) {
            layers.push_back(pack);
        }
        if (pack.kind == 0) out.has_base = true;
        if (pack.kind == 1) {
            out.has_update = true;
            out.update_version = std::max(out.update_version, pack.version);
        }
        if (pack.kind == 2) out.dlc_count++;
        out.parts.push_back({pack.kind, pack.id, pack.version});
    }
    std::ranges::stable_sort(layers, [](const Package& a, const Package& b) {
        return a.kind != b.kind ? a.kind < b.kind : a.version < b.version;
    });

    out.ok = true;
    uint64_t update = 0;
    for (const auto& l : layers) {
        if (!(l.id & ~uint64_t{0xfff})) continue;
        if (!l.kind) { out.title_id = l.id; break; }
        update = l.id;
    }
    if (!out.title_id) {
        out.title_id = update & ~uint64_t{0xfff};
    }
    for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
        Fact f[COUNT + 1]{};
        const unsigned first = Facts(read, data_at, *it, f);
        if (out.version.empty()) out.version = Text(read, f[first + VERSION], 16);
        if (out.version.empty() && IsNacp(f[first + NACP])) out.version = Text(read, {f[first + NACP].at + 0x3060, 16}, 16);
        if (out.title.empty()) out.title = Text(read, f[first + TITLE], 128);
        if (out.publisher.empty()) out.publisher = Text(read, f[first + PUBLISHER], 128);
        if (!out.nacp_size && IsNacp(f[first + NACP])) {
            out.nacp_at = f[first + NACP].at;
            out.nacp_size = f[first + NACP].size;
        }
        if (!out.icon_size && IsIcon(read, f[first + ICON])) {
            out.icon_at = f[first + ICON].at;
            out.icon_size = f[first + ICON].size;
        }
        if (!out.memory.ok && f[first + NPDM].size >= 24) {
            uint8_t npdm[32]{};
            const size_t n = std::min<size_t>(f[first + NPDM].size, sizeof(npdm));
            if (read(f[first + NPDM].at, npdm, n)) {
                out.memory = npdm::ParseMemory({npdm, n});
            }
        }
    }
    return out;
}

// the donor is the game the Hub runs inside: the NUP runs in its process, so it needs at least the NUP's
// RM and SR. Unknown when either header is missing.
enum class Fit { Unknown, Fits, TooSmall };

inline Fit Fits(const npdm::Memory& nup, const npdm::Memory& donor) {
    if (!nup.ok || !donor.ok) {
        return Fit::Unknown;
    }
    return nup.rm_mib <= donor.rm_mib && nup.sr_mib <= donor.sr_mib ? Fit::Fits : Fit::TooSmall;
}

} // namespace sphaira::nup_preview
