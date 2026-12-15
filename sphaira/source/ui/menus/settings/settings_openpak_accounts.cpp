// Kefir Settings > OpenPak > Accounts: the OpenPak accounts saved on this console, and one page of details for each.
// Requests and saving: openpak_account.cpp. A password is typed on the console keyboard and goes only to openpak.org.

#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "openpak_account.hpp"
#include "openpak_apply.hpp"
#include "swkbd.hpp"
#include "ui/openpak_link_box.hpp"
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
constexpr size_t kMaxFriends = 20;

// the page that is open: fetched when it opens and again on Refresh
op::AccountDetails g_details;
std::string g_details_handle;

auto Name(const op::AccountInfo& a) -> std::string {
    return a.name.empty() ? a.handle : a.name;
}

auto Platform(const std::string& ns) -> std::string {
    return ns == "switch" ? "Switch" : ns == "3ds" ? "3DS" : ns == "wiiu" ? "Wii U" : ns;
}

auto Megabytes(long long bytes) -> std::string {
    return std::to_string((bytes + 500000) / 1000000) + " MB";
}

auto Row(std::string label, std::string description, std::string value, std::function<void()> action = {}) -> SettingsItem {
    return SettingsItem{std::move(label), std::move(description), [v = std::move(value)](){ return v; }, std::move(action)};
}

// e-mail and password on the console keyboard; a saved account opens its page
void SignIn() {
    std::string email;
    std::string password;
    if (R_FAILED(swkbd::ShowText(email, "OpenPak e-mail"_i18n.c_str(), nullptr, 3, 128)) ||
        R_FAILED(swkbd::ShowPassword(password, "Password"_i18n.c_str(), 8, 128))) {
        return;
    }
    std::string handle;
    const auto kind = op::AccountSignIn(email, password, handle);
    password.assign(password.size(), '\0');
    switch (kind) {
        case op::SignInKind::Token:
            g_details_handle.clear();
            App::Push<OpenPakListMenu>(handle, [handle](){ return BuildOpenPakAccountDetails(handle); });
            break;
        case op::SignInKind::Rejected:
            App::Push<OptionBox>("Wrong e-mail or password."_i18n, "OK"_i18n);
            break;
        case op::SignInKind::TwoFactor:
            App::Push<OptionBox>("This account uses two-factor sign-in. Kefir Hub cannot sign in to it yet."_i18n, "OK"_i18n);
            break;
        case op::SignInKind::Suspended:
            App::Push<OptionBox>("This account is suspended."_i18n, "OK"_i18n);
            break;
        default:
            App::Push<OptionBox>("Could not sign in. Check the internet connection and try again."_i18n, "OK"_i18n);
    }
}

} // namespace

auto BuildOpenPakAccountsItems() -> std::vector<SettingsItem> {
    std::vector<SettingsItem> items;
    for (const auto& a : op::Accounts()) {
        items.push_back(Row(Name(a.info), a.info.email.empty() ? a.info.handle : a.info.email,
            a.signed_in ? a.info.handle : "Sign in again"_i18n,
            [handle = a.info.handle](){
                g_details_handle.clear();
                App::Push<OpenPakListMenu>(handle, [handle](){ return BuildOpenPakAccountDetails(handle); });
            }));
    }
    items.push_back(Row("Sign in"_i18n, "Sign in with the e-mail and password of an existing OpenPak account."_i18n, {}, [](){ SignIn(); }));
    items.push_back(Row("Create account"_i18n, "Open the OpenPak sign-up page: scan the QR code, or open it in the console's browser."_i18n, {},
        [](){ openpak_link::CreateAccount(); }));
    return items;
}

