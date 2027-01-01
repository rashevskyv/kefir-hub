// kaiHEN update from the Hub (Switch 2 build only). See kaihen_update.hpp.
#include "kaihen_update.hpp"

#include "app.hpp"
#include "archive_extract.hpp"
#include "auto_update.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "hasher.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "ui/remote_input.hpp"
#include "version_compare.hpp"
#include "ui/about_box.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/settings/settings_translations.hpp"

#include <yyjson.h>
#include <algorithm>
#include <cstring>

namespace sphaira {
bool IsKefirHubNacp(const NacpStruct& nacp);
} // namespace sphaira

namespace sphaira::kaihen_update {
namespace {

constexpr fs::FsPath ZIP_PATH{"/switch/sphaira/cache/kaihen.zip"};
constexpr fs::FsPath FORK_ZIP_PATH{"/switch/sphaira/cache/kaihen_fork.zip"};
constexpr const char* STAGE_DIR = "/config/kefir/kaihen_new"; // unpacked here first, then swapped in
constexpr const char* OLD_DIR = "/config/kefir/kaihen_old";   // the replaced files, until the swap is done

bool g_offered{}; // main thread only: one offer per Hub run, also when the network comes back

auto ReadText(const char* path) -> std::string {
    std::vector<u8> data;
    if (R_FAILED(fs::FsNativeSd().read_entire_file(path, data))) {
        return {};
    }
    return {data.begin(), data.end()};
}

void WriteText(const char* path, const std::string& text) {
    fs::FsNativeSd().CreateDirectoryRecursively("/config/kefir");
    fs::FsNativeSd().write_entire_file(path, std::vector<u8>(text.begin(), text.end()));
}

auto HubIsHbmenu() -> bool {
    if (App::IsHbmenu() || App::GetReplaceHbmenuEnable()) {
        return true;
    }
    NacpStruct nacp;
    return R_SUCCEEDED(nro_get_nacp("/hbmenu.nro", nacp)) && IsKefirHubNacp(nacp);
}

// Puts the files unpacked in STAGE_DIR at their `targets`, all of them or none.
auto SwapStaged(fs::Fs& fs, const std::vector<std::string>& targets) -> Result {
    Result failed{};
    const auto exists = [&fs](const std::string& path) { return fs.FileExists(path.c_str()); };
    const auto move = [&fs, &failed](const std::string& from, const std::string& to) {
        fs.CreateDirectoryRecursivelyWithPath(to.c_str());
        const Result rc = fs.RenameFile(from.c_str(), to.c_str());
        if (R_FAILED(rc)) {
            log_write("[kaiHEN] %s -> %s: 0x%X\n", from.c_str(), to.c_str(), rc);
            failed = R_FAILED(failed) ? failed : rc;
        }
        return R_SUCCEEDED(rc);
    };
    // ponytail: put back at the next install only; a card without HEN cannot start the Hub anyway
    R_UNLESS(PutBack(targets, OLD_DIR, exists, move), failed);
    fs.DeleteDirectoryRecursively(OLD_DIR);
    // on false the card is as it was; a file a failed undo left behind stays in OLD_DIR
    R_UNLESS(SwapIn(targets, STAGE_DIR, OLD_DIR, exists, move), failed);
    fs.DeleteDirectoryRecursively(OLD_DIR);
    R_SUCCEED();
}

auto Install(ui::ProgressBox* pbox, const std::string& url, const std::string& sha256) -> Result {
    fs::FsNativeSd fs;
    ON_SCOPE_EXIT(fs.DeleteFile(ZIP_PATH));
    R_TRY(ui::menu::settings::detail::DownloadFile(pbox, "Downloading kaiHEN"_i18n, url, ZIP_PATH));

    if (!sha256.empty()) {
        pbox->NewTransfer("Checking the download"_i18n);
        std::string got;
        R_TRY(hash::Hash(pbox, hash::Type::Sha256, &fs, ZIP_PATH, got));
        if (got != sha256) {
            log_write("[kaiHEN] SHA-256 %s, release says %s\n", got.c_str(), sha256.c_str());
            R_THROW(Result_AppstoreFailedMd5); // the App Store's "download hash differs" code; the log has both hashes
        }
    }

    // the names first, nothing written: a fork with another zip layout must not replace part of kaiHEN
    const bool hub_is_hbmenu = HubIsHbmenu();
    std::vector<std::string> names;
    R_TRY(archive::List(pbox, &fs, ZIP_PATH, names));
    std::vector<std::string> targets;
    for (const auto& name : names) {
        if (auto out = MapEntry(name, hub_is_hbmenu)) {
            targets.push_back(std::move(*out));
        }
    }
    std::ranges::sort(targets);
    targets.erase(std::ranges::unique(targets).begin(), targets.end());
    R_UNLESS(std::ranges::binary_search(targets, std::string{HEN_PATH}), Result_AppstoreFailedParseManifest);

    // unpack beside the card's kaiHEN: a failed download or a full card changes nothing
    fs.DeleteDirectoryRecursively(STAGE_DIR);
    ON_SCOPE_EXIT(fs.DeleteDirectoryRecursively(STAGE_DIR));
    R_TRY(archive::ExtractMapped(pbox, &fs, ZIP_PATH, [hub_is_hbmenu](std::string_view entry) -> std::optional<std::string> {
        const auto out = MapEntry(entry, hub_is_hbmenu);
        return out ? std::optional{STAGE_DIR + *out} : std::nullopt;
    }, true));

    // the zip's own bootstrap.bin: only over a copy the card already has
    if (std::ranges::find(names, std::string_view{"bootstrap.bin"}) != names.end()) {
        for (const std::string path : {"/kaihen/bootstrap.bin", "/kaihen/bin/bootstrap.bin"}) {
            if (fs.FileExists(path.c_str()) && !std::ranges::binary_search(targets, path)) {
                R_TRY(archive::ExtractMapped(pbox, &fs, ZIP_PATH, [&path](std::string_view entry) -> std::optional<std::string> {
                    return entry == "bootstrap.bin" ? std::optional{STAGE_DIR + path} : std::nullopt;
                }));
                targets.insert(std::ranges::upper_bound(targets, path), path);
            }
        }
    }

    R_TRY(SwapStaged(fs, targets));
    fs.DeleteFile("/switch/ounceshell.nro"); // releases before 20261127 had OunceShell here; its tool deletes it too
    R_SUCCEED();
}

// The fork's own two files over the release they were made for; `url` is the fork zip, `version` the release.
// ponytail: the base zip is not checked against a SHA-256 (the fork's release text names none for it)
auto InstallFork(ui::ProgressBox* pbox, const std::string& version, const std::string& url) -> Result {
    // the fork's zip first: when it does not arrive, the card stays as it was
    fs::FsNativeSd fs;
    ON_SCOPE_EXIT(fs.DeleteFile(FORK_ZIP_PATH));
    R_TRY(ui::menu::settings::detail::DownloadFile(pbox, "Downloading the nx2-flow fork"_i18n, url, FORK_ZIP_PATH));
    std::vector<std::string> names;
    R_TRY(archive::List(pbox, &fs, FORK_ZIP_PATH, names));
    const auto has = [&names](std::string_view want) { return std::ranges::find(names, want) != names.end(); };
    R_UNLESS(has("sdcard/kaihen/bin/hen/main") && has("sdcard/kaihen/bin/ro/main"), Result_AppstoreFailedParseManifest);

    R_TRY(Install(pbox, ForkBaseUrl(version), {}));
    fs.DeleteFile(FORK_MARKER_PATH); // the base replaced the fork's files
    fs.DeleteDirectoryRecursively(STAGE_DIR);
    ON_SCOPE_EXIT(fs.DeleteDirectoryRecursively(STAGE_DIR));
    R_TRY(archive::ExtractMapped(pbox, &fs, FORK_ZIP_PATH, [](std::string_view entry) -> std::optional<std::string> {
        const auto out = MapForkEntry(entry);
        return out ? std::optional{STAGE_DIR + *out} : std::nullopt;
    }));
    R_TRY(SwapStaged(fs, {"/kaihen/bin/hen/main", "/kaihen/bin/ro/main"}));
    WriteText(FORK_MARKER_PATH, version);
    R_SUCCEED();
}

void Run(const std::string& repo, const std::string& tag, const std::string& url, const std::string& sha256) {
    const bool fork = repo == FORK_REPO;
    App::Push<ui::ProgressBox>(0, "Updating"_i18n, "kaiHEN " + tag, [fork, tag, url, sha256](auto pbox) -> Result {
        return fork ? InstallFork(pbox, tag, url) : Install(pbox, url, sha256);
    }, [repo, fork](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "kaiHEN update failed."_i18n);
            return;
        }
        WriteText(REPO_PATH, repo);
        if (!fork) {
            fs::FsNativeSd().DeleteFile(FORK_MARKER_PATH);
        }
        // the fork's files need a restart: kaiHEN's reload does not take them over
        if (fork || !CanReload()) {
            App::Push<ui::OptionBox>("kaiHEN is updated. Restart the console before you start it again."_i18n, "OK"_i18n);
            return;
        }
        App::Push<ui::OptionBox>("kaiHEN is updated. Reload it now, without a console restart? The Hub closes after that."_i18n,
            "Later"_i18n, "Reload"_i18n, 1, [](auto op) {
                if (op && *op == 1) {
                    Reload();
                }
            });
    });
}

