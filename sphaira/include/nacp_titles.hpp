#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <zlib.h>

// Firmware 21.0.0+ NACP packed title block (titles_data_format == 1 at offset 0x3215):
// instead of 16 plain NacpLanguageEntry records, offset 0x0000 holds
// { uint16_t buffer_size; uint8_t buffer[0x2FFE]; } containing a raw DEFLATE stream
// (wbits = -15) of 32 NacpLanguageEntry records (0x6000 bytes).
// Installed libnx nacpGetLanguageEntry() does not decompress this block.
namespace sphaira::nacp_titles {

inline constexpr std::size_t NAME_SIZE = 0x200;
inline constexpr std::size_t AUTHOR_SIZE = 0x100;
inline constexpr std::size_t ENTRY_SIZE = NAME_SIZE + AUTHOR_SIZE; // 0x300
inline constexpr std::size_t PLAIN_COUNT = 16;
inline constexpr std::size_t PACKED_COUNT = 32;
inline constexpr std::size_t BLOCK_SIZE = PLAIN_COUNT * ENTRY_SIZE;   // 0x3000
inline constexpr std::size_t UNPACKED_SIZE = PACKED_COUNT * ENTRY_SIZE; // 0x6000
inline constexpr std::size_t OFF_TITLES_DATA_FORMAT = 0x3215;
inline constexpr std::size_t NACP_SIZE = 0x4000;

// Unpacks a compressed 0x3000-byte title block in place into 16 plain entries
// (language order is identical). Returns false and leaves `block` unchanged on bad data.
inline bool UnpackBlock(std::uint8_t* block) {
    if (!block) {
        return false;
    }

    std::uint16_t size = 0;
    std::memcpy(&size, block, sizeof(size));
    if (size == 0) {
        return false;
    }

    std::vector<std::uint8_t> out(UNPACKED_SIZE, 0);
    z_stream z{};
    z.next_in = block + sizeof(size);
    z.avail_in = static_cast<uInt>(std::min<std::size_t>(size, BLOCK_SIZE - sizeof(size)));
    z.next_out = out.data();
    z.avail_out = static_cast<uInt>(out.size());
    if (inflateInit2(&z, -15) != Z_OK) {
        return false;
    }
    const int rc = inflate(&z, Z_FINISH);
    inflateEnd(&z);
    // All 32 entries already written -> end-of-stream marker is optional.
    if (rc != Z_STREAM_END && !((rc == Z_OK || rc == Z_BUF_ERROR) && z.avail_out == 0)) {
        return false;
    }

    auto has_name = [&](std::size_t i) {
        return out[i * ENTRY_SIZE] != 0;
    };
    std::size_t first = 0;
    while (first < PACKED_COUNT && !has_name(first)) {
        first++;
    }
    if (first == PACKED_COUNT) {
        return false;
    }

    // If only extended FW 21+ slots (16..31) carry a name, promote the first one into slot 0.
    if (first >= PLAIN_COUNT) {
        std::memcpy(out.data(), &out[first * ENTRY_SIZE], ENTRY_SIZE);
    }

    for (std::size_t i = 0; i < PLAIN_COUNT; i++) {
        auto* entry = &out[i * ENTRY_SIZE];
        if (!has_name(i)) {
            std::memset(entry, 0, ENTRY_SIZE); // empty so libnx falls back to a named entry
        } else {
            entry[NAME_SIZE - 1] = 0;
            entry[ENTRY_SIZE - 1] = 0;
        }
    }

    std::memcpy(block, out.data(), BLOCK_SIZE);
    return true;
}

// If `raw_nacp` has titles_data_format == 1, unpacks its title block in place and sets
// titles_data_format = 0. Plain NACPs (format != 1) return true untouched.
inline bool UnpackNacp(std::uint8_t* raw_nacp, std::size_t raw_size) {
    if (!raw_nacp || raw_size < NACP_SIZE) {
        return false;
    }
    if (raw_nacp[OFF_TITLES_DATA_FORMAT] != 1) {
        return true;
    }
    if (!UnpackBlock(raw_nacp)) {
        return false;
    }
    raw_nacp[OFF_TITLES_DATA_FORMAT] = 0;
    return true;
}

} // namespace sphaira::nacp_titles
