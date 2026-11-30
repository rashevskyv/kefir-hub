#include "nup_layout.hpp"

#include <cstdio>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

using namespace sphaira::nup;

// not SHA-256: the test only checks where the hash lands.
static Hash FakeSha(const void* data, size_t size) {
    Hash h{};
    for (size_t i = 0; i < size; i++) {
        h[i % 32] ^= static_cast<const uint8_t*>(data)[i];
    }
    h[0] = static_cast<uint8_t>(size);
    return h;
}

static uint64_t Get(const std::vector<uint8_t>& b, size_t off, size_t bytes) {
    uint64_t v = 0;
    for (size_t i = 0; i < bytes; i++) {
        v |= uint64_t{b[off + i]} << (8 * i);
    }
    return v;
}

static Node File(const char* name, uint64_t size) {
    Node n{name, false};
    n.size = size;
    n.sha.fill(static_cast<uint8_t>(size));
    return n;
}

int main() {
    // readdir order: "main" before "a.bin", "sub" dir in the middle.
    Package p;
    p.title_id = 0x0100000000010000;
    p.version = 0x10000;
    p.kind = Kind_Update;
    Node exefs{"exefs", true};
    exefs.children.push_back(File("main", 100));
    exefs.children.push_back(File("main.npdm", 0));
    Node romfs{"romfs", true};
    romfs.children.push_back(File("z.bin", 5));
    Node sub{"sub", true};
    sub.children.push_back(File("x", 17));
    romfs.children.push_back(sub);
    romfs.children.push_back(File("a.bin", 3));
    p.root.children.push_back(exefs);
    p.root.children.push_back(romfs);

    std::vector<Package> pkgs{p};
    const auto l = Plan(pkgs);

    // pre-order: root 0, exefs 1, romfs 2, sub 3; files main 0, main.npdm 1, z.bin 2, x 3, a.bin 4.
    CHECK(l.dirs.size() == 4);
    CHECK(l.files.size() == 5);
    CHECK(l.dirs[3]->name == "sub");
    CHECK(l.files[3]->name == "x");
    CHECK(l.children_count == 2 + 2 + 3 + 1);

    const uint64_t pool = 0 + 5 + 5 + 3 + 4 + 9 + 5 + 1 + 5;
    CHECK(l.pool_size == pool);
    CHECK(l.toc_size == 0x30 + 0x40 + 0x18 * 4 + 0x50 * 5 + 4 * 8 + pool);
    CHECK(l.blob_offset == Align16(0x80 + l.toc_size));
    CHECK(l.blob_offset % 16 == 0);

    // non-empty files are 16-aligned in index order; an empty file has offset 0.
    CHECK(l.files[0]->offset == l.blob_offset);
    CHECK(l.files[1]->offset == 0);
    CHECK(l.files[2]->offset == Align16(l.blob_offset + 100));
    CHECK(l.files[3]->offset == Align16(l.files[2]->offset + 5));
    CHECK(l.files[4]->offset == Align16(l.files[3]->offset + 17));
    CHECK(l.file_size == l.files[4]->offset + 3);

    const auto toc = BuildToc(pkgs, l);
    CHECK(toc.size() == l.toc_size);
    CHECK(std::memcmp(toc.data(), "TOC\1", 4) == 0);
    CHECK(Get(toc, 0x04, 4) == 1);
    CHECK(Get(toc, 0x08, 8) == 4);
    CHECK(Get(toc, 0x10, 8) == 5);

    // package record
    CHECK(Get(toc, 0x30, 8) == p.title_id);
    CHECK(Get(toc, 0x38, 4) == 0);
    CHECK(Get(toc, 0x3C, 4) == 1);
    CHECK(Get(toc, 0x40, 4) == 2);
    CHECK(Get(toc, 0x44, 4) == 0x10000);
    CHECK(toc[0x48] == Kind_Update);

    // romfs dir (index 2): children sorted by name: a.bin (file 4), sub (dir 3), z.bin (file 2).
    const size_t dir_off = 0x70;
    const size_t child_off = dir_off + 0x18 * 4 + 0x50 * 5;
    const size_t romfs_rec = dir_off + 0x18 * 2;
    CHECK(Get(toc, romfs_rec + 12, 4) == 3);
    const size_t first = Get(toc, romfs_rec + 8, 4);
    CHECK(Get(toc, child_off + 4 * first, 4) == 4 + 4);
    CHECK(Get(toc, child_off + 4 * (first + 1), 4) == 3);
    CHECK(Get(toc, child_off + 4 * (first + 2), 4) == 4 + 2);

    // file record of "x" (index 3): name in the pool, size, extent, hash.
    const size_t pool_off = Get(toc, 0x18, 8);
    const size_t x_rec = dir_off + 0x18 * 4 + 0x50 * 3;
    const size_t name_off = Get(toc, x_rec, 4);
    CHECK(Get(toc, x_rec + 4, 4) == 1);
    CHECK(toc[pool_off + name_off] == 'x');
    CHECK(Get(toc, x_rec + 0x08, 8) == 17);
    CHECK(Get(toc, x_rec + 0x10, 8) == l.files[3]->offset);
    CHECK(Get(toc, x_rec + 0x18, 8) == 17);
    CHECK(toc[x_rec + 0x20] == 17 && toc[x_rec + 0x3F] == 17);

    const auto h = BuildHeader(pkgs, l, toc, FakeSha);
    CHECK(h.size() == 0x80);
    CHECK(std::memcmp(h.data(), "NUP\1", 4) == 0);
    CHECK(Get(h, 0x04, 2) == 0x80);
    CHECK(Get(h, 0x08, 8) == 0x80);
    CHECK(Get(h, 0x10, 8) == toc.size());
    CHECK(h[0x18] == FakeSha(toc.data(), toc.size())[0]);
    CHECK(Get(h, 0x38, 8) == l.blob_offset);
    CHECK(Get(h, 0x40, 8) == l.file_size);
    CHECK(Get(h, 0x48, 4) == 1);
    CHECK(h[0x50] == 13);

    std::printf("test_nup_layout: %d checks ok\n", g_checks);
    return 0;
}
