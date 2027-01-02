#pragma once

// Console Transfer, installed games: what of one game goes to the other console, and the
// names its mod files travel under. Pure logic, host-tested in tests/test_games_transfer_plan.cpp.

#include "files_transfer_plan.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::games_transfer {

struct Pick {
    uint64_t app_id{};
    bool whole{true};              // everything that is installed, mods and saves too
    std::vector<uint64_t> parts{}; // !whole: content meta ids (base, update, each DLC)
    std::vector<std::string> mods{}; // !whole: mod names; "" is the unnamed mod
    std::vector<std::string> saves{}; // !whole: keys of the saves (save::SaveEntryKey)

    auto HasPart(uint64_t id) const -> bool { return whole || std::ranges::find(parts, id) != parts.end(); }
    auto HasMod(std::string_view name) const -> bool { return whole || std::ranges::find(mods, name) != mods.end(); }
    auto HasSave(std::string_view key) const -> bool { return whole || std::ranges::find(saves, key) != saves.end(); }
};

// a save ready to go: a backup zip on the sender's card and its place in a backup folder.
struct PackedSave {
    uint64_t app_id{};
    std::string name{}; // whose save
    std::string path{};
    std::string rel{};
    int64_t size{};
};

// The list of files on the USB cable has only names. This one stands for the mods and saves of the games:
// 8 bytes of length, then the JSON of GET /games. Their files are asked for by their path on the sender.
inline constexpr const char* EXTRAS_NAME = "Mods and saves.json"; // the receiver's queue shows it as it is

// what a receiver accepts as the place of a save: a zip inside the backup folder.
inline auto IsSaveRel(std::string_view rel) -> bool {
    return rel.ends_with(".zip") && path::IsSafeArchiveEntry(rel);
}

// a mod file as "Install as mod" reads it (mod_install_plan.hpp, Classify).
inline auto PayloadRel(uint64_t tid, std::string_view in_title) -> std::string {
    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llX", static_cast<unsigned long long>(tid));
    return "contents/" + std::string{hex} + "/" + std::string{in_title};
}

// a patch that is off ("<build>.ips.off") travels as "<build>.ips": the receiver sets its state.
inline auto PatchRel(std::string_view folder, std::string_view file) -> std::string {
    if (file.ends_with(".off")) {
        file.remove_suffix(4);
    }
    return "exefs_patches/" + std::string{folder} + "/" + std::string{file};
}

// what a receiver accepts from the other console: no way out of the two folders.
inline auto IsWireRel(std::string_view rel) -> bool {
    return (rel.starts_with("contents/") || rel.starts_with("exefs_patches/")) && path::IsSafeArchiveEntry(rel);
}

} // namespace sphaira::games_transfer
