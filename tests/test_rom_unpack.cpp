// host test for the ROM download rules (rom_unpack.hpp): the emulator folder, which files are archives, which entries are the game.
#include "rom_unpack.hpp"
#include <cassert>
#include <cstdio>

using namespace sphaira::rom;

int main() {
    // the folder follows the emulator; a system Tico has no folder for goes to /roms
    assert(RomsDir(Target::Tico, "ps2") == "/tico/roms/ps2/");
    assert(RomsDir(Target::RetroArch, "ps2") == "/roms/ps2/");
    assert(RomsDir(Target::Tico, "atari-2600") == "/roms/atari-2600/");
    SetCurrentTarget(Target::Tico);
    assert(RomsFolder("psx") == "/tico/roms/psx");
    SetCurrentTarget(Target::RetroArch);
    assert(RomsDir("psx") == "/roms/psx/");

    // the saved word
    Target t{};
    // an own folder: a subfolder per system
    SetCustomBase("/games/roms/");
    assert(RomsDir(Target::Custom, "ps2") == "/games/roms/ps2/");
    assert(ParseTarget("custom\n/games/roms\n", t) && t == Target::Custom && ParseCustomBase("custom\n/games/roms\n") == "/games/roms");
    assert(ParseCustomBase("custom\n").empty());
    assert(ParseTarget("tico\n", t) && t == Target::Tico);
    assert(ParseTarget("  RetroArch", t) == false); // the file is written by the Hub in lower case
    assert(ParseTarget("retroarch\r\n", t) && t == Target::RetroArch);
    assert(!ParseTarget("", t) && !ParseTarget("dolphin", t));

    // archives the Hub unpacks; a zip stays (Tico reads it), a game file is not an archive
    assert(IsUnpackable("Kingdom Hearts.7z") && IsUnpackable("Yakuza.RAR") && IsUnpackable("a.tar.gz") && IsUnpackable("b.tgz"));
    assert(!IsUnpackable("x.zip") && !IsUnpackable("x.chd") && !IsUnpackable("x.iso") && !IsUnpackable(".rar"));

    // one game file in a scene release: named like the archive, the nfo and the pictures stay out
    auto p = PlanUnpack({"Shadow Hearts\\SLUS_203.47.SHADOW_HEARTS.ISO", "Shadow Hearts\\et.nfo", "Shadow Hearts\\Front Cover.jpg", "Shadow Hearts\\"}, "Shadow Hearts.rar");
    assert(p.size() == 1 && p[0].out == "Shadow Hearts.iso" && p[0].entry == "Shadow Hearts\\SLUS_203.47.SHADOW_HEARTS.ISO");

    // a .bin with its .cue keep their names (the cue points at the bin), flat
    p = PlanUnpack({"Ring of Red/Ring of Red (USA).bin", "Ring of Red/Ring of Red (USA).cue"}, "Ring of Red.rar");
    assert(p.size() == 2 && p[0].out == "Ring of Red (USA).bin" && p[1].out == "Ring of Red (USA).cue");

    // a set packed twice (a rar of rar parts) is left alone
    assert(PlanUnpack({"g/b-gbu.rar", "g/b-gbu.r00", "g/b-gbu.r01"}, "Gladiator Begins.rar").empty());
    // only junk: nothing
    assert(PlanUnpack({"readme.txt", "cover.jpg"}, "x.7z").empty());
    // the same name in two folders (two discs): nothing is lost, the archive is left for the user
    assert(PlanUnpack({"CD1/game.bin", "CD2/game.bin"}, "Pack.7z").empty());
    // a lone volume of a set is not unpacked; the whole archive suffix is not part of the game name
    assert(IsUnpackable("Game.part1.rar") && IsUnpackable("Game.7z.001") && !IsUnpackable("Game.7z.002"));
    assert(ArchiveStem("Game.part01.rar") == "Game" && ArchiveStem("Game.7z.001") == "Game" && ArchiveStem("Game.parts.rar") == "Game.parts");
    assert(ArchiveStem("X.tar.gz") == "X" && ArchiveStem("Shadow Hearts.rar") == "Shadow Hearts" && ArchiveStem("A.B.7z") == "A.B");
    p = PlanUnpack({"foo.gz"}, "X.tar.gz");
    assert(p.size() == 1 && p[0].out == "X.gz");

    std::puts("test_rom_unpack: ok");
    return 0;
}
