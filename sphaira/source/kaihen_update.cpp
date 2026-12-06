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
#include "version_compare.hpp"
#include "ui/about_box.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/settings/settings_translations.hpp"

#include <yyjson.h>
#include <cstring>

namespace sphaira {
bool IsKefirHubNacp(const NacpStruct& nacp);
} // namespace sphaira

namespace sphaira::kaihen_update {
namespace {

constexpr const char* LATEST_URL{"https://api.github.com/repos/ouncebrew/kaihen/releases/latest"};
constexpr fs::FsPath CACHE_PATH{"/switch/sphaira/cache/kaihen_latest.json"};
constexpr fs::FsPath ZIP_PATH{"/switch/sphaira/cache/kaihen.zip"};

bool g_offered{}; // main thread only: one offer per Hub run, also when the network comes back

auto ReadText(const char* path) -> std::string {
    std::vector<u8> data;
    if (R_FAILED(fs::FsNativeSd().read_entire_file(path, data))) {
        return {};
    }
    return {data.begin(), data.end()};
}

// "?" when the card has no system.json (kaiHEN before 20261127) or it does not parse
auto InstalledVersion() -> std::string {
    const auto text = ReadText(SYSTEM_JSON);
    auto doc = yyjson_read(text.data(), text.size(), YYJSON_READ_NOFLAG);
    if (!doc) {
        return "?";
    }
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    const char* v = yyjson_get_str(yyjson_obj_get(yyjson_doc_get_root(doc), "version"));
    return v && *v ? v : "?";
}

auto HubIsHbmenu() -> bool {
    if (App::IsHbmenu() || App::GetReplaceHbmenuEnable()) {
        return true;
    }
    NacpStruct nacp;
    return R_SUCCEEDED(nro_get_nacp("/hbmenu.nro", nacp)) && IsKefirHubNacp(nacp);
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

    // ponytail: files are replaced one by one; a failure half way leaves a mixed kaiHEN, which the next update fixes
    const bool hub_is_hbmenu = HubIsHbmenu();
    R_TRY(archive::ExtractMapped(pbox, &fs, ZIP_PATH, [hub_is_hbmenu](std::string_view entry) {
        return MapEntry(entry, hub_is_hbmenu);
    }));
    fs.DeleteFile("/switch/ounceshell.nro"); // releases before 20261127 had OunceShell here; its tool deletes it too
    R_SUCCEED();
}

void Offer(const std::string& installed, const std::string& tag, const std::string& url, const std::string& sha256) {
    auto box = std::make_unique<ui::OptionBox>(
        "A new kaiHEN is available. Put it on the microSD card?"_i18n + "\n" + installed + " -> " + tag + "\n\n" +
        "If your exploit tool copies kaiHEN to the card by itself, update the tool instead."_i18n,
        "Later"_i18n, "Skip this update"_i18n, "Update"_i18n, 2,
        [tag, url, sha256](auto op) {
            if (!op) {
                return;
            }
            if (*op == 1) {
                fs::FsNativeSd().CreateDirectoryRecursively("/config/kefir");
                fs::FsNativeSd().write_entire_file(SKIP_PATH, std::vector<u8>(tag.begin(), tag.end()));
                return;
            }
            if (*op != 2) {
                return;
            }
            App::Push<ui::ProgressBox>(0, "Updating"_i18n, "kaiHEN " + tag, [url, sha256](auto pbox) -> Result {
                return Install(pbox, url, sha256);
            }, [](Result rc) {
                if (R_FAILED(rc)) {
                    App::PushErrorBox(rc, "kaiHEN update failed."_i18n);
                    return;
                }
                App::Push<ui::OptionBox>("kaiHEN is updated. Restart the console before you start it again."_i18n, "OK"_i18n);
            });
        });
    box->SetExtra("What's new"_i18n, [installed, tag]() {
        App::Push<ui::AboutBox>(installed, tag, REPO, "kaiHEN");
    });
    App::Push(std::move(box));
}

} // namespace

void Check() {
    if (g_offered || !fs::FsNativeSd().FileExists(HEN_PATH)) {
        return;
    }
    fs::FsNativeSd().CreateDirectoryRecursively("/switch/sphaira/cache");
    curl::Api().ToFileAsync(
        curl::Url{LATEST_URL},
        curl::Path{CACHE_PATH},
        curl::StopToken{},
        curl::Flags{curl::Flag_Cache},
        curl::Header{
            { "Accept", "application/vnd.github+json" },
        },
        curl::OnComplete{[](auto& result) {
            if (!result.success || (result.code != 200 && result.code != 304) || g_offered) {
                log_write("[kaiHEN] release check failed: code %ld\n", result.code);
                return false;
            }
            auto_update::Release release;
            if (!auto_update::ReadRelease(CACHE_PATH, release)) {
                return false;
            }
            const auto installed = InstalledVersion();
            const bool newer = installed == "?" || version::IsNewer(installed, release.tag);
            if (!newer || ReadText(SKIP_PATH) == release.tag) {
                log_write("[kaiHEN] card %s, latest %s: nothing to offer\n", installed.c_str(), release.tag.c_str());
                return true;
            }
            std::string url;
            for (const auto& a : release.assets) {
                if (a.name.starts_with("kaiHEN-") && a.name.ends_with(".zip")) {
                    url = a.browser_download_url;
                }
            }
            if (url.empty()) {
                return true;
            }
            g_offered = true;
            log_write("[kaiHEN] card %s, offering %s\n", installed.c_str(), release.tag.c_str());
            Offer(installed, release.tag, url, Sha256FromBody(release.body));
            return true;
        }}
    );
}

} // namespace sphaira::kaihen_update
