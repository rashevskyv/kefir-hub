#pragma once

// Switch 2: the mods of the game loaders (NX2 Flow, N Launcher, NX2 BreRun). Each loader keeps
// one folder per game, and a file there says which of its mods are on
// (docs/dev/MODS-DESIGN.md, section 17). Pure logic, host-tested in tests/test_mod_loaders.cpp.

#include "mod_plan.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::mods {

enum class Loader : uint8_t {
    Flow,         // NX2 Flow: mods/ and modsets/<name>/; game.cfg: modset=, modson=A|B, mods=off
    NLauncher,    // N Launcher, Switch 2 game: mods/ and modsets/<name>/; game.cfg: modset=
    NLauncherSw1, // N Launcher, Switch 1 game: mods/<name>/; game.cfg: mods_enabled=A|B or NONE
    BreRun,       // BreRun up to 0.9.0: mods/ and modsets/<name>/; modsets.enabled, a name a line
    BreRunPacks,  // BreRun 0.9.5 on: mods/<name>/; profiles/selection.txt, a name a line
};

// true: every mod is a folder in mods/. false: "" is mods/ itself, the others are in modsets/.
inline auto HasPacks(Loader l) -> bool {
    return l == Loader::NLauncherSw1 || l == Loader::BreRunPacks;
}

inline auto LoaderName(Loader l) -> const char* {
    return l == Loader::Flow ? "NX2 Flow" : l == Loader::BreRun || l == Loader::BreRunPacks ? "BreRun" : "N Launcher";
}

// true: switching one mod of this loader on switches the others off.
inline auto OneAtATime(Loader l) -> bool {
    return l == Loader::Flow || l == Loader::NLauncher;
}

// switching several mods on at once: each names the group in which only one may be on ("" =
// no such limit). true: two share a group, so one would switch the other off again.
inline auto ExclusiveClash(std::vector<std::string> groups) -> bool {
    std::erase(groups, std::string{});
    std::ranges::sort(groups);
    return std::ranges::adjacent_find(groups) != groups.end();
}

// the file in the loader's game folder that says what is on.
inline auto SelectionFile(Loader l) -> const char* {
    return l == Loader::BreRun ? "modsets.enabled" : l == Loader::BreRunPacks ? "profiles/selection.txt" : "game.cfg";
}

// the mod's folder inside the loader's game folder. N Launcher calls loose files in mods/ ".".
inline auto SetFolder(Loader l, std::string_view name) -> std::string {
    if (HasPacks(l)) {
        return name == "." ? "mods" : "mods/" + std::string{name};
    }
    return name.empty() ? "mods" : "modsets/" + std::string{name};
}

namespace detail {

// the lines that are not empty, without the '\r' of a Windows editor.
inline auto Lines(std::string_view text) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (size_t at = 0; at < text.size();) {
        const auto end = std::min(text.find('\n', at), text.size());
        auto line = text.substr(at, end - at);
        if (line.ends_with('\r')) line.remove_suffix(1);
        if (!line.empty()) out.emplace_back(line);
        at = end + 1;
    }
    return out;
}

inline auto SplitBar(std::string_view s) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (size_t at = 0; at < s.size();) {
        const auto end = std::min(s.find('|', at), s.size());
        if (end > at) out.emplace_back(s.substr(at, end - at));
        at = end + 1;
    }
    return out;
}

inline auto JoinBar(const std::vector<std::string>& list) -> std::string {
    std::string out;
    for (const auto& s : list) out += (out.empty() ? "" : "|") + s;
    return out;
}

// the value of a "key=value" line; nullopt: no such line.
inline auto Value(std::string_view file, std::string_view key) -> std::optional<std::string> {
    for (const auto& line : Lines(file)) {
        if (line.size() > key.size() && line[key.size()] == '=' && std::string_view{line}.starts_with(key)) {
            return line.substr(key.size() + 1);
        }
    }
    return std::nullopt;
}

