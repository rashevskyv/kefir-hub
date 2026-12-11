// Shared helpers of tests/test_mod_merge*.cpp (not a test itself).
#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

#include "mod_merge.hpp"

namespace mm = sphaira::mods::merge;

inline int g_fail = 0;
inline int g_checks = 0;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

inline mm::Bytes B(const std::string& s) { return mm::Bytes(s.begin(), s.end()); }
inline std::string Str(mm::View v) { return std::string(v.begin(), v.end()); }

// Fake zstd: magic + the raw bytes. Enough to test the plumbing without a zstd library.
inline mm::Codec FakeCodec() {
    mm::Codec c;
    c.unzstd = [](mm::View in) -> std::optional<mm::Bytes> {
        if (!mm::detail::IsZstd(in)) return std::nullopt;
        return mm::Bytes(in.begin() + 4, in.end());
    };
    c.zstd = [](mm::View raw, mm::View) -> std::optional<mm::Bytes> {
        mm::Bytes o{0x28, 0xB5, 0x2F, 0xFD};
        o.insert(o.end(), raw.begin(), raw.end());
        return o;
    };
    return c;
}

struct F {
    std::string name;
    mm::Bytes data;
    uint32_t align = 4;
};

inline mm::Bytes MakeSarc(const std::vector<F>& files, bool big = false, uint32_t mult = 0x65, uint32_t min_align = 4) {
    mm::Sarc s;
    s.big = big;
    s.mult = mult;
    s.min_data_align = min_align;
    for (const auto& f : files) s.files.push_back({f.name, f.data, f.align, 0});
    const auto w = mm::SarcWrite(s, size_t(1) << 28);
    if (!w) { std::printf("MakeSarc failed\n"); std::exit(2); }
    return *w;
}

inline std::optional<mm::Sarc> Parse(mm::View v) { return mm::SarcParse(v); }

inline const mm::SarcFile* Find(const mm::Sarc& s, const std::string& n) {
    for (const auto& f : s.files) if (f.name == n) return &f;
    return nullptr;
}

inline mm::Merged Merge(mm::View base, const std::vector<mm::Bytes>& mods, const mm::Codec& c = FakeCodec(), const mm::Limits& l = {}) {
    std::vector<mm::View> v;
    for (const auto& m : mods) v.emplace_back(m);
    return mm::MergeFile(base, v, c, l);
}

inline int Finish(const char* name) {
    std::printf("%s: %d checks, %d failed\n", name, g_checks, g_fail);
    return g_fail ? 1 : 0;
}
