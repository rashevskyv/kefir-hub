#pragma once

// The saves of games that run from files. A launcher keeps such a save as a plain folder on the SD card, with
// the raw files of one save in it. Here: where these folders are, and what a normal save backup of one needs.
// libnx-free so it has a host test (tests/test_nup_saves.cpp).

#include "nup_launch.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::nup_saves {

enum class Kind {
    Flat,   // the launcher's own game loader: one folder, whoever plays; the account save or the device save
    User,   // LayeredFS: a folder per user of the console
    Device, // LayeredFS: the save the whole console shares
};

struct Place {
    std::string launcher{};
    std::string path{};
    Kind kind{};
    std::string slot{}; // empty: the launcher has one slot, or this is its default one
    uint64_t uid[2]{}; // Kind::User, as in AccountUid
    bool old{};        // a folder of an older BreRun; the present one does not read it
};

// the names of the folders inside `folder`; empty when it is not there
using ListFn = std::function<std::vector<std::string>(const std::string& folder)>;

// a user's folder: the 32 hex digits of the user id, high half first
inline std::string UserFolder(const uint64_t (&uid)[2]) {
    char out[33];
    std::snprintf(out, sizeof(out), "%016llx%016llx", (unsigned long long)uid[1], (unsigned long long)uid[0]);
    return out;
}

inline bool ParseUserFolder(std::string_view name, uint64_t (&uid)[2]) {
    if (name.size() != 32) return false;
    uint64_t half[2]{};
    for (size_t i = 0; i < name.size(); i++) {
        const char c = nup_launch::detail::Lower(name[i]);
        const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (digit < 0) return false;
        half[i / 16] = half[i / 16] << 4 | uint64_t(digit);
    }
    uid[1] = half[0];
    uid[0] = half[1];
    return uid[0] || uid[1];
}

// BreRun numbers its slots: "slot-1" ... "slot-9". Empty for any other name.
inline std::string BreRunSlot(std::string_view name) {
    return name.size() == 6 && name.starts_with("slot-") && name[5] >= '1' && name[5] <= '9' ? std::string{name.substr(5)} : std::string{};
}

// what BreRun keeps for a game, beside either copy of its NRO: Switch 1 and Switch 2 games alike
inline std::vector<std::string> BreRunHomes(uint64_t title) {
    char id[17];
    std::snprintf(id, sizeof(id), "%016llX", (unsigned long long)(title & ~uint64_t{0xfff}));
    std::vector<std::string> out;
    for (const std::string nro : nup_launch::BRERUN_PATHS) {
        out.push_back(nro.substr(0, nro.find_last_of('/')) + "/contents/" + id);
    }
    return out;
}

// every save folder of the game, of all launchers
inline std::vector<Place> Find(uint64_t title, const ListFn& list) {
    std::vector<Place> out;
    const auto layered = [&](const std::string& launcher, const std::string& folder, const std::string& slot) {
        for (const auto& name : list(folder)) {
            Place p{launcher, folder + "/" + name, Kind::Device, slot};
            if (nup_launch::FolderKey(name) == "device") {
                out.push_back(p);
            } else if (ParseUserFolder(name, p.uid)) {
                p.kind = Kind::User;
                out.push_back(p);
            }
        }
    };

    char id[17];
    std::snprintf(id, sizeof(id), "%016llX", (unsigned long long)title);
    std::vector<std::string> seen;
    for (const auto& home : nup_launch::GameHomes(id)) {
        const auto key = nup_launch::FolderKey(home.dir);
        if (std::ranges::find(seen, key) != seen.end()) continue;
        seen.push_back(key);
        const std::string launcher{home.launcher};
        const bool old = launcher == "BreRun";
        for (const auto& name : list(home.dir)) { // other names beside these are caches, mods and the launcher's own backups
            const auto folder = home.dir + "/" + name;
            if (name == "save") {
                out.push_back({launcher, folder, Kind::Flat, {}, {}, old});
            } else if (name == "saves") {
                for (const auto& slot : list(folder)) {
                    if (slot[0] != '.') out.push_back({launcher, folder + "/" + slot, Kind::Flat, slot, {}, old});
                }
            } else if (name == "lfs-save") {
                layered(launcher, folder, {});
            } else if (name == "lfs-saves") {
                for (const auto& slot : list(folder)) {
                    if (slot[0] != '.') layered(launcher, folder + "/" + slot, slot);
                }
            }
        }
    }
    for (const auto& home : BreRunHomes(title)) {
        for (const auto& name : list(home + "/saves")) {
            const auto folder = home + "/saves/" + name;
            if (name == "direct") {
                for (const auto& slot : list(folder)) {
                    if (const auto n = BreRunSlot(slot); !n.empty()) out.push_back({"BreRun", folder + "/" + slot, Kind::Flat, n});
                }
            } else if (const auto n = BreRunSlot(name); !n.empty()) {
                layered("BreRun", folder, n);
            }
        }
    }
    return out;
}

