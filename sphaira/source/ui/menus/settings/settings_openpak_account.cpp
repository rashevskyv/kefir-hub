// One OpenPak account: sections on the left (also L / R), what openpak.org says on the right.
// X reads it again, Y opens the website, START signs out.

#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "openpak_account.hpp"
#include "ui/option_box.hpp"
#include "web.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

namespace {

using namespace detail;
namespace op = ::sphaira::openpak;

constexpr const char* kSiteAccount = "https://openpak.org/account";
constexpr s64 kSections = 5;
constexpr float kSectionH = 62.f;
constexpr float kRowsH = 480.f;
constexpr float kRowsW = 815.f;

auto SectionLabel(s64 i) -> std::string {
    switch (i) {
        case 0: return "Overview"_i18n;
        case 1: return "Friends"_i18n;
        case 2: return "Linked platforms"_i18n;
        case 3: return "Cloud saves"_i18n;
        default: return "Profiles on this console"_i18n;
    }
}

auto Platform(const std::string& ns) -> std::string {
    return ns == "switch" ? "Switch" : ns == "3ds" ? "3DS" : ns == "wiiu" ? "Wii U" : ns;
}

auto Megabytes(long long bytes) -> std::string {
    return std::to_string((bytes + 500000) / 1000000) + " MB";
}

auto Row(std::string label, std::string description, std::string value) -> SettingsItem {
    return SettingsItem{std::move(label), std::move(description), [v = std::move(value)](){ return v; }, {}};
}

} // namespace

OpenPakAccountMenu::OpenPakAccountMenu(std::string handle) : MenuBase{handle, MenuFlag_None}, m_handle{std::move(handle)} {
    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            if (!m_details.ok) {
                SignInAgain();
            } else if (!m_rows.empty()) {
                m_in_rows = true;
            }
        }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){
            if (m_in_rows) {
                m_in_rows = false;
            } else {
                SetPop();
            }
        }}),
        std::make_pair(Button::X, Action{"Refresh"_i18n, [this](){
            Fetch();
        }}),
        std::make_pair(Button::Y, Action{"Open on openpak.org"_i18n, [](){
            if (const auto rc = WebShow(kSiteAccount); R_FAILED(rc) && !App::IsApplet()) {
                App::PushErrorBox(rc, "Could not open the browser. Open openpak.org/account on your phone."_i18n);
            }
            App::ResetTouchAfterApplet();
        }}),
        std::make_pair(Button::START, Action{"Sign out"_i18n, [this](){
            App::Push<OptionBox>("Remove this account from this console? Profiles stay linked."_i18n, "Cancel"_i18n, "Sign out"_i18n, 0,
                [handle = m_handle](auto choice){
                    if (choice && *choice == 1) {
                        op::AccountSignOut(handle); // the page closes when it gets the focus back
                    }
                });
        }}),
        std::make_pair(Button::L, Action{[this](){
            SetSection(m_section - 1);
        }}),
        std::make_pair(Button::R, Action{[this](){
            SetSection(m_section + 1);
        }})
    );
    m_sections = std::make_unique<List>(1, kSections, Vec4{75.f, 132.f, 305.f, 480.f}, Vec4{75.f, 132.f, 290.f, kSectionH});
    m_sections->SetLayout(List::Layout::GRID);
    m_sections->SetPageJump(false);
    MakeList();
    Fetch();
}

OpenPakAccountMenu::~OpenPakAccountMenu() = default;

void OpenPakAccountMenu::MakeList() {
    const auto rows = std::max<s64>(1, static_cast<s64>(kRowsH / m_row_h));
    m_list = std::make_unique<List>(1, rows, Vec4{390.f, 132.f, kRowsW + 15.f, kRowsH}, Vec4{390.f, 132.f, kRowsW, m_row_h});
    m_list->SetLayout(List::Layout::GRID);
    m_list->SetPageJump(false);
}

void OpenPakAccountMenu::Fetch() {
    m_details = op::AccountFetchDetails(m_handle);
    SetSection(m_details.ok ? m_section : 0);
}

