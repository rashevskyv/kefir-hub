#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "app.hpp"
#include "ftpsrv_helper.hpp"
#include "haze_helper.hpp"
#include "i18n.hpp"
#include "swkbd.hpp"
#include "web.hpp"

#include <array>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {
namespace {

#ifndef __SWITCH2__ // Switch 2 has one game dump format, so no choice to describe
auto MtpGamesLayoutLabel(long layout) -> std::string {
    switch (layout) {
        case 0: return "Compatible dump"_i18n;
        case 1: return "Separate files"_i18n;
        default: return "Both"_i18n;
    }
}

auto MtpGamesLayoutDescription(long layout) -> std::string {
    switch (layout) {
        case 0: return "One NSP per game with base, update and DLC together."_i18n;
        case 1: return "A folder per game with each component as its own NSP."_i18n;
        default: return "Merged (one NSP), Separate (folder per game) and Forwarders."_i18n;
    }
}
#endif

// FTP ("bis:") and MTP ("NAND backup") show the same partitions.
auto NandBackupInfo() -> std::string {
    return "Shows the partitions of the internal memory as files, to make a backup of them. They can only be read. A full backup is BootPartition1Root.bin, BootPartition2Root.bin and UserDataRoot.bin. UserDataRoot.bin is as large as the whole memory. With emuMMC, these are the partitions of the system that runs now."_i18n;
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

auto MakeUploadConnsItem() -> SettingsItem {
    return { "Upload connections"_i18n, "Web server: send one file over several connections at once. Auto lets the page pick the number that is fastest, up to 6. Off = one connection. Applies to the next upload."_i18n, [](){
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
    }};
}

auto BuildFtpItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(MakeBoolItem("FTP"_i18n, "Run the FTP server in the background."_i18n, App::GetFtpEnable, App::SetFtpEnable));
    items.emplace_back(MakeBoolItem("Anonymous (no login)"_i18n, "Allow connecting without a username or password."_i18n, App::GetFtpAnon, App::SetFtpAnon));

    items.emplace_back(SettingsItem{
        "Username"_i18n,
        "FTP username (used when anonymous is off)."_i18n,
        [](){ const auto n = App::GetFtpUser(); return n.empty() ? "Not set"_i18n : n; },
        [](){
            std::string value = App::GetFtpUser();
            if (R_SUCCEEDED(swkbd::ShowText(value, "FTP username"_i18n.c_str(), value.c_str()))) {
                App::SetFtpUser(value);
            }
        }
    });

    items.emplace_back(SettingsItem{
        "Password"_i18n,
        "FTP password (used when anonymous is off)."_i18n,
        [](){ return App::GetFtpPass().empty() ? "Not set"_i18n : std::string("********"); },
        [](){
            std::string value = App::GetFtpPass();
            if (R_SUCCEEDED(swkbd::ShowText(value, "FTP password"_i18n.c_str(), value.c_str()))) {
                App::SetFtpPass(value);
            }
        }
    });

    items.emplace_back(SettingsItem{
        "Port"_i18n,
        "TCP port the FTP server listens on (default 5000)."_i18n,
        [](){ return std::to_string(App::GetFtpPort()); },
        [](){
            s64 value = App::GetFtpPort();
            if (R_SUCCEEDED(swkbd::ShowNumPad(value, "FTP port"_i18n.c_str(), std::to_string(value).c_str())) && value > 0 && value <= 65535) {
                App::SetFtpPort(value);
            }
        }
    });

#ifndef __SWITCH2__
    items.emplace_back(MakeBoolItem("Show Saves"_i18n, "Show a saves folder with decrypted game saves. Copy save files to the PC and back; each change is saved on the console at once."_i18n, App::GetFtpShowSaves, App::SetFtpShowSaves));
#endif
    items.emplace_back(MakeBoolItem("Show NAND and contents"_i18n, "Show the NAND partitions USER and SYSTEM and the installed contents folders. Changing files there can break the console."_i18n, sphaira::ftpsrv::GetShowSystem, sphaira::ftpsrv::SetShowSystem));
    items.emplace_back(MakeBoolItem("NAND backup (read-only)"_i18n, NandBackupInfo(), sphaira::ftpsrv::GetShowNand, sphaira::ftpsrv::SetShowNand));

    return items;
}

auto BuildWebServerItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(MakeBoolItem("Web server"_i18n, "Run the web server in the background, like FTP: open the console's address in a browser to send or download files. Off = it runs only while its window is open."_i18n, App::GetWebBackground, App::SetWebBackground));
#ifndef __SWITCH2__
    items.emplace_back(MakeBoolItem("Saves in web server"_i18n, "Show a Saves section in the web file manager with decrypted game saves. Download, upload, replace and delete save files; each change is saved on the console at once."_i18n, App::GetWebShowSaves, App::SetWebShowSaves));
#endif
    items.emplace_back(MakeUploadConnsItem());

