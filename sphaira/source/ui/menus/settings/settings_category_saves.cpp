#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/file_picker.hpp"
#include "ui/menus/save/save_locations.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/popup_list.hpp"
#include "app.hpp"
#include "evman.hpp"
#include "i18n.hpp"
#include "location.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

void AddSaveSyncLocationInteractive() {
    std::vector<std::string> before;
    for (const auto& loc : save::GetWebdavLocations()) {
        before.push_back(loc.name);
    }

    evman::push(evman::FunctionalEventData{[before](){
        filebrowser::AddNetworkLocationInteractive([before](){
            for (const auto& loc : save::GetWebdavLocations()) {
                if (std::find(before.cbegin(), before.cend(), loc.name) != before.cend()) {
                    continue;
                }

                App::SetWebdavUrl(loc.name);  // AddNetworkLocationInteractive opens the form itself
                return;
            }
        });
    }});
}

auto MakeSaveSyncLocationItem() -> SettingsItem {
    return {
        "Save sync location"_i18n,
        "Network location that save backups are uploaded to. Only WebDAV locations can be used."_i18n,
        [](){
            const auto name = App::GetWebdavUrlName();
            return name.empty() ? "None"_i18n : name;
        },
        [](){
            const auto locations = save::GetWebdavLocations();

            if (locations.empty()) {
                AddSaveSyncLocationInteractive();
                return;
            }

            PopupList::Items list;
            list.push_back("None"_i18n);

            s64 current = 0;
            for (size_t i = 0; i < locations.size(); i++) {
                list.push_back(locations[i].name);
                if (locations[i].name == App::GetWebdavUrlName()) {
                    current = static_cast<s64>(i) + 1;
                }
            }

            const auto add_index = static_cast<s64>(list.size());
            list.push_back("+ Add network location"_i18n);

            App::Push<PopupList>("Save sync location"_i18n, std::move(list), [locations, add_index](std::optional<s64> op_index){
                if (!op_index) {
                    return;
                }
                if (*op_index == add_index) {
                    AddSaveSyncLocationInteractive();
                } else if (!*op_index) {
                    App::SetWebdavUrl("");
                } else {
                    App::SetWebdavUrl(locations[*op_index - 1].name);
                }
            }, current);
        }
    };
}

void PickSaveDefaultLocationFolder() {
    App::Push<filepicker::Menu>(
        filepicker::LocationCallback{[](const fs::FsPath& path, const filebrowser::FsEntry& fs_entry) -> bool {
            const auto backup_root = save::NormalizeBackupRoot(path, fs_entry);
            const auto is_stdio = fs_entry.type == filebrowser::FsType::Stdio;
            const save::RecentBackupDir recent{
                is_stdio,
                is_stdio ? fs_entry.root.toString() : "",
                fs_entry.name.toString(),
                backup_root,
            };
            save::PushRecentBackupDir(recent);
            App::SetSaveDefaultLocation(save::MakeLocationKey(recent));
            return true;
        }},
        std::vector<std::string>{},
        fs::FsPath{},
        true
    );
}

namespace {

auto BuildServerCopyItems() -> std::vector<SettingsItem> {
    return {
        MakeSaveSyncLocationItem(),
        MakeBoolItem("Auto-sync after backup"_i18n, "Shared with Backup: upload every new backup, manual or automatic, to the save sync location."_i18n, App::GetSaveAutosync, App::SetSaveAutosync),
        MakeUploadAutoBackupsItem(),
        MakeBoolItem("Include remote backups"_i18n, "When restoring, also list backups that exist on WebDAV but not on this console."_i18n, App::GetSaveRestoreIncludeRemote, App::SetSaveRestoreIncludeRemote),
    };
}

auto BuildSaveShownItems() -> std::vector<SettingsItem> {
    return {
        MakeBoolItem("Installed game saves"_i18n, "Show saves belonging to games that are currently installed."_i18n, App::GetSaveShowInstalled, App::SetSaveShowInstalled),
        MakeBoolItem("Deleted game saves"_i18n, "Show orphaned saves whose game is no longer installed."_i18n, App::GetSaveShowDeleted, App::SetSaveShowDeleted),
        MakeBoolItem("Backups"_i18n, "Show a tile for every game that has a save backup on the SD card."_i18n, App::GetSaveShowBackups, App::SetSaveShowBackups),
    };
}

} // namespace

auto BuildSavesCategoryItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(SettingsItem{
        "Default location"_i18n,
        "Storage used for Backup and Restore unless you pick another."_i18n,
        [](){
            const auto key = App::GetSaveDefaultLocation();
            const auto choices = save::ListBackupLocationChoices();
            if (key.empty() && !choices.empty()) {
                return choices.front().label;
            }
            for (const auto& c : choices) {
                if (c.key == key) {
                    return c.label;
                }
            }
            return save::MakeSdLocationLabel(save::DEFAULT_BACKUP_ROOT);
        },
        [](){
            const auto choices = save::ListBackupLocationChoices();
            PopupList::Items list;
            s64 current = 0;
            const auto key = App::GetSaveDefaultLocation();
            for (size_t i = 0; i < choices.size(); i++) {
                list.push_back(choices[i].label);
                if (!key.empty() && choices[i].key == key) {
                    current = static_cast<s64>(i);
                }
            }
            const auto picker_index = static_cast<s64>(list.size());
            list.push_back("Choose Folder..."_i18n);

            App::Push<PopupList>("Default location"_i18n, std::move(list), [choices, picker_index](std::optional<s64> op_index){
                if (!op_index) {
                    return;
                }
                if (*op_index == picker_index) {
                    PickSaveDefaultLocationFolder();
                    return;
                }
                if (*op_index >= 0 && *op_index < static_cast<s64>(choices.size())) {
                    App::SetSaveDefaultLocation(choices[static_cast<size_t>(*op_index)].key);
                }
            }, current);
        }
    });
    items.emplace_back(MakeBoolItem("Compress backup"_i18n, "Save backups as compressed ZIP archives to reduce disk space."_i18n, App::GetSaveCompressBackup, App::SetSaveCompressBackup));
    items.emplace_back(MakeFolderItem("Auto backup"_i18n, "Copy changed saves on each Hub start, size limit and excluded games."_i18n, BuildAutoBackupItems));
    items.emplace_back(MakeFolderItem("Server copies"_i18n, "Upload backups to a network location and list the ones stored there."_i18n, BuildServerCopyItems));
    items.emplace_back(MakeFolderItem("What to show"_i18n, "Which games and backups the Saves menu lists."_i18n, BuildSaveShownItems));
    items.emplace_back(MakeFolderItem("Backup folders"_i18n, "Manage custom folders scanned for save backups."_i18n, BuildSaveBackupSearchPathsItems));

    return items;
}

} // namespace sphaira::ui::menu::settings
