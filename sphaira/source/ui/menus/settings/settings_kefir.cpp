#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/settings/settings_kefir.hpp"
#include "ui/menus/settings/settings_switch.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "ui/menus/settings/settings_tweaks.hpp"
#include "hats_version.hpp"
#include "mod_build_info.hpp"
#include "openpak_apply.hpp"
#include "version_compare.hpp"

#include "app.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/hold_confirm_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/first_run_hint.hpp"
#include "ui/progress_box.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

using namespace detail;

constexpr const char* ATMOSPHERE_CONFIG = "/atmosphere/config/system_settings.ini";

// This Kefir has the low-memory LayeredFS builder (Kefirosphere patch core 0039): its set.mitm
// knows the key. set.mitm also answers for any key found in the ini, so with the key written
// there (by the Hub or by hand) the question proves nothing and the switch stays visible.
auto HasLowMemoryMods() -> bool {
    if (!ReadIniRawValue(ATMOSPHERE_CONFIG, "atmosphere", mods::LOW_MEMORY_KEY).empty()) {
        return true;
    }
    if (R_FAILED(setsysInitialize())) {
        return false;
    }
    u64 size{};
    const auto rc = setsysGetSettingsItemValueSize("atmosphere", mods::LOW_MEMORY_KEY, &size);
    setsysExit();
    return R_SUCCEEDED(rc) && size == 1;
}

void ToggleKefirSetting(const KefirSetting& setting) {
    const auto enabled = !setting.get();
    auto warning = setting.warning_on;

    if (warning.empty()) {
        warning = enabled
            ? "This setting changes Kefir or Atmosphere files and will reboot the console."
            : "This setting changes Kefir or Atmosphere files and will reboot the console.";
    }
    if (enabled && !setting.note_on.empty()) {
        warning += "\n\n" + setting.note_on;
    }

    App::Push<HoldConfirmBox>(
        warning,
        setting.hold_seconds,
        [setting, enabled](bool confirmed){
            if (!confirmed) {
                return;
            }

            App::Push<ProgressBox>(
                0,
                enabled ? "Enabling"_i18n : "Disabling"_i18n,
                setting.label,
                [setting, enabled](auto pbox) -> Result {
                    pbox->NewTransfer(setting.description);
                    return setting.set(enabled);
                },
                [](Result rc){
                    if (R_FAILED(rc)) {
                        App::PushErrorBox(rc, "Failed to apply Kefir setting"_i18n);
                    }
                }
            );
        }
    );
}

auto MakeKefirToggle(KefirSetting setting) -> SettingsItem {
    SettingsItem item{
        setting.label,
        setting.description,
        {},
        [setting](){
            ToggleKefirSetting(setting);
        }
    };
    item.tri = [setting](){
        return static_cast<int>(TriFromBool(setting.get(), setting.pending && setting.pending()));
    };
    return item;
}

void RunPackageAction(const PackageAction& action) {
    const auto start = [action](){
        App::Push<ProgressBox>(
            0,
            "Running"_i18n,
            action.label,
            [action](auto pbox) -> Result {
                return action.run(pbox);
            },
            [label = action.label](Result rc){
                if (rc == Result_TransferCancelled) {
                    return; // the user cancelled: no error box
                }
                if (R_FAILED(rc)) {
                    log_write_error("[PACKAGE] action \"%s\" failed: 0x%X", label.c_str(), rc);
                    App::PushErrorBox(rc, "Failed to run package action"_i18n);
                } else {
                    App::Notify("Done"_i18n);
                }
            }
        );
    };

    if (!action.hold) {
        start();
        return;
    }

    auto warning = action.warning;
    if (warning.empty()) {
        warning = "This action changes files on the SD card. Hold A to continue."_i18n;
    }

    App::Push<HoldConfirmBox>(
        warning,
        action.hold_seconds,
        [start](bool confirmed){
            if (confirmed) {
                start();
            }
        }
    );
}

auto MakePackageAction(PackageAction action) -> SettingsItem {
    return {
        action.label,
        action.description,
        [](){
            return std::string{};
        },
        [action](){
            RunPackageAction(action);
        },
        SettingsItemKind::Download,
    };
}

#ifdef __SWITCH2__
// No Atmosphère on Switch 2: its own system flag says whether the USB port may link at USB 3.0.
auto Usb30DeviceEnabled() -> bool {
    bool on = true;
    if (R_SUCCEEDED(setsysInitialize())) {
        setsysGetUsb30DeviceEnableFlag(&on);
        setsysExit();
    }
    return on;
}

