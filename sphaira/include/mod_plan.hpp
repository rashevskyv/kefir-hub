#pragma once

// Mods of one game, switched by renaming only (docs/dev/MODS-DESIGN.md, section 5).
// In the title folder (atmosphere/contents/<id>) the active mod's parts (romfs, exefs...)
// sit at the top, next to an empty "enabled_<name>" folder that keeps its name. A mod that
// is off is a "disabled_<name>" folder with its parts inside. An IPS patch that is off is
// renamed to *.ips.off. Pure logic, host-tested in tests/test_mod_plan.cpp.
//
// Several mods at once (Title::stack): a Kefir with patch core 0040 also reads the romfs of
// every "enabled_<name>" folder. There a mod that is only a romfs stays in its folder and is
// switched by one rename, next to any number of others. A mod with any other part (exefs,
// romfs.bin...) still goes to the top, one at a time. The loader's rules, which this file
// must match: the folder name is at most MAX_FOLDER bytes, at most MAX_STACKED folders, the
// top romfs wins over the folders, and of two folders the first by name wins a shared file.

#include "mod_translation.hpp"
#include "release_text.hpp"
#include "sd_name.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::mods {

// romfs.replace is kaiHEN's (Switch 2): it makes romfs.bin replace the whole RomFS.
// romfslite and romfsliteex are read by a mod's own exefs code, so they must go on and off with it.
inline constexpr std::string_view PARTS[]{"romfs", "romfs.bin", "romfs.replace", "exefs", "exefs.nsp", "manual_html",
                                          "romfslite", "romfsliteex"};
inline constexpr std::string_view ENABLED_PREFIX{"enabled_"};
inline constexpr std::string_view DISABLED_PREFIX{"disabled_"};
inline constexpr size_t MAX_NAME = 48;
inline constexpr size_t MAX_FOLDER = 64;  // "enabled_<name>", in bytes
inline constexpr size_t MAX_STACKED = 30; // the loader reads 31 enabled folders: one is kept for mod_merge_plan.hpp
// where an install writes before it becomes a mod. Not a mod itself.
inline constexpr std::string_view STAGING{"new_tmp"};

enum class State : uint8_t {
    On,
    Off,
    Fix,     // a switch was interrupted: enabling or disabling again finishes it
    Blocked, // the same part is both at the top and in the mod's folder: nothing is touched
};

// an enabled_<name> / disabled_<name> folder and the parts inside it.
struct Folder {
    std::string name;
    bool enabled{};
    std::vector<std::string> parts{};
    Passport passport{}; // of a translation (mod_translation.hpp)
};

struct Title {
    std::vector<std::string> top{}; // parts at the top of the title folder
    // a translation unpacked by hand leaves its passport next to the parts at the top. It belongs to the unnamed mod.
    // ponytail: with an enabled_ folder that owns those parts nobody reads it
    std::string top_passport_file{}; // its name on the card; empty: none
    Passport top_passport{};
    std::vector<Folder> folders{};
    bool stack{}; // the loader also reads the romfs of every enabled_ folder
};

struct Mod {
    std::string name; // empty: parts at the top that no folder names (put there by hand)
    State state{};
    bool stacks{};  // only a romfs, and the loader stacks: on together with other mods
    bool layered{}; // has files in the game's or a DLC's title folder
    bool patch{};   // has IPS patches
    bool loose{};   // a patch folder put there by hand; `name` is the folder
    bool generated{}; // not a mod: the merged files Kefir Hub makes from the mods (mod_merge_plan.hpp)
    Passport passport{}; // of a translation: its title is shown instead of `name`
};

// one step, paths relative to the title folder (or to the patch folder).
struct Step {
    bool make_dir{}; // create `to`; else rename `from` -> `to`
    std::string from;
    std::string to;
};

using Plan = std::optional<std::vector<Step>>; // nullopt: cannot be done without overwriting

inline auto Same(std::string_view a, std::string_view b) -> bool {
    return release::detail::Lower(a) == release::detail::Lower(b);
}

inline auto IsPart(std::string_view name) -> bool {
    return std::any_of(std::begin(PARTS), std::end(PARTS), [&](auto p) { return Same(p, name); });
}

// these parts are files, the others are folders.
inline auto IsFilePart(std::string_view name) -> bool {
    return Same(name, "romfs.bin") || Same(name, "romfs.replace") || Same(name, "exefs.nsp");
}

