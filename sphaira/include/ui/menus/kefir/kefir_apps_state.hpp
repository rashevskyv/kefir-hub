#pragma once

// The pure part of the Updater's Apps tab: which updater an app uses and what its row says.
// libnx-free, so tests/test_kefir_apps_state.cpp runs it on the host.

#include "version_compare.hpp"

#include <cctype>
#include <string>
#include <string_view>

namespace sphaira::ui::menu::kefir {

// what the row of one app says
enum class AppState {
    Update, // a newer version is out
    Latest, // the installed version is the newest
    NoInfo, // no source knows this app, or its source did not answer
};

// where an app gets its update from
enum class AppSource {
    Hub,   // Kefir Hub itself: its GitHub release
    Dbi,   // DBI: the translated build of DBIPatcher, with the language the card has
    Store, // every other app: the App Store sources, matched by the nro path
    Github, // an app of GITHUB_APPS: its own GitHub release
    Sync,   // a GitHub folder the user added (Options -> Add folder sync): copied to a folder on the card
    Translation, // an installed game translation with a newer build in its catalog (Ukrainian interface only)
};

constexpr std::string_view DBI_NRO_PATH = "/switch/DBI/DBI.nro";

// The apps that Tools → Software downloads straight from their GitHub release (they are not in the App Store).
// The Software menu lists them; the Updater finds them on the card by nro_path and checks the same release.
struct GithubApp {
    std::string_view name;        // the menu label (an en.json key)
    std::string_view description; // en.json key
    std::string_view downloading; // en.json key of the progress text
    std::string_view repo;        // owner/name on github.com
    std::string_view asset;       // the nro in the release
    std::string_view nro_path;    // where it goes on the card
    std::string_view icon;
    bool ukrainian_only;          // shown in the Software menu only with the Ukrainian Hub language
    bool gitlab = false;          // repo lives on gitlab.com, not github.com
    bool in_menu = true;          // false: only the Updater knows it (the Kefir package or another menu installs it)
    bool built_on_pc = false;     // the release has no nro (each user builds it on a PC): only its version is checked
    bool tile = false;            // the Homebrew tab shows a download tile when the app is not on the card
    bool updates_itself = false;  // more than one nro: the app installs its own update, only its version is checked
};

// the zips of the programs that open game files; "{v}" is the release version
#ifdef __SWITCH2__
inline constexpr std::string_view CACHALOTE_ZIP = "cachalote-{v}-switch2.zip";
inline constexpr std::string_view TORONJA_ZIP = "toronja-switch-2.zip";
#else
inline constexpr std::string_view CACHALOTE_ZIP = "cachalote-{v}-switch.zip";
inline constexpr std::string_view TORONJA_ZIP = "toronja-switch-1.zip";
#endif

inline constexpr GithubApp GITHUB_APPS[] = {
    {"UAModDownloader", "Ukrainian mods.", "Downloading UAModDownloader...", "pro100luk/UAModDownloader",
        "UAModDownloader.nro", "/switch/UAModDownloader/UAModDownloader.nro", "romfs:/theme/uamoddownloader.jpg", true},
    // UAPlay's NSP forwarder starts sdmc:/switch/UAPlay.nro, so the file goes there, not to a folder
    {"UAPlay", "Ukrainian films and series.", "Downloading UAPlay...", "Small182/UAPlay-nx",
        "UAPlay.nro", "/switch/UAPlay.nro", "romfs:/theme/uaplay.jpg", true},
    {"ModCD", "ECLIPS graphic mods.", "Downloading ModCD...", "kawaii-flesh/ModCD",
        "ModCD.nro", "/switch/ModCD/ModCD.nro", "romfs:/theme/modcd.jpg", false},
    {"SimpleModDownloader", "Game mods from GameBanana.", "Downloading SimpleModDownloader...", "PoloNX/SimpleModDownloader",
        "SimpleModDownloader.nro", "/switch/SimpleModDownloader/SimpleModDownloader.nro", "romfs:/theme/simplemoddownloader.jpg", false},
    {"NXLoad", "Game catalog and download manager.", "Downloading NXLoad...", "Small182/NXLoad",
        "NXLoad.nro", "/switch/NXLoad/NXLoad.nro", "romfs:/theme/nxload.jpg", false, false, true, false, true},
    {"TorrentShopNX", "Games, ROMs and ports from torrents.", "Downloading TorrentShopNX...", "Langegen/TorrentShopNX",
        "TorrentShopNX.nro", "/switch/TorrentShopNX/TorrentShopNX.nro", "romfs:/theme/torrentshopnx.jpg", false, false, true, false, true},
    {"pipensx", "Games from RuTracker torrents.", "Downloading pipensx...", "i3sey/pipensx",
        "pipensx.nro", "/switch/pipensx/pipensx.nro", "romfs:/theme/pipensx.jpg", false, false, true, false, true},
    // the Kefir package puts this one on the card (Kefirosphere utilities/tools_config.json has the same repo and path)
    {"NXThemesInstaller", "Installs HOME menu themes.", "Downloading NXThemesInstaller...", "exelix11/SwitchThemeInjector",
        "NXThemesInstaller.nro", "/switch/NxThemesInstaller/NXThemesInstaller.nro", "", false, false, false},
    // the nro holds the game's own code, so every user builds it from their dump: the asset is only the name of that file
    {"Wind Waker HD", "", "", "centollOS/SwitchWakerHD",
        "wwhd.nro", "/switch/wwhd/wwhd.nro", "", false, false, false, true},
    // our fork of Onyx Shell. The store lists the original package only, so the version comes from our own release
    {"Kefir Shell", "", "", "rashevskyv/onyxshell",
        "kefirshell.nro", "/switch/kefirshell/kefirshell.nro", "", false, false, false, false, false, true},
    // the launchers (launcher_apps.hpp). The name is the name of their ini in romfs:/assoc
    {"Cachalote", "", "", "Olmectron/cachalote",
        CACHALOTE_ZIP, "/switch/cachalote/cachalote.nro", "", false, false, false},
    {"Toronja", "", "", "Olmectron/toronja",
        TORONJA_ZIP, "/switch/toronja.nro", "", false, false, false},
};

inline auto IsLauncher(const GithubApp& app) -> bool {
    return app.asset.ends_with(".zip");
}

inline auto AssetName(const GithubApp& app, std::string_view version) -> std::string {
    std::string name(app.asset);
    if (const auto at = name.find("{v}"); at != std::string::npos) {
        name.replace(at, 3, version);
    }
    return name;
}

inline auto GithubDownloadUrl(const GithubApp& app) -> std::string {
    if (app.gitlab) {
        return "https://gitlab.com/" + std::string(app.repo) + "/-/releases/permalink/latest/downloads/" + std::string(app.asset);
    }
    return "https://github.com/" + std::string(app.repo) + "/releases/latest/download/" + std::string(app.asset);
}

// GitLab answers a list of releases (newest first); the reader takes the first one
inline auto GithubReleaseApiUrl(const GithubApp& app) -> std::string {
    if (app.gitlab) {
        std::string project(app.repo);
        project.replace(project.find('/'), 1, "%2F");
        return "https://gitlab.com/api/v4/projects/" + project + "/releases?per_page=1";
    }
    return "https://api.github.com/repos/" + std::string(app.repo) + "/releases/latest";
}

// the temporary file of a download: "/switch/UAPlay.nro" -> "/switch/UAPlay_new.nro"
inline auto GithubTempPath(const GithubApp& app) -> std::string {
    auto path = std::string(app.nro_path);
    return path.insert(path.size() - 4, "_new");
}

// a release tag as a version: "v1.6.0" -> "1.6.0", "UAPlay_0.5.1" -> "0.5.1"
inline auto ReleaseVersion(std::string_view tag) -> std::string {
    const auto digit = tag.find_first_of("0123456789");
    return digit == std::string_view::npos ? std::string{} : std::string(tag.substr(digit));
}

inline auto SamePath(std::string_view a, std::string_view b) -> bool {
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); i++) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

