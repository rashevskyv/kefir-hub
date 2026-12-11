// Content merge of container files that several LayeredFS mods changed (std only, no
// exceptions). Rule one: anything not exact -> Outcome::Unsupported, the caller keeps file
// priority. See mod_merge_yaz0.hpp / _sarc.hpp / _rstb.hpp for the primary sources.
//
// Deletion rule: an inner entry a mod deleted is KEPT (BCML bcml/mergers/pack.py merge_sarcs
// builds the union of every mod's files and never drops one; we do the same).
// Nested entries are merged recursively with the same 3-way rule (BCML merges nested packs
// the same way); a nested entry whose copies are not a known container keeps the first mod's.
#pragma once

#include <cstring>
#include <functional>
#include <map>
#include <set>

#include "mod_merge_rstb.hpp"
#include "mod_merge_sarc.hpp"
#include "mod_merge_yaz0.hpp"

namespace sphaira::mods::merge {

struct Codec {
    std::function<std::optional<Bytes>(View compressed)> unzstd;
    std::function<std::optional<Bytes>(View raw, View like)> zstd;
};

enum class Outcome : uint8_t {
    Merged,
    PriorityWins,
    Unsupported,
};

struct Merged {
    Outcome outcome{};
    Bytes data;
    uint32_t clashes{};
    uint32_t raw_size{};
    uint32_t old_raw{}; // SMALLEST uncompressed size among the mods' copies (0 = unknown)
    uint32_t base_raw{}; // uncompressed size of the game's copy (0 = it has none)
    // inner resources a nested merge rewrote (name = path inside its archive); the caller adds
    // them to the `grown` list of MergeSizeTable, their size table entries grow too
    std::vector<Grown> inner;
};

namespace detail {
enum class Kind : uint8_t { None, Sarc, Rstb, Restbl };
enum class Wrap : uint8_t { None, Yaz0, Zstd };

inline auto IsZstd(View s) -> bool { return s.size() >= 4 && s[0] == 0x28 && s[1] == 0xB5 && s[2] == 0x2F && s[3] == 0xFD; }
inline auto Has(View s, std::string_view magic) -> bool {
    return s.size() >= magic.size() && std::memcmp(s.data(), magic.data(), magic.size()) == 0;
}
inline auto KindOf(View raw) -> Kind {
    if (Has(raw, "SARC")) return Kind::Sarc;
    if (Has(raw, "RESTBL")) return Kind::Restbl;
    if (Has(raw, "RSTB")) return Kind::Rstb;
    return Kind::None;
}
inline auto Same(View a, View b) -> bool {
    return a.size() == b.size() && (a.empty() || std::memcmp(a.data(), b.data(), a.size()) == 0);
}

struct Unwrapped {
    Wrap wrap = Wrap::None;
    uint32_t y_align = 0;
    Bytes raw;
    Kind kind = Kind::None;
};

inline auto Unwrap(View in, const Codec& c, const Limits& l) -> std::optional<Unwrapped> {
    Unwrapped u;
    if (Has(in, "Yaz0")) {
        auto r = Yaz0Decode(in, l.max_raw, &u.y_align);
        if (!r) return std::nullopt;
        u.wrap = Wrap::Yaz0;
        u.raw = std::move(*r);
    } else if (IsZstd(in)) {
        if (!c.unzstd) return std::nullopt;
        auto r = c.unzstd(in);
        if (!r || r->size() > l.max_raw) return std::nullopt;
        u.wrap = Wrap::Zstd;
        u.raw = std::move(*r);
    } else {
        if (in.size() > l.max_raw) return std::nullopt;
        u.raw.assign(in.begin(), in.end());
    }
    u.kind = KindOf(u.raw);
    return u;
}

// compress `raw` the way `like` (parsed from `like_stored`) was compressed; verified by decoding
inline auto Rewrap(const Unwrapped& like, View like_stored, Bytes raw, const Codec& c, const Limits& l) -> std::optional<Bytes> {
    if (like.wrap == Wrap::None) return raw;
    std::optional<Bytes> out;
    if (like.wrap == Wrap::Yaz0) {
        out = Yaz0Encode(raw, like.y_align);
        const auto back = Yaz0Decode(*out, l.max_raw);
        if (!back || !Same(*back, raw)) return std::nullopt;
    } else {
        if (!c.zstd || !c.unzstd) return std::nullopt;
        out = c.zstd(raw, like_stored);
        if (!out || !IsZstd(*out)) return std::nullopt;
        const auto back = c.unzstd(*out);
        if (!back || !Same(*back, raw)) return std::nullopt;
    }
    return out;
}

// same content after removing compression
inline auto SameContent(View a, View b, const Codec& c, const Limits& l) -> bool {
    if (Same(a, b)) return true;
    if (!(Has(a, "Yaz0") || IsZstd(a) || Has(b, "Yaz0") || IsZstd(b))) return false;
    const auto ua = Unwrap(a, c, l);
    const auto ub = Unwrap(b, c, l);
    return ua && ub && Same(ua->raw, ub->raw);
}

struct Engine {
    const Codec& codec;
    const Limits& lim;
    std::span<const Grown> grown;
    uint32_t clashes = 0;
    std::vector<Grown> inner; // nested resources rewritten so far
};

inline auto MergeRaw(Engine& e, Kind k, View base, const std::vector<View>& mods, int depth) -> std::optional<Bytes>;

inline auto MergeSizeRaw(Engine& e, View base, const std::vector<View>& mods, int depth) -> std::optional<Bytes> {
    std::vector<SizeTable> t;
    t.reserve(mods.size());
    for (const auto m : mods) {
        auto p = SizeTableParse(m);
        if (!p || (!t.empty() && (p->restbl != t[0].restbl || p->big != t[0].big))) return std::nullopt;
        t.push_back(std::move(*p));
    }
    SizeTable b;
    b.restbl = t[0].restbl;
    b.big = t[0].big;
    b.version = t[0].version;
    if (!base.empty()) {
        auto p = SizeTableParse(base);
        if (!p || p->restbl != b.restbl || p->big != b.big) return std::nullopt;
        b = std::move(*p);
    }
    std::vector<const SizeTable*> ptrs;
    for (const auto& x : t) ptrs.push_back(&x);
    auto merged = SizeTableMerge(b, ptrs, e.clashes);
    if (depth == 0 && !SizeTableGrow(merged, b, ptrs, e.grown)) return std::nullopt;
    return SizeTableWrite(merged, e.lim.max_raw);
}

// one inner entry: base copy `b` (may be null), each mod's copy (null when absent)
inline auto MergeEntry(Engine& e, const std::string& name, const SarcFile* b, const std::vector<const SarcFile*>& m, int depth) -> Bytes {
    std::vector<const SarcFile*> changed;
    for (const auto* x : m) {
        if (x && (!b || !SameContent(x->data, b->data, e.codec, e.lim))) changed.push_back(x);
    }
    if (changed.empty()) return b ? b->data : Bytes{};
    std::vector<const SarcFile*> reps;
    for (const auto* x : changed) {
        bool found = false;
        for (const auto* r : reps) {
            if (SameContent(x->data, r->data, e.codec, e.lim)) { found = true; break; }
        }
        if (!found) reps.push_back(x);
    }
    if (reps.size() == 1) return changed[0]->data;

    if (depth < e.lim.max_depth) {
        std::vector<Unwrapped> u;
        bool ok = true;
        for (const auto* r : reps) {
            auto w = Unwrap(r->data, e.codec, e.lim);
            if (!w || w->kind == Kind::None || (!u.empty() && w->kind != u[0].kind)) { ok = false; break; }
            u.push_back(std::move(*w));
        }
        Unwrapped ub;
        if (ok && b) {
            auto w = Unwrap(b->data, e.codec, e.lim);
            if (!w || w->kind != u[0].kind) ok = false;
            else ub = std::move(*w);
        }
        if (ok) {
            std::vector<View> views;
            for (const auto& x : u) views.push_back(x.raw);
            const size_t mark = e.inner.size();
            auto raw = MergeRaw(e, u[0].kind, ub.raw, views, depth + 1);
            if (raw) {
                // smallest copy: `vmax + round32(new - old)` then bounds every (value, copy) pairing
                const auto present = size_t(std::count_if(m.begin(), m.end(), [](const SarcFile* x) { return x != nullptr; }));
                size_t old = b && present > changed.size() ? ub.raw.size() : SIZE_MAX; // a mod kept the game's copy
                for (const auto& x : u) old = std::min(old, x.raw.size());
                const Grown g{name, uint32_t(old), uint32_t(raw->size()), b ? uint32_t(ub.raw.size()) : 0};
                auto out = Rewrap(u[0], reps[0]->data, std::move(*raw), e.codec, e.lim);
                if (out) {
                    e.inner.push_back(g);
                    return std::move(*out);
                }
            }
            e.inner.erase(e.inner.begin() + ptrdiff_t(mark), e.inner.end()); // fell back: nothing was rewritten
        }
    }
    ++e.clashes;
    return reps[0]->data;
}

inline auto MergeSarc(Engine& e, View base, const std::vector<View>& mods, int depth) -> std::optional<Bytes> {
    std::vector<Sarc> a;
    a.reserve(mods.size());
    for (const auto m : mods) {
        auto p = SarcParse(m);
        if (!p) return std::nullopt;
        a.push_back(std::move(*p));
    }
    Sarc b;
    b.big = a[0].big;
    b.mult = a[0].mult;
    b.min_data_align = a[0].min_data_align;
    if (!base.empty()) {
        auto p = SarcParse(base);
        if (!p || !SarcRoundTrips(base)) return std::nullopt;
        b = std::move(*p);
    } else if (!SarcRoundTrips(mods[0])) {
        return std::nullopt;
    }
    using Map = std::map<std::string, const SarcFile*>;
    auto index = [](const Sarc& s) {
        Map r;
        for (const auto& f : s.files) r.emplace(f.name, &f);
        return r;
    };
    const Map bm = index(b);
    std::vector<Map> am;
    std::set<std::string> names;
    for (const auto& f : b.files) names.insert(f.name);
    for (const auto& s : a) {
        am.push_back(index(s));
        for (const auto& f : s.files) names.insert(f.name);
    }
    Sarc out;
    out.big = b.big;
    out.mult = b.mult;
    out.min_data_align = b.min_data_align;
    for (const auto& n : names) {
        const auto bi = bm.find(n);
        const SarcFile* be = bi == bm.end() ? nullptr : bi->second;
        std::vector<const SarcFile*> m;
        uint32_t align = 4;
        if (be) align = std::max(align, be->align);
        for (const auto& mp : am) {
            const auto it = mp.find(n);
            m.push_back(it == mp.end() ? nullptr : it->second);
            if (it != mp.end()) align = std::max(align, it->second->align);
        }
        SarcFile f;
        f.name = n;
        f.data = MergeEntry(e, n, be, m, depth);
        f.align = std::max(align, SarcRuleAlignment(n, f.data, out.big));
        out.files.push_back(std::move(f));
    }
    return SarcWrite(out, e.lim.max_raw);
}

inline auto MergeRaw(Engine& e, Kind k, View base, const std::vector<View>& mods, int depth) -> std::optional<Bytes> {
    if (k == Kind::Sarc) return MergeSarc(e, base, mods, depth);
    if (k == Kind::Rstb || k == Kind::Restbl) return MergeSizeRaw(e, base, mods, depth);
    return std::nullopt;
}

// two archives hold the same names with the same bytes (layout may differ)
inline auto SameFiles(View a, View b) -> bool {
    const auto x = SarcParse(a), y = SarcParse(b);
    if (!x || !y || x->files.size() != y->files.size()) return false;
    std::map<std::string, const Bytes*> m;
    for (const auto& f : y->files) m.emplace(f.name, &f.data);
    for (const auto& f : x->files) {
        const auto it = m.find(f.name);
        if (it == m.end() || !Same(f.data, *it->second)) return false;
    }
    return true;
}

inline auto MergeTop(View base, std::span<const View> mods, std::span<const Grown> grown, bool size_only, const Codec& codec,
    const Limits& lim) -> Merged {
    Merged res;
    res.outcome = Outcome::Unsupported;
    std::vector<View> in(mods.begin(), mods.end());
    if (in.empty()) {
        if (!size_only || base.empty()) return res;
        in.push_back(base);
    }
    std::vector<Unwrapped> u;
    for (const auto m : in) {
        auto w = Unwrap(m, codec, lim);
        if (!w || w->kind == Kind::None || (!u.empty() && w->kind != u[0].kind)) return res;
        u.push_back(std::move(*w));
    }
    const Kind kind = u[0].kind;
    const bool table = kind != Kind::Sarc;
    if (size_only && !table) return res;
    Unwrapped ub;
    if (!base.empty()) {
        auto w = Unwrap(base, codec, lim);
        if (!w || w->kind != kind) return res;
        ub = std::move(*w);
    }
    res.raw_size = uint32_t(u[0].raw.size());
    res.base_raw = uint32_t(ub.raw.size());
    res.old_raw = res.raw_size;
    for (const auto& x : u) res.old_raw = std::min<uint32_t>(res.old_raw, uint32_t(x.raw.size()));
    auto priority = [&] { res.outcome = Outcome::PriorityWins; return res; };
    if (!(size_only && !grown.empty())) {
        bool identical = true;
        for (const auto& x : u) identical = identical && Same(x.raw, u[0].raw);
        if (identical && !size_only) return priority();
        if (identical && size_only && in.size() == 1 && Same(u[0].raw, ub.raw)) return priority();
    }
    std::vector<View> raws;
    for (const auto& x : u) raws.emplace_back(x.raw);
    if (kind == Kind::Sarc) { // exactly one mod differs from the base: its file is the answer
        size_t differing = 0, k = 0;
        for (size_t i = 0; i < u.size(); ++i) {
            if (base.empty() || !Same(u[i].raw, ub.raw)) { ++differing; k = i; }
        }
        if (differing == 0 || (differing == 1 && k == 0)) return priority();
        if (differing == 1) {
            if (!SarcParse(u[k].raw)) return res;
            auto out = Rewrap(u[0], in[0], u[k].raw, codec, lim);
            if (!out) return res;
            res.outcome = Outcome::Merged;
            res.data = std::move(*out);
            res.raw_size = uint32_t(u[k].raw.size());
            return res;
        }
    }
    Engine e{codec, lim, grown, 0, {}};
    auto raw = MergeRaw(e, kind, ub.raw, raws, 0);
    if (!raw || raw->size() > lim.max_raw || raw->size() > 0xFFFFFFFFull) return res;
    res.clashes = e.clashes;
    res.raw_size = uint32_t(raw->size());
    if (Same(*raw, u[0].raw) || (kind == Kind::Sarc && SameFiles(*raw, u[0].raw))) return priority();
    auto out = Rewrap(u[0], in[0], std::move(*raw), codec, lim);
    if (!out) { res.clashes = 0; return res; }
    res.outcome = Outcome::Merged;
    res.data = std::move(*out);
    res.inner = std::move(e.inner);
    return res;
}
} // namespace detail

auto inline MergeFile(View base, std::span<const View> mods, const Codec& codec, const Limits& limits = {}) -> Merged {
    return detail::MergeTop(base, mods, {}, false, codec, limits);
}

// Applies `grown` to the size table. `mods` holds 0 or 1 or more tables: with 0 the answer is
// `base` plus the growth, with 1 that mod's table plus the growth.
// Rule for a grown archive that has an entry: value = max(merged value,
//   BOTW sarc-family formula align32(new_raw)+0x168+0x68 (Wii U: +0xe4+0x3c) when it is exact,
//   largest value any table had + (new_raw-old_raw) rounded up to 32 (old_raw = SMALLEST copy, so
//     this holds for every pairing of a value with a copy),
//   the game's value + (new_raw-base_raw) rounded up to 32).
// Values only go up; a value that is too big only wastes heap, one too small corrupts it.
auto inline MergeSizeTable(View base, std::span<const View> mods, std::span<const Grown> grown, const Codec& codec,
    const Limits& limits = {}) -> Merged {
    return detail::MergeTop(base, mods, grown, true, codec, limits);
}

auto inline IsSizeTablePath(std::string_view romfs_path) -> bool {
    const auto slash = romfs_path.find_last_of("/\\");
    std::string name(slash == std::string_view::npos ? romfs_path : romfs_path.substr(slash + 1));
    for (auto& c : name) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    auto ends = [&](std::string_view s) { return name.size() >= s.size() && name.compare(name.size() - s.size(), s.size(), s) == 0; };
    return name.rfind("resourcesizetable.", 0) == 0 && (ends(".srsizetable") || ends(".rsizetable") || ends(".rsizetable.zs"));
}

// `head`: the first bytes of a file (up to 16 are enough)
auto inline LooksMergeable(View head) -> bool {
    using namespace detail;
    return Has(head, "SARC") || Has(head, "Yaz0") || IsZstd(head) || Has(head, "RSTB") || Has(head, "RESTBL");
}
} // namespace sphaira::mods::merge