// an entry on the card that is a part. kaiHEN also takes romfs.bin as a folder of pieces.
inline auto IsPartEntry(std::string_view name, bool is_dir) -> bool {
    return IsPart(name) && (Same(name, "romfs.bin") || IsFilePart(name) != is_dir);
}

// "disabled_HD textures" -> {"HD textures", enabled = false}.
inline auto ParseFolderName(std::string_view dir) -> std::optional<Folder> {
    const auto low = release::detail::Lower(dir);
    for (const auto prefix : {ENABLED_PREFIX, DISABLED_PREFIX}) {
        if (low.size() > prefix.size() && low.starts_with(prefix)) {
            return Folder{std::string{dir.substr(prefix.size())}, prefix == ENABLED_PREFIX};
        }
    }
    return std::nullopt;
}

inline auto FolderName(std::string_view name, bool enabled) -> std::string {
    return std::string{enabled ? ENABLED_PREFIX : DISABLED_PREFIX} + std::string{name};
}

// an entry of a title folder that means "this game has a mod": a part, or a mod folder.
// config.ini (the forced language) and cheats/ are not mods.
inline auto IsModEntry(std::string_view name, bool is_dir) -> bool {
    return IsPartEntry(name, is_dir) || (is_dir && ParseFolderName(name).has_value());
}

// cut to `max` bytes without splitting a UTF-8 character.
inline auto CutUtf8(std::string s, size_t max) -> std::string {
    if (s.size() <= max) {
        return s;
    }
    while (max && (static_cast<unsigned char>(s[max]) & 0xC0) == 0x80) {
        max--;
    }
    s.resize(max);
    return s;
}

inline auto Trim(std::string s) -> std::string {
    const auto junk = [](char c) { return c == ' ' || c == '.'; };
    while (!s.empty() && junk(s.back())) s.pop_back();
    size_t i = 0;
    while (i < s.size() && junk(s[i])) i++;
    return s.substr(i);
}

// a mod name is a folder name: no path characters, no leading or trailing dots, Latin letters (sd_name.hpp): the
// name is compared with the folders the card lists.
inline auto SafeName(std::string_view raw) -> std::string {
    auto s = sd_name::ToLatin(raw);
    for (auto& c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u == 0x7F || std::string_view{"\\/:*?\"<>|"}.find(c) != std::string_view::npos) {
            c = '_';
        }
    }
    s = Trim(CutUtf8(Trim(std::move(s)), MAX_NAME));
    // a mod named like the staging folder would be wiped by the next install.
    return s.empty() || Same(s, STAGING) ? "Mod" : s;
}

// `name`, or "name 2", "name 3"... when it is taken.
inline auto UniqueName(const std::vector<std::string>& taken, std::string_view name) -> std::string {
    const auto base = SafeName(name);
    auto out = base;
    for (int n = 2; std::any_of(taken.begin(), taken.end(), [&](auto& t) { return Same(t, out); }); n++) {
        const auto suffix = " " + std::to_string(n);
        out = Trim(CutUtf8(base, MAX_NAME - suffix.size())) + suffix;
    }
    return out;
}

// the name offered at install: the archive or folder name without its extension and
// without the "[0100...]" / "(v1.2)" tags.
inline auto DefaultModName(std::string_view source) -> std::string {
    std::string s{source};
    const auto low = release::detail::Lower(s);
    for (const std::string_view ext : {".tar.gz", ".tar.xz", ".tar.bz2", ".zip", ".7z", ".rar", ".tar", ".tgz", ".txz", ".tbz2"}) {
        if (low.size() > ext.size() && low.ends_with(ext)) {
            s.resize(s.size() - ext.size());
            break;
        }
    }
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '[' || s[i] == '(') {
            const auto end = s.find(s[i] == '[' ? ']' : ')', i + 1);
            if (end != s.npos) {
                const auto tag = std::string_view{s}.substr(i + 1, end - i - 1);
                const bool version = tag.size() > 1 && (tag[0] == 'v' || tag[0] == 'V') && release::detail::IsDigit(tag[1]);
                if (version || release::detail::IsHex16(tag)) {
                    i = end;
                    continue;
                }
            }
        }
        if (s[i] == ' ' && !out.empty() && out.back() == ' ') {
            continue;
        }
        out += s[i];
    }
    return SafeName(out);
}

