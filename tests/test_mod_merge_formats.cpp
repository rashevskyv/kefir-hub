// Mod merge formats: Yaz0, SARC, size tables, fuzzing, and (when MERGE_SAMPLES points at a
// folder) byte-exact round trips of real files. Files are only read, never copied.
#include <filesystem>
#include <fstream>

#include "mod_merge_test_util.hpp"

static uint32_t g_rng = 12345;
static uint32_t Rnd() { g_rng = g_rng * 1664525u + 1013904223u; return g_rng >> 8; }

static void Yaz0() {
    std::vector<mm::Bytes> cases;
    cases.push_back({});
    cases.push_back({1});
    cases.push_back(mm::Bytes(100000, 0));               // long runs, overlapping copies
    mm::Bytes rnd(5000);
    for (auto& b : rnd) b = uint8_t(Rnd());
    cases.push_back(rnd);                                  // incompressible
    mm::Bytes txt;
    for (int i = 0; i < 3000; ++i) { const auto s = "entry" + std::to_string(i % 37) + ";"; txt.insert(txt.end(), s.begin(), s.end()); }
    cases.push_back(txt);
    mm::Bytes far(9000);                                   // repeats farther than the 4096 window
    for (size_t i = 0; i < far.size(); ++i) far[i] = uint8_t((i % 5000) * 7);
    cases.push_back(far);
    for (const auto& c : cases) {
        const auto z = mm::Yaz0Encode(c, 0x40);
        uint32_t al = 0;
        const auto d = mm::Yaz0Decode(z, 1 << 20, &al);
        CHECK(d && *d == c && al == 0x40);
        CHECK(z.size() <= 16 + c.size() + (c.size() + 7) / 8); // worst case 112.5%: Yaz0 has no raw block
    }
    CHECK(mm::Yaz0Encode(cases[2], 0).size() < 2000);
    // strict decoder
    const auto z = mm::Yaz0Encode(txt, 0);
    CHECK(!mm::Yaz0Decode(mm::View(z).first(z.size() - 3), 1 << 20));
    CHECK(!mm::Yaz0Decode(z, 100)); // over the limit, before allocating
    mm::Bytes bad = z;
    bad[0] = 'X';
    CHECK(!mm::Yaz0Decode(bad, 1 << 20));
    mm::Bytes huge = {'Y', 'a', 'z', '0', 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 'a'};
    CHECK(!mm::Yaz0Decode(huge, size_t(-1)));
    mm::Bytes back = {'Y', 'a', 'z', '0', 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0x7F, 0x00, 0x05, 0, 0, 0};
    CHECK(!mm::Yaz0Decode(back, 1 << 20)); // copy before the start of the output
    for (int i = 0; i < 2000; ++i) { // mutated streams never crash
        mm::Bytes m = z;
        m[Rnd() % m.size()] ^= uint8_t(1u << (Rnd() % 8));
        (void)mm::Yaz0Decode(m, 1 << 20);
        m.resize(Rnd() % m.size());
        (void)mm::Yaz0Decode(m, 1 << 20);
    }
}

static void SarcFormat() {
    // hand-assembled little endian archive: one file "a" = "xyz", mult 0x65
    const mm::Bytes hand = {'S', 'A', 'R', 'C', 0x14, 0, 0xFF, 0xFE, 0x3F, 0, 0, 0, 0x3C, 0, 0, 0, 0, 1, 0, 0,
        'S', 'F', 'A', 'T', 0x0C, 0, 1, 0, 0x65, 0, 0, 0,
        0x61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 3, 0, 0, 0,
        'S', 'F', 'N', 'T', 8, 0, 0, 0, 'a', 0, 0, 0, 'x', 'y', 'z'};
    const auto p = mm::SarcParse(hand);
    CHECK(p && p->files.size() == 1 && p->files[0].name == "a" && Str(p->files[0].data) == "xyz");
    CHECK(mm::SarcRoundTrips(hand));
    const auto two = MakeSarc({{"c", B("RS")}, {"b", B("Q")}}, true);
    const auto t = Parse(two);
    CHECK(t && t->big && t->files.size() == 2 && t->files[0].name == "b");
    CHECK(two[6] == 0xFE && two[7] == 0xFF && mm::SarcRoundTrips(two));

    // synthetic archives of many shapes survive parse -> write unchanged
    const mm::Bytes blob(777, 3);
    std::vector<mm::Bytes> arcs;
    arcs.push_back(MakeSarc({}));
    arcs.push_back(MakeSarc({{"empty", {}}, {"x", B("1")}}));
    arcs.push_back(MakeSarc({{"a.gtx", blob, 0x2000}, {"b", blob, 4}, {"c.bffnt", blob, 0x1000}, {"d", {}, 0x100}}, true, 0x65));
    { mm::Sarc ns; ns.files.push_back({"\xC3\xA9", B("x"), 4, 0}); CHECK(!mm::SarcWrite(ns, 1 << 20)); } // non-ASCII name refused
    for (int i = 0; i < 50; ++i) {
        std::vector<F> fs;
        for (int k = 0; k < 1 + int(Rnd() % 12); ++k) {
            F f;
            f.name = "dir/f" + std::to_string(Rnd() % 1000) + (Rnd() % 2 ? ".bfres" : "");
            f.data.assign(Rnd() % 400, uint8_t(i));
            f.align = 1u << (Rnd() % 9);
            bool dup = false;
            for (const auto& o : fs) dup = dup || o.name == f.name;
            if (!dup) fs.push_back(f);
        }
        arcs.push_back(MakeSarc(fs, i % 2, i % 3 ? 0x65 : 0x1F, 1u << (Rnd() % 7)));
    }
    for (const auto& a : arcs) CHECK(mm::SarcRoundTrips(a));
}

