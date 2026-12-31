// Kefir Settings > OpenPak. Rules: openpak_hosts.hpp / openpak_plan.hpp, card work: openpak_apply.cpp.

#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/settings/settings_kefir.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "ui/menus/settings/settings_tweaks.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "openpak_account.hpp"
#include "openpak_apply.hpp"
#include "openpak_certs.hpp"
#include "ui/openpak_link_box.hpp"
#include "ui/hold_confirm_box.hpp"
#include "ui/option_box.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

namespace {

using namespace detail;
namespace op = ::sphaira::openpak;

auto InstalledFirmwareText() -> std::string {
    const auto v = hosversionGet();
    return std::to_string(HOSVER_MAJOR(v)) + "." + std::to_string(HOSVER_MINOR(v)) + "." + std::to_string(HOSVER_MICRO(v));
}

// Replaces the %s of an i18n text.
auto Fill(std::string fmt, const std::string& arg) -> std::string {
    const auto pos = fmt.find("%s");
    if (pos != std::string::npos) {
        fmt.replace(pos, 2, arg);
    }
    return fmt;
}

// The Status row appears only when Nextendo cannot work: red = no ssl patch, grey = not in use.
auto StatusLamp() -> int {
    return op::FirmwareOk() ? -1 : 0;
}

auto StatusText() -> std::string {
    if (op::FirmwareOk()) {
        return "Not in use"_i18n;
    }
    return op::FirmwareTooOld(hosversionGet()) ? "Firmware too old"_i18n : "No patch for this firmware"_i18n;
}

auto StatusHelp() -> std::string {
    if (!op::FirmwareOk()) {
        return openpak_link::FirmwareNote();
    }
    return "OpenPak works on the emuMMC, or on the sysNAND while Semi-stock is on."_i18n;
}

// A toggle: store the choice, make the card match, restart only if something was really written.
auto ApplyChoice(void (*store)(bool), bool enabled) -> Result {
    if (enabled && !op::FirmwareOk()) {
        openpak_link::PushFirmwareBox();
        R_SUCCEED();
    }
    // the server list comes from openpak.org: without it there is nothing to write
    if (enabled && !op::FetchNetwork()) {
        App::Push<OptionBox>("Could not get the server list from openpak.org. Connect to the internet and try again."_i18n, "OK"_i18n);
        R_SUCCEED();
    }
    store(enabled);
    bool changed{};
    if (const auto rc = op::Reconcile(changed); R_FAILED(rc)) {
        store(!enabled); // the row must not show a choice that the card does not have
        R_THROW(rc);
    }
    if (changed) {
        RebootAfterSetting();
    }
    R_SUCCEED();
}

auto BuildOpenPakItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;

    // The toggle already shows on/off; the Status row stays only where it says why Nextendo cannot work.
    if (!op::FirmwareOk() || op::CurrentMode() == op::Mode::Other) {
        items.emplace_back(SettingsItem{
            "Status"_i18n,
            StatusHelp(),
            [](){ return StatusText(); },
            {},
        });
        items.back().lamp = StatusLamp;
        if (!op::FirmwareOk()) {
            items.back().action = [](){ openpak_link::PushFirmwareBox(); };
        }
    }

    // switching on is not enough: online play also needs an account, so the confirm box says where to make one
    auto account_note = "Online play also needs a free OpenPak account. After the restart, add an account here and link a profile to it:"_i18n +
        "\n" + "Kefir Settings"_i18n + " → OpenPak → " + "Accounts"_i18n;
    if (!op::KefirReady()) {
        account_note += "\n\n" + openpak_link::Fill("Splatoon 3, other new games and matches between players need Kefir %s or newer."_i18n, {std::to_string(op::kMinKefir)});
    }

    KefirSetting emu{
        "OpenPak on emuMMC"_i18n,
        "Sends the online services of supported games to OpenPak on the emuMMC."_i18n,
        [](){ return op::EmuEnabled(); },
        [](bool enabled){ return ApplyChoice(op::SetEmuEnabled, enabled); },
        "The console restarts to apply this. OpenPak uses the real PRODINFO of the console inside the emuMMC; Nintendo servers are not reached."_i18n,
        0.5f,
    };
    emu.note_on = account_note;
    items.emplace_back(MakeKefirToggle(emu));

    // only while Semi-stock is on; the option is switched off when Semi-stock ends
    if (op::CurrentMode() == op::Mode::SemiStock) {
        KefirSetting sys{
            "OpenPak on sysNAND (Semi-stock)"_i18n,
            "Uses OpenPak on the original system instead of the official online. Off by default."_i18n,
            [](){ return op::SysEnabled(); },
            [](bool enabled){ return ApplyChoice(op::SetSysEnabled, enabled); },
            "Semi-stock is meant for the official Nintendo online. With this on, the Nintendo services go to OpenPak instead, so the eShop and other official online features may stop working.\n\nThere is no PRODINFO protection in Semi-stock. The console restarts to apply this."_i18n,
            3.f,
        };
        sys.note_on = account_note;
        items.emplace_back(MakeKefirToggle(sys));
    }

    items.emplace_back(SettingsItem{
        "Check OpenPak"_i18n,
        "Checks the files, the certificate and the connection, and repairs what it can."_i18n,
        {},
        [](){ RunOpenPakCheck(); },
    });

