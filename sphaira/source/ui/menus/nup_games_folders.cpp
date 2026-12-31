// Switch 2: where Games from files looks for games, and the page that shows and changes the user's own
// folders ("[game_folders] path_N" in the Hub's config).

#include "ui/menus/nup_games.hpp"
#include "ui/menus/file_picker.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/settings_menu.hpp"
#include "ui/popup_list.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "nup_launch.hpp"

#include <minIni.h>

#include <algorithm>
#include <cstdio>

namespace sphaira::ui::menu::nup_games {
namespace {

constexpr const char* SECTION = "game_folders";

bool Save(const std::vector<std::string>& list) {
    if (!ini_puts(SECTION, nullptr, nullptr, App::CONFIG_PATH)) {
        return false;
    }
    for (std::size_t i = 0; i < list.size(); i++) {
        char key[32];
        std::snprintf(key, sizeof(key), "path_%zu", i);
        if (!ini_puts(SECTION, key, list[i].c_str(), App::CONFIG_PATH)) {
            return false;
        }
    }
    return true;
}

bool OnCard(const std::string& folder) {
    return fs::FsNativeSd{}.DirExists(fs::FsPath{folder});
}

void OpenInBrowser(const std::string& folder) {
    if (!OnCard(folder)) {
        App::Notify("Not found"_i18n);
        return;
    }
    constexpr filebrowser::FsEntry sd{"microSD card", "/", filebrowser::FsType::Sd};
    App::Push<filebrowser::Menu>(MenuFlag_None, sd, fs::FsPath{folder});
}

// picks a new folder, or with `old` another one to take its place
void PickFolder(const std::string& old) {
    fs::FsPath start{};
    if (!old.empty() && OnCard(old)) {
        start = old;
    }
    App::Push<filepicker::Menu>(filepicker::LocationCallback{[old](const fs::FsPath& path, const filepicker::FsEntry& entry) -> bool {
        const std::string folder = path.s;
        const auto list = GameFolders();
        std::string refused;
        if (entry.type != filepicker::FsType::Sd) {
            refused = "Only microSD folders can be used"_i18n;
        } else if (folder == "/") {
            refused = "Choose a folder, not the whole microSD card."_i18n;
        } else if (nup_launch::AlwaysSearched(folder)) {
            refused = "Games are already searched here."_i18n;
        } else if (std::ranges::any_of(list, [&folder](const std::string& f) { return path::EqualsIC(f, folder); })) {
            refused = "Already in the list."_i18n;
        }
        if (!refused.empty()) {
            App::Notify(refused);
            return false; // the picker stays open
        }
        auto changed = list;
        const bool ok = old.empty() ? nup_launch::SetFolder(changed, folder, true) : nup_launch::ReplaceFolder(changed, old, folder);
        if (!ok || !Save(changed)) {
            App::Notify("Failed to save the folders"_i18n);
            return false;
        }
        App::Notify("Games are now searched in: "_i18n + folder);
        return true;
    }}, std::vector<std::string>{}, start, true);
}

void FolderActions(const std::string& folder) {
    App::Push<PopupList>(folder, PopupList::Items{"Open in file browser"_i18n, "Change folder"_i18n, "Remove from the list"_i18n},
        [folder](std::optional<s64> op) {
            if (!op) {
                return;
            }
            if (*op == 0) {
                OpenInBrowser(folder);
            } else if (*op == 1) {
                PickFolder(folder);
            } else if (SetGameFolder(folder, false)) {
                App::Notify("Games are no longer searched in: "_i18n + folder);
            }
        });
}

auto BuildFolderItems() -> std::vector<settings::SettingsItem> {
    using settings::SettingsItem;
    using Kind = settings::SettingsItemKind;
    fs::FsNativeSd sd;
    std::vector<SettingsItem> items;

    items.push_back({"Add folder"_i18n, "Open the folder with your games and press Y."_i18n, {}, [] { PickFolder({}); }, Kind::Folder});
    const auto own = GameFolders();
    for (const auto& folder : own) {
        const bool found = sd.DirExists(fs::FsPath{folder});
        items.push_back({folder, "Your folder. Select it to change it or remove it from the list. Its files stay on the card."_i18n,
            [found] { return found ? std::string{} : "Not found"_i18n; }, [folder] { FolderActions(folder); }, Kind::Folder});
    }

    bool header{};
    for (const auto& folder : StandardFolders(sd)) {
        // one the user also added is listed above already
        if (!sd.DirExists(fs::FsPath{folder}) || std::ranges::any_of(own, [&folder](const std::string& f) { return path::EqualsIC(f, folder); })) {
            continue;
        }
        if (!header) {
            items.push_back({"ALWAYS SEARCHED"_i18n, {}, {}, {}, Kind::Header});
            header = true;
        }
        items.push_back({folder, "Kefir Hub always searches this folder. Select it to open it."_i18n, {},
            [folder] { OpenInBrowser(folder); }, Kind::Folder});
    }
    return items;
}

} // namespace

auto StandardFolders(fs::FsNativeSd& sd) -> std::vector<std::string> {
    std::vector<std::string> out(std::begin(nup_launch::SCAN_ROOTS), std::end(nup_launch::SCAN_ROOTS));
    std::vector<u8> cfg;
    if (R_SUCCEEDED(sd.read_entire_file(fs::FsPath{nup_launch::NLAUNCHER_CFG}, cfg))) {
        auto folder = nup_launch::NLauncherGamesFolder({reinterpret_cast<const char*>(cfg.data()), cfg.size()});
        if (const auto dir = path::SdFolderFromConfigValue(folder)) {
            folder = *dir;
        }
        // often one of the folders above: the page must not show it twice
        if (!folder.empty() && !nup_launch::AlwaysSearched(folder)) {
            out.push_back(std::move(folder));
        }
    }
    return out;
}

auto GameFolders() -> std::vector<std::string> {
    std::vector<std::string> out;
    ini_browse([](const mTCHAR* section, const mTCHAR*, const mTCHAR* value, void* user) -> int {
        if (section && value && path::EqualsIC(section, SECTION)) {
            nup_launch::SetFolder(*static_cast<std::vector<std::string>*>(user), value, true);
        }
        return 1;
    }, &out, App::CONFIG_PATH);
    return out;
}

bool SetGameFolder(const std::string& folder, bool add) {
    auto list = GameFolders();
    return nup_launch::SetFolder(list, folder, add) && Save(list);
}

void OpenGameFolders() {
    App::Push<settings::OpenPakMenu>("Game folders"_i18n, BuildFolderItems);
}

} // namespace sphaira::ui::menu::nup_games
