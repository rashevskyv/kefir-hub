#pragma once

// Switch 2 NUP games run by NX2 BreRun (github.com/byizmysh/nx2-brerun). Kefir Hub only finds the
// games and starts BreRun with the path; BreRun reads the NUP and its split parts itself.
// libnx-free so it has a host test (tests/test_nup_launch.cpp).

#include "path_util.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sphaira::nup_launch {

// the folders BreRun scans (README "Add games"), plus the Hub's own NUP dumps
inline constexpr const char* SCAN_ROOTS[]{
    "/Games", "/nx2-relink", "/iz2s/modules/nx2-brerun", "/nx2-flow/games", "/nx2-brerun/games",
    "/nx2", "/switch/nx2-brerun", "/switch/nx2-relink", "/dumps",
};

// the folder is one of those above, or is inside one
inline bool AlwaysSearched(std::string_view dir) {
    return std::ranges::any_of(SCAN_ROOTS, [dir](const char* root) { return path::IsSubpathOf(dir, root); });
}

// adds a games folder of the user to the list, or takes it off. False: nothing changed (the card ignores
// case, so does the list; the card's root is no games folder)
inline bool SetFolder(std::vector<std::string>& list, std::string_view folder, bool add) {
    const auto dir = path::SdFolderFromConfigValue(folder);
    if (!dir) return false;
    const auto at = std::ranges::find_if(list, [&dir](const std::string& f) { return path::EqualsIC(f, *dir); });
    if (add != (at == list.end())) return false;
    if (add) {
        list.push_back(*dir);
    } else {
        list.erase(at);
    }
    return true;
}

// `to` takes the place of `from` in the list. False, and nothing changes: `to` cannot be added
inline bool ReplaceFolder(std::vector<std::string>& list, std::string_view from, std::string_view to) {
    const auto at = static_cast<std::size_t>(
        std::ranges::find_if(list, [from](const std::string& f) { return path::EqualsIC(f, from); }) - list.begin());
    if (at == list.size() || !SetFolder(list, to, true)) return false;
    list[at] = std::move(list.back());
    list.pop_back();
    return true;
}

// where BreRun can already be. Its saves live beside the NRO that runs, so an installed copy wins.
inline constexpr const char* BRERUN_PATHS[]{
    "/switch/nx2-brerun/nx2-brerun.nro", "/iz2s/modules/nx2-brerun/nx2-brerun.nro",
};
inline constexpr const char* BRERUN_RELEASE_API = "https://api.github.com/repos/byizmysh/nx2-brerun/releases/latest";

// Every launcher keeps one folder per game, with the same layout (nx2-flow's loader, game.c):
// mods/ (the default mod set), modsets/<name>/ (the other sets), save/ and saves/<slot>/, log.txt.
// BreRun: "<its folder>/nup-<id>"; N Launcher: "/switch/n-launcher/<id>"; NX2 Flow: "/nx2-flow/<id>".
// `tid` is the 16 hex digits, upper case. Both cases of the id are listed (the launchers differ), so
// the same folder can come twice: the SD is case-insensitive, compare paths with FolderKey.
struct GameHome {
    const char* launcher;
    std::string dir;
};

inline std::vector<GameHome> GameHomes(std::string_view tid) {
    std::string lower{tid};
    for (auto& c : lower) c = (c >= 'A' && c <= 'F') ? char(c - 'A' + 'a') : c;
    std::vector<GameHome> out;
    for (const auto& id : {std::string{tid}, lower}) {
        for (const auto* base : BRERUN_PATHS) {
            std::string dir{base};
            dir.resize(dir.find_last_of('/'));
            out.push_back({"BreRun", dir + "/nup-" + id});
        }
        out.push_back({"N Launcher", "/switch/n-launcher/" + id});
        out.push_back({"NX2 Flow", "/nx2-flow/" + id});
        if (id == lower) break;
    }
    return out;
}

// a path as the case-insensitive SD sees it
inline std::string FolderKey(std::string_view path) {
    std::string out{path};
    for (auto& c : out) c = (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
    return out;
}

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
    // "Splatoon Raiders [0400380020056000][v65536]": the id and version tags are shown on their own
    while (name.ends_with(']') && name.find_last_of('[') != std::string_view::npos && name.find_last_of('[') > 0) {
        name = name.substr(0, name.find_last_of('['));
        while (name.ends_with(' ')) name.remove_suffix(1);
    }
    if (name.empty() || detail::AllDigits(name)) {
        const auto up = parent.find_last_of('/');
        const auto folder = up == std::string_view::npos ? parent : parent.substr(up + 1);
        if (!folder.empty()) return std::string{folder};
    }
    return std::string{name};
}

