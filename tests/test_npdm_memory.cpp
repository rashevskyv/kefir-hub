#include "npdm_memory.hpp"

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

using namespace sphaira::npdm;

static std::vector<uint8_t> Header(uint32_t rm, uint32_t sr) {
    std::vector<uint8_t> h(0x80, 0);
    std::memcpy(h.data(), "META", 4);
    for (int i = 0; i < 4; i++) {
        h[16 + i] = uint8_t(rm >> (8 * i));
        h[20 + i] = uint8_t(sr >> (8 * i));
    }
    return h;
}

int main() {
    const auto mk = ParseMemory(Header(192u << 20, 64u << 20)); // Mario Kart World in the owner's list
    CHECK(mk.ok && mk.rm_mib == 192 && mk.sr_mib == 64);
    CHECK(Describe(mk) == "RM 192 MiB \xC2\xB7 SR 64 MiB");

    const auto dk = ParseMemory(Header(48u << 20, 0)); // no system resource
    CHECK(dk.ok && dk.rm_mib == 48 && dk.sr_mib == 0);

    auto bad = Header(1, 1);
    bad[0] = 'X';
    CHECK(!ParseMemory(bad).ok);
    CHECK(!ParseMemory(std::span<const uint8_t>{bad.data(), 23}).ok);
    CHECK(Describe(ParseMemory(bad)) == "-");

    std::printf("test_npdm_memory: %d checks passed\n", g_checks);
    return 0;
}
