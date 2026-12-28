#include "ui/menus/themezer.hpp"
#include "ui/menus/themezer/themezer_internal.hpp"
#include "ui/progress_box.hpp"
#include "ui/option_box.hpp"
#include "app.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "download.hpp"
#include "nro.hpp"
#include "threaded_file_transfer.hpp"
#include "title_info.hpp"
#include "themezer_path.hpp"
#include "ui/menus/homebrew.hpp"
#include "i18n.hpp"
#include <switch.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace sphaira::ui::menu::themezer {
namespace {
Result DownloadFileError(Result rc) {
    switch (rc) {
        case 0:
        case FsError_UsableSpaceNotEnoughSdCard:
        case FsError_UsableSpaceNotEnoughMmcUser:
        case FsError_UsableSpaceNotEnoughMmcSystem:
        case FsError_TooLongPath:
        case FsError_InvalidCharacter:
        case Result_FsReadOnly:
            return rc;
        default:
            return Result_FsUnknownStdioError;
    }
}
}
auto BuildScreenshotTitle(const PackListEntry& pack, const ThemeEntry& theme) -> std::string {
    std::string title = ThemeTargetLabel(theme);
    if (!theme.details.name.empty() && theme.details.name != title) {
        title += " - ";
        title += theme.details.name;
    } else if (title.empty()) {
        title = pack.details.name.empty() ? "Screenshot"_i18n : pack.details.name;
    }

    return title;
}

auto SanitizedPathPart(const std::string& value, const char* fallback) -> fs::FsPath {
    return fs::FsPath{themezer_path::SanitizeSegment(value, fallback)};
}

auto BuildThemePath(const PackListEntry& entry, const ThemeEntry& theme) -> fs::FsPath {
    return fs::FsPath{themezer_path::BuildThemePath(
        THEME_FOLDER.s,
        entry.details.name,
        entry.id,
        entry.creator.display_name,
        theme.details.name,
        theme.id,
        ThemeTargetLabel(theme)
    )};
}


auto GetNroPath() -> const char* {
    fs::FsNativeSd fs;
    for (auto& path : NRO_PATHS) {
        if (fs.FileExists(path)) {
            return path;
        }
    }

    return nullptr;
}

auto HasNro() -> bool {
    return GetNroPath() != nullptr;
}

void DownloadThemesInstaller(std::function<void()> on_done) {
    App::Push<ProgressBox>(0, "Downloading "_i18n, "NXThemesInstaller", [](auto pbox) -> Result {
        pbox->NewTransfer("Downloading NXThemesInstaller..."_i18n);
        const auto result = curl::Api().ToFile(
            curl::Url{NRO_URL},
            curl::Path{NRO_DOWNLOAD_PATH},
            curl::OnProgress{pbox->OnDownloadProgressCallback()}
        );
        R_TRY(pbox->ShouldExitResult());
        if (!result.success) {
            log_write("[THEMEZER] installer download failed: http=%ld\n", result.code);
            R_TRY(DownloadFileError(result.file_error));
        }
        R_UNLESS(result.success, Result_GhdlFailedToDownloadAsset);
        R_SUCCEED();
    }, [on_done](Result rc){
        if (rc == Result_TransferCancelled) {
            return;
        }
        App::PushErrorBox(rc, "Failed to download application"_i18n);
        if (R_SUCCEEDED(rc)) {
            homebrew::SignalChange();
            App::Notify("Downloaded "_i18n + "NXThemesInstaller");
            if (on_done) {
                on_done();
            }
        }
    });
}

void PromptInstallTheme(const std::vector<std::string>& nxtheme_paths) {
    if (HasNro()) {
        App::Push<OptionBox>(
            "Theme downloaded, install now?"_i18n,
            "Back"_i18n, "Install"_i18n, 1, [nxtheme_paths](auto op_index){
                if (op_index && *op_index) {
                    std::string args;

                    for (const auto& paths : nxtheme_paths) {
                        if (!args.empty()) {
                            args += ' ';
                        }

                        args += nro_add_arg_file(paths);
                    }

                    log_write("themezer nro: %s\n", GetNroPath());
                    log_write("themezer args: %s\n", args.c_str());

                    const auto rc = nro_launch(GetNroPath(), args);
                    App::PushErrorBox(rc, "Failed to launch NXthemes_Installer.nro"_i18n);
                }
            }
        );
    } else {
        App::Push<OptionBox>(
            "NXthemes_Installer.nro not found, download now?"_i18n,
            "Back"_i18n, "Download"_i18n, 1, [nxtheme_paths](auto op_index){
                if (op_index && *op_index) {
                    DownloadThemesInstaller([nxtheme_paths]() { PromptInstallTheme(nxtheme_paths); });
                }
            }
        );
    }
}

