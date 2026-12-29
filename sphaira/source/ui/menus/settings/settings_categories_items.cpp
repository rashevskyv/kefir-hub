#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/settings/settings_sources.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/file_picker.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/save/save_locations.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/about_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/screensaver.hpp"
#include "ui/steamgriddb_icon.hpp"
#include "app.hpp"
#include "forwarder_choices.hpp"
#include "auto_update.hpp"
#include "evman.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "swkbd.hpp"
#include "ftpsrv_helper.hpp"

#include <algorithm>
#include "ui/menus/kefir/kefir_apps_auto.hpp"
#include <array>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

auto AutoUpdateModeLabel(long mode) -> std::string {
    switch (mode) {
        case 0: return "Off"_i18n;
        case 1: return "Silent"_i18n;
        case 2: return "Ask"_i18n;
        default: return "Silent"_i18n;
    }
}

auto AutoUpdateModeDescription(long mode) -> std::string {
    switch (mode) {
        case 0: return "Don't check for updates."_i18n;
        case 1: return "Download in the background. Next launch uses the new version."_i18n;
        case 2: return "Popup when a new version is found. Later, skip this version, or update now."_i18n;
        default: return AutoUpdateModeDescription(1);
    }
}

auto BuildAutoUpdateItems() -> std::vector<SettingsItem> {
    const auto mode = App::GetAutoUpdateMode();
    std::vector<SettingsItem> items = {
        { "When to install"_i18n, AutoUpdateModeDescription(mode), [](){
            return AutoUpdateModeLabel(App::GetAutoUpdateMode());
        }, [](){
            PopupList::Items choices = {
                "Off"_i18n,
                "Silent"_i18n,
                "Ask"_i18n,
            };
            App::Push<PopupList>("Auto-update"_i18n, std::move(choices), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetAutoUpdateMode(*op_index);
                }
            }, App::GetAutoUpdateMode());
        }},
    };

    // the apps and folders of Updater -> Apps (not the Hub): their own switch, Off until the user turns it on
    items.push_back({
        "Apps and folders"_i18n,
        "Check the apps and the GitHub folders of the Updater at the start. Off: never. Silent: update them without asking. Ask: a list with Later, Skip this update and Update."_i18n,
        [](){
            return AutoUpdateModeLabel(kefir::AppsUpdateMode());
        }, [](){
            PopupList::Items choices = {
                "Off"_i18n,
                "Silent"_i18n,
                "Ask"_i18n,
            };
            App::Push<PopupList>("Apps and folders"_i18n, std::move(choices), [](std::optional<s64> op_index){
                if (op_index) {
                    kefir::SetAppsUpdateMode(*op_index);
                }
            }, kefir::AppsUpdateMode());
        }});

    const auto skipped = App::GetAutoUpdateSkip();
    if (!skipped.empty()) {
        items.push_back({
            "Skipped version"_i18n,
            "Tap to ask about this version again."_i18n,
            [](){ return App::GetAutoUpdateSkip(); },
            [](){ App::SetAutoUpdateSkip(""); },
        });
    }

    return items;
}

auto BuildHomebrewSearchPathsItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(SettingsItem{
        "Add folder"_i18n,
        "Pick a folder on the microSD card to add as a homebrew search path."_i18n,
        [](){ return std::string{}; },
        [](){
            App::Push<filepicker::Menu>(
                filepicker::LocationCallback{[](const fs::FsPath& path, const filepicker::FsEntry& fs_entry) -> bool {
                    if (fs_entry.type != filepicker::FsType::Sd) {
                        App::Notify("Only microSD folders can be used"_i18n);
                        return false;
                    }
                    if (!homebrew::AddSearchPath(path)) {
                        App::Notify("Failed to add Homebrew search path"_i18n);
                        return false;
                    }
                    App::Notify("Homebrew search path added."_i18n);
                    return true;
                }},
                std::vector<std::string>{},
                fs::FsPath{},
                true
            );
        },
        SettingsItemKind::Folder,
    });

    for (const auto& path_str : homebrew::GetSearchPaths()) {
        const fs::FsPath path{path_str};
        items.emplace_back(SettingsItem{
            path_str,
            "Custom homebrew search path. Select to remove."_i18n,
            [](){ return std::string{}; },
            [path](){
                const auto prompt = "Remove Homebrew Search Path?"_i18n + "\n\n" + path.toString();
                App::Push<OptionBox>(
                    prompt,
                    "Back"_i18n,
                    "Delete"_i18n,
                    0,
                    [path](auto op_index){
                        if (op_index && *op_index == 1) {
                            if (homebrew::RemoveSearchPath(path)) {
                                App::Notify("Homebrew search path removed."_i18n);
                            } else {
                                App::Notify("Failed to remove Homebrew search path"_i18n);
                            }
                        }
                    }
                );
            }
        });
    }

    return items;
}

auto BuildSaveBackupSearchPathsItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(SettingsItem{
        "Add folder"_i18n,
        "Pick a folder on the microSD card to add as a save backup search path."_i18n,
        [](){ return std::string{}; },
        [](){
            App::Push<filepicker::Menu>(
                filepicker::LocationCallback{[](const fs::FsPath& path, const filepicker::FsEntry& fs_entry) -> bool {
                    if (fs_entry.type != filepicker::FsType::Sd) {
                        App::Notify("Only microSD folders can be used"_i18n);
                        return false;
                    }
                    if (!save::AddBackupSearchPath(path)) {
                        App::Notify("Failed to add save backup search path"_i18n);
                        return false;
                    }
                    App::Notify("Save backup search path added."_i18n);
                    return true;
                }},
                std::vector<std::string>{},
                fs::FsPath{},
                true
            );
        },
        SettingsItemKind::Folder,
    });

    for (const auto& path_str : save::GetBackupSearchPaths()) {
        const fs::FsPath path{path_str};
        items.emplace_back(SettingsItem{
            path_str,
            "Custom save backup search path. Select to remove."_i18n,
            [](){ return std::string{}; },
            [path](){
                const auto prompt = "Remove Save Backup Search Path?"_i18n + "\n\n" + path.toString();
                App::Push<OptionBox>(
                    prompt,
                    "Back"_i18n,
                    "Delete"_i18n,
                    0,
                    [path](auto op_index){
                        if (op_index && *op_index == 1) {
                            if (save::RemoveBackupSearchPath(path)) {
                                App::Notify("Save backup search path removed."_i18n);
                            } else {
                                App::Notify("Failed to remove save backup search path"_i18n);
                            }
                        }
                    }
                );
            }
        });
    }

    return items;
}