// manual: the user picked the build; otherwise the start-up offer with Later and Skip
void Offer(bool manual, const std::string& repo, const std::string& tag, const std::string& url, const std::string& sha256) {
    const auto installed = InstalledVersion();
    const bool fork = repo == FORK_REPO;
    const auto shown = fork ? tag + " + " + "nx2-flow fork"_i18n : tag;
    const auto tail = "\n\n" + "If your exploit tool copies kaiHEN to the card by itself, update the tool instead."_i18n;
    std::unique_ptr<ui::OptionBox> box;
    if (manual) {
        const bool older = version::IsNewerRelease(tag, installed); // a downgrade: say so, and Back is the default
        const auto question = older ? "The kaiHEN on the card is newer than this one. Replace it with the older one?"_i18n
                                    : "Put this kaiHEN build on the microSD card?"_i18n;
        box = std::make_unique<ui::OptionBox>(
            question + "\n" + repo + "\n" + installed + " -> " + shown + tail,
            "Back"_i18n, "Install"_i18n, older ? 0 : 1,
            [repo, tag, url, sha256](auto op) {
                if (op && *op == 1) {
                    Run(repo, tag, url, sha256);
                }
            });
    } else {
        box = std::make_unique<ui::OptionBox>(
            "A new kaiHEN is available. Put it on the microSD card?"_i18n + "\n" + installed + " -> " + shown + tail,
            "Later"_i18n, "Skip this update"_i18n, "Update"_i18n, 2,
            [repo, tag, url, sha256](auto op) {
                if (op && *op == 1) {
                    WriteText(SKIP_PATH, SkipKey(repo, tag));
                } else if (op && *op == 2) {
                    Run(repo, tag, url, sha256);
                }
            });
    }
    if (!fork) { // the fork's release tags are nx2-flow's, not kaiHEN's: there is nothing to compare
        box->SetExtra("What's new"_i18n, [installed, tag, repo]() {
            App::Push<ui::AboutBox>(installed, tag, repo, "kaiHEN");
        });
    }
    App::Push(std::move(box));
}

