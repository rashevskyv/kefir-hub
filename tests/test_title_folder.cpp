#include "title_folder.hpp"

#include <cassert>
#include <cstdio>

// a ticket of the base, the update or a DLC names the same game folder
int main() {
    using sphaira::title_folder::GameIdOfRights;
    const std::uint8_t base[16]{0x01, 0x00, 0xF2, 0xC0, 0x11, 0x5B, 0x60, 0x00, 0, 0, 0, 0, 0, 0, 0, 0x0A};
    const std::uint8_t update[16]{0x01, 0x00, 0xF2, 0xC0, 0x11, 0x5B, 0x68, 0x00};
    const std::uint8_t dlc0[16]{0x01, 0x00, 0xF2, 0xC0, 0x11, 0x5B, 0x70, 0x00};
    const std::uint8_t dlc5[16]{0x01, 0x00, 0xF2, 0xC0, 0x11, 0x5B, 0x70, 0x05};
    for (const auto* id : {base, update, dlc0, dlc5}) {
        if (GameIdOfRights(id) != 0x0100F2C0115B6000ULL) {
            std::printf("FAIL %016llX\n", static_cast<unsigned long long>(GameIdOfRights(id)));
            return 1;
        }
    }
    std::printf("test_title_folder: ok\n");
}
