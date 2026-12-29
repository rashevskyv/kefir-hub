#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/settings/settings_sources.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "ui/menus/settings/settings_tweaks.hpp"
#include "ui/menus/settings/settings_fancurve.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/file_picker.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/l_button.hpp"
#include "ui/menus/save/save_locations.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/nvg_util.hpp"
#include "ui/first_run_hint.hpp"
#include "ui/option_box.hpp"
#include "ui/about_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/screensaver.hpp"
#include "ui/steamgriddb_icon.hpp"
#include "app.hpp"
#include "report/report.hpp"
#include "auto_update.hpp"
#include "evman.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "swkbd.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

auto LanguageValue() -> std::string {
    const auto* def = i18n::FindLanguageByCode(App::GetLanguage());
    if (def) {
        return def->name;
    }
    return "English";
}

auto TextScrollSpeedValue() -> std::string {
    const auto index = ClampIndex(App::GetTextScrollSpeed(), static_cast<long>(TEXT_SCROLL_SPEED_ITEMS.size()));
    return i18n::get(TEXT_SCROLL_SPEED_ITEMS[index]);
}

auto ThemeValue() -> std::string {
    const auto themes = App::GetThemeMetaList();
    if (themes.empty()) {
        return "None";
    }

    const auto index = std::clamp<s64>(App::GetThemeIndex(), 0, static_cast<s64>(themes.size() - 1));
    return themes[index].name;
}

namespace {

auto BuildDeveloperItems() -> std::vector<SettingsItem> {
    return {
        MakeBoolItem("Logging"_i18n, "Write logs to /config/kefir/log.txt."_i18n, App::GetLogEnable, App::SetLogEnable),
        MakeBoolItem("Scripted input"_i18n, "Debug: press buttons from /config/kefir/demo/input.txt (one name per line: A, B, Up...; wait N; dump writes the open screens to state.txt)."_i18n, App::GetScriptInput, App::SetScriptInput),
    };
}

} // namespace