inline auto FindGithubApp(std::string_view nro_path) -> const GithubApp* {
    for (const auto& app : GITHUB_APPS) {
        if (SamePath(nro_path, app.nro_path)) {
            return &app;
        }
    }
    return nullptr;
}

// an update the Hub can only tell about: it does not download it
inline auto IsTellOnly(std::string_view nro_path) -> bool {
    const auto* app = FindGithubApp(nro_path);
    return app && (app->built_on_pc || app->updates_itself);
}

// hub_path: the file the Hub's own update writes. The Hub and DBI never take a store entry,
// so a store package cannot replace the running Hub or the translated DBI.
inline auto SourceOf(std::string_view nro_path, std::string_view hub_path) -> AppSource {
    if (SamePath(nro_path, hub_path)) {
        return AppSource::Hub;
    }
    // the launchers release a build for each console
    if (const auto* app = FindGithubApp(nro_path); app && IsLauncher(*app)) {
        return AppSource::Github;
    }
#ifndef __SWITCH2__ // DBI and GITHUB_APPS release Switch 1 builds: never offer them over a Switch 2 file
    if (SamePath(nro_path, DBI_NRO_PATH)) {
        return AppSource::Dbi;
    }
    if (FindGithubApp(nro_path)) {
        return AppSource::Github;
    }
#endif
    return AppSource::Store;
}

