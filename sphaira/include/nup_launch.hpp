#pragma once

// Switch 2 NUP games run by NX2 BreRun (github.com/byizmysh/nx2-brerun). Kefir Hub only finds the
// games and starts BreRun with the path; BreRun reads the NUP and its split parts itself.
// libnx-free so it has a host test (tests/test_nup_launch.cpp).

#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>

namespace sphaira::nup_launch {

// the folders BreRun scans (README "Add games"), plus the Hub's own NUP dumps
inline constexpr const char* SCAN_ROOTS[]{
    "/Games", "/nx2-relink", "/iz2s/modules/nx2-brerun", "/nx2-flow/games", "/nx2-brerun/games",
    "/nx2", "/switch/nx2-brerun", "/switch/nx2-relink", "/dumps",
};

// where BreRun can already be. Its saves live beside the NRO that runs, so an installed copy wins.
inline constexpr const char* BRERUN_PATHS[]{
    "/switch/nx2-brerun/nx2-brerun.nro", "/iz2s/modules/nx2-brerun/nx2-brerun.nro",
};
inline constexpr const char* BRERUN_RELEASE_API = "https://api.github.com/repos/byizmysh/nx2-brerun/releases/latest";

// a whole NUP and the first part of a split one start with this; the later parts do not.
inline bool IsNupHeader(std::span<const uint8_t> head) {
    return head.size() >= 4 && !std::memcmp(head.data(), "NUP\1", 4);
}

// BreRun keeps saves and logs in nup-<tid>/ and nsz-<tid>/ folders: never games, can be big.
inline bool SkipFolder(std::string_view name) {
    return name.empty() || name[0] == '.' || name.starts_with("nup-") || name.starts_with("nsz-");
}

namespace detail {
inline char Lower(char c) { return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c; }
inline bool AllDigits(std::string_view s) {
    if (s.empty()) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    return true;
}
// a part or format suffix of a split dump: nup, 001, part1, nu0, aa, aaa. One digit is not a part
// number here, so "Game v1.0.nup" keeps its ".0".
inline bool PartSuffix(std::string_view ext) {
    std::string e;
    for (char c : ext) e += Lower(c);
    if (e == "nup" || (e.size() >= 2 && AllDigits(e))) return true;
    if (e.starts_with("part") && AllDigits(std::string_view{e}.substr(4))) return true;
    if (e.size() == 3 && e.starts_with("nu") && AllDigits(std::string_view{e}.substr(2))) return true;
    return (e == "aa" || e == "aaa");
}
} // namespace detail

// "/Games/Zelda.nup.001" -> "Zelda"; "/Games/Zelda/00" -> "Zelda" (a bare part takes its folder's name)
inline std::string DisplayName(std::string_view path) {
    const auto slash = path.find_last_of('/');
    const auto parent = slash == std::string_view::npos ? std::string_view{} : path.substr(0, slash);
    std::string_view name = slash == std::string_view::npos ? path : path.substr(slash + 1);
    for (auto dot = name.find_last_of('.'); dot != std::string_view::npos && dot > 0 &&
         detail::PartSuffix(name.substr(dot + 1)); dot = name.find_last_of('.')) {
        name = name.substr(0, dot);
    }
    if (name.empty() || detail::AllDigits(name)) {
        const auto up = parent.find_last_of('/');
        const auto folder = up == std::string_view::npos ? parent : parent.substr(up + 1);
        if (!folder.empty()) return std::string{folder};
    }
    return std::string{name};
}

// BreRun's launch argument: "--nup=" and the "sdmc:/..." path as lowercase hex (boot.c iz_decode_path)
inline std::string LaunchArg(std::string_view sd_path) {
    static constexpr char HEX[] = "0123456789abcdef";
    std::string path{sd_path.starts_with("sdmc:") ? "" : "sdmc:"};
    path += sd_path;
    std::string out{"--nup="};
    for (unsigned char c : path) {
        out += HEX[c >> 4];
        out += HEX[c & 15];
    }
    return out;
}

} // namespace sphaira::nup_launch
