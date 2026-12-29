#pragma once

// Switch 2: nx2-relink ports as a place for a mod, and what folder sync updates after a release for the game
// loaders is installed (docs/dev/MODS-DESIGN.md, section 17). Pure logic, tests/test_mod_targets.cpp.

#include "folder_sync.hpp"
#include "mod_translation.hpp"
#include "release_plan.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::mods {

// a port's data folder is /nx2-relink/<name>/, and it reads mods/<path> in place of the game's file.
inline constexpr std::string_view RELINK_DIR{"/nx2-relink"};

struct RelinkPort {
    std::string name;
    uint64_t game{}; // 0: the folder has no port.json, so nothing says which game it is
};

// "title_id" of a port.json; 0 when it has none.
inline auto RelinkPortGame(std::string_view json) -> uint64_t {
    const std::string_view path[]{"title_id"};
    std::string_view id;
    detail::Json doc{json};
    if (!doc.Value(path, 1, id) || !release::detail::IsHex16(id)) {
        return 0;
    }
    return release::detail::ParseHex(id);
}

// the folders a mod of `game` can go to: the ports of the game; when none says so, those that say nothing.
inline auto RelinkPortsFor(const std::vector<RelinkPort>& ports, uint64_t game) -> std::vector<std::string> {
    std::vector<std::string> named, silent;
    for (const auto& port : ports) {
        if (game && port.game == game) {
            named.push_back(port.name);
        } else if (!port.game) {
            silent.push_back(port.name);
        }
    }
    return named.empty() ? silent : named;
}

// the folder sync entries a release brought, cut to the places it was installed to. `homes` are the loaders' game
// folders, `port` the nx2-relink one ("" when none): no release can name it, so it gets a copy of an entry.
inline auto SyncEntriesFor(const std::vector<folder_sync::Entry>& entries, const std::vector<std::string>& homes,
                           const std::string& port) -> std::vector<folder_sync::Entry> {
    std::vector<folder_sync::Entry> out;
    for (const auto& home : homes) {
        for (const auto& e : entries) {
            if (folder_sync::SameText(e.local_dir, home + "/mods")) {
                out.push_back(e);
                break;
            }
        }
    }
    const auto model = std::ranges::find_if(entries, [](const auto& e) { return e.local_dir.ends_with("/mods"); });
    if (!port.empty() && model != entries.end()) {
        auto e = *model;
        if (const auto tag = e.name.rfind(" ("); tag != std::string::npos && e.name.ends_with(")")) {
            e.name.resize(tag);
        }
        e.name += " (NX2 Relink)";
        e.local_dir = port + "/mods";
        out.push_back(std::move(e));
    }
    return out;
}

} // namespace sphaira::mods
