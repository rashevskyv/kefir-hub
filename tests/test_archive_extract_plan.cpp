// Host test for sphaira/include/archive_extract_plan.hpp

#include "archive_extract_plan.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using sphaira::archive::OutputPath;

    // normal entries keep their relative path; windows separators and a leading slash are normalised.
    assert(OutputPath("dir/file.txt", false, "/a.rar") == "dir/file.txt");
    assert(OutputPath("dir\\sub\\file.bin", false, "/a.7z") == "dir/sub/file.bin");
    assert(OutputPath("/abs/file", false, "/a.tar") == "abs/file");
    assert(OutputPath("folder/", false, "/a.tar") == "folder");

    // nothing may climb out of the target folder.
    assert(!OutputPath("../evil", false, "/a.rar"));
    assert(!OutputPath("dir/../../evil", false, "/a.rar"));
    assert(!OutputPath("c:/evil", false, "/a.rar"));
    assert(!OutputPath("", false, "/a.rar"));

    // a bare compressed stream is named after the archive.
    assert(OutputPath("data", true, "/switch/game.log.gz") == "game.log");
    assert(OutputPath("data", true, "/backup.img.xz") == "backup.img");

    // a split volume is not a bare compressed stream: part 1 must not be written out as the whole file
    using sphaira::archive::AllowRaw;
    assert(!AllowRaw("/Game.nsp.001") && !AllowRaw("/x.r00") && !AllowRaw("/x.R01"));
    assert(AllowRaw("/game.log.gz") && AllowRaw("/a.rar") && AllowRaw("/tmp/3.part") && AllowRaw("/noext"));
    assert(OutputPath("data", true, "/noext") == "noext");
    assert(!OutputPath("data", true, "/.gz"));

    using sphaira::archive::DestinationKey;
    assert(DestinationKey("/Mods//FILE.txt") == DestinationKey("/mods/file.TXT"));
    assert(DestinationKey("/Ігри/Save") == DestinationKey("/ігри/save"));
    assert(DestinationKey("/a/file") != DestinationKey("/b/file"));

    // a file that is already there: written only as the user chose.
    using sphaira::archive::ShouldWrite;
    using sphaira::archive::Overwrite;
    for (const auto ow : {Overwrite::All, Overwrite::Older, Overwrite::Keep}) {
        assert(ShouldWrite(false, ow, 0, 0)); // a new file is always written
    }
    assert(ShouldWrite(true, Overwrite::All, 200, 100));
    assert(!ShouldWrite(true, Overwrite::Keep, 100, 200));
    assert(ShouldWrite(true, Overwrite::Older, 100, 200));   // the card's copy is older
    assert(!ShouldWrite(true, Overwrite::Older, 200, 200));  // same age stays
    assert(!ShouldWrite(true, Overwrite::Older, 300, 200));  // newer stays
    assert(!ShouldWrite(true, Overwrite::Older, 0, 200));    // unknown time: not "older"
    assert(!ShouldWrite(true, Overwrite::Older, 100, 0));

    std::printf("ok  archive_extract_plan: all checks passed\n");
    return 0;
}