void OpenPakAccountMenu::SetSection(s64 section) {
    m_section = std::clamp<s64>(section, 0, kSections - 1);
    m_row = 0;
    m_in_rows = false;
    m_list->SetYoff(0);
    BuildRows();
    SetTitleSubHeading(SectionLabel(m_section), true);
    SetSubHeading("");
}

void OpenPakAccountMenu::BuildRows() {
    const auto& d = m_details;
    m_rows.clear();
    if (m_section == 4) {
        for (const auto& p : op::AccountProfiles()) {
            if (p.handle == m_handle) {
                m_rows.push_back(Row(p.name, "Profile of this console, linked to this account."_i18n, m_handle));
            }
        }
        if (m_rows.empty()) {
            m_rows.push_back(Row("No profile linked"_i18n, "", ""));
        }
    } else if (!d.ok) {
        m_rows.push_back(Row("Sign in again"_i18n, "The saved sign-in of this account no longer works."_i18n, m_handle));
    } else if (m_section == 0) {
        m_rows.push_back(Row("Name"_i18n, "", d.me.name.empty() ? d.me.handle : d.me.name));
        m_rows.push_back(Row("E-mail"_i18n, "", d.me.email + (d.email_verified ? "" : " (" + "E-mail not confirmed"_i18n + ")")));
        for (const auto& c : d.friend_codes) {
            m_rows.push_back(Row(c.label.empty() ? "Friend code"_i18n : c.label, "Friend code"_i18n, c.value));
        }
    } else if (m_section == 1) {
        for (const auto& f : d.friends) {
            m_rows.push_back(Row(f.name, f.title, f.online ? "Online"_i18n : "Offline"_i18n));
        }
        if (m_rows.empty()) {
            m_rows.push_back(Row("No friends yet"_i18n, "", ""));
        }
    } else if (m_section == 2) {
        for (const auto& p : d.platforms) {
            m_rows.push_back(Row(Platform(p), "", "Linked"_i18n));
        }
        if (m_rows.empty()) {
            m_rows.push_back(Row("None"_i18n, "", ""));
        }
    } else {
        m_rows.push_back(Row("Cloud saves"_i18n, "Set up on openpak.org: the cloud drive is chosen on the website or in the phone app."_i18n,
            !d.storage_known ? "Unavailable"_i18n :
            !d.storage.connected ? "Not connected"_i18n :
            d.storage.kind + " " + Megabytes(d.storage.used) + " / " + Megabytes(d.storage.allowance)));
    }
}

void OpenPakAccountMenu::SignInAgain() {
    OpenPakSignIn([this](const std::string& handle){
        if (handle == m_handle) {
            Fetch();
        } else {
            App::Push<OpenPakAccountMenu>(handle);
        }
    });
}

void OpenPakAccountMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    const auto accounts = op::Accounts();
    if (std::none_of(accounts.begin(), accounts.end(), [this](const auto& a){ return a.info.handle == m_handle; })) {
        SetPop(); // signed out
    }
}

void OpenPakAccountMenu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    if (m_in_rows && controller->GotDown(Button::LEFT)) {
        m_in_rows = false;
    } else if (!m_in_rows && controller->GotDown(Button::RIGHT)) {
        FireAction(Button::A);
        return;
    }
    m_sections->OnUpdate(m_in_rows ? nullptr : controller, touch, m_section, kSections, [this](bool, auto i) {
        App::PlaySoundEffect(SoundEffect_Focus);
        SetSection(i);
    }, this);
    m_list->OnUpdate(m_in_rows ? controller : nullptr, touch, m_row, m_rows.size(), [this](bool touch, auto i) {
        App::PlaySoundEffect(SoundEffect_Focus);
        m_row = i;
        m_in_rows = true;
        if (touch && !m_details.ok) {
            SignInAgain();
        }
    }, this);
}

void OpenPakAccountMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    m_sections->Draw(vg, theme, kSections, m_section, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, Row(SectionLabel(i), "", ""), !m_in_rows && m_section == i);
    });
    if (const auto h = ActionListRowHeight(vg, m_rows, kRowsW); h != m_row_h) {
        m_row_h = h;
        MakeList();
    }
    m_list->Draw(vg, theme, m_rows.size(), m_row, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, m_rows[i], m_in_rows && m_row == i);
    });
}

} // namespace sphaira::ui::menu::settings
