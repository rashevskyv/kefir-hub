#pragma once

// "Create folder with Title ID" of the file browser. The pure part is tested by tests/test_title_folder.cpp.

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace sphaira::title_folder {

// the game a ticket's title belongs to: a rights ID starts with the title ID (big endian) of the base,
// the update (...800) or a DLC (base + 0x1000 + n)
inline auto GameIdOfRights(const std::uint8_t* rights_id) -> std::uint64_t {
    std::uint64_t id{};
    for (int i = 0; i < 8; i++) {
        id = (id << 8) | rights_id[i];
    }
    const auto base = id & ~0xFFFULL;
    return (id & 0x1000) ? base - 0x1000 : base;
}

#ifdef __SWITCH__
// asks which game (Switch 1: installed only, or also the games the console has a ticket of),
// then calls done with the folder name: the 16 hex digits of the Title ID
void Pick(std::function<void(const std::string&)> done);
// the mod installer's list, limited to `only` when it is not empty: the installed games, with the
// not installed ones behind a row. B steps back, and on the first list asks before giving up.
void PickInstalled(std::vector<std::uint64_t> only, std::function<void(const std::string&)> done);
#endif

} // namespace sphaira::title_folder