auto MakeUsb30DeviceItem() -> SettingsItem {
    return MakeBoolItem("USB 3.0"_i18n,
        "Let the USB port connect to a PC at USB 3.0 speed. Off = USB 2.0 only, for MTP problems with some cables and ports. Takes effect after a restart."_i18n,
        Usb30DeviceEnabled,
        [](bool on){
            Result rc = setsysInitialize();
            if (R_SUCCEEDED(rc)) {
                rc = setsysSetUsb30DeviceEnableFlag(on);
                setsysExit();
            }
            log_write("[USB] usb30 device flag -> %d: 0x%X\n", on ? 1 : 0, rc);
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Failed to apply Kefir setting"_i18n);
                return;
            }
            App::Push<OptionBox>(
                "USB 3.0 setting saved.\n\nThe change will not take effect until the console is rebooted.\n\nReboot now?"_i18n,
                "Later"_i18n, "Reboot"_i18n, 0, [](auto op_index){
                    if (op_index && *op_index == 1) {
                        detail::RebootAfterSetting();
                    }
                });
        });
}
#endif

namespace {

auto BuildKefirItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;
    items.emplace_back(MakeKefirToggle({
        "Overclock status"_i18n,
        "Enable or disable Kefir overclock files."_i18n,
        [](){
            return fs::FileExists("/atmosphere/kips/kefir.kip");
        },
        ApplyOverclock,
        "",
        0.5f,
    }));
    // Firmware up to 19.0.1 has 40MB itself; Atmosphère 1.12.1+ gives it on 23.0.0+. An unknown
    // Atmosphère version parses as lower, so the toggle stays visible there.
    if (hosversionAtLeast(20, 0, 0) && (hosversionBefore(23, 0, 0) || version::IsLower(hats::getAtmosphereVersion(), "1.12.1"))) {
        items.emplace_back(MakeKefirToggle({
            "40MB Memory"_i18n,
            "Toggle the 40MB applet memory patch."_i18n,
            [](){
                return IniValueEquals(ATMOSPHERE_CONFIG, "atmosphere", "force_40mb_applet", "u8!0x1");
            },
            Apply40Mb,
            "",
            0.5f,
        }));
    }
    // ponytail: a missing key reads as off, which is the default of patch 0039 today. When
    // Kefir ships it on by default, read "not u8!0x0" here and in game_details_mods.cpp.
    if (HasLowMemoryMods()) {
        items.emplace_back(MakeKefirToggle({
            "Low-memory mod loading"_i18n,
            "Loads game mods with far less memory. For big games with mods on firmware 20.0.0 and later. Several mods of one game can then be on together."_i18n,
            [](){
                return IniValueEquals(ATMOSPHERE_CONFIG, "atmosphere", mods::LOW_MEMORY_KEY, "u8!0x1");
            },
            [](bool enabled) -> Result {
                R_TRY(SetIniValue(ATMOSPHERE_CONFIG, "atmosphere", mods::LOW_MEMORY_KEY, enabled ? "u8!0x1" : "u8!0x0"));
                RebootAfterSetting();
                R_SUCCEED();
            },
            "Experimental option.\n\nKefir loads the mods of games in a new way that needs far less memory. If a game with mods does not start, or its mods do not work, switch this off."_i18n,
            0.5f,
        }));
    }
    SettingsItem usb30{
        "USB 3.0"_i18n,
        "Force-enable USB 3.0 in Atmosphère. Changes only take effect after reboot."_i18n,
        {},
        [](){
            const bool currently_enabled = IniValueEquals(ATMOSPHERE_CONFIG, "usb", "usb30_force_enabled", "u8!0x1");
            const bool next_enabled = !currently_enabled;
            const auto save_setting = [next_enabled](){
                const auto rc = SetIniValue(ATMOSPHERE_CONFIG, "usb", "usb30_force_enabled", next_enabled ? "u8!0x1" : "u8!0x0");
                if (R_FAILED(rc)) {
                    App::PushErrorBox(rc, "Failed to apply Kefir setting"_i18n);
                    return;
                }

                fsdevCommitDevice("sdmc");

                App::Push<OptionBox>(
                    "USB 3.0 setting saved.\n\nThe change will not take effect until the console is rebooted.\n\nReboot now?"_i18n,
                    "Later"_i18n,
                    "Reboot"_i18n,
                    0,
                    [](auto op_index){
                        if (op_index && *op_index == 1) {
                            detail::RebootAfterSetting();
                        }
                    }
                );
            };

            if (next_enabled) {
                App::Push<HoldConfirmBox>(
                    "Enabling USB 3.0 may cause crashes, system instability, or problems with some USB devices."_i18n,
                    [save_setting](bool confirmed){
                        if (confirmed) {
                            save_setting();
                        }
                    }
                );
                return;
            }

            save_setting();
        }
    };
    usb30.tri = [](){
        return static_cast<int>(TriFromBool(IniValueEquals(ATMOSPHERE_CONFIG, "usb", "usb30_force_enabled", "u8!0x1"), false));
    };
    items.emplace_back(std::move(usb30));