// The newest nx2-flow release, a pre-release too, that carries a fork zip: its kaiHEN version and the zip's link.
auto ReadForkRelease(const char* path, std::string& version, std::string& url) -> bool {
    auto doc = yyjson_read_file(path, YYJSON_READ_NOFLAG, nullptr, nullptr);
    if (!doc) {
        return false;
    }
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    size_t i, imax, j, jmax;
    yyjson_val *release, *asset;
    yyjson_arr_foreach(yyjson_doc_get_root(doc), i, imax, release) { // newest first
        if (yyjson_get_bool(yyjson_obj_get(release, "draft"))) {
            continue;
        }
        yyjson_arr_foreach(yyjson_obj_get(release, "assets"), j, jmax, asset) {
            const char* name = yyjson_get_str(yyjson_obj_get(asset, "name"));
            const char* link = yyjson_get_str(yyjson_obj_get(asset, "browser_download_url"));
            if (name && link && !ForkVersion(name).empty()) {
                version = ForkVersion(name);
                url = link;
                return true;
            }
        }
    }
    return false;
}

void FetchFork(bool manual) {
    fs::FsNativeSd().CreateDirectoryRecursively("/switch/sphaira/cache");
    curl::Api().ToFileAsync(
        curl::Url{std::string{"https://api.github.com/repos/"} + FORK_REPO + "/releases?per_page=15"},
        curl::Path{fs::FsPath{"/switch/sphaira/cache/kaihen_fork_releases.json"}},
        curl::StopToken{},
        curl::Flags{curl::Flag_Cache},
        curl::Header{
            { "Accept", "application/vnd.github+json" },
        },
        curl::OnComplete{[manual](auto& result) {
            std::string version, url;
            if (!result.success || (result.code != 200 && result.code != 304) || !ReadForkRelease(result.path, version, url)) {
                log_write("[kaiHEN] fork: release check failed: code %ld\n", result.code);
                if (manual) {
                    App::Notify("No release found for this build."_i18n);
                }
                return false;
            }
            if (!manual) {
                const auto installed = InstalledVersion();
                if (g_offered || ForkUpToDate(ReadText(FORK_MARKER_PATH), installed, version) ||
                    ReadText(SKIP_PATH) == SkipKey(FORK_REPO, version)) {
                    log_write("[kaiHEN] card %s, fork %s: nothing to offer\n", installed.c_str(), version.c_str());
                    return true;
                }
                g_offered = true;
            }
            Offer(manual, FORK_REPO, version, url, {});
            return true;
        }}
    );
}

