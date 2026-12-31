// LINK: sphaira/source/fat_file.cpp
// FatFile on a FAT32 volume built here: a long name in two pieces, a short lowercase
// directory, a deleted entry and a file whose clusters are out of order.
#include "fat_file.hpp"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using sphaira::FatFile;

namespace {

constexpr std::size_t SECTOR = 512;
constexpr std::size_t CLUSTER = 1024;   // two sectors
constexpr std::size_t FAT_AT = 2 * SECTOR;
constexpr std::size_t DATA_AT = 4 * SECTOR; // one FAT of two sectors

struct Image {
    std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>(0x8000);

    template <typename T>
    void put(std::size_t offset, T value) {
        std::memcpy(bytes.data() + offset, &value, sizeof(value));
    }
    static std::size_t cluster(std::uint32_t c) {
        return DATA_AT + (c - 2) * CLUSTER;
    }
    void fat(std::uint32_t c, std::uint32_t next) {
        put<std::uint32_t>(FAT_AT + c * 4, next);
    }
    // a short entry at `at`.
    void entry(std::size_t at, const char* name11, std::uint8_t attr, std::uint32_t first, std::uint32_t size) {
        std::memcpy(bytes.data() + at, name11, 11);
        bytes[at + 11] = attr;
        put<std::uint16_t>(at + 20, first >> 16);
        put<std::uint16_t>(at + 26, first & 0xFFFF);
        put<std::uint32_t>(at + 28, size);
    }
    // one piece of a long name: 13 characters, then zero and 0xFFFF after the end.
    void piece(std::size_t at, std::uint8_t order, const std::string& name, std::size_t from) {
        constexpr int UNITS[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
        bytes[at] = order;
        bytes[at + 11] = 0x0F;
        for (std::size_t i = 0; i < 13; i++) {
            const auto n = from + i;
            put<std::uint16_t>(at + UNITS[i], n < name.size() ? name[n] : n == name.size() ? 0 : 0xFFFF);
        }
    }
};

Image Build() {
    Image img;
    img.put<std::uint16_t>(0x0B, SECTOR);
    img.put<std::uint8_t>(0x0D, CLUSTER / SECTOR);
    img.put<std::uint16_t>(0x0E, FAT_AT / SECTOR);
    img.put<std::uint8_t>(0x10, 1);
    img.put<std::uint32_t>(0x24, (DATA_AT - FAT_AT) / SECTOR);
    img.put<std::uint32_t>(0x2C, 2); // root
    img.put<std::uint16_t>(510, 0xAA55);

    // the root: a label, a deleted entry and the directory "save".
    img.fat(2, 0x0FFFFFFF);
    img.entry(img.cluster(2), "SAVE       ", 0x08, 0, 0);
    img.entry(img.cluster(2) + 32, "\xE5""AVE       ", 0x10, 9, 0);
    img.entry(img.cluster(2) + 64, "SAVE       ", 0x10, 3, 0);

    // "save" spans two clusters, the file is in the second.
    img.fat(3, 4);
    img.fat(4, 0x0FFFFFF8);
    for (std::size_t at = 0; at < CLUSTER; at += 32) {
        img.entry(img.cluster(3) + at, "OTHER   BIN", 0x20, 0, 0);
    }
    const std::string name = "80000000000000e2";
    img.piece(img.cluster(4), 0x42, name, 13);
    img.piece(img.cluster(4) + 32, 0x01, name, 0);
    img.entry(img.cluster(4) + 64, "800000~1   ", 0x20, 7, 2 * CLUSTER + 100);

    // 7 -> 5 -> 6.
    img.fat(7, 5);
    img.fat(5, 6);
    img.fat(6, 0x0FFFFFFF);
    std::memset(img.bytes.data() + img.cluster(7), 'a', CLUSTER);
    std::memset(img.bytes.data() + img.cluster(5), 'b', CLUSTER);
    std::memset(img.bytes.data() + img.cluster(6), 'c', CLUSTER);
    return img;
}

FatFile::Source FromBytes(const std::vector<std::uint8_t>& bytes) {
    return [&bytes](std::uint64_t offset, void* out, std::uint64_t size) {
        // past the end reads as zeros: the FAT is asked for in bigger pieces than the image has.
        std::memset(out, 0, size);
        if (offset < bytes.size()) {
            std::memcpy(out, bytes.data() + offset, std::min<std::uint64_t>(size, bytes.size() - offset));
        }
        return true;
    };
}

} // namespace

int main() {
    const auto img = Build();

    FatFile file;
    assert(file.Open(FromBytes(img.bytes), "save/80000000000000E2"));
    assert(file.Size() == 2 * CLUSTER + 100);
    std::string all(file.Size(), 0);
    assert(file.Read(0, all.data(), all.size()));
    assert(all == std::string(CLUSTER, 'a') + std::string(CLUSTER, 'b') + std::string(100, 'c'));
    char mid[4]{};
    assert(file.Read(CLUSTER - 2, mid, sizeof(mid)));
    assert(std::memcmp(mid, "aabb", 4) == 0);
    assert(!file.Read(file.Size() - 1, mid, 2));

    assert(!FatFile{}.Open(FromBytes(img.bytes), "save/80000000000000e1"));
    assert(!FatFile{}.Open(FromBytes(img.bytes), "none/80000000000000e2"));
    const std::vector<std::uint8_t> junk(0x4000, 0x5A);
    assert(!FatFile{}.Open(FromBytes(junk), "save"));

    // a chain that loops has no end.
    auto loop = img;
    loop.fat(6, 7);
    assert(!FatFile{}.Open(FromBytes(loop.bytes), "save/80000000000000e2"));

    std::puts("fat file ok");
    return 0;
}