namespace detail {

inline auto Has(const std::vector<std::string>& list, std::string_view name) -> bool {
    return std::any_of(list.begin(), list.end(), [&](auto& x) { return Same(x, name); });
}

inline auto Find(const Title& t, std::string_view name, bool enabled) -> const Folder* {
    for (const auto& f : t.folders) {
        if (f.enabled == enabled && Same(f.name, name)) {
            return &f;
        }
    }
    return nullptr;
}

// the mod is read from its own folder: on, or to be on, next to other mods.
inline auto Stacks(const Title& t, const Folder& f) -> bool {
    return t.stack && f.parts.size() == 1 && Same(f.parts[0], "romfs") && ENABLED_PREFIX.size() + f.name.size() <= MAX_FOLDER;
}

// the enabled folder the parts at the top belong to: an empty one first (a folder with parts
// is another mod, or a switch that was interrupted), then the first by name. Two such
// folders only happen when someone made one by hand.
inline auto Owner(const Title& t) -> const Folder* {
    const Folder* out = nullptr;
    for (const auto& f : t.folders) {
        if (!f.enabled || Stacks(t, f)) {
            continue;
        }
        if (!out || (f.parts.empty() && !out->parts.empty()) ||
            (f.parts.empty() == out->parts.empty() && release::detail::Lower(f.name) < release::detail::Lower(out->name))) {
            out = &f;
        }
    }
    return out;
}

// romfs leaves a folder first and enters it last, so a switch that was interrupted never
// leaves a folder holding only a romfs: that is what a stacked mod looks like.
inline auto Ordered(std::vector<std::string> parts, bool romfs_first) -> std::vector<std::string> {
    std::stable_partition(parts.begin(), parts.end(), [&](auto& p) { return Same(p, "romfs") == romfs_first; });
    return parts;
}

inline auto Names(const Title& t) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (const auto& f : t.folders) {
        out.push_back(f.name);
    }
    return out;
}

// the unnamed mod gets a folder: its passport goes in.
inline void MovePassport(const Title& t, const std::string& dir, std::vector<Step>& steps) {
    if (!t.top_passport_file.empty()) {
        steps.push_back({false, t.top_passport_file, dir + "/" + t.top_passport_file});
    }
}

} // namespace detail

inline auto ReadTitle(const Title& t) -> std::vector<Mod> {
    std::vector<Mod> out;
    const auto owner = detail::Owner(t);
    for (const auto& f : t.folders) {
        auto state = State::Off;
        const bool stacks = detail::Stacks(t, f);
        if (f.enabled) {
            state = stacks ? State::On : State::Fix;
            if (&f == owner) {
                const bool clash = std::any_of(f.parts.begin(), f.parts.end(), [&](auto& p) { return detail::Has(t.top, p); });
                state = clash ? State::Blocked : f.parts.empty() ? State::On : State::Fix;
            }
        }
        out.push_back({.name = f.name, .state = state, .stacks = stacks, .passport = f.passport});
    }
    if (!owner && !t.top.empty()) {
        out.push_back({.name = "", .state = State::On, .passport = t.top_passport});
    }
    return out;
}

// the title folder has an enabled_ or disabled_ folder of this mod.
inline auto Occupies(const Title& t, std::string_view name) -> bool {
    return detail::Find(t, name, true) || detail::Find(t, name, false);
}

// parts at the top that no folder names.
inline auto HasUnnamed(const Title& t) -> bool {
    return !detail::Owner(t) && !t.top.empty();
}

// switch `name` off, or finish an interrupted switch towards off. "" is the unnamed mod.
inline auto PlanDisable(const Title& t, std::string_view name) -> Plan {
    std::vector<Step> steps;
    const auto owner = detail::Owner(t);
    if (name.empty()) {
        if (owner || t.top.empty()) {
            return std::nullopt;
        }
        const auto fresh = UniqueName(detail::Names(t), "Mod");
        const auto dir = FolderName(fresh, true);
        steps.push_back({true, "", dir});
        detail::MovePassport(t, dir, steps);
        for (const auto& p : detail::Ordered(t.top, false)) {
            steps.push_back({false, p, dir + "/" + p});
        }
        steps.push_back({false, dir, FolderName(fresh, false)});
        return steps;
    }

    const auto f = detail::Find(t, name, true);
    if (!f) {
        return detail::Find(t, name, false) ? Plan{steps} : std::nullopt; // already off
    }
    if (detail::Find(t, name, false)) {
        return std::nullopt;
    }
    const auto dir = FolderName(f->name, true);
    if (f == owner) {
        for (const auto& p : detail::Ordered(t.top, false)) {
            if (detail::Has(f->parts, p)) {
                return std::nullopt;
            }
            steps.push_back({false, p, dir + "/" + p});
        }
    }
    steps.push_back({false, dir, FolderName(f->name, false)});
    return steps;
}

