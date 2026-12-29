#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace sphaira {

// a NAND partition is read only in whole blocks of this size.
inline constexpr std::int64_t NAND_BLOCK_SIZE = 0x4000;

// reads [off, off + size) of a partition of `total` bytes, clamped to its end, from
// any offset: a transfer can be resumed or sent in parts. `block` holds
// NAND_BLOCK_SIZE bytes, `read(offset, dst, size)` returns 0 or an error code, which
// is passed on. *out = the bytes copied to dst.
template <typename Read>
std::uint32_t ReadNand(std::int64_t off, void* dst, std::int64_t size, std::int64_t total, std::uint8_t* block, std::int64_t* out, Read&& read) {
    *out = 0;
    if (off < 0 || size <= 0 || off >= total) {
        return 0;
    }
    size = std::min(size, total - off);

    while (*out < size) {
        const auto pos = off + *out;
        const auto to = static_cast<std::uint8_t*>(dst) + *out;
        const auto skip = pos % NAND_BLOCK_SIZE;
        auto part = size - *out;

        if (!skip && part >= NAND_BLOCK_SIZE) {
            // the whole blocks go straight to the caller.
            part -= part % NAND_BLOCK_SIZE;
            if (const std::uint32_t rc = read(pos, to, part)) {
                return rc;
            }
        } else {
            const auto start = pos - skip;
            const auto length = std::min(NAND_BLOCK_SIZE, total - start);
            if (const std::uint32_t rc = read(start, block, length)) {
                return rc;
            }
            part = std::min(part, length - skip);
            std::memcpy(to, block + skip, part);
        }
        *out += part;
    }
    return 0;
}

} // namespace sphaira
