#pragma once

#include "version_compare.hpp"

#include <cstdlib>
#include <string>
#include <string_view>
#include <strings.h>
#include <vector>

namespace sphaira::ui::menu::appstore {

inline auto IsRetroArchPackageName(std::string_view name, std::string_view title) -> bool {
#ifdef __SWITCH2__
    return false; // the buildbot nightly is a Switch 1 build: a Switch 2 RetroArch comes from its catalog
#endif
    if (name == "RetroNX" || name == "retroarch" || name == "RetroArch") {
        return true;
    }
    if (title.find("Retroarch") != std::string_view::npos ||
        title.find("RetroArch") != std::string_view::npos) {
        return true;
    }
    return false;
}

// a package's "binary" is not always an app: SaltyNX names /SaltySD/saltynx_core32.elf, others "none".
inline auto IsLaunchableBinary(std::string_view binary) -> bool {
    return binary.size() > 4 && strncasecmp(binary.data() + binary.size() - 4, ".nro", 4) == 0;
}

// The shell itself. The store's "binary" is a small helper beside it, whose version never changes:
// compared with the store it always looked older.
constexpr const char* SHELL_NRO = "/config/onyxshell/onyxshell.nro";

// Is the shell on the card our fork (Kefir Shell), not the original Onyx Shell of the store? Both use the same folders.
// The first builds of the fork kept the old name; their version is above the store's.
inline auto IsShellFork(std::string_view name, const std::string& installed, const std::string& store_version) -> bool {
    return name == "Kefir Shell" || version::IsNewer(store_version, installed);
}

constexpr const char* RETROARCH_NIGHTLY_URL ="https://buildbot.libretro.com/nightly/nintendo/switch/libnx/RetroArch.7z";
// the Last-Modified of the nightly the Hub installed; the Updater compares it with the buildbot's
constexpr const char* RETROARCH_NIGHTLY_RECORD = "/switch/sphaira/cache/retroarch_nightly.txt";

// Entry::filesize is in KiB (the repo.json unit). From this size the zip is downloaded to the SD card:
// the in-memory buffer grows 1 MiB at a time and runs out of heap near 1 GiB.
constexpr unsigned long long APPSTORE_FILE_DOWNLOAD_KIB = 300ULL * 1024; // 300 MiB

inline auto IsLargeAppstoreDownload(unsigned long long filesize_kib) -> bool {
    return filesize_kib >= APPSTORE_FILE_DOWNLOAD_KIB;
}

// an entry may name its own zip (recompiles hosted on their own GitHub release).
inline auto ResolveAppstoreZipUrl(std::string_view name, std::string_view title, std::string_view base_url, std::string_view direct_url = {}) -> std::string {
    if (!direct_url.empty()) {
        return std::string(direct_url);
    }
    if (IsRetroArchPackageName(name, title)) {
        return RETROARCH_NIGHTLY_URL;
    }
    return std::string(base_url) + "/zips/" + std::string(name) + ".zip";
}

// hbstore-compatible sources. Every base serves /repo.json, /packages/<name>/icon.png and /zips/<name>.zip.
constexpr const char* SOURCE_FORTHEUSERS = "https://switch.cdn.fortheusers.org";
// Emu Radar Store: Switch ports, recompilations and decompilations, built from the SwitchPorts list
// (repository emuradar-store; the packages are the NRO of each port, hosted as release assets).
constexpr const char* SOURCE_EMURADAR_PORTS = "https://raw.githubusercontent.com/rashevskyv/emuradar-store/main";

// Switch 2 (kaiHEN) catalogs. A source is a catalog file, not a base url: each app is one direct file
// (an .nro or an archive) with its SHA-256. brewstore: {"packages":[...]} JSON. IZ2S Cheese: IZSTORE TSV.
constexpr const char* SOURCE_BREWSTORE = "https://raw.githubusercontent.com/HerXayah/brewstore-repo/main/catalog.json";
constexpr const char* SOURCE_CHEESE = "https://raw.githubusercontent.com/dadadush/switch2-homebrew-catalog/main/catalog/catalog-new.tsv";
// Emu Radar Store, Switch 2 builds: brewstore format, each app is the .nro of the port's own GitHub release.
constexpr const char* SOURCE_EMURADAR_SWITCH2 = "https://raw.githubusercontent.com/rashevskyv/emuradar-store/main/switch2.json";

inline auto DefaultSources() -> std::vector<std::string> {
#ifdef __SWITCH2__
    return {SOURCE_BREWSTORE, SOURCE_CHEESE, SOURCE_EMURADAR_SWITCH2};
#else
    return {SOURCE_FORTHEUSERS, SOURCE_EMURADAR_PORTS};
#endif
}

inline auto IsCatalogFileUrl(std::string_view source) -> bool {
    return source.ends_with(".json") || source.ends_with(".tsv");
}

inline auto RepoUrl(std::string_view source) -> std::string {
    return IsCatalogFileUrl(source) ? std::string(source) : std::string(source) + "/repo.json";
}

// a catalog app name or asset is one path part: uninstall deletes folders built from it.
inline auto IsSafeCatalogName(std::string_view name) -> bool {
    return !name.empty() && name != "." && name.find_first_of("/\\") == std::string_view::npos && name.find("..") == std::string_view::npos;
}

// "sdmc:/switch/x" -> "/switch/x"; an empty target is "/switch/<name>" (brewstore's default).
// "sdmc:/" is the SD root ("/"); empty when the target leaves the SD ("..").
inline auto CatalogTarget(std::string_view target, std::string_view name) -> std::string {
    if (target.empty()) {
        return "/switch/" + std::string(name);
    }
    if (target.starts_with("sdmc:")) {
        target.remove_prefix(5);
    }
    while (!target.empty() && target.back() == '/') {
        target.remove_suffix(1);
    }
    if (target.find("..") != std::string_view::npos) {
        return {};
    }
    return "/" + std::string(target.starts_with('/') ? target.substr(1) : target);
}

// a zip entry below the catalog's stripPrefix, relative; empty when the entry is outside it (or a folder).
inline auto StripCatalogPrefix(std::string_view entry, std::string_view prefix) -> std::string_view {
    while (!prefix.empty() && prefix.front() == '/') {
        prefix.remove_prefix(1);
    }
    while (!prefix.empty() && prefix.back() == '/') {
        prefix.remove_suffix(1);
    }
    if (!prefix.empty()) {
        if (!entry.starts_with(prefix) || entry.size() <= prefix.size() || entry[prefix.size()] != '/') {
            return {};
        }
        entry.remove_prefix(prefix.size() + 1);
    }
    if (entry.empty() || entry.back() == '/' || entry.find("..") != std::string_view::npos) {
        return {};
    }
    return entry;
}

// the store's filter names from a catalog's free-text category ("Games", "Tools", "Emulators").
inline auto CatalogCategory(std::string_view label) -> std::string {
    std::string l;
    for (const char c : label) {
        l += (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
    }
    if (l == "games" || l == "game") return "game";
    if (l == "tools" || l == "tool" || l == "utilities") return "tool";
    if (l == "emulators" || l == "emulator") return "emu";
    if (l == "ports" || l == "port") return "port";
    return l;
}

struct CatalogApp {
    std::string name, title, author, category, description, version, url, download, sha256, binary;
    unsigned long long size{};
};

// IZ2S Cheese TSV (IZSTORE1..3): "app" ID kind version title author category description, then "repository",
// "file" size sha256 name and "github" url rows. Only .nro builds are kept (.iza needs IZ2S Platform);
// Cheese on kaiHEN installs them to /switch/<id>/<id>.nro.
inline auto ParseCheeseTsv(std::string_view text) -> std::vector<CatalogApp> {
    std::vector<CatalogApp> out;
    if (!text.starts_with("IZSTORE")) {
        return out;
    }
    bool in_nro = false;
    while (!text.empty()) {
        const auto nl = text.find('\n');
        auto line = text.substr(0, nl);
        text = nl == std::string_view::npos ? std::string_view{} : text.substr(nl + 1);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }

        std::vector<std::string_view> f;
        while (true) {
            const auto tab = line.find('\t');
            f.emplace_back(line.substr(0, tab));
            if (tab == std::string_view::npos) break;
            line.remove_prefix(tab + 1);
        }

        if (f[0] == "app") {
            in_nro = f.size() >= 8 && f[2] == "nro";
            if (in_nro) {
                CatalogApp a;
                a.name = f[1]; a.version = f[3]; a.title = f[4]; a.author = f[5];
                a.category = CatalogCategory(f[6]); a.description = f[7];
                a.binary = "/switch/" + a.name + "/" + a.name + ".nro";
                out.emplace_back(std::move(a));
            }
        } else if (!in_nro) {
            continue;
        } else if (f[0] == "repository" && f.size() >= 2) {
            out.back().url = f[1];
        } else if (f[0] == "file" && f.size() >= 4 && out.back().sha256.empty()) {
            out.back().size = std::strtoull(std::string(f[1]).c_str(), nullptr, 10);
            out.back().sha256 = f[2];
        } else if (f[0] == "github" && f.size() >= 2) {
            out.back().download = f[1];
        }
    }
    std::erase_if(out, [](const auto& a) { return a.download.empty(); });
    return out;
}

// the same app listed by two catalogs: a later entry whose name or title matches an earlier one
// (case-insensitive) is dropped, so the first source wins.
template <typename T>
void DropDuplicateApps(std::vector<T>& apps) {
    const auto lower = [](std::string_view s) {
        std::string l;
        for (const char c : s) {
            l += (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
        }
        return l;
    };
    std::vector<std::string> seen;
    std::erase_if(apps, [&](const T& a) {
        // the same file is the same app even under other names ("cemu" vs "cemu-nx2")
        const auto name = lower(a.name), title = lower(a.title), hash = "#" + lower(a.sha256);
        for (const auto& s : seen) {
            if (s == name || (!title.empty() && s == title) || (hash.size() > 1 && s == hash)) {
                return true;
            }
        }
        seen.emplace_back(name);
        seen.emplace_back(title);
        seen.emplace_back(hash);
        return false;
    });
}

// IZ2S Cheese artwork.bin, next to its catalog: "IZART1\n", u8 count, then per app a 48-byte
// zero-padded name and a 96x96 RGBA icon.
constexpr unsigned ARTWORK_SIDE = 96;
constexpr unsigned long ARTWORK_PIXELS = ARTWORK_SIDE * ARTWORK_SIDE * 4;

inline auto ArtworkUrl(std::string_view catalog_url) -> std::string {
    const auto slash = catalog_url.rfind('/');
    return slash == std::string_view::npos ? std::string{} : std::string(catalog_url.substr(0, slash + 1)) + "artwork.bin";
}

// the RGBA icon of app `name`, or nullptr.
inline auto FindArtworkIcon(std::string_view bin, std::string_view name) -> const unsigned char* {
    constexpr unsigned long NAME = 48, RECORD = NAME + ARTWORK_PIXELS, HEADER = 8;
    if (!bin.starts_with("IZART1\n") || bin.size() < HEADER || name.empty() || name.size() >= NAME) {
        return nullptr;
    }
    const unsigned long count = (unsigned char)bin[7];
    for (unsigned long i = 0; i < count && HEADER + (i + 1) * RECORD <= bin.size(); i++) {
        const auto rec = bin.substr(HEADER + i * RECORD, RECORD);
        if (rec.substr(0, name.size()) == name && rec[name.size()] == '\0') {
            return (const unsigned char*)rec.data() + NAME;
        }
    }
    return nullptr;
}

// user file: one base url per line, '#' starts a comment, a trailing '/' is dropped.
// lines that are not http(s) or that repeat an earlier source are ignored.
inline void AppendSourceList(std::string_view text, std::vector<std::string>& out) {
    while (!text.empty()) {
        const auto nl = text.find('\n');
        auto line = text.substr(0, nl);
        text = nl == std::string_view::npos ? std::string_view{} : text.substr(nl + 1);

        if (const auto hash = line.find('#'); hash != std::string_view::npos) {
            line = line.substr(0, hash);
        }
        while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r' || line.back() == '/')) {
            line.remove_suffix(1);
        }
        while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) {
            line.remove_prefix(1);
        }
        if (!line.starts_with("http://") && !line.starts_with("https://")) {
            continue;
        }

        bool seen = false;
        for (const auto& s : out) {
            if (s == line) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            out.emplace_back(line);
        }
    }
}

} // namespace sphaira::ui::menu::appstore
