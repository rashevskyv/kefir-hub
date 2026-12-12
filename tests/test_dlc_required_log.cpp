// Host test for sphaira/include/dlc_required_log.hpp

#include "dlc_required_log.hpp"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

using sphaira::dlc_required::AddOriginal;

int main() {
    auto t = AddOriginal("", 0x0100ABCD00012001ULL, 65536);
    assert(t == "0100ABCD00012001=65536\n");

    // the first value stays
    t = AddOriginal(t, 0x0100ABCD00012001ULL, 0);
    assert(t == "0100ABCD00012001=65536\n");

    // a newer DLC version that asks for more replaces the old value; a lower one does not
    t = AddOriginal(t, 0x0100ABCD00012001ULL, 131072);
    assert(t == "0100ABCD00012001=131072\n");
    t = AddOriginal(t, 0x0100ABCD00012001ULL, 65536);
    assert(t == "0100ABCD00012001=131072\n");
    t = AddOriginal("", 0x0100ABCD00012001ULL, 65536);

    // a line that is not a number is none; the value stops at the end of its line
    assert(!sphaira::dlc_required::FindOriginal("0100ABCD00012001=\n0100ABCD00012002=5\n", 0x0100ABCD00012001ULL));
    assert(!sphaira::dlc_required::FindOriginal("0100ABCD00012001=abc\n", 0x0100ABCD00012001ULL));
    assert(!sphaira::dlc_required::FindOriginal("0100ABCD00012001=12x\n", 0x0100ABCD00012001ULL));
    assert(sphaira::dlc_required::FindOriginal("0100ABCD00012001=12\r\n", 0x0100ABCD00012001ULL) == 12u);
    // a bad line is replaced by a good value
    assert(AddOriginal("0100ABCD00012001=abc\n", 0x0100ABCD00012001ULL, 7) == "0100ABCD00012001=7\n");

    // another DLC is added below
    t = AddOriginal(t, 0x0100ABCD00012002ULL, 131072);
    assert(t == "0100ABCD00012001=65536\n0100ABCD00012002=131072\n");

    // a file without a final newline gets one
    t = AddOriginal("0100ABCD00012001=1", 0x0100ABCD00012002ULL, 2);
    assert(t == "0100ABCD00012001=1\n0100ABCD00012002=2\n");

    // find and remove
    const std::string two = "0100ABCD00012001=65536\n0100ABCD00012002=131072\n";
    assert(sphaira::dlc_required::FindOriginal(two, 0x0100ABCD00012002ULL) == 131072u);
    assert(sphaira::dlc_required::FindOriginal(two, 0x0100ABCD00012001ULL) == 65536u);
    assert(!sphaira::dlc_required::FindOriginal(two, 0x0100ABCD00012003ULL));
    assert(sphaira::dlc_required::RemoveOriginal(two, 0x0100ABCD00012001ULL) == "0100ABCD00012002=131072\n");
    assert(sphaira::dlc_required::RemoveOriginal(two, 0x0100ABCD00012002ULL) == "0100ABCD00012001=65536\n");
    assert(sphaira::dlc_required::RemoveOriginal(two, 0x0100ABCD00012003ULL) == two);
    assert(sphaira::dlc_required::RemoveOriginal("0100ABCD00012001=7", 0x0100ABCD00012001ULL).empty()); // no final newline

    // the file: made with its folder, the highest value stays
    const std::string dir = "/tmp/dlc_required_test";
    std::filesystem::remove_all(dir);
    const auto path = dir + "/a/b/log.txt";
    sphaira::dlc_required::Remember(path.c_str(), 0x0100ABCD00012001ULL, 9);
    sphaira::dlc_required::Remember(path.c_str(), 0x0100ABCD00012001ULL, 7);
    std::ifstream in{path};
    std::string got((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    assert(got == "0100ABCD00012001=9\n");
    std::filesystem::remove_all(dir);

    std::printf("ok  dlc_required_log: all checks passed\n");
    return 0;
}
