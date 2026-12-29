#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "control_patch.hpp"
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
#include "web.hpp"
#include "haze_helper.hpp"
#include "auto_update.hpp"
#include "evman.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "swkbd.hpp"
#include "ui/menus/update_choice.hpp"

#include <algorithm>
#include <array>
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

// Upload connections: one table for the value text and the popup. Stored values: 0 Off, 2/3/4/6, 7 Auto.
struct UploadConnsChoice {
    const char* label; // nullptr: Off (value 0) or Auto (value 7), translated when shown
    long value;
};

const std::array<UploadConnsChoice, 6>& UploadConnsChoices() {
    static const std::array<UploadConnsChoice, 6> choices{{
        {nullptr, 0}, {"2", 2}, {"3", 3}, {"4", 4}, {"6", 6}, {nullptr, 7},
    }};
    return choices;
}

std::string UploadConnsLabel(const UploadConnsChoice& c) {
    return c.label ? std::string{c.label} : (c.value == 0 ? "Off"_i18n : "Auto"_i18n);
}

// stored value -> table index; 5 (not offered) maps to 4, anything else is clamped like the server does
s64 UploadConnsIndex(long val) {
    if (val < 2) return 0;
    if (val >= 7) return 5;
    return val >= 5 ? val - 2 : val - 1; // 2->1, 3->2, 4->3, 5->3, 6->4
}