// Hub and DBI: the installed version against the newest release tag. Never offers a downgrade.
inline auto AppStateOf(const std::string& installed, const std::string& latest) -> AppState {
    if (latest.empty()) {
        return AppState::NoInfo;
    }
    return version::IsNewer(installed, latest) ? AppState::Update : AppState::Latest;
}

// RetroArch comes as the buildbot nightly, which has no version number: its Last-Modified is the version.
// "Mon, 26 Oct 2026 00:11:21 GMT" -> "2026-10-26"; empty when it is not an HTTP date
inline auto HttpDateDay(std::string_view date) -> std::string {
    constexpr std::string_view months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const auto comma = date.find(", ");
    if (comma == std::string_view::npos || date.size() < comma + 13) {
        return {};
    }
    const auto day = date.substr(comma + 2, 2);
    const auto month = date.substr(comma + 5, 3);
    const auto year = date.substr(comma + 9, 4);
    for (size_t m = 0; m < 12; m++) {
        if (month == months[m]) {
            const char mm[] = {static_cast<char>('0' + (m + 1) / 10), static_cast<char>('0' + (m + 1) % 10), 0};
            return std::string(year) + "-" + mm + "-" + std::string(day);
        }
    }
    return {};
}

// installed: the Last-Modified the Hub recorded when it installed the nightly; latest: the buildbot's one now.
// Any other build than the buildbot's current one is an update: the server is the only source.
inline auto NightlyState(std::string_view installed, std::string_view latest) -> AppState {
    if (latest.empty()) {
        return AppState::NoInfo;
    }
    return installed == latest ? AppState::Latest : AppState::Update;
}

// "Skip this update" of the background check: one line "<nro path or folder>\t<version>" per app in a text file.
// A newer version than the skipped one is offered again.
constexpr std::string_view APPS_SKIP_FILE = "/config/kefir/apps_skip.txt";

inline auto IsSkipped(std::string_view text, std::string_view key, std::string_view version) -> bool {
    size_t pos = 0;
    while (pos < text.size()) {
        auto end = text.find('\n', pos);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        auto line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (const auto tab = line.find('\t'); tab != std::string_view::npos && line.substr(0, tab) == key && line.substr(tab + 1) == version) {
            return true;
        }
        pos = end + 1;
    }
    return false;
}

inline auto AddSkip(std::string text, std::string_view key, std::string_view version) -> std::string {
    if (!text.empty() && text.back() != '\n') {
        text += '\n';
    }
    return text + std::string(key) + "\t" + std::string(version) + "\n";
}

// the record of the DBI language: the release asset of the translation, "translation_ua.bin".
// It is written beside translation.bin when a language is installed; an empty record is no record.
constexpr std::string_view DBI_LANGUAGE_RECORD = "/switch/DBI/translation.lang";
constexpr std::string_view DBI_RELEASE_DOWNLOAD = "https://github.com/rashevskyv/DBIPatcher/releases/latest/download/";

inline auto DbiLanguageAsset(std::string_view record) -> std::string {
    while (!record.empty() && (record.back() == '\n' || record.back() == '\r' || record.back() == ' ')) {
        record.remove_suffix(1);
    }
    // only a plain asset name: the record is a file on the card, anything else is not ours
    if (!record.starts_with("translation_") || !record.ends_with(".bin") ||
        record.find_first_of("/\\") != std::string_view::npos) {
        return {};
    }
    return std::string(record);
}

} // namespace sphaira::ui::menu::kefir
