#pragma once

// The mods of one game as Console Transfer offers them, and their files (web_games.cpp).

#include <switch.h>

#include <string>
#include <vector>

namespace sphaira::mods {

struct ShareMod {
    std::string name; // "": parts in the title folder that no mod folder names
    bool on{};
};

struct ShareFile {
    std::string path; // on this card
    std::string rel;  // on the wire (games_transfer_plan.hpp)
    s64 size{};
};

// Switch 2 also offers the mods of its game loaders.
auto ListShared(u64 app_id) -> std::vector<ShareMod>;
auto SharedFiles(u64 app_id, const std::string& name) -> std::vector<ShareFile>;

} // namespace sphaira::mods