static void SizeTableFormat() {
    mm::SizeTable t;
    t.names = {{"a/b.pack", 5}, {"z", 6}};
    t.crc = {{3, 30}, {0x8000, 99}, {0xFFFFFFFF, 1}};
    for (int mode = 0; mode < 3; ++mode) {
        t.restbl = mode == 2;
        t.big = mode == 1;
        const auto w = mm::SizeTableWrite(t, 1 << 20);
        CHECK(w);
        if (!w) continue;
        CHECK(w->size() == (t.restbl ? 0x16 + 24 + 2 * 164 : 12 + 24 + 2 * 132));
        const auto p = mm::SizeTableParse(*w);
        CHECK(p && p->crc == t.crc && p->names == t.names && p->big == t.big && p->restbl == t.restbl);
        const auto w2 = p ? mm::SizeTableWrite(*p, 1 << 20) : std::nullopt;
        CHECK(w2 && *w2 == *w);
        // truncated / extended / unsorted / dirty padding are refused
        for (size_t n = 0; n < w->size(); ++n) CHECK(!mm::SizeTableParse(mm::View(*w).first(n)));
        mm::Bytes e = *w;
        e.push_back(0);
        CHECK(!mm::SizeTableParse(e));
        mm::Bytes d = *w;
        d[d.size() - 10] = 'X'; // junk after the NUL in the last name field
        CHECK(!mm::SizeTableParse(d));
    }
    // known CRC32 value
    CHECK(mm::Crc32("123456789") == 0xCBF43926u);
    // hand-made RSTB, big endian, one crc entry
    mm::Bytes h = {'R', 'S', 'T', 'B', 0, 0, 0, 1, 0, 0, 0, 0, 0xDE, 0xAD, 0xBE, 0xEF, 0, 0, 0x10, 0};
    const auto p = mm::SizeTableParse(h);
    CHECK(p && p->big && p->crc.at(0xDEADBEEF) == 0x1000);
    // unsorted crc entries are refused
    mm::Bytes u = {'R', 'S', 'T', 'B', 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 1, 0, 0, 0, 3, 0, 0, 0, 1};
    CHECK(!mm::SizeTableParse(u));
}

static void Fuzz() {
    const auto codec = FakeCodec();
    const auto inner = MakeSarc({{"x", B("xx")}, {"y", B("yy")}});
    const auto base = MakeSarc({{"a", B("0")}, {"n.sarc", inner}, {"z.sbfoo", mm::Yaz0Encode(inner, 0)}});
    const auto good = MakeSarc({{"a", B("1")}, {"n.sarc", inner}, {"z.sbfoo", mm::Yaz0Encode(inner, 0)}});
    mm::SizeTable st;
    st.names = {{"p", 1}};
    st.crc = {{5, 6}};
    const auto table = *mm::SizeTableWrite(st, 1 << 16);
    st.names = {{"p", 2}};
    const auto table2 = *mm::SizeTableWrite(st, 1 << 16);
    for (const mm::Bytes* src : {&base, &good, &table}) {
        for (size_t n = 0; n < src->size(); ++n) { // every truncation
            const mm::Bytes cut(src->begin(), src->begin() + ptrdiff_t(n));
            // a truncated mod is refused (n == 0 is an empty file: not a container either)
            CHECK(Merge({}, {cut, src == &table ? table : good}, codec).outcome == mm::Outcome::Unsupported);
            // a truncated base is examined as soon as the mods differ; n == 0 means "no base"
            const bool t = src == &table;
            const auto r = Merge(cut, {t ? table : good, t ? table2 : base}, codec);
            CHECK(n == 0 ? r.outcome != mm::Outcome::Unsupported : r.outcome == mm::Outcome::Unsupported);
            if (src != &table) CHECK(!mm::SarcParse(cut) && !mm::ListSarc(cut));
            else CHECK(!mm::SizeTableParse(cut));
        }
        for (int i = 0; i < 3000; ++i) { // bit flips anywhere, as base or as mod
            mm::Bytes m = *src;
            m[Rnd() % m.size()] ^= uint8_t(1u << (Rnd() % 8));
            for (const auto& r : {Merge(m, {good, base}, codec), Merge(base, {m, good}, codec), Merge({}, {m, m}, codec)}) {
                // inputs are plain at the top, so a merged result must be an exact archive or table
                if (r.outcome == mm::Outcome::Merged) CHECK(mm::SarcRoundTrips(r.data) || mm::SizeTableParse(r.data));
            }
        }
    }
    // a hostile size field must not allocate
    mm::Bytes big = base;
    big[8] = 0xFF; big[9] = 0xFF; big[10] = 0xFF; big[11] = 0xFF;
    CHECK(!mm::SarcParse(big));
    mm::Limits tiny;
    tiny.max_raw = 64;
    CHECK(Merge(base, {good, good}, codec, tiny).outcome == mm::Outcome::Unsupported);
}