// `other` can be a later part of the split dump that starts at `first`: same folder, same name once part
// suffixes and tags are gone. The caller still keeps files that are NUPs of their own (an update beside its base).
inline bool SameDump(std::string_view first, std::string_view other) {
    const auto a = first.find_last_of('/'), b = other.find_last_of('/');
    return first != other && first.substr(0, a) == other.substr(0, b) && DisplayName(first) == DisplayName(other);
}

// A Switch 1 dump that NX2 BreRun runs (README "Switch 1 NSZ, NSP, and XCI"): .nsp, .nsz or .xci, whole or
// split by 7-Zip into "<name>.001", ".002", ... An update beside it ("Game.nsp.update.nsp") and the later
// parts are not games of their own. BreRun takes no path for these: the Hub opens its Switch 1 menu.
enum class Switch1 { No, Game, Other };

inline bool Switch1IsXci(std::string_view path) {
    auto name = FolderKey(path.substr(path.find_last_of('/') + 1));
    if (name.ends_with(".001")) name.resize(name.size() - 4);
    return name.ends_with(".xci");
}

// lower case, without the number of a split part: "Zelda.NSP.001" -> "zelda.nsp"
inline std::string Switch1Whole(std::string_view path) {
    auto out = FolderKey(path);
    if (out.size() > 4 && out[out.size() - 4] == '.' && detail::AllDigits(std::string_view{out}.substr(out.size() - 3))) {
        out.resize(out.size() - 4);
    }
    return out;
}

// a file that carries the icon of its game: a dump of any kind or a NUP, whole or the first part of a split one
inline bool HasGameIcon(std::string_view path) {
    auto name = FolderKey(path.substr(path.find_last_of('/') + 1));
    if (name.ends_with(".001")) name.resize(name.size() - 4);
    return name.ends_with(".nsp") || name.ends_with(".nsz") || name.ends_with(".xci") || name.ends_with(".xcz") || name.ends_with(".nup");
}

inline Switch1 Switch1Dump(std::string_view name) {
    std::string n;
    for (char c : name) n += detail::Lower(c);
    std::string_view v{n};
    bool later_part = false;
    if (v.size() > 4 && v[v.size() - 4] == '.' && detail::AllDigits(v.substr(v.size() - 3))) {
        later_part = v.substr(v.size() - 3) != "001";
        v.remove_suffix(4);
    }
    if (!v.ends_with(".nsp") && !v.ends_with(".nsz") && !v.ends_with(".xci")) {
        return Switch1::No;
    }
    // a dumper's "[DLC]" file is a part of its game, not a game of its own
    const bool part = v.find(".update.") != std::string_view::npos || v.find("[dlc]") != std::string_view::npos;
    return later_part || part ? Switch1::Other : Switch1::Game;
}

// the base, an update or a DLC of the game `app`, by the id in a file name (DLC ids are app + 0x1000 + n)
inline bool Switch1SameFamily(uint64_t app, uint64_t id) {
    const auto base = id & ~uint64_t{0xFFF};
    return base == app || base == app + 0x1000;
}

// "/Games/Switch1/Zelda [0100...][v0].nsz.001" -> "Zelda"
inline std::string Switch1Name(std::string_view path) {
    std::string p{path};
    if (p.size() > 4 && p[p.size() - 4] == '.' && detail::AllDigits(std::string_view{p}.substr(p.size() - 3))) {
        p.resize(p.size() - 4);
    }
    p.resize(p.size() - 4); // .nsp / .nsz / .xci
    return DisplayName(p);
}

// `path` is inside `folder`, as the case-insensitive SD sees it
inline bool IsUnder(std::string_view path, std::string_view folder) {
    while (folder.ends_with('/')) folder.remove_suffix(1);
    return path.size() > folder.size() && path[folder.size()] == '/' && FolderKey(path.substr(0, folder.size())) == FolderKey(folder);
}

// BreRun itself sees the file: it scans these roots with their subfolders (README "Add games").
// NX2 Flow's folder and the Hub's dumps are in SCAN_ROOTS for the Hub only.
inline bool BreRunSees(std::string_view path) {
    for (const std::string_view root : SCAN_ROOTS) {
        if (root != "/nx2-flow/games" && root != "/dumps" && IsUnder(path, root)) return true;
    }
    return false;
}

