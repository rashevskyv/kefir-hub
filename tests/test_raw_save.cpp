// LINK: sphaira/source/raw_save.cpp
// RawSave on a container built here: two copies picked by bits, remapped extents, a journal
// that reorders blocks and a file split in two segments.
#include "raw_save.hpp"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using sphaira::RawSave;

namespace {

constexpr std::uint64_t BLOCK = 0x200;

struct Image {
    std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>(0x20000);

    template <typename T>
    void put(std::uint64_t offset, T value) {
        std::memcpy(bytes.data() + offset, &value, sizeof(value));
    }
    void text(std::uint64_t offset, const std::string& value) {
        std::memcpy(bytes.data() + offset, value.data(), value.size());
    }
};

Image Build() {
    Image img;
    for (const auto& [offset, magic] : {std::pair<std::uint64_t, const char*>{0x100, "DISF"}, {0x300, "DPFS"},
             {0x344, "IVFC"}, {0x408, "JNGL"}, {0x608, "SAVE"}, {0x650, "RMAP"}, {0x690, "RMAP"}}) {
        img.text(offset, magic);
    }
    img.put<std::uint32_t>(0x104, 0x50000);

    // data remap: virtual 0.. lies at file 0x8000.. in two extents.
    img.put<std::uint64_t>(0x128, 0x1E000); // entries
    img.put<std::uint32_t>(0x658, 2);
    img.put<std::uint64_t>(0x148, 0x8000); // base
    const std::uint64_t data_map[] = {0, 0, 0x4000, 0, 0x4000, 0x4000, 0x10000, 0};
    std::memcpy(img.bytes.data() + 0x1E000, data_map, sizeof(data_map));
    // meta remap: virtual 0.. is the second duplex level.
    img.put<std::uint64_t>(0x138, 0x1E100);
    img.put<std::uint32_t>(0x698, 1);
    const std::uint64_t meta_map[] = {0, 0, 0x2000, 0};
    std::memcpy(img.bytes.data() + 0x1E100, meta_map, sizeof(meta_map));
    const auto data = [](std::uint64_t virt) { return 0x8000 + virt; };

    // duplex master bits (copy B of the header): level 1 block 0 comes from copy B.
    img.put<std::uint64_t>(0x258, 1);
    img.put<std::uint64_t>(0x1A8, 0x200);
    img.put<std::uint64_t>(0x1B0, 0x204);
    img.put<std::uint64_t>(0x1B8, 4);
    img.put<std::uint32_t>(0x204, 0x80000000);
    // level 1 (4 bytes, copies at data 0x100 and 0x180): level 2 block 1 comes from copy B.
    img.put<std::uint64_t>(0x158, 0x100);
    img.put<std::uint64_t>(0x160, 0x180);
    img.put<std::uint64_t>(0x168, 4);
    img.put<std::uint32_t>(0x32C, 9);
    img.put<std::uint32_t>(data(0x100), 0xFFFFFFFF); // the old copy
    img.put<std::uint32_t>(data(0x180), 0x40000000);
    // level 2: copy A at data 0x1000, copy B at 0x3000, blocks of 0x200.
    img.put<std::uint64_t>(0x170, 0x1000);
    img.put<std::uint64_t>(0x178, 0x3000);
    img.put<std::uint32_t>(0x340, 9);
    const auto meta = [&data](std::uint64_t offset) { return data((offset / BLOCK == 1 ? 0x3000 : 0x1000) + offset); };

    // journal map at meta 0: virtual block i is physical block 7 - i.
    img.put<std::uint64_t>(0x1D8, 0);
    img.put<std::uint32_t>(0x42C, 8);
    for (std::uint32_t i = 0; i < 8; i++) {
        img.put<std::uint32_t>(meta(i * 8), 0x80000000 | (7 - i));
    }
    img.put<std::uint64_t>(0x420, BLOCK);
    img.put<std::uint64_t>(0x188, 0x5000); // journal data, across the two data extents
    img.put<std::uint64_t>(0x39C, BLOCK);  // file blocks start at journal block 1
    img.put<std::uint64_t>(0x618, BLOCK);
    const auto block = [&data](std::uint32_t b) { return data(0x5000 + (7 - (b + 1)) * BLOCK); };

    // allocation table at meta 0x200 (the duplex block read from copy B).
    img.put<std::uint64_t>(0xB18, 0x200);
    img.put<std::uint64_t>(0xB20, 0x40);
    const auto fat = [&img, &meta](std::uint32_t index, std::uint32_t prev, std::uint32_t next) {
        img.put<std::uint32_t>(meta(0x200 + index * 8), prev);
        img.put<std::uint32_t>(meta(0x200 + index * 8 + 4), next);
    };
    fat(1, 0x80000000, 0);          // block 0: the file table, one block
    fat(2, 0x80000000, 0x80000005); // blocks 1..2, then block 4
    fat(3, 2, 3);                   // end of that segment
    fat(5, 2, 0);

    // file table: header, list head, one file of 0x500 bytes.
    img.put<std::uint32_t>(0x64C, 0);
    img.put<std::uint32_t>(block(0) + 4, 3);
    img.put<std::uint32_t>(block(0) + 0x60 + 0x5C, 2);
    img.text(block(0) + 2 * 0x60 + 4, "ticket.bin");
    img.put<std::uint32_t>(block(0) + 2 * 0x60 + 0x48, 1);
    img.put<std::uint64_t>(block(0) + 2 * 0x60 + 0x4C, 0x500);

    std::memset(img.bytes.data() + block(1), 'a', BLOCK);
    std::memset(img.bytes.data() + block(2), 'b', BLOCK);
    std::memset(img.bytes.data() + block(4), 'c', BLOCK);
    return img;
}

RawSave::Source FromBytes(const std::vector<std::uint8_t>& bytes) {
    return [&bytes](std::uint64_t offset, void* out, std::uint64_t size) {
        if (offset > bytes.size() || size > bytes.size() - offset) {
            return false;
        }
        std::memcpy(out, bytes.data() + offset, size);
        return true;
    };
}

} // namespace