// the active mods that switching `name` on switches off: none for a mod that stacks, else
// every mod that does not stack.
inline auto Displaced(const Title& t, std::string_view name) -> std::vector<std::string> {
    std::vector<std::string> out;
    const auto on = detail::Find(t, name, true);
    const auto mine = on ? on : detail::Find(t, name, false);
    if (!mine || detail::Stacks(t, *mine)) {
        return out;
    }
    if (HasUnnamed(t)) {
        out.emplace_back();
    }
    for (const auto& f : t.folders) {
        if (f.enabled && !Same(f.name, name) && !detail::Stacks(t, f)) {
            out.push_back(f.name);
        }
    }
    return out;
}

// switch `name` on (or finish it). The active mods it cannot share the game with
// (Displaced) are switched off first.
inline auto PlanEnable(const Title& t, std::string_view name) -> Plan {
    const auto on = detail::Find(t, name, true);
    const auto off = detail::Find(t, name, false);
    if (!on == !off) {
        return std::nullopt; // no such mod, or both folders exist
    }

    std::vector<Step> steps;
    if (detail::Stacks(t, on ? *on : *off)) {
        if (off) {
            // ponytail: the loader's limit counts every enabled folder with a romfs.
            const auto read = std::count_if(t.folders.begin(), t.folders.end(), [](auto& f) {
                return f.enabled && detail::Has(f.parts, "romfs");
            });
            if (static_cast<size_t>(read) >= MAX_STACKED) {
                return std::nullopt;
            }
            steps.push_back({false, FolderName(off->name, false), FolderName(off->name, true)});
        }
        return steps;
    }
    Title now = t;
    const auto switch_off = [&](const std::string& other) {
        const auto plan = PlanDisable(now, other);
        if (!plan) {
            return false;
        }
        steps.insert(steps.end(), plan->begin(), plan->end());
        // what the title folder looks like after it
        const bool owned_top = other.empty() || (detail::Owner(now) && Same(detail::Owner(now)->name, other));
        for (auto& f : now.folders) {
            if (f.enabled && Same(f.name, other)) {
                f.enabled = false;
            }
        }
        if (owned_top) {
            now.top.clear();
        }
        return true;
    };

    if (!detail::Owner(now) && !now.top.empty() && !switch_off("")) {
        return std::nullopt;
    }
    while (true) {
        std::string other;
        for (const auto& f : now.folders) {
            // the owner first: it holds the parts at the top
            if (f.enabled && !Same(f.name, name) && !detail::Stacks(now, f) && (other.empty() || &f == detail::Owner(now))) {
                other = f.name;
            }
        }
        if (other.empty()) {
            break;
        }
        if (!switch_off(other)) {
            return std::nullopt;
        }
    }

    const auto& f = on ? *on : *off;
    const auto dir = FolderName(f.name, true);
    if (off) {
        steps.push_back({false, FolderName(f.name, false), dir});
    }
    for (const auto& p : detail::Ordered(f.parts, true)) {
        if (detail::Has(now.top, p)) {
            return std::nullopt;
        }
        steps.push_back({false, dir + "/" + p, p});
    }
    return steps;
}

// give a mod another name. "" names the unnamed mod. nullopt: the new name is taken.
inline auto PlanRename(const Title& t, std::string_view name, std::string_view to) -> Plan {
    std::vector<Step> steps;
    if (Same(name, to)) {
        return steps;
    }
    if (detail::Find(t, to, true) || detail::Find(t, to, false)) {
        return std::nullopt;
    }
    if (name.empty()) {
        if (detail::Owner(t) || t.top.empty()) {
            return std::nullopt;
        }
        steps.push_back({true, "", FolderName(to, true)});
        detail::MovePassport(t, FolderName(to, true), steps);
        return steps;
    }
    const auto on = detail::Find(t, name, true);
    const auto off = detail::Find(t, name, false);
    if (!on == !off) {
        return std::nullopt;
    }
    const auto& f = on ? *on : *off;
    steps.push_back({false, FolderName(f.name, f.enabled), FolderName(to, f.enabled)});
    return steps;
}

