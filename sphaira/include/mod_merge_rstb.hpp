// Resource size tables for the Kefir Hub mod merge (std only, no exceptions).
//
// Primary sources read when this was written:
//  - BOTW RSTB: https://github.com/zeldamods/rstb  rstb/rstb.py (ResourceSizeTable, SizeCalculator)
//    and rstb/resource_factory_info.tsv. Layout: "RSTB", u32 crc count, u32 name count (both in the
//    file's byte order: BE = Wii U, LE = Switch), then crc entries {u32 crc32(name), u32 size}
//    sorted by crc (binary search in game), then name entries {char[128] zero padded, u32 size}.
//    Size of a "sarc" family resource on NX = align32(raw) + 0x168 + 0x68 (Wii U: +0xe4 +0x3c,
//    +0xe0 more for beventpack); extensions sarc, pack, bactorpack, bmodelsh, beventpack, stera, stats.
//  - TOTK RESTBL: https://github.com/NiceneNerd/restbl src/bin.rs, src/util.rs, src/lib.rs.
//    Layout (little endian): "RESTBL"(6), u32 version, u32 string block size (160), u32 crc
//    count, u32 name count (header 0x16); crc entries {u32 crc32, u32 value} sorted; name entries
//    {char[160] zero padded, u32 value} sorted by name. Lookup order: name table, then crc table.
//  - BCML https://github.com/NiceneNerd/BCML bcml/mergers/rstable.py: merged values are only ever
//    raised (an entry smaller than the stock value is dropped, larger wins), BOTW resource name is
//    the romfs path with the compressed ".s" extension turned into "." (sbactorpack -> bactorpack).
// NOT verified from a source: the TOTK value formula for archives (restbl does not define one;
// TKMM/TotkMerge source was not reachable). TOTK name mapping (strip ".zs") is from memory of the
// table contents ("Pack/Actor/X.pack"); lookups below only touch entries that exist.
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "mod_merge_yaz0.hpp"

namespace sphaira::mods::merge {

struct Grown {
    std::string name;
    uint32_t old_raw{}; // SMALLEST uncompressed size among the mods' copies
    uint32_t new_raw{}; // uncompressed size of the merged resource
    uint32_t base_raw{}; // the game's own copy; 0: it has none
};

struct SizeTable {
    bool restbl = false; // false: BOTW RSTB, true: TOTK RESTBL
    bool big = false;    // RSTB byte order
    uint32_t version = 1; // RESTBL
    std::map<uint32_t, uint32_t> crc;
    std::map<std::string, uint32_t> names;
};

inline auto Crc32(std::string_view s) -> uint32_t {
    static const auto table = [] {
        std::vector<uint32_t> t(256);
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            t[i] = c;
        }
        return t;
    }();
    uint32_t c = 0xFFFFFFFFu;
    for (const unsigned char ch : s) c = table[(c ^ ch) & 0xFF] ^ (c >> 8);
    return ~c;
}

namespace detail {
inline auto U32(View s, size_t o, bool big) -> uint32_t {
    return big ? (uint32_t(s[o]) << 24) | (uint32_t(s[o + 1]) << 16) | (uint32_t(s[o + 2]) << 8) | s[o + 3]
               : (uint32_t(s[o + 3]) << 24) | (uint32_t(s[o + 2]) << 16) | (uint32_t(s[o + 1]) << 8) | s[o];
}
inline void PutU32(Bytes& b, uint32_t v, bool big) {
    for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * (big ? 3 - i : i))));
}
// field of `len` bytes: NUL-terminated name, rest zero
inline auto ReadName(View s, size_t o, size_t len, std::string& out) -> bool {
    size_t n = 0;
    while (n < len && s[o + n] != 0) ++n;
    if (n == len) return false;
    for (size_t i = n; i < len; ++i) if (s[o + i] != 0) return false;
    out.assign(reinterpret_cast<const char*>(s.data() + o), n);
    return true;
}
} // namespace detail

