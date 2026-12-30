// host test for folder_icon_index.hpp (the own icons of folders). Run by tests/run.sh.
#include "folder_icon_index.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::folder_icons;

int main() {
    // the key of a folder: the card does not tell cases apart, a mount name is not part of it
    assert(Key("sd", "/", "/Roms/NES", true) == "sd/roms/nes");
    assert(Key("dev_Films", "ums0:/", "ums0:/Series") == Key("dev_Films", "ums3:/", "ums3:/Series/"));
    assert(Key("smb://nas/films/", "smb2:/", "smb2:/Old/A") == "smb://nas/films/Old/A");
    assert(Key("sd", "/", "/").empty());
    assert(Key("sd", "/", "/a\tb").empty());

    // the file, with a broken line, an empty key and Windows line ends
    auto index = Parse("3\tsd/a\r\nnonsense\n0\tsd/zero\n5\t\n7\tsd/a/b c\n12\tsd/ab");
    assert(index.size() == 3);
    assert(Format(index) == "3\tsd/a\n7\tsd/a/b c\n12\tsd/ab\n");
    assert(Find(index, "sd/a/b c") == 7 && Find(index, "sd/b") == 0);
    assert(NextId(index) == 13 && NextId({}) == 1);

    // a rename takes the folders below with it, a neighbour with a longer name stays
    bool moved{};
    assert(Move(index, "sd/a", "sd/x/y", moved).empty() && moved);
    assert(Find(index, "sd/x/y") == 3 && Find(index, "sd/x/y/b c") == 7 && Find(index, "sd/ab") == 12 && !Find(index, "sd/a"));

    // onto a folder that has an icon: the one that came stays
    assert(Move(index, "sd/x/y", "sd/ab", moved) == std::vector<uint32_t>{12} && moved);
    assert(Find(index, "sd/ab") == 3 && index.size() == 2);

    // only another case of a name, a folder without an icon, a new place that cannot be kept
    assert(Move(index, "sd/ab", "sd/ab", moved).empty() && !moved && Find(index, "sd/ab") == 3);
    assert(Move(index, "sd/none", "sd/q", moved).empty() && !moved);
    assert(Move(index, "sd/ab", "", moved).empty() && !moved && index.size() == 2);
    assert(Move(index, "", "sd/q", moved).empty() && !moved);

    assert((Drop(index, "sd/ab") == std::vector<uint32_t>{3, 7}) && index.empty());

    std::puts("test_folder_icon_index: ok");
    return 0;
}