auto BuildOpenPakAccountDetails(const std::string& handle) -> std::vector<SettingsItem> {
    if (g_details_handle != handle) {
        g_details = op::AccountFetchDetails(handle);
        g_details_handle = handle;
    }
    const auto& d = g_details;
    std::vector<SettingsItem> items;
    if (!d.ok) {
        items.push_back(Row("Sign in again"_i18n, "The saved sign-in of this account no longer works."_i18n, handle, [handle](){
            op::AccountSignOut(handle); // the account is added again by the sign-in
            SignIn();
            g_details_handle.clear();
        }));
    } else {
        items.push_back(Row("Name"_i18n, handle, Name(d.me)));
        items.push_back(Row("E-mail"_i18n, "", d.me.email + (d.email_verified ? "" : " (" + "E-mail not confirmed"_i18n + ")")));
        for (const auto& c : d.friend_codes) {
            items.push_back(Row(c.label.empty() ? "Friend code"_i18n : c.label, "Friend code"_i18n, c.value));
        }
        std::string platforms;
        for (const auto& p : d.platforms) {
            platforms += (platforms.empty() ? "" : ", ") + Platform(p);
        }
        items.push_back(Row("Linked platforms"_i18n, "", platforms.empty() ? "None"_i18n : platforms));
        items.push_back(Row("Cloud saves"_i18n, "Set up on openpak.org: the cloud drive is chosen on the website or in the phone app."_i18n,
            !d.storage_known ? "Unavailable"_i18n :
            !d.storage.connected ? "Not connected"_i18n :
            d.storage.kind + " " + Megabytes(d.storage.used) + " / " + Megabytes(d.storage.allowance)));
        if (d.friends.empty()) {
            items.push_back(Row("Friends"_i18n, "", "No friends yet"_i18n));
        }
        for (size_t i = 0; i < d.friends.size() && i < kMaxFriends; i++) {
            const auto& f = d.friends[i];
            items.push_back(Row(f.name, f.title, f.online ? "Online"_i18n : "Offline"_i18n));
        }
        if (d.friends.size() > kMaxFriends) {
            items.push_back(Row("Friends"_i18n, "", "... " + std::to_string(d.friends.size() - kMaxFriends)));
        }
    }
    bool any = false;
    for (const auto& p : op::AccountProfiles()) {
        if (p.handle == handle) {
            items.push_back(Row(p.name, "Profile of this console, linked to this account."_i18n, handle));
            any = true;
        }
    }
    if (!any) {
        items.push_back(Row("Profiles on this console"_i18n, "", "No profile linked"_i18n));
    }
    items.push_back(Row("Open on openpak.org"_i18n, "The website shows the same account; it asks for the sign-in again."_i18n, {}, [](){
        if (const auto rc = WebShow(kSiteAccount); R_FAILED(rc) && !App::IsApplet()) {
            App::PushErrorBox(rc, "Could not open the browser. Open openpak.org/account on your phone."_i18n);
        }
        App::ResetTouchAfterApplet();
    }));
    items.push_back(Row("Refresh"_i18n, "Read the account from openpak.org again."_i18n, {}, [](){ g_details_handle.clear(); }));
    items.push_back(Row("Sign out"_i18n, "Remove this account from this console. Profiles stay linked."_i18n, {}, [handle](){
        App::Push<OptionBox>("Remove this account from this console? Profiles stay linked."_i18n, "Cancel"_i18n, "Sign out"_i18n, 0,
            [handle](auto choice){
                if (choice && *choice == 1) {
                    op::AccountSignOut(handle);
                    g_details_handle.clear();
                }
            });
    }));
    return items;
}

OpenPakListMenu::OpenPakListMenu(std::string title, std::function<std::vector<SettingsItem>()> build)
    : MenuBase{title, MenuFlag_None}, m_build{std::move(build)} {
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

OpenPakListMenu::~OpenPakListMenu() = default;

void OpenPakListMenu::MakeList() {
    const auto rows = std::max<s64>(1, static_cast<s64>(462.f / m_row_h));
    m_list = std::make_unique<List>(1, rows, Vec4{75.f, 132.f, 1145.f, 462.f}, Vec4{75.f, 132.f, 1130.f, m_row_h});
    m_list->SetLayout(List::Layout::GRID);
    m_list->SetPageJump(false);
}

void OpenPakListMenu::Rebuild() {
    m_items = m_build();
    SetIndex(m_index);
}

void OpenPakListMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    Rebuild();
}

void OpenPakListMenu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    m_list->OnUpdate(controller, touch, m_index, m_items.size(), [this](bool touch, auto i) {
        if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);
}

void OpenPakListMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    if (const auto h = ActionListRowHeight(vg, m_items, 1130.f); h != m_row_h) {
        m_row_h = h;
        MakeList();
    }
    m_list->Draw(vg, theme, m_items.size(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, m_items[i], m_index == i);
    });
}

void OpenPakListMenu::SetIndex(s64 index) {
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

void OpenPakListMenu::OnSelect() {
    if (!m_items.empty() && m_items[m_index].action) {
        m_items[m_index].action();
        Rebuild(); // a refresh or a sign-out changes the rows at once
    }
}

} // namespace sphaira::ui::menu::settings