// the file with the key set, or removed (nullopt). The other lines stay.
inline auto SetValue(std::string_view file, std::string_view key, std::optional<std::string_view> value) -> std::string {
    std::string out;
    for (const auto& line : Lines(file)) {
        if (line.size() > key.size() && line[key.size()] == '=' && std::string_view{line}.starts_with(key)) {
            continue;
        }
        out += line + "\n";
    }
    if (value) {
        out += std::string{key} + "=" + std::string{*value} + "\n";
    }
    return out;
}

} // namespace detail

// is the mod on, by the text of the selection file ("" when there is no file).
inline auto LoaderModOn(Loader l, std::string_view file, std::string_view name) -> bool {
    using namespace detail;
    switch (l) {
        case Loader::Flow:
            if (Value(file, "mods") == "off") return false;
            if (const auto several = Value(file, "modson"); several && !several->empty()) {
                return Has(SplitBar(*several), name);
            }
            return Same(Value(file, "modset").value_or(""), name);
        case Loader::NLauncher:
            return Same(Value(file, "modset").value_or(""), name);
        case Loader::NLauncherSw1:
            if (const auto list = Value(file, "mods_enabled")) return Has(SplitBar(*list), name); // or "NONE"
            return Value(file, "mods") != "0";
        case Loader::BreRun: {
            const auto lines = Lines(file); // nothing chosen means mods/
            return name.empty() ? lines.empty() : Has(lines, name);
        }
        case Loader::BreRunPacks:
            return Has(Lines(file), name);
    }
    return false;
}

// the new text of the selection file with `name` switched; `names` are all mods of the folder.
// nullopt: the file cannot say this (the loader takes mods/ whenever nothing else is chosen),
// so mods/ itself has to be moved aside.
inline auto SelectLoaderMod(Loader l, std::string_view file, const std::vector<std::string>& names, std::string_view name, bool on)
    -> std::optional<std::string> {
    using namespace detail;
    const auto chosen = name.empty() ? std::nullopt : std::optional{name};
    switch (l) {
        case Loader::Flow: {
            if (on) {
                const auto on_again = SetValue(file, "mods", std::nullopt);
                // the user runs several sets: this one joins them
                if (const auto several = Value(file, "modson"); several && !several->empty() && !name.empty()) {
                    auto list = SplitBar(*several);
                    if (!Has(list, name)) list.emplace_back(name);
                    return SetValue(on_again, "modson", JoinBar(list));
                }
                return SetValue(SetValue(on_again, "modson", std::nullopt), "modset", chosen);
            }
            std::string out{file};
            if (const auto several = Value(file, "modson"); several && !several->empty()) {
                auto list = SplitBar(*several);
                std::erase_if(list, [&](auto& x) { return Same(x, name); });
                if (!list.empty()) return SetValue(file, "modson", JoinBar(list));
                out = SetValue(file, "modson", std::nullopt);
            }
            return SetValue(out, "mods", "off");
        }
        case Loader::NLauncher:
            if (!on && name.empty()) return std::nullopt;
            return SetValue(file, "modset", on ? chosen : std::nullopt);
        case Loader::NLauncherSw1: {
            std::vector<std::string> list;
            for (const auto& n : names) {
                if (Same(n, name) ? on : LoaderModOn(l, file, n)) list.push_back(n);
            }
            return SetValue(SetValue(file, "mods", std::nullopt), "mods_enabled", list.empty() ? "NONE" : JoinBar(list));
        }
        case Loader::BreRun:
            if (name.empty()) {
                return on ? std::optional<std::string>{""} : std::nullopt;
            }
            [[fallthrough]];
        case Loader::BreRunPacks: {
            // a "/slot=N" first line stays where it is
            std::string out;
            for (const auto& line : Lines(file)) {
                if (!Same(line, name)) out += line + "\n";
            }
            if (on) out += std::string{name} + "\n";
            return out;
        }
    }
    return std::nullopt;
}

} // namespace sphaira::mods
