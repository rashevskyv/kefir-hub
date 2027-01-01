#include "play_log.hpp"

#include <cassert>
#include <cstdio>

using sphaira::play_log::Describe;

int main() {
    // the high half of the id is the first one in the event
    assert(Describe(0, 0x01, 0, 0x01006A80, 0x16E0E000, 0) == "start 01006A8016E0E000");
    for (const int exit : {1, 5, 6}) {
        assert(Describe(0, 0x01, exit, 0x05000000, 0x1, 0) == "exit 0500000000000001");
    }
    assert(Describe(0, 0x15, 0, 0x01000000, 0x0000100D, 0) == "start 010000000000100D"); // Album
    assert(Describe(0, 0x01, 2, 0, 1, 0).empty()); // in focus
    assert(Describe(0, 0x11, 0, 0, 1, 0).empty()); // another applet
    assert(Describe(1, 0x01, 0, 0, 1, 0).empty()); // account event
    assert(Describe(2, 0, 0, 0, 0, 3) == "power state 3");
    std::puts("play_log: ok");
}