    return items;
}

auto BuildMtpItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    items.emplace_back(MakeBoolItem("MTP"_i18n, "Run the MTP server in the background. Shares the USB port with USB storage, so turning this on turns USB storage off."_i18n, App::GetMtpEnable, App::SetMtpEnable));

    items.emplace_back(MakeHeader("What the PC sees"_i18n));
    items.emplace_back(MakeBoolItem("Show microSD card"_i18n, "Enable or disable microSD card storage in MTP."_i18n, App::GetMtpShowSd, App::SetMtpShowSd));
#ifndef __SWITCH2__ // no game install and no raw NAND access on Switch 2
    items.emplace_back(MakeBoolItem("Show Install folder"_i18n, "Enable or disable Install folder in MTP."_i18n, App::GetMtpShowInstall, App::SetMtpShowInstall));
    items.emplace_back(MakeBoolItem("Install folders in Games"_i18n, "Off: game files are installed from the Install drive. On: the Games drive has the folders Install to SD and Install to NAND instead, and the Install drive is hidden."_i18n, App::GetMtpInstallInGames, App::SetMtpInstallInGames));
#endif
    items.emplace_back(MakeBoolItem("Show Games"_i18n, "Show a drive with installed games, updates and DLC as NSP files. Copying one to the PC dumps it. Deleting a game there removes it from the console; its saves stay."_i18n, App::GetMtpShowGames, App::SetMtpShowGames));
#ifndef __SWITCH2__ // Switch 2 has one format there: .nup
    items.emplace_back(SettingsItem{
        "Dump format"_i18n,
        MtpGamesLayoutDescription(App::GetMtpGamesLayout()),
        [](){ return MtpGamesLayoutLabel(App::GetMtpGamesLayout()); },
        [](){
            PopupList::Items choices = {
                "Compatible dump"_i18n,
                "Separate files"_i18n,
                "Both"_i18n,
            };
            App::Push<PopupList>("Dump format"_i18n, std::move(choices), [](std::optional<s64> op_index){
                if (op_index) {
                    App::SetMtpGamesLayout(*op_index);
                }
            }, App::GetMtpGamesLayout());
        }
    });