auto BuildForwarderItems() -> std::vector<SettingsItem> {
    static constexpr const char* CPU_CORE_LABELS[] = { "3 cores", "4 cores" };
    static constexpr const char* SVC_DEBUG_LABELS[] = { "Automatic", "Enabled", "Disabled" };

    auto app = App::GetApp();
    std::vector<SettingsItem> items;

    items.emplace_back(MakeOptionItem("Ask every time"_i18n,
        "Open the forwarder editor when creating a forwarder instead of using the defaults below."_i18n,
        app->m_forwarder_ask));

    items.emplace_back(MakeHeader("Defaults"_i18n));

    items.emplace_back(SettingsItem{
        "Address space"_i18n,
        "How much virtual memory the app gets. Leave Automatic (39-bit). 42-bit is the widest, but such a forwarder may not start (it did not on 23.0.1); try it only on purpose. 36-bit: only if an old app does not start. 32-bit and 32-bit (no alias): only when the app itself asks for it (Wine-NX, Box64)."_i18n,
        [](){ return i18n::get(FORWARDER_ADDRESS_SPACE_LABELS[App::GetForwarderAddressSpace()]); },
        [](){
            PopupList::Items list;
            for (const auto& label : FORWARDER_ADDRESS_SPACE_LABELS) {
                list.push_back(i18n::get(label));
            }
            App::Push<PopupList>("Address space"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetForwarderAddressSpace(*op_index);
                }
            }, App::GetForwarderAddressSpace());
        }
    });

    items.emplace_back(SettingsItem{
        "CPU cores"_i18n,
        "CPU cores available to the forwarder. Default is 3 cores; 4 cores unlocks core 3 for demanding homebrew."_i18n,
        [](){ return i18n::get(CPU_CORE_LABELS[App::GetForwarderCpuCores() == 4 ? 1 : 0]); },
        [](){
            PopupList::Items list;
            for (const auto& label : CPU_CORE_LABELS) {
                list.push_back(i18n::get(label));
            }
            App::Push<PopupList>("CPU cores"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (!op_index) {
                    return;
                }
                if (*op_index == 1) {
                    App::Push<OptionBox>(
                        "Core 3 is shared with system services. Homebrew without proper thread affinity may cause lag or instability."_i18n,
                        "Cancel"_i18n, "Enable"_i18n, 0,
                        [](std::optional<s64> opt) {
                            if (opt && *opt == 1) {
                                App::SetForwarderCpuCores(4);
                            }
                        }
                    );
                } else {
                    App::SetForwarderCpuCores(3);
                }
            }, App::GetForwarderCpuCores() == 4 ? 1 : 0);
        }
    });

    items.emplace_back(MakeOptionItem("Profile selection"_i18n,
        "Prompt for a user profile when the forwarder is launched."_i18n,
        app->m_forwarder_profile_select));

    items.emplace_back(MakeOptionItem("Screenshots"_i18n,
        "Allow the capture button to take screenshots inside the forwarder."_i18n,
        app->m_forwarder_screenshot));

    items.emplace_back(SettingsItem{
        "Video capture"_i18n,
        "Allow holding the capture button to record video inside the forwarder. Requires screenshots."_i18n,
        [](){
            if (!App::GetApp()->m_forwarder_screenshot.Get()) {
                return "Off (needs screenshots)"_i18n;
            }
            return OnOff(App::GetApp()->m_forwarder_video_capture.Get());
        },
        [](){
            if (!App::GetApp()->m_forwarder_screenshot.Get()) {
                App::Notify("Enable screenshots first"_i18n);
                return;
            }
            auto& option = App::GetApp()->m_forwarder_video_capture;
            option.Set(!option.Get());
        }
    });

    items.emplace_back(SettingsItem{
        "svcDebug"_i18n,
        "Kernel debug permission for the forwarder. Automatic enables it on Atmosphere 1.8.0 and newer."_i18n,
        [](){ return i18n::get(SVC_DEBUG_LABELS[std::clamp<long>(App::GetApp()->m_forwarder_svc_debug.Get(), 0, 2)]); },
        [](){
            PopupList::Items list;
            for (const auto& label : SVC_DEBUG_LABELS) {
                list.push_back(i18n::get(label));
            }
            App::Push<PopupList>("svcDebug"_i18n, std::move(list), [](std::optional<s64> op_index){
                if (op_index) {
                    App::GetApp()->m_forwarder_svc_debug.Set(*op_index);
                }
            }, std::clamp<long>(App::GetApp()->m_forwarder_svc_debug.Get(), 0, 2));
        }
    });

    items.emplace_back(MakeHeader("Icons"_i18n));

    items.emplace_back(SettingsItem{
        "SteamGridDB API key"_i18n,
        "Personal key used to look up forwarder icons. Set it from a phone: the console shows a QR code and you paste the key there."_i18n,
        [](){ return ui::steamgriddb::GetApiKey().empty() ? "Not set"_i18n : "Set"_i18n; },
        [](){
            if (ui::steamgriddb::GetApiKey().empty()) {
                ui::steamgriddb::RequestApiKey();
                return;
            }

            App::Push<OptionBox>(
                "SteamGridDB API key"_i18n, "Back"_i18n, "Remove"_i18n, "Replace"_i18n, 2, [](auto op_index){
                    if (!op_index || *op_index == 0) {
                        return;
                    }
                    if (*op_index == 2) {
                        ui::steamgriddb::RequestApiKey();
                    } else {
                        ui::steamgriddb::SetApiKey("");
                        App::Notify("SteamGridDB key removed"_i18n);
                    }
                }
            );
        }
    });

    return items;
}

} // namespace sphaira::ui::menu::settings
