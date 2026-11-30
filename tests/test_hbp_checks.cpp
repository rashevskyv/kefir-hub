// Host test for sphaira/include/hbp_checks.hpp

#include "hbp_checks.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::hbp;

int main() {
    constexpr std::int64_t GiB = 1LL << 30;

    // 2% of the storage, never less than 64 MiB
    assert(RoomToKeepOn(0) == RoomToKeep);
    assert(RoomToKeepOn(1 * GiB) == RoomToKeep);
    assert(RoomToKeepOn(500 * GiB) == 10 * GiB);
    assert(RoomNeeded(4 * GiB, 500 * GiB) == 14 * GiB);
    assert(RoomNeeded(4 * GiB, 0) == 4 * GiB + RoomToKeep);

    // the engine's key messages, word for word (v1.5.6)
    assert(IsKeysProblem("prod.keys not found in /switch. Dump it with Lockpick_RCM"));
    assert(IsKeysProblem("header_key is not in your keys file"));
    assert(IsKeysProblem("titlekek_13 is not in your keys, it is needed for a.nca. Your keys may be older than this game"));
    assert(IsKeysProblem("The key area key for generation 13 is not in your keys, it is needed for a.nca. Your keys may be older than this game"));
    assert(IsKeysProblem("key_area_key_application_00 is not in your keys file"));
    assert(IsKeysProblem("a.nca isn't a readable NCA3. It may be damaged, or your header_key may be wrong"));
    // a missing title key: a key dump does not help
    assert(!IsKeysProblem("a.nca needs a title key, but there is no ticket for rights ID 01. Add its key to title.keys beside your keys"));
    assert(!IsKeysProblem("a.nca uses a personalized ticket tied to one console, and its key couldn't be worked out. Add it to title.keys beside your keys"));
    assert(!IsKeysProblem("It needs 12 GB free on the SD card"));
    assert(!IsKeysProblem(""));

    std::puts("test_hbp_checks: ok");
}
