#pragma once

// The two memory sizes in the header of a Switch 2 game's main.npdm, the same two numbers NX2 BreRun
// reads (game_memory.c memory_config): RM = u32 at +0x10, SR (system resource size) = u32 at +0x14.
// libnx-free so it has a host test (tests/test_npdm_memory.cpp).

#include <cstdint>
#include <cstring>
#include <span>
#include <string>

namespace sphaira::npdm {

struct Memory {
    bool ok{};
    uint32_t rm_mib{};
    uint32_t sr_mib{};
};

inline uint32_t Le32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

inline Memory ParseMemory(std::span<const uint8_t> npdm) {
    if (npdm.size() < 24 || std::memcmp(npdm.data(), "META", 4)) {
        return {};
    }
    return {true, Le32(npdm.data() + 16) >> 20, Le32(npdm.data() + 20) >> 20};
}

// "RM 128 MiB · SR 64 MiB", or a dash when the header could not be read
inline std::string Describe(const Memory& m) {
    if (!m.ok) {
        return "-";
    }
    return "RM " + std::to_string(m.rm_mib) + " MiB \xC2\xB7 SR " + std::to_string(m.sr_mib) + " MiB";
}

} // namespace sphaira::npdm
