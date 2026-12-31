#pragma once

// The Emulators screen, the pure part: which files of a console folder make one game, and how a system looks there
// (short name, maker, colour, icon). No libnx here: tests/test_rom_games.cpp runs it on the host.

#include "rom_library.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::rom {

// ---- files -> games ----

struct DiskFile {
    std::string name;
    bool dir{};
    std::uint64_t size{};
};

struct Game {
    std::string name;  // the file that starts it (the .cue of a disc, the .m3u of a set of discs), or a folder
    bool dir{};
    std::uint64_t bytes{};
    std::vector<std::string> files; // every file of the game, `name` among them: what a delete removes
};

namespace detail {

// what an emulator writes beside a game: saves, states, patches. Never a game, and a delete of the game leaves it.
inline bool IsSaveFile(std::string_view name) {
    static constexpr std::string_view EXT[] = {
        ".srm", ".sav", ".rtc", ".eep", ".sra", ".fla", ".mpk", ".dsv", ".mcr", ".mcd", ".bak", ".ips", ".bps", ".ups", ".xdelta", ".cht", ".oops",
    };
    const auto lower = AsLower(name);
    if (std::ranges::find(EXT, std::string_view{Extension(lower)}) != std::end(EXT)) return true;
    const auto at = lower.rfind(".state"); // Game.state, Game.state1, Game.state.auto
    if (at == std::string::npos) return false;
    const auto end = at + 6;
    return end == lower.size() || lower[end] == '.' || std::isdigit(static_cast<unsigned char>(lower[end]));
}

// the list of a disc or of a set of discs; the lower the number, the more it is the file to start. 0: not a list
inline int SheetRank(std::string_view ext) {
    return ext == ".m3u" ? 1 : ext == ".cue" ? 2 : ext == ".gdi" ? 3 : ext == ".ccd" ? 4 : 0;
}

inline bool IsAudioTrack(std::string_view ext) {
    return ext == ".wav" || ext == ".mp3" || ext == ".ogg" || ext == ".flac" || ext == ".ape";
}

// what a sheet can own. A .bin or an .iso without a sheet is a game of its own.
inline bool IsTrack(std::string_view ext) {
    return ext == ".bin" || ext == ".img" || ext == ".iso" || ext == ".raw" || ext == ".sub" || ext == ".sbi" || IsAudioTrack(ext);
}

inline std::string Trimmed(std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    while (!s.empty() && s.front() == ' ') s.erase(s.begin());
    return s;
}

// "game (track 02)" -> "game", "game (disc 1) (rev 1)" -> "game (rev 1)": the text without its (word N...) group
inline std::string WithoutGroup(std::string stem, std::initializer_list<std::string_view> words) {
    for (const auto word : words) {
        const auto at = stem.find("(" + std::string{word} + " ");
        if (at == std::string::npos || at + word.size() + 2 >= stem.size() || !std::isalnum(static_cast<unsigned char>(stem[at + word.size() + 2]))) continue;
        const auto end = stem.find(')', at);
        if (end == std::string::npos) continue;
        auto head = Trimmed(stem.substr(0, at));
        const auto tail = Trimmed(stem.substr(end + 1));
        if (!head.empty() && !tail.empty()) head += ' ';
        return head + tail;
    }
    return stem;
}

inline std::string DiscBase(const std::string& stem) { return WithoutGroup(stem, {"disc", "disk", "cd"}); }
inline std::string TrackBase(const std::string& stem) { return WithoutGroup(stem, {"track"}); }

// "track03" of a Dreamcast .gdi: the name says nothing about the game
inline bool IsBareTrack(std::string_view stem) {
    return stem.size() > 5 && stem.substr(0, 5) == "track" && std::all_of(stem.begin() + 5, stem.end(), [](unsigned char c) { return std::isdigit(c); });
}

} // namespace detail

