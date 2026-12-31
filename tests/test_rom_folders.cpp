// g++ -std=c++20 -Wall -Wextra -Werror -I sphaira/include tests/test_rom_folders.cpp -o /tmp/x && /tmp/x
#include "rom_folders.hpp"

#include <cassert>
#include <cstdio>

namespace {

struct File {
    std::string name;
};

} // namespace

int main() {
    using namespace sphaira::rom;
    const std::vector<File> all{
        {"3DS games decrypted/Zelda.3ds"},
        {"readme.txt"},
        {"3DS games decrypted/EUR/Mario.3ds"},
        {"3DS DLC/Extra.cia"},
    };

    const auto root = SplitFolder(all, "");
    assert(root.files.size() == 1 && root.files[0].name == "readme.txt");
    assert(root.folders.size() == 2);
    assert(root.folders.at("3DS games decrypted").size() == 2); // every file below, the deeper one too
    assert(root.folders.at("3DS DLC").size() == 1);

    const auto inside = SplitFolder(all, "3DS games decrypted/");
    assert(inside.files.size() == 1 && inside.files[0].name == "3DS games decrypted/Zelda.3ds");
    assert(inside.folders.size() == 1 && inside.folders.at("EUR").size() == 1);

    std::puts("rom_folders: ok");
    return 0;
}