// Exact: the input must be reproducible byte for byte by SizeTableWrite, else nullopt.
inline auto SizeTableParse(View s) -> std::optional<SizeTable> {
    using namespace detail;
    SizeTable t;
    uint64_t nc = 0, nn = 0;
    size_t pos = 0, name_len = 0;
    if (s.size() >= 0x16 && std::string_view(reinterpret_cast<const char*>(s.data()), 6) == "RESTBL") {
        t.restbl = true;
        t.version = U32(s, 6, false);
        if (U32(s, 10, false) != 160) return std::nullopt;
        nc = U32(s, 14, false);
        nn = U32(s, 18, false);
        pos = 0x16;
        name_len = 160;
        if (pos + nc * 8 + nn * 164 != s.size()) return std::nullopt;
    } else if (s.size() >= 12 && std::string_view(reinterpret_cast<const char*>(s.data()), 4) == "RSTB") {
        name_len = 128;
        pos = 12;
        int fits = 0;
        for (const bool big : {false, true}) {
            const uint64_t c = U32(s, 4, big), n = U32(s, 8, big);
            if (12 + c * 8 + n * 132 == s.size()) { t.big = big; nc = c; nn = n; ++fits; }
        }
        if (fits != 1) return std::nullopt; // wrong size or ambiguous byte order
    } else {
        return std::nullopt;
    }
    const bool be = !t.restbl && t.big;
    int64_t last = -1;
    for (uint64_t i = 0; i < nc; ++i, pos += 8) {
        const uint32_t k = U32(s, pos, be);
        if (int64_t(k) <= last) return std::nullopt;
        last = k;
        t.crc.emplace(k, U32(s, pos + 4, be));
    }
    const std::string* prev = nullptr;
    for (uint64_t i = 0; i < nn; ++i, pos += name_len + 4) {
        std::string nm;
        if (!ReadName(s, pos, name_len, nm)) return std::nullopt;
        if (prev && !(*prev < nm)) return std::nullopt;
        const auto it = t.names.emplace(std::move(nm), U32(s, pos + name_len, be)).first;
        prev = &it->first;
    }
    return t;
}

inline auto SizeTableWrite(const SizeTable& t, size_t max_size) -> std::optional<Bytes> {
    using namespace detail;
    const size_t name_len = t.restbl ? 160 : 128;
    const bool be = !t.restbl && t.big;
    const uint64_t total = (t.restbl ? 0x16 : 12) + t.crc.size() * 8ull + t.names.size() * (name_len + 4);
    if (total > max_size) return std::nullopt;
    Bytes o;
    o.reserve(size_t(total));
    if (t.restbl) {
        o.insert(o.end(), {'R', 'E', 'S', 'T', 'B', 'L'});
        PutU32(o, t.version, false);
        PutU32(o, 160, false);
    } else {
        o.insert(o.end(), {'R', 'S', 'T', 'B'});
    }
    PutU32(o, uint32_t(t.crc.size()), be);
    PutU32(o, uint32_t(t.names.size()), be);
    for (const auto& [k, v] : t.crc) { PutU32(o, k, be); PutU32(o, v, be); }
    for (const auto& [k, v] : t.names) {
        if (k.size() >= name_len) return std::nullopt;
        o.insert(o.end(), k.begin(), k.end());
        o.resize(o.size() + (name_len - k.size()), 0);
        PutU32(o, v, be);
    }
    return o;
}

inline auto SizeTableGet(const SizeTable& t, std::string_view name) -> std::optional<uint32_t> {
    if (const auto it = t.names.find(std::string(name)); it != t.names.end()) return it->second;
    if (const auto it = t.crc.find(Crc32(name)); it != t.crc.end()) return it->second;
    return std::nullopt;
}
// sets where the entry already is (name table first); false when there is no entry
inline auto SizeTableSet(SizeTable& t, std::string_view name, uint32_t v) -> bool {
    if (const auto it = t.names.find(std::string(name)); it != t.names.end()) { it->second = v; return true; }
    if (const auto it = t.crc.find(Crc32(name)); it != t.crc.end()) { it->second = v; return true; }
    return false;
}

// romfs path of a merged archive -> resource names the table may know it under
inline auto SizeTableNames(bool restbl, std::string_view path) -> std::vector<std::string> {
    while (!path.empty() && path.front() == '/') path.remove_prefix(1);
    std::vector<std::string> r{std::string(path)};
    if (restbl) {
        if (path.size() > 3 && path.substr(path.size() - 3) == ".zs") r.emplace_back(path.substr(0, path.size() - 3));
    } else {
        const auto dot = path.rfind('.');
        if (dot != std::string_view::npos && dot + 2 < path.size() && path[dot + 1] == 's' && path.substr(dot + 1) != "sarc") {
            std::string n(path.substr(0, dot + 1));
            n.append(path.substr(dot + 2));
            r.push_back(std::move(n));
        }
    }
    return r;
}

