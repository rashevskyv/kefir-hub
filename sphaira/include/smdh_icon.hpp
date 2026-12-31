#pragma once

// The icon that a 3DS game carries in its own file (SMDH, 48x48). Layouts: 3dbrew "SMDH", "CIA", "NCSD", "NCCH", "3DSX".
// An encrypted game gives no icon, but a .cia keeps a plain copy in its meta section.
// Pure logic, no libnx: host test in tests/test_smdh_icon.cpp.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace sphaira::smdh {

constexpr int SIDE = 48;

namespace detail {

constexpr std::uint64_t MEDIA = 0x200;    // the unit of offsets in NCSD and NCCH
constexpr std::size_t SMDH_SIZE = 0x36C0;
constexpr std::size_t LARGE_ICON = 0x24C0; // SIDE*SIDE RGB565, in tiles of 8x8

inline auto Le32(const std::uint8_t* p) -> std::uint32_t {
    return std::uint32_t{p[0]} | std::uint32_t{p[1]} << 8 | std::uint32_t{p[2]} << 16 | std::uint32_t{p[3]} << 24;
}

// SIDE*SIDE RGBA out of the SMDH at offset, empty when there is none
template <typename Read>
auto FromSmdh(const Read& read, std::uint64_t offset) -> std::vector<std::uint8_t> {
    std::uint8_t magic[4];
    std::vector<std::uint8_t> raw(SIDE * SIDE * 2);
    if (!read(offset, magic, sizeof(magic)) || std::memcmp(magic, "SMDH", 4) || !read(offset + LARGE_ICON, raw.data(), raw.size())) return {};

    std::vector<std::uint8_t> out(SIDE * SIDE * 4);
    for (int i = 0; i < SIDE * SIDE; i++) {
        // tiles go left to right, then down; inside a tile the bits of x and y alternate (Z order)
        const int tile = i / 64, in = i % 64;
        const int x = tile % (SIDE / 8) * 8 + ((in & 1) | (in >> 1 & 2) | (in >> 2 & 4));
        const int y = tile / (SIDE / 8) * 8 + ((in >> 1 & 1) | (in >> 2 & 2) | (in >> 3 & 4));
        const unsigned c = raw[i * 2] | raw[i * 2 + 1] << 8;
        const unsigned r = c >> 11, g = c >> 5 & 0x3F, b = c & 0x1F;
        auto* px = &out[(y * SIDE + x) * 4];
        px[0] = static_cast<std::uint8_t>(r << 3 | r >> 2);
        px[1] = static_cast<std::uint8_t>(g << 2 | g >> 4);
        px[2] = static_cast<std::uint8_t>(b << 3 | b >> 2);
        px[3] = 0xFF;
    }
    return out;
}

// the "icon" file in the ExeFS of the NCCH at base. An encrypted ExeFS has no such name, so it gives nothing
template <typename Read>
auto FromNcch(const Read& read, std::uint64_t base) -> std::vector<std::uint8_t> {
    std::uint8_t head[0x200];
    if (!read(base, head, sizeof(head)) || std::memcmp(head + 0x100, "NCCH", 4)) return {};
    const auto exefs = base + Le32(head + 0x1A0) * MEDIA;
    std::uint8_t files[10 * 16];
    if (exefs == base || !read(exefs, files, sizeof(files))) return {};
    for (int i = 0; i < 10; i++) {
        const auto* f = files + i * 16;
        if (!std::memcmp(f, "icon\0\0\0\0", 8)) return FromSmdh(read, exefs + 0x200 + Le32(f + 8));
    }
    return {};
}

} // namespace detail

// read(offset, out, size) -> bool: exactly size bytes, false past the end.
// .cia, .3ds/.cci, .cxi/.app and .3dsx, told apart by their content. Empty: no icon that can be read.
template <typename Read>
auto Icon(const Read& read) -> std::vector<std::uint8_t> {
    using namespace detail;
    std::uint8_t head[0x200];
    if (!read(0, head, sizeof(head))) return {};

    if (!std::memcmp(head + 0x100, "NCSD", 4)) return FromNcch(read, Le32(head + 0x120) * MEDIA); // partition 0: the game
    if (!std::memcmp(head + 0x100, "NCCH", 4)) return FromNcch(read, 0);
    if (!std::memcmp(head, "3DSX", 4)) {
        const bool extended = (head[4] | head[5] << 8) > 32;
        return extended && Le32(head + 0x24) >= SMDH_SIZE ? FromSmdh(read, Le32(head + 0x20)) : std::vector<std::uint8_t>{};
    }

    // CIA: header, certificates, ticket, TMD, content, meta; each starts at a multiple of 64
    if (Le32(head) != 0x2020) return {};
    const auto align = [](std::uint64_t v) { return (v + 63) & ~std::uint64_t{63}; };
    const auto content = align(0x2020) + align(Le32(head + 0x8)) + align(Le32(head + 0xC)) + align(Le32(head + 0x10));
    const auto content_size = Le32(head + 0x18) | std::uint64_t{Le32(head + 0x1C)} << 32;
    if (Le32(head + 0x14) >= 0x400 + SMDH_SIZE) {
        if (auto icon = FromSmdh(read, content + align(content_size) + 0x400); !icon.empty()) return icon;
    }
    return FromNcch(read, content);
}

} // namespace sphaira::smdh
