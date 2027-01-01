#include "nup_launch.hpp"

#include <cstdio>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

using namespace sphaira::nup_launch;

// mirror of BreRun boot.c iz_decode_path: lowercase hex only, no zero byte, must give "sdmc:/..."
static bool Decode(const std::string& arg, std::string& out) {
    if (arg.rfind("--nup=", 0) != 0) return false;
    const auto hex = arg.substr(6);
    if (hex.empty() || hex.size() % 2 || hex.size() < 12) return false;
    auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    out.clear();
    for (size_t i = 0; i < hex.size(); i += 2) {
        const int a = digit(hex[i]), b = digit(hex[i + 1]);
        if (a < 0 || b < 0 || !(a || b)) return false;
        out += char(a * 16 + b);
    }
    return out.rfind("sdmc:/", 0) == 0;
}

int main() {
    std::string path;
    CHECK(Decode(LaunchArg("/Games/Zelda Tears.nup"), path));
    CHECK(path == "sdmc:/Games/Zelda Tears.nup");
    CHECK(Decode(LaunchArg("sdmc:/Games/A/00"), path));
    CHECK(path == "sdmc:/Games/A/00");
    CHECK(LaunchArg("/Z") == "--nup=73646d633a2f5a"); // lowercase hex

    const uint8_t nup[]{'N', 'U', 'P', 1, 0};
    const uint8_t part2[]{0x28, 0xb5, 0x2f, 0xfd};
    CHECK(IsNupHeader(nup));
    CHECK(!IsNupHeader(part2));
    CHECK(!IsNupHeader(std::span<const uint8_t>{nup, 3}));

    CHECK(DisplayName("/Games/Zelda.nup") == "Zelda");
    // delete takes the later parts too, and nothing from another folder or game
    CHECK(SameDump("/Games/Zelda.nup.001", "/Games/Zelda.nup.002"));
    CHECK(SameDump("/Games/Zelda/00", "/Games/Zelda/01"));
    CHECK(!SameDump("/Games/Zelda.nup.001", "/Games/Zelda.nup.001"));
    CHECK(!SameDump("/Games/Zelda.nup", "/Games/Mario.nup"));
    CHECK(!SameDump("/Games/Zelda.nup", "/Games/Old/Zelda.nup"));
    CHECK(DisplayName("/Games/Zelda.nup.001") == "Zelda");
    CHECK(DisplayName("/Games/Zelda.nup.aa") == "Zelda");
    CHECK(DisplayName("/Games/Zelda.part1.nup") == "Zelda");
    CHECK(DisplayName("/Games/Zelda.001.nup") == "Zelda");
    CHECK(DisplayName("/Games/Zelda.nu0") == "Zelda");
    CHECK(DisplayName("/Games/Mario Kart World/00") == "Mario Kart World");
    CHECK(DisplayName("/Games/Mario Kart World/001") == "Mario Kart World");
    CHECK(DisplayName("/dumps/Donkey Kong v1.0.nup") == "Donkey Kong v1.0");

    CHECK(SkipFolder("nup-0100000000001000"));
    CHECK(SkipFolder(".nxbrerun"));
    CHECK(!SkipFolder("Switch1"));

    CHECK(DisplayName("/nx2-flow/games/Splatoon Raiders [0400380020056000][v65536].nup") == "Splatoon Raiders");
    CHECK(DisplayName("/Games/[0400380020056000].nup") == "[0400380020056000]");

    CHECK(NLauncherArgs("/nx2-flow/games/A b.nup", "/switch/n-launcher.nro") ==
          "\"sdmc:/nx2-flow/games/A b.nup\" \"menu=sdmc:/switch/n-launcher.nro\"");
    CHECK(NLauncherArgs("/Games/a\"b.nup", "/x.nro").empty());
    CHECK(NLauncherGamesFolder("language=en\r\ngames=/nx2-flow/games\r\n") == "/nx2-flow/games");
    CHECK(NLauncherGamesFolder("games=\nlanguage=en").empty());

    // the game is closed back into the Hub
    const std::string flow = "\"sdmc:/nx2-flow/games/A b.nup.001\" \"menu=sdmc:/hbmenu.nro\"";
    CHECK(FlowArgs("/nx2-flow/games/A b.nup.001", "sdmc:/hbmenu.nro", "") == flow);
    CHECK(FlowArgs("/nx2-flow/games/A b.nup.001", "/hbmenu.nro", "language=ru\r\nroom=768\r\n") == flow + " \"room=768\"");
    for (const auto* bad : {"room=64", "room=4096", "room=12345678901", "room=7x", "bedroom=768", "room="}) {
        CHECK(FlowArgs("/nx2-flow/games/A b.nup.001", "/hbmenu.nro", bad) == flow);
    }
    CHECK(FlowArgs("/Games/a\"b.nup", "/hbmenu.nro", "room=768").empty());
    CHECK(HasGameIcon("/Games/A Short Hike [01004890117B2000][v0].nsz") && HasGameIcon("ums0:/x.XCZ") && HasGameIcon("/a.xci.001"));
    CHECK(!HasGameIcon("/a.xci.002") && !HasGameIcon("/a.nsp.nxbrerun") && !HasGameIcon("/a.zip.001"));
    CHECK(Switch1Unpacked("/Games/Balatro [v0].nsz") == "/Games/Balatro [v0].nsz.nxbrerun");
    CHECK(Switch1Unpacked("/Games/Borderlands.xci.001") == "/Games/Borderlands.xci.nxbrerun");
    CHECK(FlowReads("/Games/Zelda.nup.001") && FlowReads("/Games/Zelda.NSP") && FlowReads("/Games/x.nsz/Zelda.xci"));
    CHECK(!FlowReads("/Games/Zelda.NSZ") && !FlowReads("/Games/Zelda.nsz.001"));

    const auto homes = GameHomes("0400380020056ABC");
    CHECK(homes.size() == 8);
    CHECK(homes[0].dir == "/switch/nx2-brerun/nup-0400380020056ABC");
    CHECK(homes[1].dir == "/iz2s/modules/nx2-brerun/nup-0400380020056ABC");
    CHECK(homes[2].dir == "/switch/n-launcher/0400380020056ABC" && std::string{homes[2].launcher} == "N Launcher");
    CHECK(homes[3].dir == "/nx2-flow/0400380020056ABC" && std::string{homes[3].launcher} == "NX2 Flow");
    CHECK(homes[6].dir == "/switch/n-launcher/0400380020056abc");
    CHECK(GameHomes("0400380020056000").size() == 4); // all digits: one case
    CHECK(FolderKey(homes[2].dir) == FolderKey(homes[6].dir));

    CHECK(Switch1Dump("Zelda.nsp") == Switch1::Game);
    CHECK(Switch1Dump("Zelda [0100F2C0115B7001][v0][DLC].nsp") == Switch1::Other);

    // a game from another console: a folder that an installed launcher scans.
    CHECK(GamesFolder(true, true, "games=/x", "games=/y") == "/Games");
    CHECK(GamesFolder(false, true, "", "games=/y") == "/nx2-flow/games");
    CHECK(GamesFolder(false, true, "start=layered\r\ngames=/Games/Switch1\r\n", "") == "/Games/Switch1");
    CHECK(GamesFolder(false, false, "games=/x", "games=sdmc:/roms\n") == "/roms");
    CHECK(GamesFolder(false, false, "", "") == "/Games");

    // a file of the file manager that goes to a launcher
    CHECK(IsUnder("/Games/Switch1/a/Zelda.nsp", "/games/switch1") && IsUnder("/Games/a.nsp", "/Games/"));
    CHECK(!IsUnder("/Games2/a.nsp", "/Games") && !IsUnder("/Games", "/Games"));
    CHECK(Switch1IsUpdate("Baba [01002CD00A51C000][v0].nsp.update.nsp"));
    CHECK(Switch1IsUpdate("Zelda [0100F2C0115B6800][v131072].nsp") && Switch1IsUpdate("Zelda [UPD].nsp"));
    CHECK(!Switch1IsUpdate("Zelda [0100F2C0115B6000][v0].nsp") && !Switch1IsUpdate("Zelda [800].nsp"));
    {
        const std::vector<std::string> listing{"Baba.nsp", "Baba.nsp.update.nsp", "Balatro.nsz", "Big.xci.001", "Big.xci.002", "Big.txt"};
        CHECK((Switch1Set(listing, "Baba.nsp") == std::vector<std::string>{"Baba.nsp", "Baba.nsp.update.nsp"}));
        CHECK((Switch1Set(listing, "Big.xci.002") == std::vector<std::string>{"Big.xci.001", "Big.xci.002"}));
        CHECK((Switch1Set(listing, "Balatro.nsz") == std::vector<std::string>{"Balatro.nsz"}));
        // what the set holds is still a Switch 1 file for the launcher list, and only one of them is a game
        for (const char* picked : {"Baba.nsp", "Big.xci.001"}) {
            int games = 0;
            for (const auto& name : Switch1Set(listing, picked)) {
                CHECK(Switch1Dump(name) != Switch1::No);
                games += Switch1Dump(name) == Switch1::Game;
            }
            CHECK(games == 1);
        }
    }
    CHECK(SendPath("/g", "A Short Hike .nsz.update.nsz") == "/g/A Short Hike/A Short Hike .nsz.update.nsz");
    CHECK(BreRunSees("/games/Switch1/a/b.nsp") && BreRunSees("/nx2/b.nsp"));
    CHECK(!BreRunSees("/nx2-flow/games/b.nsp") && !BreRunSees("/dumps/b.nsp") && !BreRunSees("/roms/b.nsp"));
    CHECK(SendPath("/Games/Switch1/", "Baba [01002CD00A51C000][v0].nsp") == "/Games/Switch1/Baba/Baba [01002CD00A51C000][v0].nsp");
    CHECK(SendPath("/g", "Baba.nsp.update.nsp") == "/g/Baba/Baba.nsp.update.nsp");
    CHECK(SendPath("/g", "Big.xci.002") == "/g/Big/Big.xci.002");
    CHECK(SendPath("/g", "Zelda.update.nsp") == "/g/Zelda/Zelda.update.nsp");
    {
        const std::vector<std::string> names{
            "Zelda 1.2 [0100F2C0115B6000][v131072][UPD].nsp",
            "Zelda [0100F2C0115B6000][v0][BASE].nsp",
            "Zelda [0100F2C0115B7001][v0][DLC].nsp",
        };
        const auto paths = ReceivedPaths("/Games/", names);
        CHECK(paths.size() == 3);
        CHECK(paths[0] == "/Games/Zelda/Zelda [0100F2C0115B6000][v0][BASE].nsp.update.nsp");
        CHECK(paths[1] == "/Games/Zelda/Zelda [0100F2C0115B6000][v0][BASE].nsp");
        CHECK(paths[2] == "/Games/Zelda/Zelda [0100F2C0115B7001][v0][DLC].nsp");
        CHECK(Switch1Dump("Zelda [0100F2C0115B6000][v0][BASE].nsp.update.nsp") == Switch1::Other);
    }
    {
        // only the update comes: it still lands next to its base, under the launcher's name
        const std::vector<std::string> names{"Zelda 1.2 [0100F2C0115B6000][v131072][UPD].nsp"};
        const auto paths = ReceivedPaths("/Games", names, "Zelda [0100F2C0115B6000][v0][BASE].nsp");
        CHECK(paths.size() == 1);
        CHECK(paths[0] == "/Games/Zelda/Zelda [0100F2C0115B6000][v0][BASE].nsp.update.nsp");
    }
    CHECK(Switch1Dump("Zelda.XCI") == Switch1::Game);
    CHECK(Switch1Dump("Zelda.nsz.001") == Switch1::Game);
    CHECK(Switch1Dump("Zelda.nsz.002") == Switch1::Other);
    CHECK(Switch1Dump("Zelda.nsp.update.nsp") == Switch1::Other);
    CHECK(Switch1Dump("Zelda.xci.update.nsp.001") == Switch1::Other);
    CHECK(Switch1Dump("Zelda.nup") == Switch1::No);
    CHECK(Switch1Dump("Zelda.nup.001") == Switch1::No);
    CHECK(Switch1IsXci("/Games/Zelda.XCI.001"));
    CHECK(Switch1IsXci("/Games/Zelda.xci"));
    CHECK(!Switch1IsXci("/Games/Zelda.xci.update.nsp"));
    CHECK(Switch1Whole("/Games/Zelda.NSP.001") == "/games/zelda.nsp");
    CHECK(Switch1Whole("/Games/Zelda.xci.update.nsp") == "/games/zelda.xci.update.nsp");
    CHECK(Switch1SameFamily(0x01007EF00011E000, 0x01007EF00011E800)); // update
    CHECK(Switch1SameFamily(0x01007EF00011E000, 0x01007EF00011F001)); // DLC
    CHECK(!Switch1SameFamily(0x01007EF00011E000, 0x01007EF000120000));
    CHECK(!Switch1IsXci("/Games/Zelda.nsp.001"));
    CHECK(!Switch1IsXci("/Games/Zelda.nsz.001"));
    CHECK(!Switch1IsXci("/Games/Zelda.xci.002"));
    CHECK(Switch1Dump("cover.jpg") == Switch1::No);
    CHECK(Switch1Name("/Games/Switch1/Zelda [0100F2C0115B6000][v0].nsz.001") == "Zelda");
    CHECK(Switch1Name("/Games/Switch1/Mario Kart 8.xci") == "Mario Kart 8");

    // the user's own game folders: no card root, no second copy in another case, only real changes
    std::vector<std::string> folders;
    CHECK(SetFolder(folders, "sdmc:/My Games/", true) && folders == std::vector<std::string>{"/My Games"});
    CHECK(!SetFolder(folders, "/my games", true) && folders.size() == 1);
    CHECK(!SetFolder(folders, "/", true) && !SetFolder(folders, "", true));
    CHECK(!SetFolder(folders, "/Other", false));
    CHECK(SetFolder(folders, "/MY GAMES", false) && folders.empty());
    // another folder takes the place of one; a refused one leaves the list as it was
    folders = {"/A", "/B"};
    const std::vector<std::string> replaced{"/C", "/B"};
    CHECK(ReplaceFolder(folders, "/a", "/C") && folders == replaced);
    CHECK(!ReplaceFolder(folders, "/C", "/b") && !ReplaceFolder(folders, "/C", "/") && !ReplaceFolder(folders, "/gone", "/D"));
    CHECK(folders == replaced);
    CHECK(AlwaysSearched("/games/Switch1") && AlwaysSearched("/Games") && !AlwaysSearched("/GamesOld"));

    // the games of a cable transfer are grouped by application: update and DLC ids lead to the base
    CHECK(BaseIdOfNsp("Zelda [0100F2C0115B6000][v0][BASE].nsp") == 0x0100F2C0115B6000ULL);
    CHECK(BaseIdOfNsp("Zelda 1.2 [0100F2C0115B6800][v131072][UPD].nsp") == 0x0100F2C0115B6000ULL);
    CHECK(BaseIdOfNsp("Zelda [0100F2C0115B7001][v0][DLC].nsp") == 0x0100F2C0115B6000ULL);
    CHECK(BaseIdOfNsp("no id.nsp") == 0 && BaseIdOfNsp("[v1].nsp") == 0 && BaseIdOfNsp("x [zzzz][v0].nsp") == 0);

    std::printf("test_nup_launch: %d checks passed\n", g_checks);
    return 0;
}
