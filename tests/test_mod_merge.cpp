// Mod content merge: 3-way rule, nesting, wrappers, size tables. Format tests (codec, round
// trip, fuzz, real files) are in test_mod_merge_formats.cpp.
#include "mod_merge_test_util.hpp"

static void ThreeWay() {
    const auto base = MakeSarc({{"a", B("base-a")}, {"b", B("base-b")}, {"c", B("base-c")}});
    const auto m1 = MakeSarc({{"a", B("m1-a")}, {"b", B("base-b")}, {"c", B("base-c")}});
    const auto m2 = MakeSarc({{"a", B("base-a")}, {"b", B("m2-b")}, {"c", B("base-c")}});
    auto r = Merge(base, {m1, m2});
    CHECK(r.outcome == mm::Outcome::Merged);
    CHECK(r.clashes == 0);
    const auto s = Parse(r.data);
    CHECK(s && s->files.size() == 3);
    if (s) {
        CHECK(Str(Find(*s, "a")->data) == "m1-a");
        CHECK(Str(Find(*s, "b")->data) == "m2-b");
        CHECK(Str(Find(*s, "c")->data) == "base-c");
    }
    CHECK(r.raw_size == r.data.size());
    CHECK(r.old_raw == m1.size());

    // both change "a" differently, not a container: the first wins, one clash
    const auto m3 = MakeSarc({{"a", B("m3-a")}, {"b", B("base-b")}, {"c", B("base-c")}});
    r = Merge(base, {m1, m3});
    CHECK(r.clashes == 1);
    // m1 is the only file that differs from the base in "a" except m3: result == m1 content
    CHECK(r.outcome == mm::Outcome::PriorityWins);
    r = Merge(base, {m3, m2, m1});
    CHECK(r.outcome == mm::Outcome::Merged && r.clashes == 1);
    if (const auto s3 = Parse(r.data)) {
        CHECK(Str(Find(*s3, "a")->data) == "m3-a");
        CHECK(Str(Find(*s3, "b")->data) == "m2-b");
    } else CHECK(false);

    // the same change twice is no clash
    r = Merge(base, {m1, m1, m2});
    CHECK(r.outcome == mm::Outcome::Merged && r.clashes == 0);

    // deletion: a mod without "c" does not remove it
    const auto d = MakeSarc({{"a", B("base-a")}, {"b", B("base-b")}});
    const auto d1 = MakeSarc({{"a", B("m1-a")}, {"b", B("base-b")}});
    r = Merge(base, {d, d1});
    CHECK(r.outcome == mm::Outcome::Merged);
    if (const auto sd = Parse(r.data)) CHECK(Find(*sd, "c") && Str(Find(*sd, "a")->data) == "m1-a");
    else CHECK(false);
}

static void NoBaseAndShortcuts() {
    const auto m1 = MakeSarc({{"a", B("1")}, {"x", B("only1")}});
    const auto m2 = MakeSarc({{"a", B("2")}, {"y", B("only2")}});
    auto r = Merge({}, {m1, m2});
    CHECK(r.outcome == mm::Outcome::Merged && r.clashes == 1);
    if (const auto s = Parse(r.data)) {
        CHECK(s->files.size() == 3 && Str(Find(*s, "a")->data) == "1");
        CHECK(Find(*s, "x") && Find(*s, "y"));
    } else CHECK(false);

    CHECK(Merge({}, {m1}).outcome == mm::Outcome::PriorityWins);
    CHECK(Merge({}, {m1, m1}).outcome == mm::Outcome::PriorityWins);
    CHECK(Merge(m1, {m1, m1}).outcome == mm::Outcome::PriorityWins);
    // the first mod equals the base, the second changed: the answer is the second file
    const auto base = MakeSarc({{"a", B("base")}});
    const auto ch = MakeSarc({{"a", B("changed")}});
    r = Merge(base, {base, ch});
    CHECK(r.outcome == mm::Outcome::Merged && r.data == ch);
    CHECK(Merge({}, {}).outcome == mm::Outcome::Unsupported);
    CHECK(Merge({}, {B("not a container at all")}).outcome == mm::Outcome::Unsupported);
    CHECK(Merge({}, {m1, B("plain")}).outcome == mm::Outcome::Unsupported);
    CHECK(Merge(B("junk"), {m1, m2}).outcome == mm::Outcome::Unsupported);
}