    items.emplace_back(SettingsItem{
        "Accounts"_i18n,
        "OpenPak accounts saved on this console. Add one here before you link a profile."_i18n,
        [](){ const auto n = op::Accounts().size(); return n ? std::to_string(n) : "None"_i18n; },
        [](){ openpak_link::PushAccounts(); },
    });

    items.emplace_back(SettingsItem{
        "System firmware"_i18n,
        // the first 16 digits of the build ID name the firmware well enough and keep the row on one line
        Fill("OpenPak needs a patch for the ssl module of this firmware. ssl ID: %s"_i18n,
             [](){ auto id = op::SslBuildIdText(); return id.empty() ? std::string{"-"} : id.substr(0, 16); }()),
        [](){ return InstalledFirmwareText(); },
        {},
    });

    // read once per page build: loading checks the signature of the saved ceiling
    const auto server = op::LoadNetwork().server;
    items.emplace_back(SettingsItem{
        "Server"_i18n,
        "Address of the OpenPak server, as openpak.org gave it."_i18n,
        [shown = server.empty() ? std::string{"-"} : server](){ return shown; },
        {},
    });

    // One row: the release this Hub carries; when OpenPak has a newer release, the same row says so.
    SettingsItem release{
        "Release in this Hub"_i18n,
        "Patches of OpenPak Switch Patcher, AGPL-3.0 license."_i18n,
        [](){
            const auto v = op::CurrentVersions();
            return op::UpdateAvailable(v) ? v.hub + " · " + Fill("update %s: update Kefir Hub"_i18n, v.latest) : v.hub;
        },
        [](){
            const auto v = op::CurrentVersions();
            if (op::UpdateAvailable(v)) {
                App::Push<OptionBox>(
                    Fill("A newer OpenPak release exists: %s. This Kefir Hub carries an older one, so its patches may not fit the current OpenPak. Update Kefir Hub: Updater → Apps."_i18n, v.latest),
                    "OK"_i18n);
            }
        },
    };
    // red only while an update exists; no lamp otherwise (a lamp function, even one that answers -1, draws a grey dot)
    if (op::UpdateAvailable(op::CurrentVersions())) {
        release.lamp = [](){ return 0; };
    }
    items.emplace_back(std::move(release));

    if (op::RestartNeeded()) {
        items.emplace_back(SettingsItem{
            "Restart needed"_i18n,
            "Restart the console so that the changes take effect."_i18n,
            [](){ return std::string{"!"}; },
            [](){
                App::Push<HoldConfirmBox>("Restart the console so that the changes take effect."_i18n, 0.5f, [](bool ok){
                    if (ok) {
                        RebootAfterSetting();
                    }
                });
            },
        });
    }

    return items;
}

} // namespace

OpenPakMenu::OpenPakMenu() : OpenPakMenu{"OpenPak", BuildOpenPakItems} {}

OpenPakMenu::OpenPakMenu(const std::string& title, Builder build) : MenuBase{title, MenuFlag_None}, m_build{std::move(build)} {
    op::RefreshVersionsAsync();
    m_items = m_build();
    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            OnSelect();
        }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){
            SetPop();
        }})
    );

    MakeList();
    SetIndex(0);
}

void OpenPakMenu::MakeList() {
    const auto rows = std::max<s64>(1, static_cast<s64>(462.f / m_row_h));
    m_list = std::make_unique<List>(1, rows, Vec4{75.f, 132.f, 1145.f, 462.f}, Vec4{75.f, 132.f, 1130.f, m_row_h});
    m_list->SetCaption([this](s64 i){ return m_items[i].kind == SettingsItemKind::Header; });
}

OpenPakMenu::~OpenPakMenu() = default;

void OpenPakMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    op::RefreshVersionsAsync();
    std::string item_label;
    if (!m_items.empty()) {
        item_label = m_items[m_index].label;
    }
    m_items = m_build();
    auto it = std::find_if(m_items.cbegin(), m_items.cend(), [&](const auto& item) {
        return item.label == item_label;
    });
    SetIndex(it == m_items.cend() ? m_index : std::distance(m_items.cbegin(), it));
}

void OpenPakMenu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    m_list->OnUpdate(controller, touch, m_index, m_items.size(), [this](bool touch, auto i) {
        if (touch && i < static_cast<s64>(m_items.size()) && m_items[i].kind == SettingsItemKind::Header) {
            return;
        }
        if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);
}

void OpenPakMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    if (const auto h = ActionListRowHeight(vg, m_items, 1130.f); h != m_row_h) {
        m_row_h = h;
        MakeList();
    }
    m_list->Draw(vg, theme, m_items.size(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, m_items[i], m_index == i);
    });
}

void OpenPakMenu::SetIndex(s64 index) {
    if (m_items.empty()) {
        m_index = 0;
        return;
    }
    m_index = ResolveItemIndex(m_items, index, m_index);
    if (!m_index) {
        m_list->SetYoff(0);
    } else {
        m_list->EnsureVisible(m_index, m_items.size());
    }
    SetTitleSubHeading(m_items[m_index].description, true);
    SetSubHeading("");
}

void OpenPakMenu::OnSelect() {
    if (!m_items.empty() && m_items[m_index].action) {
        m_items[m_index].action();
    }
}

} // namespace sphaira::ui::menu::settings
