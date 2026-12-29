#ifndef __SWITCH2__ // Switch 2: no game install and no game dump

#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/update_choice.hpp"
#include "ui/popup_list.hpp"
#include "app.hpp"
#include "control_patch.hpp"
#include "i18n.hpp"
#include "swkbd.hpp"

#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {
namespace {

// The same number pad and limits as the reserve rows of the install options sidebar.
auto MakeReserveItem(std::string label, std::string description, std::string prompt, long (*get)(), void (*set)(long)) -> SettingsItem {
    return {
        std::move(label),
        std::move(description),
        [get](){ return std::to_string(get()) + " MB"; },
        [prompt = std::move(prompt), get, set](){
            s64 out = get();
            if (R_SUCCEEDED(swkbd::ShowNumPad(out, prompt.c_str(), std::to_string(out).c_str(), 1, 5)) && out >= 0 && out <= 32768) {
                set(out);
            }
        }
    };
}

auto MakeInstallLocationItem() -> SettingsItem {
    return { "Install location"_i18n, "Choose system memory or microSD card."_i18n, [](){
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
    }};
}

auto MakeAlreadyInstalledItem() -> SettingsItem {
    return { "If already installed"_i18n, "Skip or prompt for titles or NCAs that are already installed."_i18n, [](){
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

        App::Push<PopupList>("If already installed"_i18n, std::move(items), [](std::optional<s64> op_index){
            if (op_index) {
                App::GetApp()->m_skip_if_already_installed.Set(*op_index);
            }
        }, App::GetApp()->m_skip_if_already_installed.Get());
    }};
}

// the config keys say "skip", the rows say what happens: On = installed / checked
auto MakeNotSkippedItem(std::string label, std::string description, option::OptionBool& skip) -> SettingsItem {
    return MakeBoolItem(std::move(label), std::move(description),
        [&skip](){ return !skip.Get(); },
        [&skip](bool on){ skip.Set(!on); });
}

auto BuildInstallContentItems() -> std::vector<SettingsItem> {
    auto* app = App::GetApp();
    return {
        MakeNotSkippedItem("Base game"_i18n, "Install the base game from a package."_i18n, app->m_skip_base),
        MakeNotSkippedItem("Updates"_i18n, "Install game updates from a package."_i18n, app->m_skip_patch),
        MakeNotSkippedItem("DLC"_i18n, "Install DLC from a package."_i18n, app->m_skip_addon),
        MakeNotSkippedItem("DLC updates"_i18n, "Install updates for DLC (data patches) from a package."_i18n, app->m_skip_data_patch),
        MakeNotSkippedItem("Tickets"_i18n, "Install the tickets from a package. Keep this on unless you know why not."_i18n, app->m_skip_ticket),
        MakeOptionItem("Install tickets only"_i18n, "Install tickets without any title content."_i18n, app->m_ticket_only),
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
        MakeOptionItem("Allow downgrade"_i18n, "Allow lower title updates to be installed."_i18n, app->m_allow_downgrade),
    };
}

auto BuildVerifyItems() -> std::vector<SettingsItem> {
    auto* app = App::GetApp();
    return {
        MakeNotSkippedItem("Verify file integrity"_i18n, "Check the SHA-256 of every file while installing, to catch a damaged one."_i18n, app->m_skip_nca_hash_verify),
        MakeNotSkippedItem("Verify Nintendo signature"_i18n, "Check that every file header carries Nintendo's signature."_i18n, app->m_skip_rsa_header_fixed_key_verify),
        MakeOptionItem("Ignore origin flag"_i18n, "Ignore the NCA distribution bit that marks content as gamecard or digital."_i18n, app->m_ignore_distribution_bit),
        MakeOptionItem("Convert ticket on install"_i18n, "Convert a personalized ticket to a common one while installing."_i18n, app->m_convert_to_common_ticket),
        MakeOptionItem("Install without ticket"_i18n, "Convert titlekey to standard crypto."_i18n, app->m_convert_to_standard_crypto),
        MakeOptionItem("Re-encrypt to master key 0"_i18n, "Encrypt key area keys with master key 0 so older firmware can read them."_i18n, app->m_lower_master_key),
        MakeOptionItem("Lower required firmware"_i18n, "Lower the required system version recorded in the metadata."_i18n, app->m_lower_system_version),
    };
}

auto BuildRestrictionItems() -> std::vector<SettingsItem> {
    return {
        MakeBoolItem("Start without linked account"_i18n, "Installed games no longer ask for a linked Nintendo Account."_i18n, control_patch::GetInstallNoLinkedAccount, control_patch::SetInstallNoLinkedAccount),
        MakeBoolItem("Allow screenshots"_i18n, "Installed games allow screenshots even where they forbid them."_i18n, control_patch::GetInstallScreenshots, control_patch::SetInstallScreenshots),
        MakeBoolItem("Allow video capture"_i18n, "Installed games allow video capture (and screenshots)."_i18n, control_patch::GetInstallVideo, control_patch::SetInstallVideo),
    };
}

auto BuildInstallQueueItems() -> std::vector<SettingsItem> {
    auto* app = App::GetApp();
    return {
        MakeReserveItem("Reserve free space (system)"_i18n, "Free space to keep on system memory when planning installs (MB)."_i18n,
            "Enter System Reserve Free Space (MB)"_i18n, App::GetInstallReserveMb, App::SetInstallReserveMb),
        MakeReserveItem("Reserve free space (microSD)"_i18n, "Free space to keep on the microSD card when planning installs (MB)."_i18n,
            "Enter microSD Reserve Free Space (MB)"_i18n, App::GetInstallReserveSdMb, App::SetInstallReserveSdMb),
        MakeOptionItem("Speed up install and compression"_i18n, "Raise the CPU clock while games are installed or compressed."_i18n, app->m_progress_boost_mode),
        MakeOptionItem("Remember queue changes"_i18n, "Keep the options you change in the queue for next time."_i18n, app->m_save_settings_globally),
        MakeOptionItem("Ban warning on sysMMC"_i18n, "Warn before every install while the console runs sysMMC."_i18n, app->m_install_ban_warning),
    };
}

auto BuildDumpItems() -> std::vector<SettingsItem> {
    auto* app = App::GetApp();
    return {
        MakeOptionItem("Create nested folder"_i18n, "Create a nested folder for each game dump."_i18n, app->m_dump_app_folder),
        MakeOptionItem("Name XCI folder like the file"_i18n, "Append .xci to the dump folder name; some devices only read the dump when the folder matches the file exactly."_i18n, app->m_dump_append_folder_with_xci),
        MakeOptionItem("Trim XCI"_i18n, "Remove unused data from XCI dumps."_i18n, app->m_dump_trim_xci),
        MakeOptionItem("Label trimmed XCI"_i18n, "Mark trimmed XCI output names."_i18n, app->m_dump_label_trim_xci),
        MakeOptionItem("USB transfer stream"_i18n, "Stream dump output over USB."_i18n, app->m_dump_usb_transfer_stream),
        MakeOptionItem("Convert ticket on dump"_i18n, "Convert a personalized ticket to a common one while dumping."_i18n, app->m_dump_convert_to_common_ticket),
    };
}

} // namespace

auto BuildGamesCategoryItems() -> std::vector<SettingsItem> {
    return {
        MakeInstallLocationItem(),
        MakeAlreadyInstalledItem(),
        MakeFolderItem("What to install"_i18n, "What a package installs and what it skips."_i18n, BuildInstallContentItems),
        MakeFolderItem("Verification and conversion"_i18n, "Signature checks, tickets and encryption."_i18n, BuildVerifyItems),
        MakeFolderItem("Game restrictions"_i18n, "Account, screenshots and video in installed games. Needs sigpatches."_i18n, BuildRestrictionItems),
        MakeFolderItem("Space, speed and queue"_i18n, "Free space to keep, CPU boost, saved queue options and the sysMMC warning."_i18n, BuildInstallQueueItems),
        MakeFolderItem("Dump"_i18n, "Game dump naming and transfer options."_i18n, BuildDumpItems),
    };
}

} // namespace sphaira::ui::menu::settings

#endif