void Fetch(const std::string& repo, bool manual) {
    auto cache_name = repo;
    std::replace(cache_name.begin(), cache_name.end(), '/', '_');
    fs::FsNativeSd().CreateDirectoryRecursively("/switch/sphaira/cache");
    curl::Api().ToFileAsync(
        curl::Url{"https://api.github.com/repos/" + repo + "/releases/latest"},
        curl::Path{fs::FsPath{"/switch/sphaira/cache/kaihen_" + cache_name + ".json"}},
        curl::StopToken{},
        curl::Flags{curl::Flag_Cache},
        curl::Header{
            { "Accept", "application/vnd.github+json" },
        },
        curl::OnComplete{[repo, manual](auto& result) {
            auto_update::Release release;
            if (!result.success || (result.code != 200 && result.code != 304) || !auto_update::ReadRelease(result.path, release)) {
                log_write("[kaiHEN] %s: release check failed: code %ld\n", repo.c_str(), result.code);
                if (manual) {
                    App::Notify("No release found for this build."_i18n);
                }
                return false;
            }
            std::string url, sha256;
            for (const auto& a : release.assets) {
                if (IsReleaseZip(a.name)) {
                    url = a.browser_download_url;
                    sha256 = Sha256FromDigest(a.digest);
                }
            }
            if (url.empty()) {
                if (manual) {
                    App::Notify("No release found for this build."_i18n);
                }
                return true;
            }
            if (!manual) {
                const auto installed = InstalledVersion();
                const bool newer = installed == "?" || version::IsNewerRelease(installed, release.tag);
                if (g_offered || !newer || ReadText(SKIP_PATH) == SkipKey(repo, release.tag)) {
                    log_write("[kaiHEN] card %s, latest %s: nothing to offer\n", installed.c_str(), release.tag.c_str());
                    return true;
                }
                g_offered = true;
            }
            Offer(manual, repo, release.tag, url, sha256.empty() ? Sha256FromBody(release.body) : sha256);
            return true;
        }}
    );
}

void SaveForks(const std::vector<Build>& forks) {
    std::string text;
    for (const auto& f : forks) {
        text += f.repo + "\t" + f.description + "\n";
    }
    WriteText(FORKS_PATH, text);
}

} // namespace

auto InstalledVersion() -> std::string {
    const auto text = ReadText(SYSTEM_JSON);
    auto doc = yyjson_read(text.data(), text.size(), YYJSON_READ_NOFLAG);
    if (!doc) {
        return "?"; // kaiHEN before 20261127, or the file does not parse
    }
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    const char* v = yyjson_get_str(yyjson_obj_get(yyjson_doc_get_root(doc), "version"));
    return v && *v ? v : "?";
}

auto CanReload() -> bool {
    const auto text = ReadText(SYSTEM_JSON);
    auto doc = yyjson_read(text.data(), text.size(), YYJSON_READ_NOFLAG);
    if (!doc) {
        return false;
    }
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    const auto handover = yyjson_obj_get(yyjson_doc_get_root(doc), "hen_reload");
    return CardCanReload(InstalledVersion(), handover ? yyjson_get_int(handover) : -1) && HenCanReload();
}

