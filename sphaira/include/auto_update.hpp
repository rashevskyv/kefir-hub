#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <cctype>
#include <algorithm>
#include <cstring>

#include "version_compare.hpp"

#ifdef __SWITCH__
#include "fs.hpp"
#endif

namespace sphaira::auto_update {

enum class Mode : long {
    Off = 0,
    Silent = 1,
    Notify = 2,
};

enum class JobState : std::uint8_t {
    Idle = 0,
    Checking,
    Available,
    Downloading,
    Installing,
    Ready,
    Failed,
};

struct Job {
    JobState state{JobState::Idle};
    float progress{};
    std::string version{};
    std::string url{};
};

struct ReleaseAsset {
    std::string name{};
    std::string browser_download_url{};
    std::string content_type{};
    uint64_t size{0};
};

// the parts of a GitHub "releases/latest" answer the updaters use
struct Release {
    std::string tag{};
    std::string body{};
    std::vector<ReleaseAsset> assets{};
};

// one entry of a GitHub "releases" list, for the What's new screen
struct ReleaseNote {
    std::string tag{};
    std::string body{};
};

// What the user gets going from `installed` to `target`: every release newer than installed and not newer than
// target, newest first, each under a "# <product> <tag>" heading. The body's own "# ..." title and its
// "Update from X." line are dropped (the screen shows the range above the text), and so is everything from a
// "**Warning:**" line on (kaiHEN repeats its warning, error codes and build notes in every release).
// An unknown installed version ("?") gives the target's notes only.
inline auto ReleaseNotesBetween(std::span<const ReleaseNote> releases, const std::string& installed, const std::string& target,
                                const std::string& product = "Kefir Hub") -> std::string {
    const bool known = !version::Parse(installed).empty();
    std::vector<const ReleaseNote*> picked;
    for (const auto& r : releases) {
        const bool after_installed = known ? version::IsNewer(installed, r.tag) : version::IsEqual(r.tag, target);
        if (after_installed && !version::IsNewer(target, r.tag)) {
            picked.push_back(&r);
        }
    }
    std::stable_sort(picked.begin(), picked.end(), [](const ReleaseNote* a, const ReleaseNote* b) {
        return version::IsNewer(b->tag, a->tag);
    });

    std::string out;
    for (const auto* r : picked) {
        if (!out.empty()) {
            out += "\n";
        }
        out += "# " + product + " " + r->tag + "\n";
        bool seen_text = false;
        size_t pos = 0;
        while (pos < r->body.size()) {
            auto end = r->body.find('\n', pos);
            if (end == std::string::npos) {
                end = r->body.size();
            }
            std::string_view line{r->body.data() + pos, end - pos};
            if (line.ends_with('\r')) {
                line.remove_suffix(1);
            }
            pos = end + 1;
            if (!seen_text) {
                if (line.empty()) {
                    continue;
                }
                seen_text = true;
                if (line.starts_with("# ")) {
                    continue;
                }
            }
            if (line.starts_with("Update from ")) {
                continue;
            }
            if (line.starts_with("**Warning:**")) {
                break;
            }
            out.append(line);
            out += '\n';
        }
    }
    return out;
}

inline std::string ToLower(std::string_view str) {
    std::string result;
    result.reserve(str.size());
    for (char c : str) {
        result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return result;
}

inline std::string_view GetBasename(std::string_view path) {
    auto pos = path.find_last_of("/\\");
    if (pos != std::string_view::npos) {
        return path.substr(pos + 1);
    }
    return path;
}

inline int ScoreAsset(std::string_view asset_name, std::string_view running_exe_basename) {
    const std::string lower_asset = ToLower(asset_name);
    const std::string lower_running = ToLower(running_exe_basename);

    const bool is_nro = lower_asset.ends_with(".nro");
    const bool is_zip = lower_asset.ends_with(".zip");

    if (!is_nro && !is_zip) {
        return 0;
    }

    // Exact name match
    if (lower_asset == lower_running) {
        return 100;
    }

    const bool running_is_kefir = lower_running.find("kefir") != std::string::npos;
    const bool running_is_sphaira = lower_running.find("sphaira") != std::string::npos;

    if (running_is_kefir) {
        if (is_nro && lower_asset.find("kefir") != std::string::npos) {
            return 90;
        }
        if (is_nro && lower_asset.find("sphaira") != std::string::npos) {
            return 85;
        }
        if (is_nro) {
            return 80;
        }
        if (is_zip && lower_asset.find("kefir") != std::string::npos) {
            return 70;
        }
        if (is_zip) {
            return 60;
        }
    } else if (running_is_sphaira) {
        if (is_nro && lower_asset.find("sphaira") != std::string::npos) {
            return 90;
        }
        if (is_nro && lower_asset.find("kefir") != std::string::npos) {
            return 85;
        }
        if (is_nro) {
            return 80;
        }
        if (is_zip && lower_asset.find("sphaira") != std::string::npos) {
            return 70;
        }
        if (is_zip) {
            return 60;
        }
    } else {
        // hbmenu or generic name
        if (is_nro && (lower_asset.find("kefir-hub") != std::string::npos || lower_asset.find("sphaira") != std::string::npos)) {
            return 90;
        }
        if (is_nro) {
            return 80;
        }
        if (is_zip) {
            return 60;
        }
    }

    return 0;
}

// A release carries one NRO per console: kefir-hub.nro (Switch 1, the name every older client looks for)
// and SWITCH2_ASSET (the libounce build). The Switch 2 name has no "kefir" or "sphaira" in it, so
// ScoreAsset, which older Switch 1 clients run unchanged, always ranks kefir-hub.nro above it.
inline constexpr std::string_view SWITCH2_ASSET = "hub-switch2.nro";
#ifdef __SWITCH2__
inline constexpr bool SWITCH2_BUILD = true;
#else
inline constexpr bool SWITCH2_BUILD = false;
#endif

// switch2: a Switch 2 build takes only SWITCH2_ASSET (-1 when the release has none, e.g. a robot release
// built for Switch 1 alone); a Switch 1 build never takes it.
inline int SelectBestAsset(std::span<const ReleaseAsset> assets, std::string_view running_exe_path, bool switch2 = SWITCH2_BUILD) {
    const std::string_view basename = GetBasename(running_exe_path);
    int best_index = -1;
    int best_score = 0;

    for (size_t i = 0; i < assets.size(); ++i) {
        if ((ToLower(assets[i].name) == SWITCH2_ASSET) != switch2) {
            continue;
        }
        const int score = ScoreAsset(assets[i].name, basename);
        if (score > best_score) {
            best_score = score;
            best_index = static_cast<int>(i);
        }
    }

    return best_index;
}

// The update replaces the file the Hub runs from. Started as /hbmenu.nro (the Kefir layout),
// it updates /hbmenu.nro: a copy under /switch is never preferred and never created.
// No argv[0] at all: the Kefir layout keeps the Hub only as /hbmenu.nro.
inline auto InstallDestinationFor(std::string_view running_exe_path) -> std::string {
    return running_exe_path.empty() ? std::string{"/hbmenu.nro"} : std::string{running_exe_path};
}

#ifdef __SWITCH__
// Resolves the destination install path for the NRO update (see InstallDestinationFor).
fs::FsPath ResolveInstallDestination(const fs::FsPath& running_exe_path);

// Atomically installs the staging file to destination (and /hbmenu.nro if replace_hbmenu is enabled).
bool InstallNroUpdate(const fs::FsPath& staging_path, const fs::FsPath& dest_path, bool replace_hbmenu);

auto GetJob() -> Job;
void SetJobState(JobState state);
void SetJobProgress(float progress);
void SetAvailable(std::string version, std::string url);
auto ConsumeNotifyPrompt() -> bool;

// Runs the installed copy: the one the update just wrote, not necessarily the file that is running now.
void RestartIntoNew();

// Once per frame from the App loop: after a silent update (nobody asked for it) tells the user and asks
// whether to restart now. A confirmed update never asks, it restarts by itself.
void Poll();
// show_progress: the user asked for this update (the Updater's Apps tab), so it gets a progress box even in Silent mode
void StartDownload(bool show_progress = false);

// reads a saved "releases/latest" answer; false when the file is not JSON or has no tag_name
auto ReadRelease(const char* path, Release& out) -> bool;
#endif

} // namespace sphaira::auto_update