// the name says it is an update: "Game.nsp.update.nsp", "[UPD]" or a title id that ends in 800
inline bool Switch1IsUpdate(std::string_view name) {
    const auto n = FolderKey(name);
    if (n.find(".update.") != std::string::npos || n.find("[upd]") != std::string::npos) return true;
    for (auto at = n.find('['); at != std::string::npos; at = n.find('[', at + 1)) {
        if (n.size() > at + 17 && n[at + 17] == ']' && !n.compare(at + 14, 3, "800") &&
            n.find_first_not_of("0123456789abcdef", at + 1) == at + 17) return true;
    }
    return false;
}

// the files of one game in a folder listing: the picked file, its split parts and "<it>.update.nsp"
inline std::vector<std::string> Switch1Set(std::span<const std::string> listing, std::string_view picked) {
    const auto whole = Switch1Whole(picked);
    std::vector<std::string> out;
    for (const auto& name : listing) {
        const auto w = Switch1Whole(name);
        if (w == whole || w.starts_with(whole + ".update.")) out.push_back(name);
    }
    return out;
}

// where one file of a game goes in a launcher's folder: "<folder>/<game>/<file>"
inline std::string SendPath(std::string_view folder, std::string_view name) {
    const auto stem = name.substr(0, FolderKey(name).find(".update."));
    std::string out{folder};
    while (out.ends_with('/')) out.pop_back();
    auto game = Switch1Dump(stem) != Switch1::No ? Switch1Name(stem) : DisplayName(stem);
    while (game.ends_with(' ') || game.ends_with('.')) game.pop_back(); // FAT takes no such folder name
    out += "/" + game + "/";
    out += name;
    return out;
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

// N Launcher (github.com/davidkalil10/n-launcher). It decompresses a NUP's code into its own cache first,
// then hands off to its game loader; the Hub can open N Launcher, or hand off to that loader directly once
// N Launcher has installed it (gui_switch.cpp install_runtime).
inline constexpr const char* NLAUNCHER_PATHS[]{
    "/switch/n-launcher.nro", "/switch/n-launcher/n-launcher.nro",
};
inline constexpr const char* NLAUNCHER_LOADER = "/switch/n-launcher/.runtime/n-launcher-game.nro";
inline constexpr const char* NLAUNCHER_CFG = "/switch/n-launcher/menu.cfg";

// the loader's arguments after argv[0], as N Launcher builds them (profile.cpp launch_arguments): the
// quoted NUP and menu=<the NRO to return to>. Empty when a path cannot be quoted.
inline std::string NLauncherArgs(std::string_view nup, std::string_view menu) {
    std::string out;
    for (auto [prefix, s] : {std::pair{"", nup}, std::pair{"menu=", menu}}) {
        if (s.empty() || s.find_first_of("\"\r\n") != std::string_view::npos) return {};
        out += out.empty() ? "\"" : " \"";
        out += prefix;
        out += s.starts_with("sdmc:") ? "" : "sdmc:";
        out += s;
        out += '"';
    }
    return out;
}

// the value of a "key=value" line of a launcher's .cfg; `key` has the "=". Empty when it is not there.
inline std::string CfgValue(std::string_view cfg, std::string_view key) {
    while (!cfg.empty()) {
        const auto end = cfg.find('\n');
        auto line = cfg.substr(0, end);
        while (line.ends_with('\r')) line.remove_suffix(1);
        if (line.starts_with(key) && line.size() > key.size()) return std::string{line.substr(key.size())};
        if (end == std::string_view::npos) break;
        cfg.remove_prefix(end + 1);
    }
    return {};
}

// "games=/nx2-flow/games" from N Launcher's menu.cfg: its NUP folder, scanned too
inline std::string NLauncherGamesFolder(std::string_view cfg) {
    return CfgValue(cfg, "games=");
}

// the folder a "games=" line of a launcher's menu.cfg names, else `fallback`
inline std::string CfgFolder(std::string_view cfg, std::string_view fallback) {
    auto dir = CfgValue(cfg, "games=");
    if (dir.starts_with("sdmc:")) dir.erase(0, 5);
    return dir.starts_with('/') ? dir : std::string{fallback};
}

// where a Switch 1 game from another console goes: a folder that a launcher on this card scans.
inline std::string GamesFolder(bool brerun, bool flow, std::string_view flow_cfg, std::string_view nlauncher_cfg) {
    if (brerun) return "/Games";
    return flow ? CfgFolder(flow_cfg, "/nx2-flow/games") : CfgFolder(nlauncher_cfg, "/Games");
}

// the application a dumped NSP belongs to ("Name [0100...800][v1][UPD].nsp"): an update is the
// application id + 0x800, a DLC is + 0x1000 + n. 0 for a name without an id.
inline std::uint64_t BaseIdOfNsp(std::string_view name) {
    const auto v = name.rfind("][v");
    if (v == std::string_view::npos || v < 17 || name[v - 17] != '[') return 0;
    std::uint64_t id{};
    for (const char c : name.substr(v - 16, 16)) {
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (d < 0) return 0;
        id = id << 4 | static_cast<std::uint64_t>(d);
    }
    id &= ~std::uint64_t{0xFFF};
    return name.find("[DLC", v) != std::string_view::npos ? id - 0x1000 : id;
}

// the path for each file of a received game ("Name [id][v0][BASE].nsp", "...[UPD].nsp", "...[DLC].nsp"):
// one folder per game, the update as "<base file>.update.nsp" (BreRun wants that name, the Hub hides it).
// base_hint: the game's base file, when only an update or DLC of it comes.
inline std::vector<std::string> ReceivedPaths(std::string_view folder, std::span<const std::string> names, std::string_view base_hint = {}) {
    std::vector<std::string> out;
    if (names.empty()) return out;
    std::string base{base_hint};
    for (const auto& n : names) {
        if (n.find("[BASE]") != std::string::npos) { base = n; break; }
    }
    const auto& first = base.empty() ? names[0] : base;
    std::string dir{folder};
    while (dir.ends_with('/')) dir.pop_back();
    dir += "/" + (first.size() > 4 ? Switch1Name(first) : first) + "/";
    for (const auto& n : names) {
        const bool update = !base.empty() && n.find("[UPD]") != std::string::npos;
        out.push_back(dir + (update ? base + ".update.nsp" : n));
    }
    return out;
}

// NX2 Flow (github.com/Olmectron/nx2-flow, docs/layout.md "Starting a game"): its menu hands a game to its
// loader, and so does the Hub. The loader reads the game's options (language, mods) from /nx2-flow/<id>/game.cfg.
inline constexpr const char* FLOW_MENU = "/switch/nx2-flow/nx2-flow.nro";
inline constexpr const char* FLOW_LOADER = "/switch/nx2-flow/nx2-game.nro";
// where the Hub takes NX2 Flow from when the card has none: the latest stable release
inline constexpr const char* FLOW_RELEASE_API = "https://api.github.com/repos/Olmectron/nx2-flow/releases/latest";
// what the loader needs for a Switch 1 game: the console's keys, and three modules of the console,
// taken once from the process of a Switch 1 title (nx2_compat.hpp)
inline constexpr const char* FLOW_KEYS = "/switch/prod.keys";
inline constexpr const char* FLOW_MODULES[]{
    "/nx2-flow/compat/compat0.nso.zst",
    "/nx2-flow/compat/compat1.nso.zst",
    "/nx2-flow/compat/compat2.nso.zst",
};

// it reads .nup, .nsp and .xci, whole or in parts, but no .nsz
inline bool FlowReads(std::string_view path) {
    return FolderKey(path.substr(path.find_last_of('/') + 1)).find(".nsz") == std::string::npos;
}

// the unpacked copy NX2 BreRun leaves beside a dump ("<file>.nxbrerun", no part number): a folder with
// exefs/ and romfs.bin that the loader runs, the only way for an NSZ
inline std::string Switch1Unpacked(std::string_view path) {
    if (path.size() > 4 && path[path.size() - 4] == '.' && detail::AllDigits(path.substr(path.size() - 3))) {
        path.remove_suffix(4);
    }
    return std::string{path} + ".nxbrerun";
}

// the loader's arguments after argv[0]: as N Launcher's, and room=<MB> when the game's game.cfg has it (the
// loader needs it before it can read a file). A value outside NX2 Flow's own limits is left out, as its menu does.
// `menu`: what runs when the game is closed — the Hub itself.
inline std::string FlowArgs(std::string_view game, std::string_view menu, std::string_view game_cfg) {
    auto out = NLauncherArgs(game, menu);
    const auto room = CfgValue(game_cfg, "room=");
    if (!out.empty() && room.size() <= 4 && detail::AllDigits(room)) {
        int mb = 0;
        for (char c : room) mb = mb * 10 + (c - '0');
        if (mb >= 128 && mb <= 2048) out += " \"room=" + std::to_string(mb) + "\"";
    }
    return out;
}

} // namespace sphaira::nup_launch
