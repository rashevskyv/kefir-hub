#include "mod_targets.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira;
using namespace sphaira::mods;

namespace {

constexpr uint64_t GAME = 0x0400380020056000;
constexpr uint64_t OTHER = 0x0400486024DEC000;

void Ports() {
    assert(RelinkPortGame(R"({"title": "Zelda", "title_id": "0400486024dec000"})") == OTHER);
    assert(RelinkPortGame(R"({"title": "Zelda"})") == 0);
    assert(RelinkPortGame("") == 0);
    assert(RelinkPortGame(R"({"title_id": "not an id"})") == 0);

    const std::vector<RelinkPort> ports{{"raiders", 0}, {"zelda", OTHER}};
    assert(RelinkPortsFor(ports, OTHER) == std::vector<std::string>{"zelda"});
    assert(RelinkPortsFor(ports, GAME) == std::vector<std::string>{"raiders"}); // no port names it: the silent ones
    assert(RelinkPortsFor({{"zelda", OTHER}}, GAME).empty());
}

void Updates() {
    const std::vector<folder_sync::Entry> release{
        {"UA (NX2 Flow)", "o/r", "main", "files", "/nx2-flow/0400380020056000/mods"},
        {"UA (N-Launcher)", "o/r", "main", "files", "/switch/n-launcher/0400380020056000/mods"},
    };
    const auto one = SyncEntriesFor(release, {"/nx2-flow/0400380020056000"}, "");
    assert(one.size() == 1 && one[0].name == "UA (NX2 Flow)");
    const auto port = SyncEntriesFor(release, {}, "/nx2-relink/splatoonraiders");
    assert(port.size() == 1 && port[0].name == "UA (NX2 Relink)");
    assert(port[0].local_dir == "/nx2-relink/splatoonraiders/mods" && port[0].remote_dir == "files");
    assert(SyncEntriesFor({}, {"/nx2-flow/x"}, "/nx2-relink/y").empty());
    // the list reader drops a protected folder: these two must pass it
    assert(folder_sync::CleanLocalDir(port[0].local_dir) == port[0].local_dir);
    assert(folder_sync::CleanLocalDir(one[0].local_dir) == one[0].local_dir);
}

} // namespace

int main() {
    Ports();
    Updates();
    std::puts("mod targets: ok");
}
