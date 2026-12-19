#pragma once

// ROM downloads, the pure part: which emulator the games are for (it decides the folder), which
// downloaded files are archives the Hub unpacks, and which files of an archive are the game.
// No libnx here, so tests/test_rom_unpack.cpp runs it on the host.

#include <algorithm>
#include <atomic>
#include <cctype>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::rom {

enum class Target { RetroArch, Tico };

// the folders /tico/roms/ has (Tico makes them for its own systems); another system goes to /roms/
inline bool TicoHas(std::string_view console) {
    static constexpr std::string_view FOLDERS[] = {
        "ps2", "psx", "nes", "snes", "n64", "gb", "gbc", "gba", "3ds", "nds", "gc", "wii", "genesis", "master-system",
        "game-gear", "sega-cd", "saturn", "dc", "atomiswave", "naomi", "psp",
    };
    return std::ranges::find(FOLDERS, console) != std::end(FOLDERS);
}

inline std::atomic<int>& TargetValue() {
    static std::atomic<int> value{static_cast<int>(Target::RetroArch)};
    return value;
}
inline Target CurrentTarget() { return static_cast<Target>(TargetValue().load()); }
inline void SetCurrentTarget(Target t) { TargetValue() = static_cast<int>(t); }

// "/tico/roms/ps2/" or "/roms/ps2/", with the slash at the end
inline std::string RomsDir(Target target, std::string_view console) {
    return std::string{target == Target::Tico && TicoHas(console) ? "/tico/roms/" : "/roms/"} + std::string{console} + "/";
}
inline std::string RomsDir(std::string_view console) { return RomsDir(CurrentTarget(), console); }
// the same without the slash at the end ("/tico/roms/ps2")
inline std::string RomsFolder(std::string_view console) {
    auto dir = RomsDir(console);
    dir.pop_back();
    return dir;
}

// the saved choice: one word in /config/kefir/roms_target.txt; false = nothing chosen yet
inline bool ParseTarget(std::string_view text, Target& out) {
    const auto start = text.find_first_not_of(" \t\r\n");
    if (start == std::string_view::npos) return false;
    text.remove_prefix(start);
    if (text.rfind("tico", 0) == 0) { out = Target::Tico; return true; }
    if (text.rfind("retroarch", 0) == 0) { out = Target::RetroArch; return true; }
    return false;
}
inline const char* TargetWord(Target t) { return t == Target::Tico ? "tico" : "retroarch"; }

inline std::string AsLower(std::string_view s) {
    std::string out{s};
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

inline std::string Extension(std::string_view name) {
    const auto slash = name.find_last_of("/\\");
    if (slash != std::string_view::npos) name.remove_prefix(slash + 1);
    const auto dot = name.rfind('.');
    return dot == std::string_view::npos ? std::string{} : AsLower(name.substr(dot));
}

inline std::string BaseName(std::string_view name) {
    const auto slash = name.find_last_of("/\\");
    return std::string{slash == std::string_view::npos ? name : name.substr(slash + 1)};
}

inline std::string WithoutExtension(std::string_view name) {
    const auto base = BaseName(name);
    const auto dot = base.rfind('.');
    return dot == std::string::npos || !dot ? base : base.substr(0, dot);
}

// "Game.tar.gz" -> "Game": the whole archive suffix goes, not only the last extension
inline std::string ArchiveStem(std::string_view name) {
    auto base = BaseName(name);
    const auto lower = AsLower(base);
    for (const char* ext : {".tar.gz", ".tar.xz", ".tar.bz2"}) {
        const std::string_view e{ext};
        if (lower.size() > e.size() && lower.compare(lower.size() - e.size(), e.size(), e) == 0) {
            return base.substr(0, base.size() - e.size());
        }
    }
    return WithoutExtension(base);
}

// an archive the Hub unpacks after the download. A zip stays as it is: Tico reads zipped games itself.
inline bool IsUnpackable(std::string_view name) {
    const auto lower = AsLower(name);
    // one volume of a set ("Game.part2.rar"): the set is unpacked by the user, a lone volume cannot be
    if (const auto part = lower.rfind(".part"); part != std::string::npos && lower.size() > 9 && lower.compare(lower.size() - 4, 4, ".rar") == 0) {
        const auto digits = lower.substr(part + 5, lower.size() - 4 - (part + 5));
        if (!digits.empty() && std::all_of(digits.begin(), digits.end(), [](unsigned char c) { return std::isdigit(c); })) return false;
    }
    for (const char* ext : {".rar", ".7z", ".tar", ".tar.gz", ".tgz", ".tar.xz", ".txz", ".tar.bz2", ".tbz2"}) {
        const std::string_view e{ext};
        if (lower.size() > e.size() && lower.compare(lower.size() - e.size(), e.size(), e) == 0) return true;
    }
    return false;
}

// the game files an unpacked archive leaves ("Game.rar" -> "Game.iso"): a download is skipped when one is there
inline constexpr std::string_view GAME_EXTENSIONS[] = {
    ".iso", ".chd", ".bin", ".cue", ".cso", ".gcz", ".rvz", ".wbfs", ".nds", ".3ds", ".cia", ".gba", ".gbc", ".gb", ".sfc",
    ".smc", ".nes", ".z64", ".n64", ".v64", ".gen", ".md", ".smd", ".pce", ".cdi", ".gdi", ".elf", ".pbp",
};

// what a release carries besides the game: text, pictures, checksums
inline bool IsJunk(std::string_view entry) {
    static constexpr std::string_view JUNK[] = {
        ".nfo", ".txt", ".diz", ".jpg", ".jpeg", ".png", ".gif", ".bmp", ".url", ".sfv", ".md5", ".sha1", ".htm", ".html",
        ".pdf", ".mds", ".db", ".ini", ".lnk", ".xml", ".json",
    };
    const auto ext = Extension(entry);
    return std::ranges::find(JUNK, std::string_view{ext}) != std::end(JUNK);
}

struct Placed {
    std::string entry; // the path inside the archive
    std::string out;   // the file name in the games folder
};

// Which entries of an archive go to the games folder. One game file is named like the archive
// ("Shadow Hearts.rar" -> "Shadow Hearts.iso"): the name of a scene release is no title. Several files
// (a .bin with its .cue) keep their names, flat.
inline std::vector<Placed> PlanUnpack(const std::vector<std::string>& entries, std::string_view archive_name) {
    std::vector<std::string> kept;
    for (const auto& e : entries) {
        if (!e.empty() && e.back() != '/' && e.back() != '\\' && !IsJunk(e)) kept.push_back(e);
    }
    std::vector<Placed> out;
    // a scene release packed twice (a .rar of .rar parts): the Hub leaves it for the user
    for (const auto& e : kept) {
        const auto ext = Extension(e);
        if (IsUnpackable(e) || (ext.size() == 4 && ext[1] == 'r' && std::isdigit(static_cast<unsigned char>(ext[2])) && std::isdigit(static_cast<unsigned char>(ext[3])))) {
            return out;
        }
    }
    if (kept.size() == 1) {
        out.push_back({kept[0], ArchiveStem(archive_name) + Extension(kept[0])});
        return out;
    }
    // two files of one name (a CD1/game.bin and a CD2/game.bin) cannot share a folder: left for the user
    std::set<std::string> seen;
    for (const auto& e : kept) {
        auto name = BaseName(e);
        if (!seen.insert(AsLower(name)).second) return {};
        out.push_back({e, std::move(name)});
    }
    return out;
}

} // namespace sphaira::rom
