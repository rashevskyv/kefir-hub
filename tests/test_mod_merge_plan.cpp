#include "mod_merge.hpp"
#include "mod_merge_plan.hpp"
#include "mod_merge_zstd.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::mods;
using namespace sphaira::mods::merge;

namespace {

auto Stacked(std::string name, bool enabled = true) -> Folder {
    return {std::move(name), enabled, {"romfs"}};
}

void Order() {
    // the merged folder is read before every usual mod name, whatever its case.
    for (const auto* name : {"0", "A mod", "a mod", "_x", "HD textures", "~last", "zz", "\xD0\x9C\xD0\xBE\xD0\xB4"}) {
        assert(Before(MERGED_NAME, name) && !Outranks(name));
    }
    // these are read before it: their files cannot be merged.
    for (const auto* name : {"", "!first", "!MERGE", " space"}) {
        assert(Outranks(name));
    }
    assert(!Outranks(MERGED_NAME) && !Before("B", "a") && Before("a", "B") && Before("a", "ab") && !Before("ab", "a"));
    // the whole folder name fits the loader's limit.
    assert(ENABLED_PREFIX.size() + MERGED_NAME.size() <= MAX_FOLDER);
    assert(!ParseFolderName(MERGING)); // the folder being written is no mod folder
}

void RootList() {
    Title t;
    t.folders = {Stacked("b"), Stacked("C"), Stacked("a", false), Stacked("A2"), {"exe", true, {"romfs", "exefs"}}};
    assert(Roots(t).empty()); // this loader reads one mod

    t.stack = true;
    assert((Roots(t) == std::vector<std::string>{"A2", "b", "C"}));
    t.top = {"exefs", "romfs"};
    assert((Roots(t) == std::vector<std::string>{"", "A2", "b", "C"}));
    t.top = {"exefs"};
    assert((Roots(t) == std::vector<std::string>{"A2", "b", "C"}));
}

void SharedFiles() {
    const std::vector<std::vector<File>> files{
        {{"Pack/a.pack", 10}, {"only0", 1}},
        {{"Pack/a.pack", 20}, {"b.bin", 5}, {"pack/a.pack", 7}},
        {{"Pack/a.pack", 30}, {"b.bin", 6}},
    };
    const auto shared = FindShared(files);
    assert(shared.size() == 2);
    assert(shared[0].path == "Pack/a.pack" && (shared[0].roots == std::vector<uint32_t>{0, 1, 2}) && shared[0].bytes == 60);
    assert(shared[1].path == "b.bin" && (shared[1].roots == std::vector<uint32_t>{1, 2}) && shared[1].bytes == 11);
    assert(FindShared({}).empty() && FindShared({files[0]}).empty());
}

void Manifests() {
    const Manifest m{{"", "A mod", "b=c"}, {{"Pack/a|b.pack", {1, 2}, true}, {"c.bin", {0, 1, 2}, false}}, 65536};
    const auto back = ParseManifest(WriteManifest(m));
    assert(back && back->roots == m.roots && back->game == 65536 && back->files.size() == 2 && back->Merged() == 1);
    assert(back->files[0].path == "Pack/a|b.pack" && back->files[0].merged && (back->files[0].roots == std::vector<uint32_t>{1, 2}));
    assert(back->files[1].path == "c.bin" && !back->files[1].merged && (back->files[1].roots == std::vector<uint32_t>{0, 1, 2}));
    assert(!IsStale(*back, {"", "a MOD", "b=c"}, 65536)); // the card does not tell the case apart
    assert(IsStale(*back, {"A mod", "b=c"}, 65536) && IsStale(*back, {"", "A mod", "b=c", "d"}, 65536) && IsStale(*back, {"", "b=c", "A mod"}, 65536));
    assert(IsStale(*back, {"", "A mod", "b=c"}, 131072)); // the game was updated

    // the folder emptied before a change of the mods: made for no mods, out of date for any two.
    const auto empty = ParseManifest(WriteManifest({}));
    assert(empty && empty->roots.empty() && empty->files.empty() && IsStale(*empty, {"a", "b"}, 0));

    // a file that is not ours, or was cut short, is not a manifest.
    assert(!ParseManifest("") && !ParseManifest("root=a\n") && !ParseManifest("kefir-hub merged 2\n"));
    const auto bare = ParseManifest("kefir-hub merged 1\r\nroot=\r\nnew key=1\r\n");
    assert(bare && bare->roots == std::vector<std::string>{""} && bare->files.empty());
    // a damaged list of files: an index of no root, no second bar, an empty index, no index at all.
    for (const auto* line : {"file=M|2|a", "file=M|0", "file=M|0,|a", "file=M|,0|a", "file=M||a", "file=M|x|a", "file=|0|a", "game=1x"}) {
        assert(!ParseManifest(std::string{"kefir-hub merged 1\nroot=a\nroot=b\n"} + line + "\n"));
    }
    assert(ParseManifest("kefir-hub merged 1\nroot=a\nroot=b\nfile=F|0,1|a\n"));
    // every version of a game fits; one more digit does not.
    Manifest top;
    top.game = UINT32_MAX;
    assert(ParseManifest(WriteManifest(top))->game == UINT32_MAX);
    assert(!ParseManifest("kefir-hub merged 1\ngame=4294967296\n") && !ParseManifest("kefir-hub merged 1\ngame=99999999999999999999999\n"));
}

// reads a frame the way RFC 8878 lays it out. The real libzstd took the same frames
// (one-shot and streaming with a 128 KiB window) when this was written.
void StoredFrames() {
    for (const size_t size : {size_t{0}, size_t{1}, size_t{1024}, size_t{1025}, size_t{131072}, size_t{131073}, size_t{400001}}) {
        std::vector<uint8_t> raw(size);
        for (size_t i = 0; i < size; i++) {
            raw[i] = static_cast<uint8_t>(i * 7 + (i >> 9));
        }
        const auto f = StoredZstd(raw);
        assert(f.size() >= 17 && std::equal(f.begin(), f.begin() + 4, ZSTD_MAGIC) && f[4] == 0xC0);
        const size_t window = size_t{1024} << (f[5] >> 3);
        assert(!(f[5] & 7) && window <= 131072 && (window >= size || window == 131072));
        uint64_t content = 0;
        for (int i = 0; i < 8; i++) {
            content |= uint64_t{f[6 + i]} << (8 * i);
        }
        assert(content == size);
        std::vector<uint8_t> back;
        size_t pos = 14;
        for (bool last = false; !last;) {
            assert(pos + 3 <= f.size());
            const uint32_t h = f[pos] | (f[pos + 1] << 8) | (f[pos + 2] << 16);
            last = h & 1;
            assert(((h >> 1) & 3) == 0 && (h >> 3) <= window && pos + 3 + (h >> 3) <= f.size());
            back.insert(back.end(), f.begin() + pos + 3, f.begin() + pos + 3 + (h >> 3));
            pos += 3 + (h >> 3);
        }
        assert(pos == f.size() && back == raw);
    }
}

// a mod made an archive bigger and shipped no size table: every copy of the table still has
// the game's value, so the entry grows from the game's own size.
void GrowthFromTheGame() {
    for (const bool restbl : {true, false}) {
        SizeTable t;
        t.restbl = restbl;
        const std::string name = restbl ? "Pack/Actor/A.pack" : "Model/A.bfres"; // RSTB: no exact formula for this one
        if (restbl) {
            t.names[name] = 1000;
        } else {
            t.crc[Crc32(name)] = 1000;
        }
        const auto base = SizeTableWrite(t, 1 << 20);
        assert(base);
        const Codec codec{};
        const std::vector<View> no_mods;
        const auto value = [&](uint32_t old_raw, uint32_t new_raw, uint32_t base_raw) -> uint32_t {
            const Grown grown{restbl ? name + ".zs" : name, old_raw, new_raw, base_raw};
            const auto m = MergeSizeTable(*base, no_mods, std::span{&grown, 1}, codec);
            if (m.outcome == Outcome::PriorityWins) {
                return 1000;
            }
            assert(m.outcome == Outcome::Merged);
            const auto out = SizeTableParse(m.data);
            assert(out);
            return *SizeTableGet(*out, name);
        };
        assert(value(900, 900, 700) == 1000 + 224); // 200 more than the game's, in steps of 32
        assert(value(900, 900, 900) == 1000);       // as big as the game's
        assert(value(900, 900, 0) == 1000);         // the game has no such archive
        assert(value(800, 900, 700) == 1000 + 224); // the bigger of the two rules
        assert(value(600, 900, 850) == 1000 + 320);
    }
}

} // namespace

int main() {
    GrowthFromTheGame();
    StoredFrames();
    Order();
    RootList();
    SharedFiles();
    Manifests();
    std::puts("test_mod_merge_plan: ok");
    return 0;
}
