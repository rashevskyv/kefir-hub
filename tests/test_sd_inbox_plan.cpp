#include "sd_inbox_plan.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using namespace sphaira::sd_inbox;

    // the microSD drive has an empty storage name; other drives are skipped.
    assert(SdPath("//_install/a.kefir-sd.tar") == "/_install/a.kefir-sd.tar");
    assert(SdPath("//a.zip") == "/a.zip");
    assert(!SdPath("/install/game.nsp"));
    assert(!SdPath("//"));
    assert(!SdPath("///x"));

    assert(IsArchive("/x/a.ZIP") && IsArchive("/a.7z") && IsArchive("/a.tar.gz") && IsArchive("/a.7z.001"));
    assert(!IsArchive("/a.nsp") && !IsArchive("/a.r00") && !IsArchive("/a.7z.002"));

    const auto d = Split({
        "/_install/b.kefir-sd.tar", "/roms/a.zip", "/_install/A.kefir-sd.zip", "/game.nsp",
        "/m/x.part1.rar", "/m/x.part2.rar", "/m/y.rar", "/m/y.r00", "/m/z.7z.001", "/m/z.7z.002",
        "/roms/a.zip", "/n/p.part2.rar",
    });
    assert((d.bundles == std::vector<std::string>{"/_install/A.kefir-sd.zip", "/_install/b.kefir-sd.tar"}));
    assert((d.archives == std::vector<std::string>{"/roms/a.zip", "/m/x.part1.rar", "/m/y.rar", "/m/z.7z.001", "/n/p.part2.rar"}));
    assert((d.packages == std::vector<std::string>{"/game.nsp"}));

    // any archive in the inbox is unpacked like a bundle, split ones by their first volume.
    const auto in = Split({"/_install/m.part2.rar", "/_install/m.part1.rar", "/_install/a.zip", "/_install/x.nsp"});
    assert((in.bundles == std::vector<std::string>{"/_install/a.zip", "/_install/m.part1.rar"}) && in.archives.empty());

    assert(Destination("/", "dir/a.txt") == "/dir/a.txt");
    assert(Destination("/switch/x", "./a\\b.bin") == "/switch/x/a/b.bin");
    assert(!Destination("/x", "../evil"));
    assert(Destination("/x", "/abs") == "/x/abs");              // stays inside dest

    // a kept bundle is skipped at the next start only with the same name and size.
    const auto kept = KeptLine("a.kefir-sd.tar", 100) + KeptLine("b.kefir-sd.tar", 7);
    assert(IsKept(kept, "a.kefir-sd.tar", 100) && IsKept(kept, "b.kefir-sd.tar", 7));
    assert(!IsKept(kept, "a.kefir-sd.tar", 101));        // a new file under the same name
    assert(!IsKept(kept, "kefir-sd.tar", 7));             // a suffix of a kept name
    assert(!IsKept(kept, "a.kefir-sd.tar", 10));          // a prefix of a kept size
    assert(!IsKept("", "a.kefir-sd.tar", 100));

    std::printf("ok  sd_inbox_plan: all checks passed\n");
    return 0;
}
