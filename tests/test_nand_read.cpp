// the reads of a NAND partition: whole blocks only, any offset and size for the caller.
#include "nand_read.hpp"

#include <cassert>
#include <cstdio>
#include <vector>

using sphaira::NAND_BLOCK_SIZE;

int main() {
    constexpr std::int64_t B = NAND_BLOCK_SIZE;
    for (const std::int64_t total : {B * 4, B * 3 + 0x200}) {
        std::vector<std::uint8_t> disk(total);
        for (std::int64_t i = 0; i < total; i++) {
            disk[i] = static_cast<std::uint8_t>(i * 7 + i / 251);
        }
        const auto read = [&](std::int64_t off, void* dst, std::int64_t size) -> std::uint32_t {
            assert(off % B == 0 && off >= 0 && size > 0 && off + size <= total);
            assert(size % B == 0 || off + size == total);
            std::memcpy(dst, disk.data() + off, size);
            return 0;
        };

        std::vector<std::uint8_t> block(B), dst(total + B);
        const std::int64_t points[] = {0, 1, B - 1, B, B + 1, B * 2 - 3, total - 1, total, total + 5};
        const std::int64_t sizes[] = {0, 1, 3, B - 1, B, B + 1, B * 2 + 5, total, total + B};
        for (const auto off : points) {
            for (const auto size : sizes) {
                std::int64_t got = -1;
                assert(sphaira::ReadNand(off, dst.data(), size, total, block.data(), &got, read) == 0);
                const auto want = off >= total ? 0 : std::min(size, total - off);
                assert(got == want);
                assert(!got || !std::memcmp(dst.data(), disk.data() + off, got));
            }
        }

        // an error is passed on.
        std::int64_t got = 0;
        const auto fail = [](std::int64_t, void*, std::int64_t) -> std::uint32_t { return 0x1234; };
        assert(sphaira::ReadNand(5, dst.data(), 100, total, block.data(), &got, fail) == 0x1234);
        assert(got == 0);
    }
    std::puts("ok  nand_read");
}
