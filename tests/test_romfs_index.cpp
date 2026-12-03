#include "romfs_index.hpp"

#include <cstdio>
#include <vector>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

using namespace sphaira;

static void Put(std::vector<uint8_t>& b, size_t off, uint64_t v, size_t bytes) {
    if (b.size() < off + bytes) b.resize(off + bytes);
    for (size_t i = 0; i < bytes; i++) b[off + i] = static_cast<uint8_t>(v >> (8 * i));
}

static void Name(std::vector<uint8_t>& b, size_t off, const char* n) {
    const size_t len = std::strlen(n);
    Put(b, off, len, 4);
    b.resize(off + 4 + ((len + 3) & ~size_t{3}));
    std::memcpy(b.data() + off + 4, n, len);
}

static void DirEntry(std::vector<uint8_t>& b, size_t at, uint32_t sibling, uint32_t child_dir, uint32_t child_file, const char* n) {
    Put(b, at + 0, 0, 4);
    Put(b, at + 4, sibling, 4);
    Put(b, at + 8, child_dir, 4);
    Put(b, at + 0xC, child_file, 4);
    Put(b, at + 0x10, 0, 4);
    Name(b, at + 0x14, n);
}

static void FileEntry(std::vector<uint8_t>& b, size_t at, uint32_t sibling, uint64_t off, uint64_t size, const char* n) {
    Put(b, at + 0, 0, 4);
    Put(b, at + 4, sibling, 4);
    Put(b, at + 8, off, 8);
    Put(b, at + 0x10, size, 8);
    Put(b, at + 0x18, 0, 4);
    Name(b, at + 0x1C, n);
}

int main() {
    // root: dir "a" (file "y"), file "x" then file "zz"
    std::vector<uint8_t> dirs, files;
    DirEntry(dirs, 0, romfs::None, 0x18, 0, "");
    DirEntry(dirs, 0x18, romfs::None, romfs::None, 0x48, "a");
    FileEntry(files, 0, 0x24, 0, 100, "x");
    FileEntry(files, 0x24, romfs::None, 112, 5, "zz");
    FileEntry(files, 0x48, romfs::None, 128, 7, "y");

    nup::Node root{"romfs", true};
    romfs::Files out;
    CHECK(romfs::Parse(dirs, files, root, out));
    CHECK(root.children.size() == 3);
    CHECK(root.children[0].name == "a" && root.children[0].dir);
    CHECK(root.children[0].children.size() == 1 && root.children[0].children[0].name == "y");
    CHECK(root.children[1].name == "x" && root.children[1].size == 100);
    CHECK(root.children[2].name == "zz" && root.children[2].size == 5);
    CHECK(out.size() == 3);
    CHECK(out.at("/x").offset == 0 && out.at("/x").size == 100);
    CHECK(out.at("/zz").offset == 112);
    CHECK(out.at("/a/y").offset == 128 && out.at("/a/y").size == 7);

    // a loop (dir "a" is its own sibling) stops instead of hanging
    std::vector<uint8_t> loop = dirs;
    Put(loop, 0x18 + 4, 0x18, 4);
    nup::Node r2{"romfs", true};
    romfs::Files o2;
    CHECK(!romfs::Parse(loop, files, r2, o2));

    // a cut table fails
    nup::Node r3{"romfs", true};
    romfs::Files o3;
    CHECK(!romfs::Parse(std::span(dirs).first(0x20), files, r3, o3));

    // header
    std::vector<uint8_t> h(0x50);
    Put(h, 0, 0x50, 8);
    Put(h, 0x18, 0x200, 8);
    Put(h, 0x20, 0x30, 8);
    Put(h, 0x38, 0x300, 8);
    Put(h, 0x40, 0x6C, 8);
    Put(h, 0x48, 0x400, 8);
    romfs::Header hd;
    CHECK(romfs::ParseHeader(h, hd));
    CHECK(hd.dir_meta_off == 0x200 && hd.dir_meta_size == 0x30 && hd.file_meta_off == 0x300 && hd.data_off == 0x400);
    Put(h, 0, 0, 8); // zeros: a base whose data is in its update
    CHECK(!romfs::ParseHeader(h, hd));

    std::printf("test_romfs_index: %d checks passed\n", g_checks);
    return 0;
}
