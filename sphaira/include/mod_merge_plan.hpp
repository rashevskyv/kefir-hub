#pragma once

// Files that several mods of a game hold, and the folder Kefir Hub writes their merged
// copies to. Pure logic for the host tests; the card work is in mod_merge_store.cpp.
//
// The loader (Kefirosphere patch core 0040) reads the top romfs first, then the romfs of
// every enabled_ folder in name order, and the first one that holds a path wins it. The
// merged copies go to enabled_!merged/romfs: that name sorts before any usual mod name,
// so the loader takes the merged file. Nothing in a mod is changed; deleting the folder
// undoes the merge.

#include "mod_plan.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::mods::merge {

inline constexpr std::string_view MERGED_NAME{"!merged"};
// written while merging, renamed to enabled_!merged when every file is there. Not a mod folder.
inline constexpr std::string_view MERGING{"merging_tmp"};
// inside the folder, next to romfs: the loader does not read it. A folder without it is the user's.
inline constexpr std::string_view MANIFEST{"kefir-hub-merged.txt"};

// what the title folder says about merging. The user agrees once; from then on Kefir Hub
// merges again after every change of the mods, until the user switches it off.
enum class Kind : uint8_t {
    None,    // never asked, or fewer than two mods are on together
    On,      // enabled_!merged is there and fits the mods that are on
    Pending, // agreed, but the mods changed since: enabled_!merged has no romfs until the next merge
    Off,     // the user said no: disabled_!merged (only the manifest) keeps the answer
};

inline auto StateOf(Kind kind) -> State {
    return kind == Kind::On ? State::On : kind == Kind::Off ? State::Off : State::Fix;
}

// the loader's order of mod folders: bytes compared after ASCII lower-casing.
inline auto Before(std::string_view a, std::string_view b) -> bool {
    const auto low = [](unsigned char c) -> unsigned char { return c >= 'A' && c <= 'Z' ? c + 32 : c; };
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
        [&](char x, char y) { return low(x) < low(y); });
}

// a romfs the loader reads before the merged folder: a file it holds cannot be merged.
// "" is the romfs at the top of the title folder.
inline auto Outranks(std::string_view root) -> bool {
    return root.empty() || Before(root, MERGED_NAME);
}

// the romfs folders the loader layers, first wins: "" when the top has a romfs, then the
// mods that are on next to each other. Empty when this loader does not stack.
inline auto Roots(const Title& t) -> std::vector<std::string> {
    std::vector<std::string> out;
    if (!t.stack) {
        return out;
    }
    for (const auto& f : t.folders) {
        if (f.enabled && mods::detail::Stacks(t, f)) {
            out.push_back(f.name);
        }
    }
    std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return Before(a, b); });
    if (mods::detail::Has(t.top, "romfs")) {
        out.insert(out.begin(), std::string{});
    }
    return out;
}

struct File {
    std::string path; // inside romfs, '/' separated
    uint64_t size{};
};

struct Shared {
    std::string path;
    std::vector<uint32_t> roots; // indexes of the roots that hold it, first wins
    uint64_t bytes{};            // all copies together
    // ponytail: paths are compared as written. The card is case-blind and the game is not, so
    // "Pack/a" in one mod and "pack/a" in another is not listed (the loader's own known limit).
};

// files[i]: the files of root i. The result is sorted by path.
inline auto FindShared(const std::vector<std::vector<File>>& files) -> std::vector<Shared> {
    std::map<std::string, Shared> all;
    for (uint32_t root = 0; root < files.size(); root++) {
        for (const auto& f : files[root]) {
            auto& s = all[f.path];
            if (s.roots.empty() || s.roots.back() != root) { // a root lists a path once
                s.roots.push_back(root);
                s.bytes += f.size;
            }
        }
    }
    std::vector<Shared> out;
    for (auto& [path, s] : all) {
        if (s.roots.size() > 1) {
            s.path = path;
            out.push_back(std::move(s));
        }
    }
    return out;
}

// what the merged folder was made from, and what became of every shared file. It is out of
// date as soon as the roots differ.
struct Entry {
    std::string path;
    std::vector<uint32_t> roots; // indexes into Manifest::roots, first wins
    bool merged{};               // the game gets every mod's changes; else the first root's file
};

struct Manifest {
    std::vector<std::string> roots;
    std::vector<Entry> files;
    uint32_t game{}; // version of the game the files were merged against (its update changes them)

    auto Merged() const -> size_t {
        return static_cast<size_t>(std::count_if(files.begin(), files.end(), [](auto& f) { return f.merged; }));
    }
};

inline auto WriteManifest(const Manifest& m) -> std::string {
    std::string out = "kefir-hub merged 1\ngame=" + std::to_string(m.game) + "\n";
    for (const auto& root : m.roots) {
        out += "root=" + root + "\n";
    }
    for (const auto& f : m.files) {
        out += f.merged ? "file=M|" : "file=F|";
        for (size_t i = 0; i < f.roots.size(); i++) {
            out += (i ? "," : "") + std::to_string(f.roots[i]);
        }
        out += "|" + f.path + "\n";
    }
    return out;
}

// nullopt: not a manifest of Kefir Hub, or a damaged one.
inline auto ParseManifest(std::string_view text) -> std::optional<Manifest> {
    Manifest out;
    bool first = true;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (first) {
            if (line != "kefir-hub merged 1") {
                return std::nullopt;
            }
            first = false;
        } else if (line.starts_with("root=")) {
            out.roots.emplace_back(line.substr(5));
        } else if (line.starts_with("game=")) {
            uint64_t game = 0;
            for (const char c : line.substr(5)) {
                if (c < '0' || c > '9' || (game = game * 10 + (c - '0')) > UINT32_MAX) {
                    return std::nullopt;
                }
            }
            out.game = static_cast<uint32_t>(game);
        } else if (line.starts_with("file=")) {
            line.remove_prefix(5);
            const auto bar = line.find('|', 2);
            if (line.size() < 4 || line[1] != '|' || bar == std::string_view::npos) {
                return std::nullopt;
            }
            Entry e{std::string{line.substr(bar + 1)}, {}, line[0] == 'M'};
            uint32_t n = 0;
            bool digit = false;
            for (const char c : line.substr(2, bar - 1)) { // "0,2|": every index ends in ',' or '|'
                if (c >= '0' && c <= '9' && n < 1000) {
                    n = n * 10 + (c - '0');
                    digit = true;
                } else if ((c == ',' || c == '|') && digit) {
                    e.roots.push_back(n);
                    n = 0;
                    digit = false;
                } else {
                    return std::nullopt;
                }
            }
            out.files.push_back(std::move(e));
        }
    }
    for (const auto& f : out.files) {
        if (f.roots.empty() || std::any_of(f.roots.begin(), f.roots.end(), [&](uint32_t r) { return r >= out.roots.size(); })) {
            return std::nullopt;
        }
    }
    return first ? std::nullopt : std::optional{out};
}

// ponytail: a mod whose files were changed by hand while it stayed on is not seen; any switch,
// rename, delete or install in Kefir Hub empties the folder. Add file sizes here if that bites.
inline auto IsStale(const Manifest& m, const std::vector<std::string>& roots, uint32_t game) -> bool {
    return m.game != game || m.roots.size() != roots.size() ||
        !std::equal(roots.begin(), roots.end(), m.roots.begin(), [](auto& a, auto& b) { return Same(a, b); });
}

} // namespace sphaira::mods::merge