int main() {
    const auto img = Build();
    RawSave save;
    assert(save.Open(FromBytes(img.bytes)));

    RawSave::File file;
    assert(!save.Find("missing", file));
    assert(save.Find("ticket.bin", file));
    assert(file.size == 0x500);

    std::string all(file.size, 0);
    assert(save.Read(file, 0, all.data(), all.size()));
    assert(all == std::string(BLOCK, 'a') + std::string(BLOCK, 'b') + std::string(0x100, 'c'));

    // across the end of the first segment.
    char mid[4]{};
    assert(save.Read(file, 2 * BLOCK - 2, mid, sizeof(mid)));
    assert(std::memcmp(mid, "bbcc", 4) == 0);
    assert(!save.Read(file, 0x4FF, mid, 2));

    // a broken first header: its hash does not hold, so the second copy is used.
    const auto hash = [](const void* data, std::uint64_t size, std::uint8_t* out) {
        std::uint32_t sum = 0;
        for (std::uint64_t i = 0; i < size; i++) {
            sum = sum * 31 + static_cast<const std::uint8_t*>(data)[i];
        }
        std::memset(out, 0, 32);
        std::memcpy(out, &sum, sizeof(sum));
    };
    auto twin = img;
    hash(twin.bytes.data() + 0x300, 0x3D00, twin.bytes.data() + 0x108);
    std::memcpy(twin.bytes.data() + 0x4000, twin.bytes.data(), 0x4000);
    twin.put<std::uint32_t>(0x340, 31);
    assert(!RawSave{}.Open(FromBytes(twin.bytes)));
    assert(RawSave{}.Open(FromBytes(twin.bytes), hash));
    twin.put<std::uint8_t>(0x4000 + 0x3000, 1); // the second copy is broken too
    RawSave torn;
    assert(!torn.Open(FromBytes(twin.bytes), hash));
    assert(std::string(torn.Why()) == "header hash");

    // not a save, and a cut one.
    const std::vector<std::uint8_t> junk(0x10000, 0x5A);
    assert(!RawSave{}.Open(FromBytes(junk)));
    const std::vector<std::uint8_t> cut(img.bytes.begin(), img.bytes.begin() + 0x4000);
    assert(!RawSave{}.Open(FromBytes(cut)));

    std::puts("raw save ok");
    return 0;
}