    if (IsEmummcEnabled()) {
        items.emplace_back(MakeKefirToggle({
            "Redirect Emunand saves to SD"_i18n,
            "Experimental save redirection for emuMMC."_i18n,
            [](){
                return IniValueEquals(ATMOSPHERE_CONFIG, "atmosphere", "fsmitm_redirect_saves_to_sd", "u8!0x1");
            },
            ApplyRedirectSaves,
            "Experimental option.\n\nThis redirects emuMMC saves to the SD card. Use it only if you understand the risk; changing save paths can make saves appear missing until the setting is reverted."_i18n,
            0.5f,
        }));
    }

    items.emplace_back(MakeKefirToggle({
        "8GB DRAM status"_i18n,
        "Only for consoles with physically soldered 8GB RAM."_i18n,
        [](){
            return fs::FileExists("/tegraexplorer/scripts/Remove_8GB-RAM_config.te");
        },
        Apply8GbDram,
        "Only for consoles with physically soldered 8GB RAM. Other consoles will not boot correctly.\n\nTo disable it if the console does not boot:\nhekate > payloads > TegraExplorer > Remove_8GB-RAM_config.te"_i18n,
        3.f,
    }));

    if (::sphaira::openpak::kEnabled) {
        items.emplace_back(SettingsItem{
            "OpenPak"_i18n,
            "Online play for supported games on the emuMMC, through OpenPak."_i18n,
            [](){
                return std::string{};
            },
            [](){
                App::Push<ui::menu::settings::OpenPakMenu>();
            },
            SettingsItemKind::Folder,
        });
        // green = on, red = off; drawn right after the label, the arrow keeps the right edge
        items.back().lamp = [](){ return ::sphaira::openpak::Active() ? 1 : 0; };
    }

    items.emplace_back(SettingsItem{
        "Translate Interface"_i18n,
        "Interface translation package tools."_i18n,
        [](){
            return std::string{};
        },
        [](){
            App::Push<ui::menu::settings::TranslateMenu>();
        },
        SettingsItemKind::Folder,
    });

    return items;
}


} // namespace

KefirSettingsMenu::KefirSettingsMenu() : MenuBase{"Kefir Settings"_i18n, MenuFlag_None} {
    m_items = BuildKefirItems();
    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            OnSelect();
        }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){
            SetPop();
        }})
    );

    m_list = std::make_unique<List>(1, 7, Vec4{75.f, 132.f, 1145.f, 462.f}, Vec4{75.f, 132.f, 1130.f, 66.f});
    SetIndex(0);
}

KefirSettingsMenu::~KefirSettingsMenu() = default;

void KefirSettingsMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    std::string item_label;
    if (!m_items.empty()) {
        item_label = m_items[m_index].label;
    }
    m_items = BuildKefirItems();
    auto it = std::find_if(m_items.cbegin(), m_items.cend(), [&](const auto& item) {
        return item.label == item_label;
    });
    SetIndex(it == m_items.cend() ? m_index : std::distance(m_items.cbegin(), it));
}

void KefirSettingsMenu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);

    if (hint::TakeFirst(FirstRunHint::KefirSettings)) {
        App::Push<OptionBox>(::sphaira::openpak::kEnabled
            ? "Here is what used to be in the Ultrahand overlay: Overclock status, 40MB Memory, USB 3.0, "
              "Redirect Emunand saves to SD, 8GB DRAM status, OpenPak and Translate Interface.\n\n"
              "DBI and the Homebrew App Store are in Tools → Software."_i18n
            : "Here is what used to be in the Ultrahand overlay: Overclock status, 40MB Memory, USB 3.0, "
              "Redirect Emunand saves to SD, 8GB DRAM status and Translate Interface.\n\n"
              "DBI and the Homebrew App Store are in Tools → Software."_i18n, "OK"_i18n);
    }
    m_list->OnUpdate(controller, touch, m_index, m_items.size(), [this](bool touch, auto i) {
        if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);
}

void KefirSettingsMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    FitActionList(vg, m_list, m_items, m_index);
    m_list->Draw(vg, theme, m_items.size(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, m_items[i], m_index == i);
    });
}

void KefirSettingsMenu::SetIndex(s64 index) {
    if (m_items.empty()) {
        m_index = 0;
        return;
    }
    m_index = std::clamp<s64>(index, 0, static_cast<s64>(m_items.size() - 1));
    if (!m_index) {
        m_list->SetYoff(0);
    }
    SetTitleSubHeading(m_items[m_index].description, true);
    SetSubHeading("");
}

void KefirSettingsMenu::OnSelect() {
    if (!m_items.empty() && m_items[m_index].action) {
        m_items[m_index].action();
    }
}


} // namespace sphaira::ui::menu::settings