static void Nested() {
    auto inner = [](const std::string& x, const std::string& y) { return MakeSarc({{"x", B(x)}, {"y", B(y)}}); };
    const auto base = MakeSarc({{"n.sarc", inner("x0", "y0")}, {"k", B("k")}});
    const auto m1 = MakeSarc({{"n.sarc", inner("x1", "y0")}, {"k", B("k")}});
    const auto m2 = MakeSarc({{"n.sarc", inner("x0", "y2")}, {"k", B("k")}});
    auto r = Merge(base, {m1, m2});
    CHECK(r.outcome == mm::Outcome::Merged && r.clashes == 0);
    if (const auto s = Parse(r.data)) {
        const auto in = Parse(Find(*s, "n.sarc")->data);
        CHECK(in && Str(Find(*in, "x")->data) == "x1" && Str(Find(*in, "y")->data) == "y2");
    } else CHECK(false);

    // depth limit: no recursion allowed -> the first mod's nested file, one clash
    // (m2q adds a file so the result differs from m1 and is really merged)
    mm::Limits l;
    l.max_depth = 0;
    const auto m2q = MakeSarc({{"n.sarc", inner("x0", "y2")}, {"k", B("k")}, {"q", B("q")}});
    r = Merge(base, {m1, m2q}, FakeCodec(), l);
    CHECK(r.outcome == mm::Outcome::Merged && r.clashes == 1);
    CHECK(r.inner.empty());
    if (const auto s = Parse(r.data)) {
        const auto in = Parse(Find(*s, "n.sarc")->data);
        CHECK(in && Str(Find(*in, "x")->data) == "x1" && Str(Find(*in, "y")->data) == "y0");
        CHECK(Find(*s, "q"));
    } else CHECK(false);

    // nested and Yaz0-compressed with the first mod's alignment kept
    const auto z1 = mm::Yaz0Encode(inner("x1", "y0"), 0x80);
    const auto z2 = mm::Yaz0Encode(inner("x0", "y2"), 0x80);
    const auto zb = mm::Yaz0Encode(inner("x0", "y0"), 0x80);
    const auto sb = MakeSarc({{"p.sbfoo", zb}});
    r = Merge(sb, {MakeSarc({{"p.sbfoo", z1}}), MakeSarc({{"p.sbfoo", z2}})});
    CHECK(r.outcome == mm::Outcome::Merged && r.clashes == 0);
    if (const auto s = Parse(r.data)) {
        const auto& d = Find(*s, "p.sbfoo")->data;
        CHECK(d.size() > 16 && std::memcmp(d.data(), "Yaz0", 4) == 0);
        CHECK(mm::Yaz0Peek(d) && mm::Yaz0Peek(d)->alignment == 0x80);
        const auto raw = mm::Yaz0Decode(d, 1 << 20);
        const auto in = raw ? Parse(*raw) : std::nullopt;
        CHECK(in && Str(Find(*in, "x")->data) == "x1" && Str(Find(*in, "y")->data) == "y2");
    } else CHECK(false);

    // the same inner content compressed differently is no change
    const auto zb2 = mm::Yaz0Encode(inner("x0", "y0"), 0);
    { const auto q = Merge(sb, {MakeSarc({{"p.sbfoo", zb2}}), MakeSarc({{"p.sbfoo", zb}})}); CHECK(q.outcome != mm::Outcome::Unsupported && q.clashes == 0); }
}

static void OuterWrap() {
    const auto base = MakeSarc({{"a", B("0")}});
    const auto m1 = MakeSarc({{"a", B("1")}, {"p", B("p")}});
    const auto m2 = MakeSarc({{"a", B("0")}, {"q", B("q")}});
    const auto codec = FakeCodec();
    auto z = [&](const mm::Bytes& b) { return *codec.zstd(b, {}); };
    auto r = Merge(z(base), {z(m1), z(m2)});
    CHECK(r.outcome == mm::Outcome::Merged);
    CHECK(mm::detail::IsZstd(r.data));
    const auto raw = codec.unzstd(r.data);
    const auto s = raw ? Parse(*raw) : std::nullopt;
    CHECK(s && s->files.size() == 3);
    CHECK(r.raw_size == (raw ? raw->size() : 0));
    // no zstd codec: cannot decode, so not merged
    CHECK(Merge(z(base), {z(m1), z(m2)}, mm::Codec{}).outcome == mm::Outcome::Unsupported);
    // Yaz0 outer
    r = Merge(base, {mm::Yaz0Encode(m1, 0x10), mm::Yaz0Encode(m2, 0x10)});
    CHECK(r.outcome == mm::Outcome::Merged && mm::Yaz0Peek(r.data) && mm::Yaz0Peek(r.data)->alignment == 0x10);
    // a codec that returns garbage must not produce output
    mm::Codec bad = codec;
    bad.zstd = [](mm::View, mm::View) -> std::optional<mm::Bytes> { return mm::Bytes{0x28, 0xB5, 0x2F, 0xFD, 1, 2}; };
    CHECK(Merge(z(base), {z(m1), z(m2)}, bad).outcome == mm::Outcome::Unsupported);
}