// the slot BreRun's game loader is set to: the last "direct_slot = N" of the game's loader.cfg, else 1
inline std::string BreRunDirectSlot(std::string_view cfg) {
    std::string slot{"1"};
    while (!cfg.empty()) {
        const auto end = cfg.find('\n');
        std::string line;
        for (char c : cfg.substr(0, end)) {
            if (c == '#') break;
            if (c != ' ' && c != '\t' && c != '\r') line += c;
        }
        if (line.starts_with("direct_slot=")) {
            const auto n = BreRunSlot("slot-" + line.substr(12));
            slot = n.empty() ? "1" : n;
        }
        if (end == std::string_view::npos) break;
        cfg.remove_prefix(end + 1);
    }
    return slot;
}

// The folder a launcher will read for a game that has no save there yet. `home` is the launcher's folder of the
// game (for BreRun one of BreRunHomes), `cfg` its options file there (game.cfg, loader.cfg). N Launcher runs a
// Switch 1 dump only through LayeredFS. `uid` is the user for LayeredFS; `device`: the save is the console's.
inline Place DefaultPlace(const std::string& launcher, const std::string& home, std::string_view cfg, bool switch1, bool device, const uint64_t (&uid)[2]) {
    if (launcher == "BreRun") {
        const auto slot = BreRunDirectSlot(cfg);
        return {launcher, home + "/saves/direct/slot-" + slot, Kind::Flat, slot};
    }
    auto slot = nup_launch::CfgValue(cfg, "save=");
    if (slot == "default" || slot.starts_with('.') || slot.find_first_of("/\\:") != std::string::npos) slot.clear();
    const bool layered = launcher == "N Launcher" ? switch1 || nup_launch::CfgValue(cfg, "force_lfs=") == "1"
                                                  : nup_launch::CfgValue(cfg, "start=") == "layered";
    if (!layered) {
        return {launcher, home + (slot.empty() ? "/save" : "/saves/" + slot), Kind::Flat, slot};
    }
    Place p{launcher, home + (slot.empty() ? "/lfs-save/" : "/lfs-saves/" + slot + "/"), device ? Kind::Device : Kind::User, slot, {uid[0], uid[1]}};
    p.path += device ? std::string{"device"} : UserFolder(uid);
    return p;
}

// the save part of a game's NACP: the values the console makes a save with
struct SaveRules {
    bool known{};
    uint64_t owner{};
    uint64_t user_size{}, user_journal{};
    uint64_t device_size{}, device_journal{};
};

inline constexpr size_t NACP_SAVE_AT = 0x3078, NACP_SAVE_END = 0x30A0;

inline SaveRules ReadRules(std::span<const uint8_t> nacp) {
    if (nacp.size() < NACP_SAVE_END) return {};
    const auto le64 = [&](size_t i) {
        uint64_t v{};
        for (size_t b = 8; b--;) v = v << 8 | nacp[NACP_SAVE_AT + i * 8 + b];
        return v;
    };
    return {true, le64(0), le64(1), le64(2), le64(3), le64(4)};
}

// The application whose save it is. The file of a Switch 2 Edition holds program 0400...001; its save, like
// every save, belongs to the application, 0400...000. Only when the NACP says that the owner is another id.
inline uint64_t SaveTitle(uint64_t title, const SaveRules& rules) {
    const bool edition = title >> 56 == 4 && (title & 0xfff) == 1 && rules.known && rules.owner != title;
    return edition ? title - 1 : title;
}

// a flat folder does not say whose save it is.
// ponytail: a game with both an account and a device save has them mixed there; it counts as the account's
inline bool IsDevice(const Place& p, const SaveRules& rules) {
    return p.kind == Kind::Device || (p.kind == Kind::Flat && rules.known && !rules.user_size && rules.device_size);
}

// The size a console save needs for these files: what the NACP gives, or more when they have outgrown it.
// Files take whole 16 KiB blocks there.
inline uint64_t DataSize(uint64_t nacp_size, std::span<const uint64_t> files) {
    constexpr uint64_t BLOCK = 0x4000;
    uint64_t need{};
    for (const auto size : files) need += (size + BLOCK - 1) / BLOCK * BLOCK;
    return std::max(nacp_size, need);
}

// BreRun's own records in a save folder (".brerun-donor-<id>-result.tsv"): not a part of the save
inline bool IsLauncherFile(std::string_view name) {
    return name.starts_with(".brerun-");
}

// BreRun has not finished its own restore or import into this slot: the folder must stay as it is
inline constexpr const char* BUSY_MARKERS[]{".brerun-restore-publication", ".brerun-import-publication"};

} // namespace sphaira::nup_saves
