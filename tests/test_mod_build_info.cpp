#include "mod_build_info.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::mods;

int main() {
    // the file as Kefir's fs.mitm writes it
    const auto info = ParseBuildInfo(
        "builder=incremental\nincremental_tried=1\nincremental_stage=5\nincremental_result=0x00000000\n"
        "classic_result=0x00000000\nmod_dirs=12\nmod_files=340\nreplaced_files=300\nnew_files=40\nnew_dirs=2\nbuild_ms=812\n");
    assert(info && info->builder == Builder::LowMemory && info->ms == 812 && info->hidden == 0);

    // several mod folders at once (patch 0040): files that a mod with a higher priority hid
    const auto stacked = ParseBuildInfo("builder=incremental\nmod_roots=3\nhidden_files=17\nbuild_ms=900\n");
    assert(stacked && stacked->hidden == 17 && stacked->ms == 900);

    // the new builder failed or was not tried (romfs.bin): the classic one built the mods
    const auto classic = ParseBuildInfo("builder=classic\r\nincremental_tried=0\r\nbuild_ms=12400\r\n");
    assert(classic && classic->builder == Builder::Classic && classic->ms == 12400);

    // both failed: the game ran without mods
    const auto none = ParseBuildInfo("builder=passthrough\nbuild_ms=3\n");
    assert(none && none->builder == Builder::None);

    // no time line: still an answer
    assert(ParseBuildInfo("builder=classic\n")->ms == 0);

    // not the file, a cut file, a builder of a later Kefir
    assert(!ParseBuildInfo(""));
    assert(!ParseBuildInfo("build_ms=5\n"));
    assert(!ParseBuildInfo("builder="));
    assert(!ParseBuildInfo("builder=turbo\nbuild_ms=5\n"));

    std::puts("test_mod_build_info: ok");
    return 0;
}