// By the names alone: a sheet is not opened. Folders stay as they are, one entry each. Sorted by name, any case.
inline std::vector<Game> GroupGames(const std::vector<DiskFile>& entries) {
    struct Part {
        const DiskFile* file;
        std::string ext, stem; // lower case
        size_t owner;          // index of the part this one belongs to, itself for a game
    };
    std::vector<Game> out;
    std::vector<Part> parts;
    for (const auto& e : entries) {
        if (e.name.empty() || e.name.front() == '.') continue;
        if (e.dir) {
            out.push_back({e.name, true, 0, {e.name}});
            continue;
        }
        const auto lower = AsLower(e.name);
        // a PICO-8 cartridge is a picture
        if (detail::IsSaveFile(lower) || (IsJunk(lower) && !lower.ends_with(".p8.png"))) continue;
        parts.push_back({&e, Extension(lower), WithoutExtension(lower), parts.size()});
    }

    // the best sheet of each name; the tracks go to it
    std::map<std::string, size_t> discs, sets;
    size_t gdi = parts.size(), gdis = 0;
    for (size_t i = 0; i < parts.size(); i++) {
        const auto rank = detail::SheetRank(parts[i].ext);
        if (!rank) continue;
        auto& names = rank == 1 ? sets : discs;
        const auto [it, added] = names.emplace(parts[i].stem, i);
        if (!added && rank < detail::SheetRank(parts[it->second].ext)) it->second = i;
        if (parts[i].ext == ".gdi") {
            gdi = i;
            gdis++;
        }
    }
    for (size_t i = 0; i < parts.size(); i++) {
        auto& p = parts[i];
        if (const auto rank = detail::SheetRank(p.ext); rank > 1) {
            p.owner = discs.at(p.stem);
        } else if (detail::IsTrack(p.ext)) {
            auto it = discs.find(p.stem);
            if (it == discs.end()) it = discs.find(detail::TrackBase(p.stem));
            if (it != discs.end()) p.owner = it->second;
            else if (gdis == 1 && detail::IsBareTrack(p.stem)) p.owner = gdi;
        } else if (p.ext == ".cia") {
            // "game.cxi" is what the Hub took out of "game.cia": one game, and a delete removes both
            const auto it = std::ranges::find_if(parts, [&p](const Part& o) { return o.ext == ".cxi" && o.stem == p.stem; });
            if (it != parts.end()) p.owner = it->owner;
        }
    }
    // the discs of a set: "Game.m3u" owns "Game (Disc 1).chd" and "Game.cue"
    for (size_t i = 0; i < parts.size(); i++) {
        auto& p = parts[i];
        if (p.owner != i || p.ext == ".m3u") continue;
        auto it = sets.find(p.stem);
        if (it == sets.end()) it = sets.find(detail::DiscBase(p.stem));
        if (it != sets.end()) p.owner = it->second;
    }

    std::map<size_t, Game> games;
    for (size_t i = 0; i < parts.size(); i++) {
        auto root = i;
        while (parts[root].owner != root) root = parts[root].owner;
        const auto& ext = parts[root].ext;
        if (root == i && (detail::IsAudioTrack(ext) || ext == ".sub" || ext == ".sbi")) continue; // music or a leftover
        auto& game = games[root];
        game.name = parts[root].file->name;
        game.bytes += parts[i].file->size;
        game.files.push_back(parts[i].file->name);
    }
    for (auto& [_, game] : games) out.push_back(std::move(game));
    std::sort(out.begin(), out.end(), [](const Game& a, const Game& b) {
        const auto x = AsLower(a.name), y = AsLower(b.name);
        return x != y ? x < y : a.name < b.name;
    });
    return out;
}

// ---- the tile of a system ----

struct SystemName {
    std::string name;  // "NES", "Nintendo 64"
    std::string maker; // "Nintendo"; empty when the system has none
};

// "Nintendo - NES" -> NES by Nintendo, "Nintendo - 64" -> Nintendo 64, "Arcade (MAME)" -> Arcade by MAME
inline SystemName SplitConsoleName(std::string_view full) {
    if (const auto dash = full.find(" - "); dash != std::string_view::npos) {
        const auto maker = full.substr(0, dash), name = full.substr(dash + 3);
        // "64", "DS", "2600" say nothing without the maker
        const bool bare = name.size() <= 2 || std::isdigit(static_cast<unsigned char>(name.front()));
        if (bare && maker.find(' ') == std::string_view::npos) return {std::string{maker} + " " + std::string{name}, std::string{maker}};
        return {std::string{name}, std::string{maker}};
    }
    if (const auto open = full.find(" ("); open != std::string_view::npos && full.back() == ')') {
        return {std::string{full.substr(0, open)}, std::string{full.substr(open + 2, full.size() - open - 3)}};
    }
    return {std::string{full}, {}};
}

