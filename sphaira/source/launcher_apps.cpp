#include "launcher_apps.hpp"

#include "app.hpp"
#include "auto_update.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "threaded_file_transfer.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/settings/settings_translations.hpp"

namespace sphaira::launcher_apps {

using ui::menu::kefir::GithubApp;
namespace kefir = ui::menu::kefir;
namespace detail = ui::menu::settings::detail;

auto Install(ui::ProgressBox* pbox, const GithubApp& app) -> Result {
    const fs::FsPath json{"/switch/sphaira/cache/launcher.json"};
    const fs::FsPath zip{"/switch/sphaira/cache/launcher.zip"};
    R_TRY(detail::DownloadFile(pbox, "Downloading..."_i18n, kefir::GithubReleaseApiUrl(app), json));
    auto_update::Release release;
    R_UNLESS(auto_update::ReadRelease(json, release), FsError_PathNotFound);

    const auto name = kefir::AssetName(app, kefir::ReleaseVersion(release.tag));
    std::string url;
    for (const auto& asset : release.assets) {
        if (asset.name == name) {
            url = asset.browser_download_url;
        }
    }
    R_UNLESS(!url.empty(), FsError_PathNotFound);

    fs::FsNativeSd fs;
    ON_SCOPE_EXIT(fs.DeleteFile(zip));
    R_TRY(detail::DownloadFile(pbox, "Downloading..."_i18n, url, zip));

    // only the program itself: the zips also hold documents and helpers for other consoles
    const auto temp = kefir::GithubTempPath(app);
    R_TRY(detail::EnsureParentDirectory(temp));
    bool found{};
    R_TRY(thread::TransferUnzipAll(pbox, zip, &fs, "/", [&](const fs::FsPath& entry, fs::FsPath& path) {
        if (!kefir::SamePath(entry.s, app.nro_path.substr(1))) {
            return false;
        }
        path = temp.c_str();
        found = true;
        return true;
    }));
    R_UNLESS(found, FsError_PathNotFound);
    return detail::MovePath(temp, std::string(app.nro_path));
}

auto OfferInstall(const std::string& path, std::function<void()> then) -> bool {
    const auto* app = kefir::FindGithubApp(path);
    if (!app || !kefir::IsLauncher(*app) || fs::FsNativeSd().FileExists(path.c_str())) {
        return false;
    }

    const std::string name{app->name};
    const auto question = "This game needs a separate program. Download it?"_i18n +
        "\n\n" + name + " (github.com/" + std::string(app->repo) + ")";
    App::Push<ui::OptionBox>(question, "Back"_i18n, "Download"_i18n, 1, [app, name, then](auto op) {
        if (!op || !*op) {
            return;
        }
        App::Push<ui::ProgressBox>(0, "Downloading..."_i18n, name, [app](auto pbox) -> Result {
            return Install(pbox, *app);
        }, [then](Result rc) {
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Download failed"_i18n);
            } else if (then) {
                then();
            }
        });
    });
    return true;
}

} // namespace sphaira::launcher_apps