// ---- real files (read only): MERGE_SAMPLES=<folder>
static void Real(const std::filesystem::path& root) {
    namespace fs = std::filesystem;
    int total = 0, exact = 0, inner_total = 0, inner_exact = 0, yaz = 0, merged = 0;
    std::vector<std::string> bad;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || it->file_size(ec) > (96u << 20)) continue;
        std::ifstream f(it->path(), std::ios::binary);
        mm::Bytes data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        mm::View v = data;
        mm::Bytes raw;
        if (mm::detail::Has(v, "Yaz0")) {
            auto d = mm::Yaz0Decode(v, 256u << 20);
            if (!d) { bad.push_back("yaz0:" + it->path().string()); continue; }
            ++yaz;
            const auto z = mm::Yaz0Encode(*d, 0);
            CHECK(mm::Yaz0Decode(z, 256u << 20) == d);
            raw = std::move(*d);
        } else {
            raw = std::move(data);
        }
        const auto kind = mm::detail::KindOf(raw);
        if (kind == mm::detail::Kind::Sarc) {
            ++total;
            if (mm::SarcRoundTrips(raw)) ++exact; else bad.push_back(it->path().string());
            if (const auto s = mm::SarcParse(raw)) {
                for (const auto& e : s->files) {
                    mm::View ev = e.data;
                    mm::Bytes er;
                    if (mm::detail::Has(ev, "Yaz0")) { auto d = mm::Yaz0Decode(ev, 256u << 20); if (!d) continue; er = std::move(*d); }
                    else er.assign(ev.begin(), ev.end());
                    if (mm::detail::KindOf(er) != mm::detail::Kind::Sarc) continue;
                    ++inner_total;
                    if (mm::SarcRoundTrips(er)) ++inner_exact; else bad.push_back(it->path().string() + "//" + e.name);
                }
                // merge smoke test: a mod that adds one file to the real archive
                mm::Sarc add = *s;
                add.files.push_back({"zz_added_by_test", B("x"), 4, 0});
                mm::Sarc add2 = *s;
                add2.files.push_back({"zz_added_by_test2", B("y"), 4, 0});
                const auto w = mm::SarcWrite(add, 512u << 20), w2 = mm::SarcWrite(add2, 512u << 20);
                if (w && w2 && mm::SarcRoundTrips(raw)) {
                    const auto r = Merge(raw, {*w, *w2});
                    const auto m = mm::SarcParse(r.data);
                    CHECK(r.outcome == mm::Outcome::Merged && m && m->files.size() == s->files.size() + 2);
                    if (r.outcome == mm::Outcome::Merged) ++merged;
                    // and the merge of unchanged mods gives the file back
                    CHECK(Merge(raw, {raw, raw}).outcome == mm::Outcome::PriorityWins);
                }
            }
        } else if (kind != mm::detail::Kind::None) {
            ++total;
            const auto p = mm::SizeTableParse(raw);
            const auto w = p ? mm::SizeTableWrite(*p, raw.size() + 16) : std::nullopt;
            if (w && *w == raw) ++exact; else bad.push_back(it->path().string());
        }
    }
    std::printf("REAL %s: %d top-level (%d exact), %d nested sarc (%d exact), %d yaz0 files, %d merge smoke ok\n",
        root.string().c_str(), total, exact, inner_total, inner_exact, yaz, merged);
    for (size_t i = 0; i < bad.size() && i < 10; ++i) std::printf("  not exact: %s\n", bad[i].c_str());
}

int main() {
    Yaz0();
    SarcFormat();
    SizeTableFormat();
    Fuzz();
    if (const char* s = std::getenv("MERGE_SAMPLES")) {
        std::error_code ec;
        if (std::filesystem::is_directory(s, ec)) Real(s);
    } else {
        std::printf("MERGE_SAMPLES not set: real-file round trip skipped\n");
    }
    return Finish("test_mod_merge_formats");
}