#endif
    items.emplace_back(MakeBoolItem("Show Saves"_i18n, "Show a drive with decrypted game saves. Copy save files to the PC and back; each change is saved on the console at once."_i18n, App::GetMtpShowSaves, App::SetMtpShowSaves));

    items.emplace_back(MakeHeader("Internal memory: careful"_i18n));
    items.emplace_back(MakeBoolItem("Show NAND Saves (USER:/save)"_i18n, "Show a read/write drive with raw NAND user save files (DISA containers)."_i18n, App::GetMtpShowRawSaves, App::SetMtpShowRawSaves));
    items.emplace_back(MakeBoolItem("Show NAND System Saves (SYSTEM:/save)"_i18n, "Show a read/write drive with raw NAND system save files."_i18n, App::GetMtpShowRawSystemSaves, App::SetMtpShowRawSystemSaves));
    items.emplace_back(MakeBoolItem("Show contents folders"_i18n, "Show drives with the installed contents folders (microSD card, NAND user, NAND system). Changing files there can break the console."_i18n, sphaira::haze::GetShowContents, sphaira::haze::SetShowContents));
    items.emplace_back(MakeBoolItem("NAND backup (read-only)"_i18n, NandBackupInfo(), sphaira::haze::GetShowNand, sphaira::haze::SetShowNand));

    items.emplace_back(MakeHeader("Names and own folders"_i18n));
    items.emplace_back(SettingsItem{
        "microSD card name"_i18n,
        "Set custom name for microSD card in MTP."_i18n,
        [](){ const auto n = App::GetMtpNameSd(); return n.empty() ? "Default"_i18n : n; },
        [](){
            std::string value = App::GetMtpNameSd();
            if (R_SUCCEEDED(swkbd::ShowText(value, "microSD card name"_i18n.c_str(), value.c_str()))) {
                App::SetMtpNameSd(value);
            }
        }
    });

    items.emplace_back(SettingsItem{
        "Install folder name"_i18n,
        "Set custom name for Install folder in MTP."_i18n,
        [](){ const auto n = App::GetMtpNameInstall(); return n.empty() ? "Default"_i18n : n; },
        [](){
            std::string value = App::GetMtpNameInstall();
            if (R_SUCCEEDED(swkbd::ShowText(value, "Install folder name"_i18n.c_str(), value.c_str()))) {
                App::SetMtpNameInstall(value);
            }
        }
    });

    for (const auto& folder : App::GetMtpFolders()) {
        items.emplace_back(SettingsItem{
            folder,
            "Folder exposed over MTP. Select to remove it."_i18n,
            [](){ return std::string{}; },
            [folder](){
                App::Push<OptionBox>(
                    "Remove this folder from MTP?"_i18n + "\n" + folder,
                    "Back"_i18n, "Remove"_i18n, 0, [folder](auto op_index){
                        if (op_index && *op_index) {
                            App::RemoveMtpFolder(folder);
                        }
                    }
                );
            }
        });
    }

    items.emplace_back(SettingsItem{
        "Add folder"_i18n,
        "Pick a folder on the microSD card to expose as its own MTP storage."_i18n,
        [](){ return std::string{}; },
        [](){
            auto browser = std::make_unique<::sphaira::ui::menu::filebrowser::Menu>(MenuFlag_None);
            browser->SetFolderPicker([](const fs::FsPath& folder){
                App::AddMtpFolder(folder.toString());
                App::Notify("Added MTP folder"_i18n);
            });
            App::Push(std::move(browser));
        },
        SettingsItemKind::Folder,
    });

    return items;
}

// A server's folder row, with a lamp: green while the server runs, red while it does not.
auto MakeServerFolder(std::string label, std::string description, std::function<std::vector<SettingsItem>()> builder, bool (*running)()) -> SettingsItem {
    auto item = MakeFolderItem(std::move(label), std::move(description), std::move(builder));
    item.lamp = [running](){ return running() ? 1 : 0; };
    return item;
}

} // namespace

auto BuildPcAccessCategoryItems() -> std::vector<SettingsItem> {
    // the same "running" tests as the indicators in the header (menu_base.cpp)
    return {
        MakeServerFolder("FTP"_i18n, "Login, anonymous access and port."_i18n, BuildFtpItems, sphaira::ftpsrv::IsRunning),
        MakeServerFolder("Web server"_i18n, "Web server on or off, saves in it and upload connections."_i18n, BuildWebServerItems, sphaira::WebShareIsRunning),
        MakeServerFolder("MTP"_i18n, "Configure which folders are visible over MTP and their names."_i18n, BuildMtpItems,
            [](){ return sphaira::haze::IsRunning() || App::IsMtpWaitingForPc(); }),
        MakeBoolItem("PC Install on connect"_i18n, "When a computer is plugged in, look for a USB install app (DBI Backend, ns-usbloader, Goldleaf) for a few seconds and open PC Install (USB) if one answers. Otherwise MTP starts as usual."_i18n, App::GetUsbInstallOnConnect, App::SetUsbInstallOnConnect),
#ifdef __SWITCH2__
        MakeUsb30DeviceItem(),
#endif
        MakeBoolItem("Nxlink"_i18n, "Receive .nro files from a PC."_i18n, App::GetNxlinkEnable, App::SetNxlinkEnable),
    };
}

} // namespace sphaira::ui::menu::settings
