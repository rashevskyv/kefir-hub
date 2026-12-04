#pragma once

// The pills of a NUP game: the same labels and colours as the installed games (Base / Update / DLC /
// LayeredFS), so a NUP reads like any other game. libnx-free, host-tested (tests/test_nup_badges.cpp).

#include <cstdint>
#include <string>
#include <vector>

namespace sphaira::nup_badges {

struct Input {
    bool has_base{};
    bool has_update{}; // an update inside the NUP, or an update NUP of the same game beside it
    uint32_t dlc{};
    uint32_t mods{};   // mod sets of the game in every launcher's folder (mods/, modsets/<name>/)
    bool switch1{};    // a Switch 1 NSP / NSZ / XCI that NX2 BreRun runs
};

// `kind` is the installed-games label that picks the colour; `text` is what the pill says.
struct Badge {
    const char* kind;
    std::string text;
};

inline std::vector<Badge> Make(const Input& in) {
    std::vector<Badge> out;
    if (in.switch1) out.push_back({"Base", "Switch 1"});
    if (in.has_base) out.push_back({"Base", "Base"});
    if (in.dlc) out.push_back({"DLC", in.dlc > 1 ? "DLC " + std::to_string(in.dlc) : "DLC"});
    if (in.has_update) out.push_back({"Update", "Update"});
    if (in.mods) out.push_back({"LayeredFS", in.mods > 1 ? "LayeredFS " + std::to_string(in.mods) : "LayeredFS"});
    return out;
}

} // namespace sphaira::nup_badges