auto InstallTheme(sphaira::ui::ProgressBox* pbox, const PackListEntry& entry) -> Result {
    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());

    std::vector<std::string> nxtheme_paths;
    for (const auto& theme : entry.themes) {
        if (pbox->ShouldExit()) {
            return pbox->ShouldExitResult();
        }
        if (theme.download_url.empty()) {
            continue;
        }

        const auto theme_label = theme.details.name.empty() ? entry.details.name : theme.details.name;
        pbox->NewTransfer("Downloading "_i18n + theme_label);

        const auto out_path = BuildThemePath(entry, theme);
        log_write("starting themezer download: %s -> %s\n", theme.download_url.c_str(), out_path.s);

        const auto result = curl::Api().ToFile(
            curl::Url{theme.download_url},
            curl::Path{out_path},
            curl::OnProgress{pbox->OnDownloadProgressCallback()}
        );

        R_TRY(pbox->ShouldExitResult());

        if (!result.success) {
            log_write("[THEMEZER] download failed: url=%s path=%s http=%ld\n", theme.download_url.c_str(), out_path.s, result.code);
            R_TRY(DownloadFileError(result.file_error));
        }
        R_UNLESS(result.success, Result_ThemezerFailedToDownloadTheme);
        nxtheme_paths.emplace_back(out_path);
    }

    // ensure that we actually downloaded the theme.
    R_UNLESS(!nxtheme_paths.empty(), Result_ThemezerFailedToDownloadTheme);

    PromptInstallTheme(nxtheme_paths);

    log_write("finished install :)\n");
    R_SUCCEED();
}

auto InstallThemePackage(sphaira::ui::ProgressBox* pbox, const std::string& name, const std::string& url) -> Result {
    const auto zip_path = paths::DOWNLOADS + "/theme.zip";
    pbox->NewTransfer("Downloading "_i18n + name);

    const auto result = curl::Api().ToFile(
        curl::Url{url},
        curl::Path{zip_path},
        curl::OnProgress{pbox->OnDownloadProgressCallback()}
    );
    R_TRY(pbox->ShouldExitResult());
    R_TRY(DownloadFileError(result.file_error));
    R_UNLESS(result.success, Result_ThemezerFailedToDownloadTheme);

    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());
    R_TRY(fs.CreateDirectoryRecursively("/themes/"));

    pbox->NewTransfer("Extracting " + name);

    std::vector<std::string> nxtheme_paths;
    auto filter = [&](const fs::FsPath& entry_name, fs::FsPath& path) -> bool {
        // A pack can be laid out from the SD root (themes/ plus the qlaunch patch it needs).
        // Only these two folders leave /themes/.
        const std::string_view entry{entry_name.s};
        if (entry.starts_with("themes/") || entry.starts_with("atmosphere/exefs_patches/")) {
            path = fs::AppendPath("/", entry_name);
        }

        std::string_view sv{path.s};
        const std::string_view suffix{".nxtheme"};
        if (sv.size() >= suffix.size()) {
            auto str_end = sv.substr(sv.size() - suffix.size());
            if (std::equal(str_end.begin(), str_end.end(), suffix.begin(), [](char a, char b){
                return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
            })) {
                nxtheme_paths.emplace_back(path.s);
            }
        }
        return true;
    };

    R_TRY(thread::TransferUnzipAll(pbox, zip_path, &fs, "/themes/", filter));
    fs.DeleteFile(zip_path);

    PromptInstallTheme(nxtheme_paths);

    log_write("finished theme package install :)\n");
    R_SUCCEED();
}


} // namespace sphaira::ui::menu::themezer