auto SelectedRepo() -> std::string {
    const auto repo = ParseRepo(ReadText(REPO_PATH));
    return repo ? *repo : std::string{REPO};
}

auto Builds() -> std::vector<Build> {
    std::vector<Build> out{
        {REPO, "The official kaiHEN: the homebrew enabler and minimal custom firmware for Switch 2."_i18n},
        {"SeanHeuc/kaihen", "Official kaiHEN with fixes for starting Switch 1 and Switch 2 Edition games with R, and an optional log on the card."_i18n},
        {FORK_REPO, "SeanHeuc's kaiHEN with the nx2-flow fork (pre-release builds too): smooth videos, quick starts and large games from the card, a USB drive or a PC. Needs a console restart."_i18n},
        {"Ben216k/kaihen", "Official kaiHEN plus mods for system programs and applets, a force-quit combo (hold L+R+ZL+ZR+Plus) and reload without a restart."_i18n},
    };
    for (auto& f : ParseForks(ReadText(FORKS_PATH))) {
        if (std::ranges::none_of(out, [&f](const auto& b) { return b.repo == f.repo; })) {
            if (f.description.empty()) {
                f.description = "Your own link."_i18n;
            }
            out.push_back(std::move(f));
        }
    }
    return out;
}

void InstallFrom(const std::string& repo) {
    repo == FORK_REPO ? FetchFork(true) : Fetch(repo, true);
}

void Check() {
    if (g_offered || !fs::FsNativeSd().FileExists(HEN_PATH)) {
        return;
    }
    const auto repo = SelectedRepo();
    repo == FORK_REPO ? FetchFork(false) : Fetch(repo, false);
}

namespace {

void StoreFork(const std::string& link, std::stop_token token, const std::function<void()>& done) {
    const auto repo = ParseRepo(link);
    if (!repo) {
        App::Notify("This is not a link to a GitHub repository."_i18n);
        return;
    }
    for (const auto& b : Builds()) {
        if (b.repo == *repo) {
            App::Notify("Already in the list."_i18n);
            return;
        }
    }
    // the repository's own description is the row's description; the link is kept also when GitHub does not answer
    curl::Api().ToMemoryAsync(curl::Url{"https://api.github.com/repos/" + *repo}, curl::StopToken{token},
        curl::Header{{"Accept", "application/vnd.github+json"}}, curl::OnComplete{[repo = *repo, done](auto& result) {
            std::string description;
            if (auto doc = yyjson_read(reinterpret_cast<const char*>(result.data.data()), result.data.size(), YYJSON_READ_NOFLAG)) {
                if (const char* d = yyjson_get_str(yyjson_obj_get(yyjson_doc_get_root(doc), "description")); d && result.success) {
                    description = d;
                    std::ranges::replace_if(description, [](char c) { return c == '\n' || c == '\r' || c == '\t'; }, ' ');
                }
                yyjson_doc_free(doc);
            }
            auto forks = ParseForks(ReadText(FORKS_PATH));
            forks.push_back({repo, description});
            SaveForks(forks);
            done();
            return true;
        }});
}

} // namespace

void AddFork(std::stop_token token, const std::function<void()>& done) {
    ui::remote_input::Options opts;
    opts.title = opts.guide = "GitHub link of a kaiHEN fork"_i18n;
    opts.default_text = "https://github.com/";
    opts.max_length = 200;
    ui::remote_input::PromptTextInput(opts, [token, done](const std::string& link) {
        StoreFork(link, token, done);
    });
}

void RemoveFork(const std::function<void()>& done) {
    auto forks = std::make_shared<std::vector<Build>>(ParseForks(ReadText(FORKS_PATH)));
    if (forks->empty()) {
        App::Notify("You have no links of your own."_i18n);
        return;
    }
    ui::PopupList::Items names;
    for (const auto& f : *forks) {
        names.push_back(f.repo);
    }
    App::Push<ui::PopupList>("Remove a fork link"_i18n, std::move(names), [forks, done](std::optional<s64> op) {
        if (!op || *op < 0 || *op >= static_cast<s64>(forks->size())) {
            return;
        }
        forks->erase(forks->begin() + *op);
        SaveForks(*forks);
        done();
    });
}

} // namespace sphaira::kaihen_update
