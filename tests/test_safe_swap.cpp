// Safe swap of a file or folder, and the sweep after a cut (safe_swap.hpp) on a temp folder.
// LINK: sphaira/source/safe_swap.cpp
#include "safe_swap.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/stat.h>

using namespace sphaira::safe_swap;

namespace {

auto Exists(const std::string& p) -> bool {
    struct stat st{};
    return stat(p.c_str(), &st) == 0;
}

void Put(const std::string& p, const std::string& text) {
    std::system(("mkdir -p '" + p.substr(0, p.rfind('/')) + "'").c_str());
    std::ofstream(p) << text;
}

auto Read(const std::string& p) -> std::string {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

void Rm(const std::string& p) {
    std::system(("rm -rf '" + p + "'").c_str());
}

} // namespace

int main() {
    char tmpl[] = "/tmp/safe_swap_test_XXXXXX";
    const std::string sd = mkdtemp(tmpl);

    // replace a file: the new one is in place, nothing is left next to it
    Put(sd + "/payload.bin", "old");
    Put(sd + "/payload.bin" + NEW_SUFFIX, "new");
    assert(Swap(sd + "/payload.bin", sd + "/payload.bin" + NEW_SUFFIX, Rm));
    assert(Read(sd + "/payload.bin") == "new");
    assert(!Exists(sd + "/payload.bin" + OLD_SUFFIX) && !Exists(sd + "/payload.bin" + NEW_SUFFIX));

    // no old file: the new one just moves in
    Put(sd + "/a/b.nro" + NEW_SUFFIX, "n");
    assert(Swap(sd + "/a/b.nro", sd + "/a/b.nro" + NEW_SUFFIX, Rm));
    assert(Read(sd + "/a/b.nro") == "n");

    // a folder works too
    Put(sd + "/d/x.txt", "old");
    Put(sd + "/d_new/y.txt", "new");
    assert(Swap(sd + "/d", sd + "/d_new", Rm));
    assert(Exists(sd + "/d/y.txt") && !Exists(sd + "/d/x.txt") && !Exists(sd + "/d" + OLD_SUFFIX));

    // a stale .khub_old with dest gone is the only original: it goes back, then the swap goes on
    Put(sd + "/orig.bin" + OLD_SUFFIX, "original");
    assert(!Swap(sd + "/orig.bin", sd + "/nothing2" + NEW_SUFFIX, Rm)); // no new file: the original is back
    assert(Read(sd + "/orig.bin") == "original" && !Exists(sd + "/orig.bin" + OLD_SUFFIX));

    // the same, and a new file is there: the restored original is discarded, the new one moves in
    Put(sd + "/orig2.bin" + OLD_SUFFIX, "original");
    Put(sd + "/orig2.bin" + NEW_SUFFIX, "new");
    assert(Swap(sd + "/orig2.bin", sd + "/orig2.bin" + NEW_SUFFIX, Rm));
    assert(Read(sd + "/orig2.bin") == "new" && !Exists(sd + "/orig2.bin" + OLD_SUFFIX));

    // the new file is missing: the old one stays, the call fails
    Put(sd + "/keep.bin", "keep");
    assert(!Swap(sd + "/keep.bin", sd + "/nothing" + NEW_SUFFIX, Rm));
    assert(Read(sd + "/keep.bin") == "keep" && !Exists(sd + "/keep.bin" + OLD_SUFFIX));

    // an old copy that cannot be deleted blocks the move aside: the call fails, nothing moves
    Put(sd + "/e/x.txt", "keep");
    Put(sd + "/e" + OLD_SUFFIX + "/stuck.txt", "stuck");
    Put(sd + "/e_new/y.txt", "new");
    assert(!Swap(sd + "/e", sd + "/e_new", [](const std::string&) {}));
    assert(Read(sd + "/e/x.txt") == "keep" && Read(sd + "/e_new/y.txt") == "new");
    Rm(sd + "/e" + OLD_SUFFIX); // the Sweep checks below start from a clean root

    // a cut after "dest -> old": Sweep puts the old file back
    Put(sd + "/bootloader/lost.bin" + OLD_SUFFIX, "was here");
    Put(sd + "/bootloader/lost.bin" + NEW_SUFFIX, "half");
    // a cut after the swap: Sweep deletes the old copy and keeps the new file
    Put(sd + "/bootloader/ok.bin", "new");
    Put(sd + "/bootloader/ok.bin" + OLD_SUFFIX, "older");
    assert(Sweep(sd, 0, Rm) == 0); // depth 0 does not look into /bootloader
    assert(Sweep(sd + "/bootloader", 0, Rm) == 3);
    assert(Read(sd + "/bootloader/lost.bin") == "was here");
    assert(Read(sd + "/bootloader/ok.bin") == "new");
    assert(!Exists(sd + "/bootloader/ok.bin" + OLD_SUFFIX) && !Exists(sd + "/bootloader/lost.bin" + NEW_SUFFIX));

    // depth: one level below is reached with depth 1, never further
    Put(sd + "/switch/app/x.nro" + NEW_SUFFIX, "n");
    Put(sd + "/switch/app/deep/y.nro" + NEW_SUFFIX, "n");
    assert(Sweep(sd + "/switch", 1, Rm) == 1);
    assert(!Exists(sd + "/switch/app/x.nro" + NEW_SUFFIX) && Exists(sd + "/switch/app/deep/y.nro" + NEW_SUFFIX));

    // the root of the card: "/" style path without a double slash is checked on a plain folder
    assert(Sweep(sd + "/missing", 3, Rm) == 0);

    Rm(sd);
    std::puts("test_safe_swap: ok");
    return 0;
}
