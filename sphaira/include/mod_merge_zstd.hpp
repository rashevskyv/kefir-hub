#pragma once

// A zstd frame that stores its content as it is (raw blocks, RFC 8878 3.1.1). Kefir Hub is
// built without the zstd compressor; a merged file a game expects compressed is written
// this way. The frame names no dictionary, so every zstd reader takes it.
// ponytail: the merged file takes its full size on the card. Build the compressor in
// (ZSTD_BUILD_COMPRESSION) if merged folders grow too big.

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

namespace sphaira::mods::merge {

inline constexpr uint8_t ZSTD_MAGIC[4]{0x28, 0xB5, 0x2F, 0xFD};

inline auto StoredZstd(std::span<const uint8_t> raw) -> std::vector<uint8_t> {
    // the window is what zstd picks for a file this small, at most one block (128 KiB).
    uint32_t window_log = 10;
    while (window_log < 17 && (size_t{1} << window_log) < raw.size()) {
        window_log++;
    }
    const size_t block = size_t{1} << window_log;

    std::vector<uint8_t> out;
    out.reserve(raw.size() + 14 + 3 * (raw.size() / block + 1));
    out.insert(out.end(), std::begin(ZSTD_MAGIC), std::end(ZSTD_MAGIC));
    out.push_back(0xC0);                                              // content size in 8 bytes, no checksum, no dictionary
    out.push_back(static_cast<uint8_t>((window_log - 10) << 3));       // window descriptor
    for (int i = 0; i < 8; i++) {
        out.push_back(static_cast<uint8_t>(static_cast<uint64_t>(raw.size()) >> (8 * i)));
    }
    size_t pos = 0;
    do {
        const size_t n = std::min(block, raw.size() - pos);
        const bool last = pos + n == raw.size();
        const uint32_t header = (static_cast<uint32_t>(n) << 3) | (last ? 1 : 0); // block type 0: raw
        out.push_back(static_cast<uint8_t>(header));
        out.push_back(static_cast<uint8_t>(header >> 8));
        out.push_back(static_cast<uint8_t>(header >> 16));
        out.insert(out.end(), raw.begin() + pos, raw.begin() + pos + n);
        pos += n;
    } while (pos < raw.size());
    return out;
}

} // namespace sphaira::mods::merge
