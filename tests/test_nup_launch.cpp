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

    const std::string flow = "\"sdmc:/nx2-flow/games/A b.nup.001\" \"menu=sdmc:/switch/nx2-flow/nx2-flow.nro\"";
    CHECK(FlowArgs("/nx2-flow/games/A b.nup.001", "") == flow);
    CHECK(FlowArgs("/nx2-flow/games/A b.nup.001", "language=ru\r\nroom=768\r\n") == flow + " \"room=768\"");
    for (const auto* bad : {"room=64", "room=4096", "room=12345678901", "room=7x", "bedroom=768", "room="}) {
        CHECK(FlowArgs("/nx2-flow/games/A b.nup.001", bad) == flow);
    }
    CHECK(FlowArgs("/Games/a\"b.nup", "room=768").empty());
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
    CHECK(GamesFolder(true, true, "games=/x") == "/Games");
    CHECK(GamesFolder(false, true, "") == "/nx2-flow/games");
    CHECK(GamesFolder(false, false, "games=sdmc:/roms\n") == "/roms");
    CHECK(GamesFolder(false, false, "") == "/Games");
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

    std::printf("test_nup_launch: %d checks passed\n", g_checks);
    return 0;
}
