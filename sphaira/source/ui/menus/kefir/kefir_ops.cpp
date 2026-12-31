#include "ui/menus/kefir/kefir_internal.hpp"
#include "ui/menus/kefir/kefir_firmware.hpp"
#include "ui/menus/kefir/kefir_fw_guard.hpp"
#include "account/account_restore.hpp"
#include "ui/menus/kefir/kefir_firmware_cleanup.hpp"
#include "ui/menus/kefir/kefir_changelog.hpp"
#include "ui/menus/ghdl.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/error_box.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "net.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "utils/utils.hpp"
#include "text_helper.hpp"
#include "path_util.hpp"

#include <memory>
#include <string>
#include <utility>

namespace sphaira::ui::menu::kefir {
using namespace detail;

namespace {

// what a download needs on the microSD: the archive plus what it unpacks to, with a margin
constexpr s64 KEFIR_NEED_MB = 700;    // user, 2026-10-16: Kefir needs 600-700 MB
constexpr s64 FIRMWARE_NEED_MB = 1000; // a firmware zip is ~400 MB and unpacks to about the same
constexpr const char* PENDING_FIRMWARE_PATH = "/config/kefir/pending_firmware.txt";

// false = not enough: a box with the free and the needed space is shown. An unreadable free space lets it try.
bool EnoughSdSpace(s64 need_mb) {
    s64 free{};
    if (R_FAILED(fs::FsNativeSd{}.GetFreeSpace("/", &free)) || free <= 0 || free >= (need_mb << 20)) {
        return true;
    }
    log_write("[kefir] not enough SD space: %lld MB free, %lld MB needed\n", (long long)(free >> 20), (long long)need_mb);
    App::Push<OptionBox>(
        "Not enough free space on the microSD card."_i18n + "\n\n" +
            "Free:"_i18n + " " + std::to_string(free >> 20) + " MB · " + "needed:"_i18n + " " + std::to_string(need_mb) + " MB\n\n" +
            "Delete something you do not need (old backups, games) and try again."_i18n,
        "OK"_i18n);
    return false;
}

} // namespace

void Menu::OpenSelected() {
    if (m_entries.empty() || m_index >= static_cast<s64>(m_entries.size())) {
        return;
    }

    const auto entry = m_entries[m_index];
    switch (entry.type) {
        case UpdaterEntryType::Network:
            App::Push<ui::menu::gh::Menu>(MenuFlag_None);
            break;
        case UpdaterEntryType::CustomLink:
            ui::menu::gh::DownloadDirectLink();
            break;
        case UpdaterEntryType::Kefir:
            InstallKefir(entry);
            break;
        case UpdaterEntryType::Firmware:
            DownloadFirmware(entry);
            break;
        case UpdaterEntryType::FirmwareManual:
            OpenManualFirmwarePicker();
            break;
        case UpdaterEntryType::Section:
            break;
    }
}

void Menu::OpenManualFirmwarePicker() {
    auto browser = std::make_unique<::sphaira::ui::menu::filebrowser::Menu>(MenuFlag_None);
    browser->SetFolderPicker([this](const fs::FsPath& selected_path) {
        // record the choice; consumed in OnFocusGained once the browser closes,
        // so nothing is pushed over the soon-to-be-popped file browser.
        m_pending_manual_firmware = selected_path;
        m_pending_manual_firmware_is_zip = ::sphaira::path::EqualsIC(text_helper::GetExtension(selected_path.s), "zip");
    });
    App::Push(std::move(browser));
}

void Menu::StartManualZipFirmware(const fs::FsPath& zip_path) {
    std::string name = zip_path.s;
    if (const auto slash = name.find_last_of('/'); slash != std::string::npos) {
        name = name.substr(slash + 1);
    }
    if (name.empty()) {
        name = "Firmware";
    }

    App::Push<ProgressBox>(0, "Extracting"_i18n, name,
        [zip_path](auto pbox) -> Result {
            return detail::ExtractManualFirmwareZip(pbox, zip_path);
        },
        [this, name, zip_path](Result rc) {
            if (R_FAILED(rc)) {
                detail::CleanupManualFirmwareStaging();
                if (rc == Result_TransferCancelled) {
                    return;
                }
                App::PushErrorBox(rc, "Failed to extract"_i18n + " " + name);
                return;
            }

            PromptInstallFirmware(name, detail::MANUAL_FIRMWARE_DEST, std::nullopt, zip_path);
        });
}

void Menu::InstallKefir(const UpdaterEntry& entry, std::function<void()> on_success) {
    if (!EnoughSdSpace(KEFIR_NEED_MB)) {
        return;
    }
    App::Push<KefirChangelogBox>(entry,
        [this, entry, on_success = std::move(on_success)]() mutable {
            RunKefirInstall(entry, std::move(on_success));
        });
}

void Menu::RunKefirInstall(const UpdaterEntry& entry, std::function<void()> on_success) {
    if (!EnoughSdSpace(KEFIR_NEED_MB)) {
        return;
    }
    // Kefir without a reboot is useless: say so before the download, then reboot without asking.
    // The Kefir-then-firmware chain (on_success) reboots after the firmware instead.
    if (!on_success) {
        App::Push<OptionBox>(
            "After Kefir is downloaded and unpacked, the console reboots automatically."_i18n,
            "Continue"_i18n,
            [this, entry](auto op_index) {
                if (op_index) {
                    StartKefirInstall(entry, nullptr);
                }
            });
        return;
    }
    StartKefirInstall(entry, std::move(on_success));
}

void Menu::StartKefirInstall(const UpdaterEntry& entry, std::function<void()> on_success) {
    net::RequireConnection([this, entry, on_success = std::move(on_success)]() mutable {
        App::Push<ProgressBox>(0, "Installing"_i18n, entry.name,
            [entry](auto pbox) -> Result {
                return detail::DownloadAndInstallKefir(pbox, entry);
            },
            [this, entry, on_success = std::move(on_success)](Result rc) mutable {
                if (R_FAILED(rc)) {
                    if (rc == Result_TransferCancelled) {
                        return;
                    }
                    if (rc == Result_AppstoreFailedZipDownload || rc == Result_CurlTimeout || rc == Result_CurlResolveHost) {
                        App::PushErrorBox(rc, "Failed to download"_i18n + " " + entry.name);
                    } else {
                        App::PushErrorBox(rc, "Failed to install"_i18n + " " + entry.name);
                    }
                    return;
                }

                RefreshSystemInfo();
                m_kefir_page.reset(); // the Kefir tab reads the new installed version
                SyncKefirPage();
                if (on_success) {
                    on_success();
                    return;
                }

                if (const Result reboot_rc = utils::requestForcedReboot(); R_FAILED(reboot_rc)) {
                    App::PushErrorBox(reboot_rc, "Failed to reboot"_i18n);
                }
            });
    });
}

void Menu::DownloadFirmware(const UpdaterEntry& entry) {
    if (!EnoughSdSpace(FIRMWARE_NEED_MB)) {
        return;
    }
    // asked before the 400 MB download; the same check runs again on the validated package
    if (!IsFirmwareSupported(entry.name)) {
        PromptKefirThenFirmware(entry.name);
        return;
    }

    // a downgrade is fully acknowledged BEFORE anything is downloaded: the
    // warning and the downgrade-fix choice are both answered up front, so
    // nothing is fetched until the user has accepted it.
    const auto downgrade = PromptDowngradeAck(entry.name, "Download"_i18n,
        [this, entry](bool apply_fix) {
            StartFirmwareDownload(entry, apply_fix);
        });

    if (downgrade) {
        return;
    }

    const std::string message = "Update firmware to"_i18n + " " + entry.name + "?\n\n" + "The firmware will be downloaded, installed, and the console will reboot automatically. Do not power off the console."_i18n;

    App::Push<OptionBox>(message, "Cancel"_i18n, "Update"_i18n, 1,
        [this, entry](auto op_index) {
            if (!op_index || *op_index != 1) {
                return;
            }

            StartFirmwareDownload(entry, std::nullopt);
        });
}

void Menu::StartFirmwareDownload(const UpdaterEntry& entry, std::optional<bool> acked_downgrade_fix) {
    net::RequireConnection([this, entry, acked_downgrade_fix]() {
        App::Push<ProgressBox>(0, "Downloading"_i18n, entry.name,
            [entry](auto pbox) -> Result {
                return detail::DownloadAndExtractFirmware(pbox, entry);
            },
            [this, entry, acked_downgrade_fix](Result rc) {
                if (R_FAILED(rc)) {
                    if (rc == Result_TransferCancelled) {
                        return;
                    }
                    App::PushErrorBox(rc, "Failed to download"_i18n + " " + entry.name);
                    return;
                }

                PromptInstallFirmware(entry.name, "/firmware", acked_downgrade_fix);
            });
    });
}

bool Menu::PromptDowngradeAck(const std::string& target_version, const std::string& confirm_label, std::function<void(bool)> on_ack, std::function<void()> on_cancel) {
    if (!IsDowngrade(target_version)) {
        return false;
    }

    App::Push<DowngradeWarningBox>(
        m_current_firmware,
        target_version,
        confirm_label,
        [this, on_ack = std::move(on_ack), on_cancel = std::move(on_cancel)](auto op_index) {
            if (!op_index || *op_index != 1) {
                if (on_cancel) {
                    on_cancel();
                }
                return;
            }

            // nothing to ask while the fix has no working implementation.
            if (!detail::IsDowngradeFixAvailable()) {
                on_ack(false);
                return;
            }

            // apply the configured downgrade-fix policy.
            switch (m_downgrade_fix_mode.Get()) {
                case DowngradeFixMode_Off:
                    on_ack(false);
                    break;
                case DowngradeFixMode_Automatic:
                    on_ack(true);
                    break;
                case DowngradeFixMode_Optional:
                default: {
                    const std::string msg = "Apply downgrade fix?\n\nThis stages TegraExplorer downgrade fix to delete system save 8000000000000073 after install.\n\nChoose No to install without it."_i18n;
                    App::Push<OptionBox>(msg, "No"_i18n, "Yes"_i18n, 1,
                        [on_ack, on_cancel](auto fix_index) {
                            if (!fix_index) {
                                if (on_cancel) {
                                    on_cancel();
                                }
                                return;
                            }
                            on_ack(*fix_index == 1);
                        });
                    break;
                }
            }
        });

    return true;
}

void Menu::PromptInstallFirmware(const std::string& display_name, const fs::FsPath& path, std::optional<bool> acked_downgrade_fix, std::optional<fs::FsPath> origin_zip, bool is_manual_folder) {
    auto validation = std::make_shared<FirmwareValidation>();
    App::Push<ProgressBox>(0, "Validating"_i18n, display_name,
        [validation, path](auto pbox) -> Result {
            pbox->NewTransfer("Validating firmware contents..."_i18n);
            return detail::ValidateFirmware(validation.get(), path);
        },
        [this, display_name, path, validation, acked_downgrade_fix, origin_zip, is_manual_folder](Result rc) {
            if (R_FAILED(rc)) {
                if (origin_zip) {
                    detail::CleanupManualFirmwareStaging();
                }
                auto message = "Firmware validation failed"_i18n;
                // FS "data corrupted" (2002-4000..4999): a file in the folder is damaged, say what to do
                if (R_MODULE(rc) == Module_Fs && R_DESCRIPTION(rc) >= 4000 && R_DESCRIPTION(rc) <= 4999) {
                    message += "\n" + "This folder does not contain a valid Nintendo Switch firmware package. Select the folder with the .nca files inside, or download the firmware again."_i18n;
                }
                App::PushErrorBox(rc, message);
                return;
            }

            const auto version = detail::FormatFirmwareVersion(validation->info.version);
            // every install path (list, manual folder, manual zip, file browser) ends here: the one place that knows the real version
            if (!IsFirmwareSupported(version)) {
                if (origin_zip) {
                    detail::CleanupManualFirmwareStaging();
                }
                PromptKefirThenFirmware(version);
                return;
            }
            // the user already chose to update: no further question, install right away.
            const bool use_exfat = validation->info.exfat_supported &&
                                   R_SUCCEEDED(validation->validation.exfat_result);
            auto prompt_install_confirm = [this, display_name, path, origin_zip, is_manual_folder, use_exfat](bool apply_fix) {
                InstallFirmware(display_name, path, apply_fix, origin_zip, is_manual_folder, use_exfat);
            };

            // the downgrade warning/fix is only relevant when installing a LOWER firmware.
            if (!IsDowngrade(version)) {
                prompt_install_confirm(false);
                return;
            }

            // downloaded firmware already warned before fetching it, so
            // the warning is not repeated here.
            if (acked_downgrade_fix.has_value()) {
                prompt_install_confirm(*acked_downgrade_fix);
                return;
            }

            // manual install or initially unknown download: warn immediately after validation.
            if (!PromptDowngradeAck(version, "Continue"_i18n,
                    [prompt_install_confirm](bool apply_fix) {
                        prompt_install_confirm(apply_fix);
                    },
                    [origin_zip]() {
                        if (origin_zip) {
                            detail::CleanupManualFirmwareStaging();
                        }
                    })) {
                prompt_install_confirm(false);
            }
        });
}

void Menu::InstallFirmware(const std::string& display_name, const fs::FsPath& path, bool apply_downgrade_fix, std::optional<fs::FsPath> origin_zip, bool is_manual_folder, std::optional<bool> known_use_exfat) {
    auto fix = std::make_shared<DowngradeFixResult>();

    App::Push<ProgressBox>(0, "Updating Firmware"_i18n, display_name,
        [path, apply_downgrade_fix, fix, is_manual_folder, known_use_exfat](auto pbox) -> Result {
            bool use_exfat = false;
            if (known_use_exfat.has_value()) {
                use_exfat = *known_use_exfat;
            } else {
                FirmwareValidation validation{};
                R_TRY(detail::ValidateFirmware(&validation, path));
                use_exfat = validation.info.exfat_supported &&
                            R_SUCCEEDED(validation.validation.exfat_result);
            }
            return detail::InstallValidatedFirmware(pbox, use_exfat, path, apply_downgrade_fix, fix.get(), is_manual_folder);
        },
        [path, apply_downgrade_fix, fix, origin_zip, is_manual_folder](Result rc) {
            if (rc == Result_TransferCancelled) {
                if (origin_zip) {
                    detail::CleanupManualFirmwareStaging();
                }
                return;
            }
            if (R_FAILED(rc)) {
                if (origin_zip) {
                    detail::CleanupManualFirmwareStaging();
                }
                App::PushErrorBox(rc, "Firmware update failed"_i18n);
                return;
            }

            // the firmware is installed: reboot without asking (there is no way back).
            // Only a failed theme cleanup is shown first, because it needs manual action.
            auto do_reboot = [apply_downgrade_fix, fix]() {
                if (apply_downgrade_fix && fix->staged) {
                    fs::FsPath te_bin;
                    if (utils::findTegraExplorerPayload(te_bin) &&
                        utils::rebootToPayload(static_cast<const char*>(te_bin))) {
                        return;
                    }
                }
                if (const Result reboot_rc = utils::requestForcedReboot(); R_FAILED(reboot_rc)) {
                    App::PushErrorBox(reboot_rc, "Failed to reboot"_i18n);
                }
            };
            auto prompt_reboot = [fix, do_reboot]() {
                if (!fix->cleanup_failed) {
                    do_reboot();
                    return;
                }
                App::Push<OptionBox>(
                    "WARNING: Failed to remove custom themes and translations! Incompatible themes or translations can cause Atmosphere error 2162-0002 on reboot. Remove them manually before booting the new firmware."_i18n,
                    "Later"_i18n, "Reboot"_i18n, 1,
                    [do_reboot](auto op_index) {
                        if (op_index && *op_index == 1) {
                            do_reboot();
                        }
                    });
            };

            if (ShouldPromptManualFolderCleanup(is_manual_folder, R_SUCCEEDED(rc), rc == Result_TransferCancelled)) {
                const auto folder = path;
                App::Push<OptionBox>(
                    "Delete firmware folder?"_i18n,
                    "Keep"_i18n, "Delete"_i18n, 0,
                    [folder, prompt_reboot = std::move(prompt_reboot)](auto op_index) {
                        if (ShouldExecuteFolderDeletion(op_index)) {
                            const auto valid_folder = ValidateManualFirmwareFolder(folder.s);
                            Result del_rc = 0;
                            if (!valid_folder) {
                                del_rc = FsError_PathNotFound;
                            } else {
                                fs::FsNativeSd fs;
                                del_rc = fs.GetFsOpenResult();
                                if (R_SUCCEEDED(del_rc)) {
                                    const fs::FsPath target{*valid_folder};
                                    if (fs.DirExists(target)) {
                                        del_rc = fs.DeleteDirectoryRecursively(target);
                                    } else {
                                        del_rc = FsError_PathNotFound;
                                    }
                                    if (R_SUCCEEDED(del_rc)) {
                                        del_rc = fs.Commit();
                                    }
                                }
                            }

                            prompt_reboot();
                            if (R_FAILED(del_rc)) {
                                App::PushErrorBox(del_rc, "Failed to delete firmware folder"_i18n);
                            }
                            return;
                        }

                        prompt_reboot();
                    });
            } else if (origin_zip) {
                const auto zip = *origin_zip;
                std::string zip_name = zip.s;
                if (const auto slash = zip_name.find_last_of('/'); slash != std::string::npos) {
                    zip_name = zip_name.substr(slash + 1);
                }
                std::string zip_msg = "Delete original firmware archive?\n\n"_i18n + zip_name;
                App::Push<OptionBox>(
                    zip_msg,
                    "Keep"_i18n, "Delete"_i18n, 0,
                    [zip, prompt_reboot = std::move(prompt_reboot)](auto op_index) {
                        if (op_index && *op_index == 1) {
                            fs::FsNativeSd fs;
                            if (R_SUCCEEDED(fs.GetFsOpenResult())) {
                                if (fs.FileExists(zip)) {
                                    fs.DeleteFile(zip);
                                    fs.Commit();
                                }
                            }
                        }
                        prompt_reboot();
                    });
            } else {
                prompt_reboot();
            }
        }, false);
}

void Menu::PromptKefirThenFirmware(const std::string& target_version) {
    UpdaterEntry kefir_entry;
    // only a NEWER Kefir can help: the installed one does not support the firmware
    if (!FindKefirUpdate(kefir_entry) || !IsKefirUpdate(kefir_entry)) {
        App::Push<ErrorBox>("Firmware"_i18n + " " + target_version + ": " + "the current Kefir does not support it, and no newer Kefir was found. Do not update the firmware yet: the console may not start."_i18n);
        return;
    }

    App::Push<OptionBox>(
        detail::FirmwareUnsupportedReason(target_version, m_supported_firmware),
        "Cancel"_i18n, "Update Kefir"_i18n, 1,
        [this, kefir_entry, target_version](auto op_index) {
            if (!op_index || *op_index != 1) {
                return;
            }

            // the wish is remembered only after Kefir is really on the card (not enough space, a failed
            // download or Stop leave no file and no notice); then the console reboots and the Hub offers the firmware again
            InstallKefir(kefir_entry, [target_version]() {
                fs::FsNativeSd sd;
                sd.CreateDirectoryRecursively("/config/kefir");
                if (auto* f = std::fopen(PENDING_FIRMWARE_PATH, "w")) {
                    const auto text = fwguard::FormatPending(target_version);
                    std::fwrite(text.data(), 1, text.size(), f);
                    std::fclose(f);
                }
                account_restore::ArmReopenHubHint("Kefir is updated. Open Kefir Hub to update the firmware."_i18n, false);
                if (const Result reboot_rc = utils::requestForcedReboot(); R_FAILED(reboot_rc)) {
                    App::PushErrorBox(reboot_rc, "Failed to reboot"_i18n);
                }
            });
        });
}

void ResumeFirmwareAfterKefir() {
    std::string text;
    if (auto* f = std::fopen(PENDING_FIRMWARE_PATH, "r")) {
        char buf[64]{};
        std::fread(buf, 1, sizeof(buf) - 1, f);
        std::fclose(f);
        text = buf;
    }
    const auto pending = fwguard::ParsePending(text);
    if (pending.empty()) {
        return;
    }
    std::remove(PENDING_FIRMWARE_PATH);

    if (fwguard::ResumeAfterKefirUpdate(pending, detail::ReadCurrentKefirSupportedFirmware()) == fwguard::Resume::Offer) {
        App::Push<OptionBox>(
            "Firmware"_i18n + " " + pending + ": " + "Kefir is updated and now supports this firmware. You can update it in the Firmware tab."_i18n,
            "OK"_i18n);
    } else {
        App::Push<ErrorBox>("Firmware"_i18n + " " + pending + ": " + "this Kefir still does not support it. Do not update the firmware yet: the console may not start."_i18n);
    }
}

} // namespace sphaira::ui::menu::kefir