// BOTW exact size of a sarc-family resource, nullopt for anything else
inline auto BotwSarcSize(std::string_view name, uint32_t raw, bool wiiu) -> std::optional<uint32_t> {
    const auto dot = name.rfind('.');
    if (dot == std::string_view::npos) return std::nullopt;
    const auto e = name.substr(dot + 1);
    if (!(e == "sarc" || e == "pack" || e == "bactorpack" || e == "bmodelsh" || e == "beventpack" || e == "stera" || e == "stats")) {
        return std::nullopt;
    }
    const uint64_t a = (uint64_t(raw) + 31) & ~31ull;
    const uint64_t v = a + (wiiu ? 0xe4 + 0x3c + (e == "beventpack" ? 0xe0 : 0) : 0x168 + 0x68);
    if (v > 0xFFFFFFFFull) return std::nullopt;
    return uint32_t(v);
}

// Merge of the mods' tables, per entry. The loader serves a shared file from ONE mod, so any
// mod's value may belong to the file in use: value = the LARGEST among the tables that hold the
// entry (changed or not); never lowered under a file that is not merged (too large only wastes
// heap, too small corrupts it). `base` is only the fallback. An entry the base has and some mod
// lacks (that mod deleted it): RSTB drops it (BOTW computes a missing size itself, restoring the
// game's value is unsafe when that mod's file is bigger); RESTBL keeps it (TOTK's behaviour on a
// missing entry is unknown) with the largest value of the mods that hold it, else the base's, but
// only with two or more mods: one mod alone = its table as is. `clashes` counts entries that two
// mods changed to two different values.
inline auto SizeTableMerge(const SizeTable& base, const std::vector<const SizeTable*>& mods, uint32_t& clashes) -> SizeTable {
    SizeTable out = base;
    if (mods.empty()) return out;
    out.version = mods[0]->version; // the header of the table the loader served until now
    auto go = [&](auto member) {
        auto all = base.*member; // every key of the base and of the mods
        for (const auto* m : mods) for (const auto& kv : m->*member) all.emplace(kv);
        auto& om = out.*member;
        om.clear();
        for (const auto& kv : all) {
            const auto& k = kv.first;
            const auto b = (base.*member).find(k);
            const bool in_base = b != (base.*member).end();
            size_t held = 0;
            uint32_t best = 0, first = 0;
            bool changed = false, differ = false;
            for (const auto* m : mods) {
                const auto it = (m->*member).find(k);
                if (it == (m->*member).end()) continue;
                ++held;
                best = std::max(best, it->second);
                if (in_base && it->second == b->second) continue; // not a change
                if (changed && it->second != first) differ = true;
                if (!changed) first = it->second;
                changed = true;
            }
            if (differ) ++clashes;
            if (held == mods.size() || !in_base) om[k] = best;
            else if (out.restbl && mods.size() > 1) om[k] = held ? best : b->second;
        }
    };
    go(&SizeTable::crc);
    go(&SizeTable::names);
    return out;
}

// Raises the entries of archives the merge made bigger; see MergeSizeTable for the rule.
inline auto SizeTableGrow(SizeTable& merged, const SizeTable& base, const std::vector<const SizeTable*>& mods,
    std::span<const Grown> grown) -> bool {
    for (const auto& g : grown) {
        const uint64_t growth = g.new_raw > g.old_raw ? uint64_t(g.new_raw - g.old_raw) : 0;
        for (const auto& n : SizeTableNames(merged.restbl, g.name)) {
            const auto cur = SizeTableGet(merged, n);
            if (!cur) continue;
            uint32_t vmax = *cur;
            if (const auto b = SizeTableGet(base, n)) vmax = std::max(vmax, *b);
            for (const auto* m : mods) if (const auto v = SizeTableGet(*m, n)) vmax = std::max(vmax, *v);
            uint64_t nv = *cur;
            if (!merged.restbl) {
                if (const auto f = BotwSarcSize(n, g.new_raw, merged.big)) nv = std::max<uint64_t>(nv, *f);
            }
            if (growth) nv = std::max<uint64_t>(nv, uint64_t(vmax) + ((growth + 31) & ~31ull));
            // a mod that made the archive bigger and shipped no table leaves the game's value in
            // every copy: the game's own pair (value, size) is the one that is surely right.
            if (const auto b = SizeTableGet(base, n); b && g.base_raw && g.new_raw > g.base_raw) {
                nv = std::max<uint64_t>(nv, uint64_t(*b) + ((uint64_t(g.new_raw - g.base_raw) + 31) & ~31ull));
            }
            if (nv > 0xFFFFFFFFull) return false;
            SizeTableSet(merged, n, uint32_t(nv));
        }
    }
    return true;
}
} // namespace sphaira::mods::merge