enum class PlatformIcon { Nes, Snes, N64, MegaDrive, PlayStation, GameBoy, Gba, Nds, Psp, Arcade, Disc, Computer };

struct PlatformLook {
    PlatformIcon icon;
    std::uint32_t rgb; // the tile; the same in every theme, as a cover is
};

// a system without a shape of its own shares one: a disc, a handheld, a computer. An unknown folder gets the general pad.
inline PlatformLook LookOf(std::string_view folder) {
    struct Row { std::string_view folder; PlatformLook look; };
    using enum PlatformIcon;
    static constexpr Row ROWS[] = {
        {"nes", {Nes, 0xb3262e}}, {"fds", {Nes, 0xa8482c}}, {"snes", {Snes, 0x6a4fa3}}, {"n64", {N64, 0x1f7a4d}},
        {"gb", {GameBoy, 0x7d8a2e}}, {"gbc", {GameBoy, 0x8a3f9e}}, {"gba", {Gba, 0x3d3fa8}}, {"nds", {Nds, 0x5b6b78}},
        {"3ds", {Nds, 0xb23a48}}, {"gc", {Disc, 0x5a4b9c}}, {"wii", {Disc, 0x2f86a6}}, {"wiiu", {Psp, 0x2b6f9f}},
        {"virtual-boy", {Gba, 0xa11f28}}, {"pokemon-mini", {GameBoy, 0xb58a1c}}, {"game-and-watch", {Gba, 0x8a6d3b}},
        {"sg-1000", {Computer, 0x2e6f9e}}, {"master-system", {Nes, 0x9c2f45}}, {"game-gear", {Gba, 0x2a5f8f}},
        {"genesis", {MegaDrive, 0x1c5fb0}}, {"sega-cd", {Disc, 0x1f4f8a}}, {"sega-32x", {MegaDrive, 0x6b3a86}},
        {"saturn", {Disc, 0x3f5a8c}}, {"dc", {Disc, 0xc7641a}}, {"naomi", {Arcade, 0xb8562a}}, {"atomiswave", {Arcade, 0x6f45a0}},
        {"psx", {PlayStation, 0x4a5563}}, {"ps2", {PlayStation, 0x2b3f8c}}, {"psp", {Psp, 0x26788c}}, {"vita", {Psp, 0x1e5fa0}},
        {"pc-engine", {Nes, 0xb5582c}}, {"pc-engine-cd", {Disc, 0x9a4a2e}}, {"supergrafx", {Nes, 0x5c6b3a}}, {"pc-fx", {Disc, 0x4c6a5a}},
        {"neo-geo", {Arcade, 0x9a7a1e}}, {"neo-geo-cd", {Disc, 0x8a6a1c}}, {"neo-geo-pocket", {Gba, 0x4a6a8a}},
        {"neo-geo-pocket-color", {Gba, 0x2f7f6a}}, {"atari-2600", {Computer, 0x8c4a26}}, {"atari-5200", {Computer, 0x6e5140}},
        {"atari-7800", {Computer, 0x7a3a3a}}, {"atari-lynx", {Gba, 0xa06a1e}}, {"atari-jaguar", {MegaDrive, 0x9c2a2a}},
        {"wonderswan", {Gba, 0x5a7a6a}}, {"wonderswan-color", {Gba, 0x3a7a9a}}, {"colecovision", {Computer, 0x3a4a8a}},
        {"intellivision", {Computer, 0x7a5a2a}}, {"odyssey2", {Computer, 0x4a5a6a}}, {"vectrex", {Computer, 0x3f5f5f}},
        {"channel-f", {Computer, 0x8a5a3a}}, {"supervision", {GameBoy, 0x5f7f4f}}, {"3do", {Disc, 0x7a4a7a}}, {"cd-i", {Disc, 0x3a6a7a}},
        {"arcade", {Arcade, 0xa8327e}}, {"fbneo", {Arcade, 0x8a2f5f}}, {"amiga", {Computer, 0xa83a3a}}, {"zx-spectrum", {Computer, 0x8a5a2b}},
        {"chip8", {Computer, 0x4f6f2f}}, {"pico8", {Computer, 0x9a2f5a}}, {"flash", {Computer, 0xa8402a}},
    };
    for (const auto& r : ROWS) {
        if (r.folder == folder) return r.look;
    }
    return {Nes, 0x55606b};
}

} // namespace sphaira::rom