static void Layout() {
    // alignments of the sources survive, entries sorted by hash, base byte order kept
    const mm::Bytes big(300, 7);
    const auto base = MakeSarc({{"tex.gtx", big, 0x100}, {"a", B("a")}, {"b", B("b")}}, true, 0x65);
    const auto m1 = MakeSarc({{"tex.gtx", big, 0x100}, {"a", B("a1")}, {"b", B("b")}}, false, 0x65);
    const auto m2 = MakeSarc({{"tex.gtx", big, 0x100}, {"a", B("a")}, {"b", B("b2")}, {"c", B("c")}}, false, 0x65);
    const auto r = Merge(base, {m1, m2});
    CHECK(r.outcome == mm::Outcome::Merged);
    CHECK(r.data.size() > 8 && r.data[6] == 0xFE && r.data[7] == 0xFF); // big endian like the base
    const auto s = Parse(r.data);
    CHECK(s && s->big && s->mult == 0x65);
    if (s) {
        for (size_t i = 1; i < s->files.size(); ++i) {
            CHECK(mm::SarcHash(s->mult, s->files[i - 1].name) < mm::SarcHash(s->mult, s->files[i].name));
        }
        const auto* t = Find(*s, "tex.gtx");
        CHECK(t && t->align >= 0x100);
        CHECK(mm::SarcRoundTrips(r.data));
    }
    const auto l = mm::ListSarc(r.data);
    CHECK(l && l->size() == 4);
    if (l) for (const auto& e : *l) if (e.name == "tex.gtx") CHECK((size_t(e.data.data() - r.data.data()) % 0x100) == 0);
}

// ---- size tables
static mm::Bytes Table(bool restbl, bool big, std::map<std::string, uint32_t> names, std::map<uint32_t, uint32_t> crc = {}) {
    mm::SizeTable t;
    t.restbl = restbl;
    t.big = big;
    t.names = std::move(names);
    t.crc = std::move(crc);
    return *mm::SizeTableWrite(t, 1 << 20);
}
static uint32_t Val(mm::View v, const std::string& name) {
    const auto t = mm::SizeTableParse(v);
    const auto g = t ? mm::SizeTableGet(*t, name) : std::nullopt;
    return g ? *g : 0xFFFFFFFFu;
}

