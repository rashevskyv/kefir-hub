#include "mod_install_plan.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::mods;

namespace {

constexpr uint64_t GAME = 0x0100ABCD12340000;
constexpr uint64_t DLC = 0x0100ABCD12341001;
constexpr uint64_t OTHER = 0x0100FFFF00000000;

void Is(const char* path, Kind kind, const char* root, uint64_t tid, const char* rest) {
    const auto e = Classify(path);
    assert(e.kind == kind && e.root == root && e.tid == tid && e.rest == rest);
}

void Paths() {
    Is("atmosphere/contents/0100ABCD12340000/romfs/a.bin", Kind::Payload, "", GAME, "romfs/a.bin");
    Is("My Mod/Atmosphere/Contents/0100abcd12340000/ExeFS/main", Kind::Payload, "My Mod", GAME, "exefs/main");
    Is("titles/0100ABCD12340000/romfs.bin", Kind::Payload, "", GAME, "romfs.bin");
    Is("contents/0100ABCD12340000/exefs.nsp", Kind::Payload, "", GAME, "exefs.nsp");
    Is("pack/0100ABCD12340000/romfs/x/y", Kind::Payload, "pack", GAME, "romfs/x/y");
    Is("Mod/romfs/data/x", Kind::Payload, "Mod", 0, "romfs/data/x");
    Is("romfs.bin", Kind::Payload, "", 0, "romfs.bin");
    Is("a/atmosphere/exefs_patches/fps/AABB.ips", Kind::Patch, "a", 0, "AABB.ips");
    Is("exefs_patches/AABB.IPS", Kind::Patch, "", 0, "AABB.IPS");
    Is("atmosphere/contents/0100ABCD12340000/cheats/AABB.txt", Kind::Cheat, "", GAME, "AABB.txt");

    Is("./Mod\\romfs\\a", Kind::Payload, "Mod", 0, "romfs/a");
    // a mod packed for kaiHEN (Switch 2)
    Is("Mod/kaihen/contents/0100abcd12340000/romfs/a", Kind::Payload, "Mod", GAME, "romfs/a");
    Is("kaihen/contents/0100ABCD12340000/romfs.replace", Kind::Payload, "", GAME, "romfs.replace");
    // a release packed for the Switch 2 game loaders: their mods/ folder is the RomFS
    Is("nx2-flow/0100ABCD12340000/mods/Font/a.bfarc", Kind::Payload, "", GAME, "romfs/Font/a.bfarc");
    Is("Pack/switch/n-launcher/0100abcd12340000/mods/Mals/b", Kind::Payload, "Pack", GAME, "romfs/Mals/b");
    Is("nx2-flow/0100ABCD12340000/mods/kefir_translation.json", Kind::Payload, "", GAME, "kefir_translation.json");
    Is("nx2-flow/0100ABCD12340000/mods/translation.json", Kind::Payload, "", GAME, "romfs/translation.json"); // the game's own file
    // the passport of a translation: next to the parts, or in the enabled_ folder older releases pack
    Is("atmosphere/contents/0100ABCD12340000/Translation.json", Kind::Payload, "", GAME, "translation.json");
    Is("contents/0100ABCD12340000/enabled_UA/kefir_translation.json", Kind::Payload, "", GAME, "kefir_translation.json");
    Is("pack/0100ABCD12340000/translation.json", Kind::Payload, "pack", GAME, "translation.json");
    Is("Mod/translation.json", Kind::Payload, "Mod", 0, "translation.json");
    Is("Mod/romfs/translation.json", Kind::Payload, "Mod", 0, "romfs/translation.json");
    for (const auto* skip : {"nx2-flow/0100ABCD12340000/mods", "nx2-flow/0100ABCD12340000/game.cfg", "switch/n-launcher/menu.cfg",
            "config/kefir/folder_sync.d/x.json"}) {
        assert(Classify(skip).kind == Kind::Skip);
    }
    assert(LooksLikeMod("nx2-flow", true, true));
    Is("switch/n-launcher/0100ABCD12340000/mods/Cool/romfs/a", Kind::Payload, "switch/n-launcher/0100ABCD12340000/mods/Cool", 0,
        "romfs/a");

    for (const auto* skip : {"romfs/../../../evil", "contents/0100ABCD12340000/romfs/./a", "readme.txt","Mod/screenshot.png", "romfs", "romfs.bin/x",
            "atmosphere/contents/0100ABCD12340000/config.ini", "atmosphere/contents/0100ABCD12340000/flags/boot2.flag",
            "atmosphere/contents/0100ABCD12340000/cheats/toggles.txt", "exefs_patches/readme.txt"}) {
        assert(Classify(skip).kind == Kind::Skip);
    }
}

void Grouping() {
    const auto v = Variants({
        "60fps/romfs/a", "30fps/romfs/a", "30fps/romfs/b", "readme.txt",
        "cheats only/atmosphere/contents/0100ABCD12340000/cheats/AA.txt",
    });
    assert(v.size() == 2 && v[0].root == "30fps" && v[0].entries.size() == 2 && v[1].root == "60fps");
    assert(Variants({"readme.txt"}).empty() && Variants({"data/translation.json"}).empty());
    // game files, DLC files, a patch and a cheat that share a root are one mod
    const auto one = Variants({
        "atmosphere/contents/0100ABCD12340000/romfs/a",
        "atmosphere/contents/0100ABCD12341001/romfs/b",
        "atmosphere/exefs_patches/x/AA.ips",
        "atmosphere/contents/0100ABCD12340000/cheats/BB.txt",
    });
    assert(one.size() == 1 && one[0].entries.size() == 4);
    assert(Games(one[0]) == std::vector<uint64_t>{GAME});
    // a release holds the same files once per loader: one copy is installed
    const auto release = Variants({
        "nx2-flow/0100ABCD12340000/mods/Mals/a",
        "switch/n-launcher/0100ABCD12340000/mods/Mals/a",
        "config/kefir/folder_sync.d/x.json",
    });
    assert(release.size() == 1 && release[0].entries.size() == 1 && IsLoaderRelease(release[0]));
    assert(!IsLoaderRelease(one[0]));
}

void Resolving() {
    const auto v = Variants({
        "contents/0100ABCD12340000/romfs/a",
        "contents/0100ABCD12341001/romfs/b",
        "exefs_patches/x/AA.ips",
        "contents/0100ABCD12340000/cheats/BB.txt",
    })[0];
    auto w = Resolve(v, GAME);
    assert(w.size() == 4);
    assert(w[0].tid == GAME && w[0].dest == "romfs/a");
    assert(w[1].tid == DLC && w[1].dest == "romfs/b");
    assert(w[2].tid == GAME && w[2].dest == "AA.ips.off");
    assert(w[3].tid == GAME && w[3].dest == "BB.txt" && w[3].kind == Kind::Cheat);

    // another region: everything moves, the DLC keeps its offset
    w = Resolve(v, OTHER);
    assert(w[0].tid == OTHER && w[1].tid == OTHER + (DLC - GAME) && w[2].tid == OTHER);

    // no title in the path
    w = Resolve(Variants({"romfs/a"})[0], OTHER);
    assert(w.size() == 1 && w[0].tid == OTHER);

    // two games in one root: only the chosen one
    const auto two = Variants({"contents/0100ABCD12340000/romfs/a", "contents/0100FFFF00000000/romfs/b"})[0];
    w = Resolve(two, OTHER);
    assert(w.size() == 1 && w[0].dest == "romfs/b");

    // the passport goes into a folder with parts
    const auto passport = Variants({"contents/0100ABCD12340000/enabled_U/kefir_translation.json", "contents/0100ABCD12340000/translation.json",
        "contents/0100ABCD12341001/romfs/b"})[0];
    assert(PassportEntry(passport)->rest == TRANSLATION_FILE && !PassportEntry(v) && ChangesProgram(v) && !ChangesProgram(passport));
    w = Resolve(passport, OTHER);
    assert(w.size() == 3 && w[0].tid == OTHER + (DLC - GAME) && w[1].tid == w[0].tid && w[2].tid == w[0].tid);
    const auto both = Variants({"contents/0100ABCD12340000/translation.json", "contents/0100ABCD12341001/romfs/b",
        "contents/0100ABCD12340000/romfs/a"})[0];
    w = Resolve(both, GAME);
    assert(w.size() == 3 && w[0].tid == GAME);
    // only patches: there is no folder for it
    w = Resolve(Variants({"contents/0100ABCD12340000/translation.json", "exefs_patches/x/AA.ips"})[0], GAME);
    assert(w.size() == 1 && w[0].kind == Kind::Patch);
}

void Offering() {
    assert(LooksLikeMod("RomFS", true, false) && LooksLikeMod("atmosphere", true, false));
    assert(LooksLikeMod("romfs.bin", false, false) && !LooksLikeMod("romfs", false, false));
    assert(LooksLikeMod("0100ABCD12340000", true, true) && !LooksLikeMod("0100ABCD12340000", true, false));
    assert(!LooksLikeMod("switch", true, true) && !LooksLikeMod("readme.txt", false, true));
}

} // namespace

int main() {
    Offering();
    Paths();
    Grouping();
    Resolving();
    std::puts("test_mod_install_plan: ok");
}