// what deleting a mod removes. The parts at the top go only with the mod that owns them.
// nullopt: no such mod, or it is Blocked and nothing may be touched.
inline auto DeleteTargets(const Title& t, std::string_view name) -> std::optional<std::vector<std::string>> {
    std::vector<std::string> out;
    const auto owner = detail::Owner(t);
    if (name.empty()) {
        if (owner || t.top.empty()) {
            return std::nullopt;
        }
        out = t.top;
        if (!t.top_passport_file.empty()) out.push_back(t.top_passport_file);
        return out;
    }
    const auto on = detail::Find(t, name, true);
    const auto off = detail::Find(t, name, false);
    if (!on && !off) {
        return std::nullopt;
    }
    if (on && on == owner) {
        for (const auto& p : t.top) {
            if (detail::Has(on->parts, p)) {
                return std::nullopt;
            }
            out.push_back(p);
        }
    }
    if (on) out.push_back(FolderName(on->name, true));
    if (off) out.push_back(FolderName(off->name, false));
    return out;
}

// ---- IPS patches: <buildid>.ips is applied, <buildid>.ips.off is not ----

inline auto IsPatchOn(std::string_view file) -> bool { return file.size() > 4 && file.ends_with(".ips"); }
inline auto IsPatchOff(std::string_view file) -> bool { return file.size() > 8 && file.ends_with(".ips.off"); }

// nullopt: no patch files here.
inline auto PatchState(const std::vector<std::string>& files) -> std::optional<State> {
    const bool on = std::any_of(files.begin(), files.end(), [](auto& f) { return IsPatchOn(f); });
    const bool off = std::any_of(files.begin(), files.end(), [](auto& f) { return IsPatchOff(f); });
    if (!on && !off) {
        return std::nullopt;
    }
    return on && off ? State::Fix : on ? State::On : State::Off;
}

inline auto PlanPatches(const std::vector<std::string>& files, bool enable) -> Plan {
    std::vector<Step> steps;
    for (const auto& f : files) {
        if (enable ? !IsPatchOff(f) : !IsPatchOn(f)) {
            continue;
        }
        const auto to = enable ? f.substr(0, f.size() - 4) : f + ".off";
        if (detail::Has(files, to)) {
            return std::nullopt;
        }
        steps.push_back({false, f, to});
    }
    return steps;
}

// ---- patch folders somebody put there by hand ----

using ModuleId = std::array<uint8_t, 0x20>;

// not one the Hub manages: its own are "<title id> <name>", the "openpak_" and "nextendo_" ones are those services'.
inline auto IsLoosePatchFolder(std::string_view name) -> bool {
    const auto lower = release::detail::Lower(name);
    if (lower.starts_with("openpak_") || lower.starts_with("nextendo_")) {
        return false;
    }
    return !(name.size() > 16 && name[16] == ' ' && release::detail::IsHex16(name.substr(0, 16)));
}

// the file is a patch (on or off) for the executable with this id. Atmosphère reads the
// name as the id in hex, padded with zeros.
inline auto IsPatchFor(std::string_view file, const ModuleId& id) -> bool {
    const auto stem = file.substr(0, file.size() - (IsPatchOn(file) ? 4 : IsPatchOff(file) ? 8 : file.size()));
    if (stem.empty() || stem.size() % 2 || stem.size() > id.size() * 2) {
        return false;
    }
    std::string hex;
    for (const auto byte : id) {
        hex += "0123456789abcdef"[byte >> 4];
        hex += "0123456789abcdef"[byte & 0xF];
    }
    return hex.starts_with(release::detail::Lower(stem)) && hex.find_first_not_of('0', stem.size()) == hex.npos;
}

// one mod can hold folders in the game and its DLC and a patch folder.
inline auto Combine(const std::vector<State>& states) -> State {
    const auto all = [&](State s) { return std::all_of(states.begin(), states.end(), [s](auto x) { return x == s; }); };
    if (std::find(states.begin(), states.end(), State::Blocked) != states.end()) {
        return State::Blocked;
    }
    return states.empty() ? State::Off : all(State::On) ? State::On : all(State::Off) ? State::Off : State::Fix;
}

} // namespace sphaira::mods