static void SizeTables() {
    for (const bool restbl : {false, true}) {
        const bool big = !restbl && true;
        const auto k1 = mm::Crc32("Actor/Pack/A.bactorpack"), k2 = mm::Crc32("Actor/Pack/B.bactorpack");
        const auto base = Table(restbl, big, {{"long/name.txt", 100}}, {{k1, 1000}, {k2, 2000}});
        const auto m1 = Table(restbl, big, {{"long/name.txt", 150}}, {{k1, 1500}, {k2, 2000}});
        const auto m2 = Table(restbl, big, {{"long/name.txt", 120}}, {{k1, 1200}, {k2, 3000}});
        const auto r = Merge(base, {m1, m2});
        CHECK(r.outcome == mm::Outcome::Merged);
        const auto t = mm::SizeTableParse(r.data);
        CHECK(t && t->crc.at(k1) == 1500 && t->crc.at(k2) == 3000 && t->names.at("long/name.txt") == 150);
        CHECK(r.clashes == 2);
        CHECK(Merge(base, {base}).outcome == mm::Outcome::PriorityWins);
        // one mod lowers a value, another keeps it: the file in use may be the keeper's, so 1000
        const auto lo = Table(restbl, big, {{"long/name.txt", 100}}, {{k1, 900}, {k2, 2000}});
        const auto r2 = Merge(base, {base, lo});
        CHECK(r2.outcome == mm::Outcome::PriorityWins); // result == the first mod's table
        const auto r2b = mm::MergeSizeTable(base, std::vector<mm::View>{lo, base}, {}, FakeCodec());
        const auto t2 = mm::SizeTableParse(r2b.data);
        CHECK(r2b.outcome == mm::Outcome::Merged && t2 && t2->crc.at(k1) == 1000 && Val(r2b.data, "x") == 0xFFFFFFFFu);
        // a mod deletes k2 (base 2000), the other keeps it: RSTB drops the entry, RESTBL keeps 2000
        const auto del = Table(restbl, big, {{"long/name.txt", 100}}, {{k1, 1000}});
        const auto pb = mm::SizeTableParse(base), pd = mm::SizeTableParse(del);
        uint32_t clashes = 0;
        const auto t3 = mm::SizeTableMerge(*pb, {&*pb, &*pd}, clashes);
        CHECK(t3.crc.count(k2) == (restbl ? 1u : 0u) && (!restbl || t3.crc.at(k2) == 2000) && t3.crc.at(k1) == 1000);
        // every mod deleted it: RSTB drops it, RESTBL (two mods) falls back to the base value
        const auto t3b = mm::SizeTableMerge(*pb, {&*pd, &*pd}, clashes);
        CHECK(t3b.crc.count(k2) == (restbl ? 1u : 0u) && (!restbl || t3b.crc.at(k2) == 2000));
        // one mod alone: its table as is, deletion included
        const auto t4 = mm::SizeTableMerge(*pb, {&*pd}, clashes);
        CHECK(t4.crc == pd->crc && t4.names == pd->names);
        CHECK(mm::MergeSizeTable(base, std::vector<mm::View>{del}, {}, FakeCodec()).outcome == mm::Outcome::PriorityWins);
    }
    // BOTW: exact formula for a grown archive; BE = Wii U constants
    const auto name = std::string("Actor/Pack/A.sbactorpack");
    const auto canon = std::string("Actor/Pack/A.bactorpack");
    const auto base = Table(false, false, {}, {{mm::Crc32(canon), 5000}});
    const auto codec = FakeCodec();
    std::vector<mm::Grown> g{{name, 1000, 100000}};
    const mm::View bv(base);
    auto r = mm::MergeSizeTable(bv, {}, g, codec);
    CHECK(r.outcome == mm::Outcome::Merged);
    // formula: align32(100000)=100000 + 0x168 + 0x68 = 100464 ; growth rule: 5000 + 99008(96 rounded)
    CHECK(Val(r.data, canon) == 5000u + ((100000u - 1000u + 31u) & ~31u));
    // not in the table: untouched
    g = {{"Actor/Pack/Other.sbactorpack", 1000, 100000}};
    CHECK(mm::MergeSizeTable(bv, {}, g, codec).outcome == mm::Outcome::PriorityWins);
    // not grown: untouched
    g = {{name, 1000, 1000}};
    CHECK(mm::MergeSizeTable(bv, {}, g, codec).outcome == mm::Outcome::PriorityWins);
    // formula bigger than the growth rule: the formula wins (table value tiny, raw big, old==new)
    const auto tiny = Table(false, false, {}, {{mm::Crc32(canon), 10}});
    g = {{name, 100000, 100001}};
    const std::vector<mm::View> one{tiny};
    r = mm::MergeSizeTable({}, one, g, codec);
    CHECK(r.outcome == mm::Outcome::Merged && Val(r.data, canon) == 100032u + 0x168 + 0x68);
    // one mod ships the table: its value plus growth
    const auto m = Table(false, false, {}, {{mm::Crc32(canon), 9000}});
    const std::vector<mm::View> mv{m};
    g = {{name, 100, 200}};
    r = mm::MergeSizeTable(bv, mv, g, codec);
    CHECK(Val(r.data, canon) == 9000u + 128u);
    // TOTK: ".zs" stripped, growth rule only
    const auto tk = Table(true, false, {{"Pack/Actor/Foo.pack", 777}});
    g = {{"Pack/Actor/Foo.pack.zs", 10, 70}};
    r = mm::MergeSizeTable(tk, {}, g, codec);
    CHECK(r.outcome == mm::Outcome::Merged && Val(r.data, "Pack/Actor/Foo.pack") == 777u + 64u);
    // needs a table; mixed kinds refused
    CHECK(mm::MergeSizeTable({}, {}, g, codec).outcome == mm::Outcome::Unsupported);
    const std::vector<mm::View> mixed{tk, bv};
    CHECK(mm::MergeSizeTable({}, mixed, {}, codec).outcome == mm::Outcome::Unsupported);
    // archives go to MergeFile, tables to MergeSizeTable only
    const auto sarc = MakeSarc({{"a", B("a")}});
    const std::vector<mm::View> sv{sarc};
    CHECK(mm::MergeSizeTable({}, sv, {}, codec).outcome == mm::Outcome::Unsupported);
    // MergeFile also understands tables (no grown)
    CHECK(Merge(base, {m, base}).outcome == mm::Outcome::PriorityWins);
}