void Menu::BuildCategories() {
    [[maybe_unused]] auto* app = App::GetApp(); // only the Switch 1 Install and Dump lists use it

    m_categories = {
        {
            "General"_i18n,
            "Language, timing and application flow."_i18n,
            {
                MakeFolderItem("Auto-update"_i18n, "When and how new versions are installed."_i18n, BuildAutoUpdateItems),
                { "Language"_i18n, "Select the active interface language."_i18n, LanguageValue, [](){
                    App::OpenLanguageSelectDialog(false);
                }},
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
                { "L button on the main screen"_i18n, "Open a menu or start an action with L on the main screen. R still opens Tools."_i18n, [](){
                    const auto name = l_button::Label();
                    return name.empty() ? "Off"_i18n : name;
                }, l_button::OpenPicker },
                MakeBoolItem("12 Hour Time"_i18n, "Use 12 hour clock format."_i18n, App::Get12HourTimeEnable, App::Set12HourTimeEnable),
                MakeBoolItem("Clock sync"_i18n, "Correct the console clock from an internet time server in the background."_i18n, App::GetNtpEnable, App::SetNtpEnable),
                MakeBoolItem("Logging"_i18n, "Write logs to /config/kefir/log.txt."_i18n, App::GetLogEnable, App::SetLogEnable),
                MakeBoolItem("Do not send error reports"_i18n, "Kefir Hub sends the developer a report about an unexpected error: the error, the versions and the end of the log. Private data is removed first. Turn this on to send nothing."_i18n, report::IsDisabled, report::SetDisabled),
                MakeBoolItem("Scripted input"_i18n, "Debug: press buttons from /config/kefir/demo/input.txt (one name per line: A, B, Up...; wait N; dump writes the open screens to state.txt)."_i18n, App::GetScriptInput, App::SetScriptInput),
                { "Show first-run hints again"_i18n, "Show the one-time hints for the main screen, Tools and Kefir Settings again."_i18n, [](){ return std::string{}; }, [](){
                    hint::ResetAll();
                    App::Notify("The hints will show again."_i18n);
                }},
                { "About"_i18n, "View application version and changelog."_i18n, [](){ return "v" + std::string(APP_VERSION); }, [](){
                    App::Push<AboutBox>();
                }},
                { "Restart Kefir Hub"_i18n, "Close and reopen the application."_i18n, [](){ return std::string{}; }, [](){
                    App::ExitRestart();
                }},
                { "Exit"_i18n, "Close Kefir Hub."_i18n, [](){ return std::string{}; }, [](){
                    App::Exit();
                }},
            }
        },
        {
            "Homebrew"_i18n,
            "Homebrew search paths and application options."_i18n,
            {
                MakeFolderItem("Homebrew Search Paths"_i18n, "Manage custom folders scanned for homebrew applications."_i18n, BuildHomebrewSearchPathsItems),
#ifndef __SWITCH2__ // forwarders are installed titles: no install on Switch 2
                MakeFolderItem("Forwarders"_i18n, "Defaults baked into forwarders you create: address space, profile selection, capture and svcDebug."_i18n, BuildForwarderItems),
#endif
                MakeBoolItem("Replace hbmenu on exit"_i18n, "Replace /hbmenu.nro with Kefir Hub on exit."_i18n, App::GetReplaceHbmenuEnable, App::SetReplaceHbmenuEnable),
            }
        },
        {
            "Saves"_i18n,
            "What the Saves menu shows, and where backups go."_i18n,
            BuildSavesCategoryItems(),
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
                MakeBoolItem("Animated waves"_i18n, "Enable animated background waves in the bottom bar."_i18n, App::GetAnimatedWavesEnable, App::SetAnimatedWavesEnable),
                MakeBoolItem("Animated background (Onyx)"_i18n, "", App::GetAnimatedBackgroundEnable, App::SetAnimatedBackgroundEnable),
                MakeBoolItem("Switch 2 cursor"_i18n, "Draw the selection cursor as a turning four colour ring, like on Switch 2."_i18n, App::GetSwitch2Cursor, App::SetSwitch2Cursor),
                MakeFolderItem("Kefir Hub theme options"_i18n, "Select the Kefir Hub interface theme and visual options."_i18n, BuildThemeOptionItems),
            }
        },
        {
            "Network"_i18n,
            "Servers that let a PC reach this console."_i18n,
            {
                MakeBoolItem("FTP"_i18n, "Run the FTP server in the background."_i18n, App::GetFtpEnable, App::SetFtpEnable),
                MakeBoolItem("Web server"_i18n, "Run the web server in the background, like FTP: open the console's address in a browser to send or download files. Off = it runs only while its window is open."_i18n, App::GetWebBackground, App::SetWebBackground),
#ifndef __SWITCH2__
                MakeBoolItem("Saves in web server"_i18n, "Show a Saves section in the web file manager with decrypted game saves. Download, upload, replace and delete save files; each change is saved on the console at once."_i18n, App::GetWebShowSaves, App::SetWebShowSaves),
#endif
                MakeFolderItem("FTP settings"_i18n, "Login, anonymous access and port."_i18n, BuildFtpItems),
                MakeBoolItem("MTP"_i18n, "Run the MTP server in the background. Shares the USB port with USB storage, so turning this on turns USB storage off."_i18n, App::GetMtpEnable, App::SetMtpEnable),
                MakeFolderItem("MTP storages"_i18n, "Configure which folders are visible over MTP and their names."_i18n, BuildMtpStorageItems),
                MakeBoolItem("PC Install on connect"_i18n, "When a computer is plugged in, look for a USB install app (DBI Backend, ns-usbloader, Goldleaf) for a few seconds and open PC Install (USB) if one answers. Otherwise MTP starts as usual."_i18n, App::GetUsbInstallOnConnect, App::SetUsbInstallOnConnect),
#ifdef __SWITCH2__
                MakeUsb30DeviceItem(),
#endif
                MakeBoolItem("Nxlink"_i18n, "Receive .nro files from a PC."_i18n, App::GetNxlinkEnable, App::SetNxlinkEnable),
                { "Upload connections"_i18n, "Web server: send one file over several connections at once. Auto lets the page pick the number that is fastest, up to 6. Off = one connection. Applies to the next upload."_i18n, [](){
                    return UploadConnsLabel(UploadConnsChoices()[UploadConnsIndex(WebUploadConnsOption().Get())]);
                }, [](){
                    PopupList::Items items;
                    for (const auto& c : UploadConnsChoices()) {
                        items.push_back(UploadConnsLabel(c));
                    }
                    App::Push<PopupList>("Upload connections"_i18n, std::move(items), [](std::optional<s64> op_index){
                        if (op_index) {
                            WebUploadConnsOption().Set(UploadConnsChoices()[*op_index].value);
                        }
                    }, UploadConnsIndex(WebUploadConnsOption().Get()));
                }},
            }
        },
        {
            "Sources"_i18n,
            "Storage and network locations to browse and install from."_i18n,
            BuildSourcesCategoryItems(this)
        },
#ifndef __SWITCH2__ // Switch 2: no game install and no game dump
        {
            "Install"_i18n,
            "Install behavior and safety switches."_i18n,
            {
                MakeHeader("Where and when"_i18n),
                MakeOptionItem("Ban warning on sysMMC"_i18n, "Warn before every install while the console runs sysMMC."_i18n, app->m_install_ban_warning),
                { "Install location"_i18n, "Choose system memory or microSD card."_i18n, [](){
                    const auto loc = App::GetInstallLocation();
                    if (loc >= 0 && loc < 5) {
                        static constexpr const char* labels[] = {
                            "microSD card only",
                            "System memory only",
                            "System first, then SD",
                            "SD first, then system",
                            "Automatic"
                        };
                        return i18n::get(labels[loc]);
                    }
                    return std::string{};
                }, [](){
                    PopupList::Items items;
                    items.push_back("microSD card only"_i18n);
                    items.push_back("System memory only"_i18n);
                    items.push_back("System first, then SD"_i18n);
                    items.push_back("SD first, then system"_i18n);
                    items.push_back("Automatic"_i18n);

                    App::Push<PopupList>("Install location"_i18n, std::move(items), [](std::optional<s64> op_index){
                        if (op_index) {
                            App::SetInstallLocation(*op_index);
                        }
                    }, App::GetInstallLocation());
                }},
                MakeOptionItem("Allow downgrade"_i18n, "Allow lower title updates to be installed."_i18n, app->m_allow_downgrade),
#if ENABLE_NETWORK_INSTALL
                { "Several updates of one game"_i18n, "The queue has more than one update for a game: install only the newest one, or ask which one. An update older than the one on the console is asked about when it is the only one in the queue."_i18n, [](){
                    const auto val = dbi::UpdateChoiceOption().Get();
                    return val == dbi::UpdateChoice_Ask ? "Ask"_i18n : "Newest"_i18n;
                }, [](){
                    PopupList::Items items;
                    items.push_back("Newest"_i18n);
                    items.push_back("Ask"_i18n);
                    App::Push<PopupList>("Several updates of one game"_i18n, std::move(items), [](std::optional<s64> op_index){
                        if (op_index) {
                            dbi::UpdateChoiceOption().Set(*op_index);
                        }
                    }, dbi::UpdateChoiceOption().Get());
                }},
#endif
                { "Skip if already installed"_i18n, "Skip or prompt for titles or NCAs that are already installed."_i18n, [](){
                    const auto val = App::GetApp()->m_skip_if_already_installed.Get();
                    if (val >= 0 && val < 3) {
                        static constexpr const char* labels[] = {
                            "Reinstall",
                            "Skip",
                            "Prompt"
                        };
                        return i18n::get(labels[val]);
                    }
                    return std::string{};
                }, [](){
                    PopupList::Items items;
                    items.push_back("Reinstall"_i18n);
                    items.push_back("Skip"_i18n);
                    items.push_back("Prompt"_i18n);

                    App::Push<PopupList>("Already installed behaviour"_i18n, std::move(items), [](std::optional<s64> op_index){
                        if (op_index) {
                            App::GetApp()->m_skip_if_already_installed.Set(*op_index);
                        }
                    }, App::GetApp()->m_skip_if_already_installed.Get());
                }},
                MakeOptionItem("Save options globally"_i18n, "Save install options globally or locally for session."_i18n, app->m_save_settings_globally),
                MakeOptionItem("Boost CPU during transfer"_i18n, "Enable CPU boost during transfers."_i18n, app->m_progress_boost_mode),
                MakeFolderItem("Screen off (Minus)"_i18n, "Blank or dim the panel while a long queue runs, and choose what the screensaver shows."_i18n, BuildScreenOffItems),

                MakeHeader("What to install"_i18n),
                MakeOptionItem("Install tickets only"_i18n, "Install tickets without any title content."_i18n, app->m_ticket_only),
                MakeOptionItem("Skip base game"_i18n, "Skip installing base applications."_i18n, app->m_skip_base),
                MakeOptionItem("Skip game updates"_i18n, "Skip installing title updates."_i18n, app->m_skip_patch),
                MakeOptionItem("Skip DLC"_i18n, "Skip installing DLC content."_i18n, app->m_skip_addon),
                MakeOptionItem("Skip DLC updates"_i18n, "Skip installing updates for DLC (data patches)."_i18n, app->m_skip_data_patch),
                MakeOptionItem("Skip tickets"_i18n, "Skip installing tickets."_i18n, app->m_skip_ticket),

                MakeHeader("Verification and conversion"_i18n),
                MakeOptionItem("Skip NCA hash verify"_i18n, "Skip SHA-256 verification over NCA content."_i18n, app->m_skip_nca_hash_verify),
                MakeOptionItem("Skip RSA header verify"_i18n, "Skip RSA NCA fixed-key header verification."_i18n, app->m_skip_rsa_header_fixed_key_verify),
                MakeOptionItem("Skip RSA NPDM verify"_i18n, "Skip RSA NPDM fixed-key verification."_i18n, app->m_skip_rsa_npdm_fixed_key_verify),
                MakeOptionItem("Ignore origin flag"_i18n, "Ignore the NCA distribution bit that marks content as gamecard or digital."_i18n, app->m_ignore_distribution_bit),
                MakeOptionItem("Convert ticket on install"_i18n, "Convert a personalized ticket to a common one while installing."_i18n, app->m_convert_to_common_ticket),
                MakeOptionItem("Convert to standard crypto"_i18n, "Convert titlekey to standard crypto."_i18n, app->m_convert_to_standard_crypto),
                MakeOptionItem("Re-encrypt to master key 0"_i18n, "Encrypt key area keys with master key 0 so older firmware can read them."_i18n, app->m_lower_master_key),
                MakeOptionItem("Lower required firmware"_i18n, "Lower the required system version recorded in the metadata."_i18n, app->m_lower_system_version),

                MakeHeader("Game restrictions (need sigpatches)"_i18n),
                MakeBoolItem("Start without linked account"_i18n, "Installed games no longer ask for a linked Nintendo Account."_i18n, control_patch::GetInstallNoLinkedAccount, control_patch::SetInstallNoLinkedAccount),
                MakeBoolItem("Allow screenshots"_i18n, "Installed games allow screenshots even where they forbid them."_i18n, control_patch::GetInstallScreenshots, control_patch::SetInstallScreenshots),
                MakeBoolItem("Allow video capture"_i18n, "Installed games allow video capture (and screenshots)."_i18n, control_patch::GetInstallVideo, control_patch::SetInstallVideo),
            }
        },
        {
            "Dump"_i18n,
            "Game dump naming and transfer options."_i18n,
            {
                MakeOptionItem("Create nested folder"_i18n, "Create a nested folder for each game dump."_i18n, app->m_dump_app_folder),
                MakeOptionItem("Name XCI folder like the file"_i18n, "Append .xci to the dump folder name; some devices only read the dump when the folder matches the file exactly."_i18n, app->m_dump_append_folder_with_xci),
                MakeOptionItem("Trim XCI"_i18n, "Remove unused data from XCI dumps."_i18n, app->m_dump_trim_xci),
                MakeOptionItem("Label trimmed XCI"_i18n, "Mark trimmed XCI output names."_i18n, app->m_dump_label_trim_xci),
                MakeOptionItem("USB transfer stream"_i18n, "Stream dump output over USB."_i18n, app->m_dump_usb_transfer_stream),
                MakeOptionItem("Convert ticket on dump"_i18n, "Convert a personalized ticket to a common one while dumping."_i18n, app->m_dump_convert_to_common_ticket),
            }
        },
#endif
    };
}

} // namespace sphaira::ui::menu::settings