void Menu::BuildCategories() {
    m_categories = {
        {
            "General"_i18n,
            "Language, timing and application flow."_i18n,
            {
                { "Language"_i18n, "Select the active interface language."_i18n, LanguageValue, [](){
                    App::OpenLanguageSelectDialog(false);
                }},
                MakeBoolItem("12 Hour Time"_i18n, "Use 12 hour clock format."_i18n, App::Get12HourTimeEnable, App::Set12HourTimeEnable),
                MakeBoolItem("Clock sync"_i18n, "Correct the console clock from an internet time server in the background."_i18n, App::GetNtpEnable, App::SetNtpEnable),
                { "L button on the main screen"_i18n, "Open a menu or start an action with L on the main screen. R still opens Tools."_i18n, [](){
                    const auto name = l_button::Label();
                    return name.empty() ? "Off"_i18n : name;
                }, l_button::OpenPicker },
                { "Show first-run hints again"_i18n, "Show the one-time hints for the main screen, Tools and Kefir Settings again."_i18n, [](){ return std::string{}; }, [](){
                    hint::ResetAll();
                    App::Notify("The hints will show again."_i18n);
                }},
            }
        },
        {
            "Appearance"_i18n,
            "Theme and visual options."_i18n,
            {
                { "Theme"_i18n, "Select the active Kefir Hub theme."_i18n, ThemeValue, [](){
                    const auto themes = App::GetThemeMetaList();
                    if (!themes.empty()) {
                        PopupList::Items items;
                        for (const auto& theme : themes) {
                            items.push_back(theme.name);
                        }
                        App::Push<PopupList>("Theme"_i18n, std::move(items), [](std::optional<s64> op_index){
                            if (op_index) {
                                App::SetTheme(*op_index);
                            }
                        }, App::GetThemeIndex());
                    }
                }},
                MakeBoolItem("Animated background (Onyx)"_i18n, "", App::GetAnimatedBackgroundEnable, App::SetAnimatedBackgroundEnable),
                MakeBoolItem("Animated waves"_i18n, "Enable animated background waves in the bottom bar."_i18n, App::GetAnimatedWavesEnable, App::SetAnimatedWavesEnable),
                MakeBoolItem("Switch 2 cursor"_i18n, "Draw the selection cursor as a turning four colour ring, like on Switch 2."_i18n, App::GetSwitch2Cursor, App::SetSwitch2Cursor),
                { "Text scroll speed"_i18n, "Select how fast long labels scroll."_i18n, TextScrollSpeedValue, [](){
                    PopupList::Items items;
                    for (const auto& speed : TEXT_SCROLL_SPEED_ITEMS) {
                        items.push_back(i18n::get(speed));
                    }
                    App::Push<PopupList>("Text scroll speed"_i18n, std::move(items), [](std::optional<s64> op_index){
                        if (op_index) {
                            App::SetTextScrollSpeed(*op_index);
                        }
                    }, App::GetTextScrollSpeed());
                }},
                MakeFolderItem("Screensaver"_i18n, "When the screensaver starts and what it shows."_i18n, BuildScreensaverItems),
                MakeFolderItem("Screen during long work"_i18n, "What Minus and idle time do while a long task runs."_i18n, BuildLongWorkScreenItems),
            }
        },
#ifndef __SWITCH2__ // Switch 2: no game install and no game dump
        {
            "Games"_i18n,
            "Installing and dumping games."_i18n,
            BuildGamesCategoryItems(),
        },
#endif
        {
            "Saves"_i18n,
            "What the Saves menu shows, and where backups go."_i18n,
            BuildSavesCategoryItems(),
        },
        {
            "Homebrew"_i18n,
            "Homebrew search paths and application options."_i18n,
            {
                MakeFolderItem("Program folders"_i18n, "Manage custom folders scanned for homebrew applications."_i18n, BuildHomebrewSearchPathsItems),
#ifndef __SWITCH2__ // forwarders are installed titles: no install on Switch 2
                MakeFolderItem("Forwarders"_i18n, "Defaults baked into forwarders you create: address space, profile selection, capture and svcDebug."_i18n, BuildForwarderItems),
#endif
                MakeBoolItem("Replace hbmenu on exit"_i18n, "Replace /hbmenu.nro with Kefir Hub on exit."_i18n, App::GetReplaceHbmenuEnable, App::SetReplaceHbmenuEnable),
            }
        },
        {
            "PC access"_i18n,
            "Servers that let a PC reach this console."_i18n,
            BuildPcAccessCategoryItems(),
        },
        {
            "Sources"_i18n,
            "Storage and network locations to browse and install from."_i18n,
            BuildSourcesCategoryItems(this)
        },
        {
            "About Hub"_i18n,
            "Version, updates and restart."_i18n,
            {
                { "About"_i18n, "View application version and changelog."_i18n, [](){ return "v" + std::string(APP_VERSION); }, [](){
                    App::Push<AboutBox>();
                }},
                MakeFolderItem("Auto-update"_i18n, "When and how new versions are installed."_i18n, BuildAutoUpdateItems),
                // the config key says "disabled", the row says what happens: On = reports are sent
                MakeBoolItem("Send error reports"_i18n, "Kefir Hub sends the developer a report about an unexpected error: the error, the versions and the end of the log. Private data is removed first. Turn this off to send nothing."_i18n,
                    [](){ return !report::IsDisabled(); },
                    [](bool on){ report::SetDisabled(!on); }),
                MakeFolderItem("For developers"_i18n, "Logging and scripted input for debugging."_i18n, BuildDeveloperItems),
                { "Restart Kefir Hub"_i18n, "Close and reopen the application."_i18n, [](){ return std::string{}; }, [](){
                    App::ExitRestart();
                }},
                { "Exit"_i18n, "Close Kefir Hub."_i18n, [](){ return std::string{}; }, [](){
                    App::Exit();
                }},
            }
        },
    };
}

} // namespace sphaira::ui::menu::settings