// a Yaz0 pack inside an archive that both mods grew: the merge reports the inner resource
static void NestedGrowth() {
    auto inner = [](size_t x, size_t y) { return MakeSarc({{"x", mm::Bytes(x, 1)}, {"y", mm::Bytes(y, 2)}}); };
    const std::string name = "Actor/Pack/X.sbactorpack", canon = "Actor/Pack/X.bactorpack";
    auto pack = [&](const mm::Bytes& in) { return MakeSarc({{name, mm::Yaz0Encode(in, 0)}}); };
    const auto ib = inner(100, 100), ia = inner(5000, 100), ic = inner(100, 5000);
    const auto r = Merge(pack(ib), {pack(ia), pack(ic)});
    CHECK(r.outcome == mm::Outcome::Merged && r.inner.size() == 1);
    if (r.outcome != mm::Outcome::Merged || r.inner.size() != 1) return;
    const auto s = Parse(r.data);
    const auto* e = s ? Find(*s, name) : nullptr;
    const auto raw = e ? mm::Yaz0Decode(e->data, 1 << 20) : std::nullopt;
    CHECK(raw && raw->size() > ia.size());
    const auto& g = r.inner[0];
    CHECK(g.name == name && raw && g.new_raw == raw->size());
    CHECK(g.old_raw == std::min(ia.size(), ic.size()) && g.base_raw == ib.size());
    // a third mod that kept the game's copy is a copy too: it is the smallest
    const auto r3 = Merge(pack(ib), {pack(ib), pack(ia), pack(ic)});
    CHECK(r3.inner.size() == 1 && r3.inner[0].old_raw == ib.size());
    // the size table: BOTW formula for the merged inner pack, only when the list is given
    const auto tbl = Table(false, false, {}, {{mm::Crc32(canon), 5680}});
    const auto t = mm::MergeSizeTable(tbl, {}, r.inner, FakeCodec());
    CHECK(t.outcome == mm::Outcome::Merged && Val(t.data, canon) >= *mm::BotwSarcSize(canon, g.new_raw, false));
    CHECK(mm::MergeSizeTable(tbl, {}, {}, FakeCodec()).outcome == mm::Outcome::PriorityWins);
}

// the largest table value grows with the growth from the SMALLEST copy
static void GrowthPairing() {
    const std::string pack = "Pack/Actor/Foo.pack";
    const auto base = Table(true, false, {});
    const auto a = Table(true, false, {{pack, 1500}}); // mod A: 1000-byte pack, entry 1500
    const auto b = Table(true, false, {});             // mod B: 50060-byte pack, no entry
    const std::vector<mm::Grown> g{{pack + ".zs", 1000, 51080, 0}};
    const auto r = mm::MergeSizeTable(base, std::vector<mm::View>{a, b}, g, FakeCodec());
    CHECK(r.outcome == mm::Outcome::Merged && Val(r.data, pack) >= 51080u);
    // MergeFile reports the smallest copy, in either order
    const auto small = MakeSarc({{"a", mm::Bytes(100, 1)}}), large = MakeSarc({{"a", mm::Bytes(5000, 1)}});
    CHECK(Merge({}, {small, large}).old_raw == small.size());
    CHECK(Merge({}, {large, small}).old_raw == small.size());
}

static void Paths() {
    CHECK(mm::IsSizeTablePath("System/Resource/ResourceSizeTable.product.srsizetable"));
    CHECK(mm::IsSizeTablePath("System/Resource/ResourceSizeTable.Product.110.rsizetable.zs"));
    CHECK(mm::IsSizeTablePath("x/ResourceSizeTable.Product.110.rsizetable"));
    CHECK(!mm::IsSizeTablePath("Pack/Actor/Foo.pack.zs"));
    CHECK(!mm::IsSizeTablePath("System/Resource/Other.rsizetable"));
    auto h = [](const char* s) { return mm::LooksMergeable({reinterpret_cast<const uint8_t*>(s), std::strlen(s)}); };
    CHECK(h("SARC....") && h("Yaz0") && h("RSTB") && h("RESTBL") && h("\x28\xB5\x2F\xFD"));
    CHECK(!h("PK\3\4") && !h("") && !h("RES"));
}

int main() {
    ThreeWay();
    NoBaseAndShortcuts();
    Nested();
    OuterWrap();
    Layout();
    SizeTables();
    NestedGrowth();
    GrowthPairing();
    Paths();
    return Finish("test_mod_merge");
}
