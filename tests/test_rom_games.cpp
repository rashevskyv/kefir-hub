// host test for rom_games.hpp: which files make one game, and how a system is named and drawn. Run by tests/run.sh.
#include "rom_games.hpp"
#include <cassert>
#include <cstdio>
#include <set>

using namespace sphaira::rom;

namespace {

std::vector<Game> Group(std::initializer_list<const char*> names) {
    std::vector<DiskFile> files;
    for (const auto* n : names) files.push_back({n, false, 10});
    return GroupGames(files);
}

bool Is(const Game& g, const char* name, std::initializer_list<const char*> files) {
    return g.name == name && g.bytes == files.size() * 10
        && std::multiset<std::string>(g.files.begin(), g.files.end()) == std::multiset<std::string>(files.begin(), files.end());
}

} // namespace

int main() {
    // plain cartridges, any case, hidden files and what is no game left out
    {
        const auto g = Group({"zelda.nes", "Mario.nes", "._Mario.nes", "readme.txt", "gamelist.xml", "Mario.srm", "Mario.state", "Mario.state1", "Mario.state.auto", "mario.png"});
        assert(g.size() == 2);
        assert(Is(g[0], "Mario.nes", {"Mario.nes"}) && Is(g[1], "zelda.nes", {"zelda.nes"}));
    }
    // the same game twice in two forms is two files the user may want to tell apart
    assert(Group({"Mario.nes", "Mario.zip"}).size() == 2);
    // ".state" inside a name is not a save state; a PICO-8 cartridge is a picture
    assert(Group({"Game.statement.nes", "celeste.p8.png"}).size() == 2);

    // a disc: the sheet is the game, whatever the number of tracks
    {
        const auto g = Group({"Rayman (USA).cue", "Rayman (USA) (Track 01).bin", "Rayman (USA) (Track 02).bin", "Rayman (USA).sbi"});
        assert(g.size() == 1);
        assert(Is(g[0], "Rayman (USA).cue", {"Rayman (USA).cue", "Rayman (USA) (Track 01).bin", "Rayman (USA) (Track 02).bin", "Rayman (USA).sbi"}));
    }
    // two sheets of one disc: the .cue starts it
    {
        const auto g = Group({"Ico.ccd", "Ico.cue", "Ico.img", "Ico.sub"});
        assert(g.size() == 1 && Is(g[0], "Ico.cue", {"Ico.ccd", "Ico.cue", "Ico.img", "Ico.sub"}));
    }
    // a .bin without a sheet is a cartridge (Genesis, Atari); lone sound tracks are no game
    {
        const auto g = Group({"Sonic.bin", "Combat.bin", "music.mp3", "left.sub"});
        assert(g.size() == 2 && g[0].name == "Combat.bin" && g[1].name == "Sonic.bin");
    }
    // Dreamcast: the tracks carry no game name; with two .gdi files nobody can tell whose they are
    {
        const auto g = Group({"Crazy Taxi.gdi", "track01.bin", "track02.raw", "track03.bin"});
        assert(g.size() == 1 && Is(g[0], "Crazy Taxi.gdi", {"Crazy Taxi.gdi", "track01.bin", "track02.raw", "track03.bin"}));
        assert(Group({"A.gdi", "B.gdi", "track01.bin"}).size() == 3);
    }
    // several discs: one game with a list, else one per disc
    {
        const auto g = Group({"FF7 (USA).m3u", "FF7 (USA) (Disc 1).cue", "FF7 (USA) (Disc 1).bin", "FF7 (USA) (Disc 2).chd", "Other.chd"});
        assert(g.size() == 2);
        assert(Is(g[0], "FF7 (USA).m3u", {"FF7 (USA).m3u", "FF7 (USA) (Disc 1).cue", "FF7 (USA) (Disc 1).bin", "FF7 (USA) (Disc 2).chd"}));
        assert(Group({"FF7 (Disc 1).chd", "FF7 (Disc 2).chd"}).size() == 2);
        assert(Group({"Riven.m3u", "Riven (Disc 1) (Rev 1).chd"}).size() == 2); // another release: not this list
        assert(Group({"Riven (Rev 1).m3u", "Riven (Disc 1 of 5) (Rev 1).chd"}).size() == 1);
        assert(Group({"Game.m3u", "Game.cue", "Game.bin"}).size() == 1);
    }
    // the .cxi the Hub took out of a .cia is the game, and the .cia goes with it
    {
        const auto g = Group({"Zelda.cia", "Zelda.cxi", "Other.cia"});
        assert(g.size() == 2 && Is(g[0], "Other.cia", {"Other.cia"}) && Is(g[1], "Zelda.cxi", {"Zelda.cia", "Zelda.cxi"}));
    }
    // folders stay entries of their own
    {
        const auto g = GroupGames({{"Mario Kart 8", true, 0}, {".hidden", true, 0}, {"a.wua", false, 5}});
        assert(g.size() == 2 && !g[0].dir && g[1].dir && g[1].files.size() == 1);
    }
    assert(GroupGames({}).empty());

    // names
    const auto named = [](std::string_view full, std::string_view name, std::string_view maker) {
        const auto s = SplitConsoleName(full);
        return s.name == name && s.maker == maker;
    };
    assert(named("Nintendo - NES", "NES", "Nintendo"));
    assert(named("Nintendo - 64", "Nintendo 64", "Nintendo"));
    assert(named("Nintendo - DS", "Nintendo DS", "Nintendo"));
    assert(named("Sega - CD", "Sega CD", "Sega"));
    assert(named("Atari - 2600", "Atari 2600", "Atari"));
    assert(named("The 3DO Company - 3DO", "3DO", "The 3DO Company"));
    assert(named("Arcade (MAME)", "Arcade", "MAME"));
    assert(named("CHIP-8", "CHIP-8", ""));
    assert(named("my folder", "my folder", ""));

    // every system has a tile of its own colour; two tiles of one shape must not look the same
    std::set<std::pair<int, std::uint32_t>> looks;
    const auto unknown = LookOf("no-such-system");
    for (const auto& c : Consoles()) {
        const auto look = LookOf(c.folder);
        assert(look.rgb != unknown.rgb);
        assert(looks.insert({static_cast<int>(look.icon), look.rgb}).second);
        assert(!SplitConsoleName(c.name).name.empty());
    }
    std::puts("test_rom_games: ok");
}
