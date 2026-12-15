// Kefir Settings > OpenPak > Accounts: the saved accounts and the sign-in. An account's page: settings_openpak_account.cpp.
// Requests and saving: openpak_account.cpp. A password is typed on a phone or the console and goes only to openpak.org.

#include "ui/menus/settings_menu.hpp"
#include "ui/menus/settings/settings_internal.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "openpak_account.hpp"
#include "openpak_apply.hpp"
#include "swkbd.hpp"
#include "ui/nvg_util.hpp"
#include "ui/openpak_link_box.hpp"
#include "ui/option_box.hpp"
#include "ui/remote_input.hpp"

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

constexpr Vec4 kBar{75.f, 560.f, 1130.f, 70.f};

auto BarHalf(int i) -> Vec4 {
    return {kBar.x + i * kBar.w / 2.f, kBar.y, kBar.w / 2.f, kBar.h};
}

auto BarLabel(int i) -> std::string {
    return i ? "Create account"_i18n : "Sign in"_i18n;
}

auto BarDescription(int i) -> std::string {
    return i ? "Open the OpenPak sign-up page: scan the QR code, or open it in the console's browser."_i18n
             : "Sign in with the e-mail and password of an existing OpenPak account."_i18n;
}

void Finish(const std::string& email, std::string password, const std::function<void(const std::string&)>& done) {
    std::string handle;
    const auto kind = op::AccountSignIn(email, password, handle);
    password.assign(password.size(), '\0');
    switch (kind) {
        case op::SignInKind::Token:
            done(handle);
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

void SignInOnConsole(const std::function<void(const std::string&)>& done) {
    std::string email;
    std::string password;
    if (R_SUCCEEDED(swkbd::ShowText(email, "OpenPak e-mail"_i18n.c_str(), nullptr, 3, 128)) &&
        R_SUCCEEDED(swkbd::ShowPassword(password, "Password"_i18n.c_str(), 8, 128))) {
        Finish(email, std::move(password), done);
    }
}

void SignInFromPhone(const std::function<void(const std::string&)>& done) {
    remote_input::Options opts;
    opts.title = "OpenPak sign-in"_i18n;
    opts.guide = opts.title;
    opts.placeholder = "E-mail"_i18n;
    opts.password_label = "Password"_i18n;
    opts.max_length = 300;
    remote_input::RequestRemoteText(opts, [done](const std::string& text) {
        std::string email;
        std::string password;
        if (op::SplitCredentials(text, email, password)) {
            Finish(email, std::move(password), done);
        }
    });
}

} // namespace

void OpenPakSignIn(std::function<void(const std::string& handle)> done) {
    App::Push<OptionBox>("OpenPak sign-in"_i18n + "\n\n" + "Select input method:"_i18n,
        "Back"_i18n, "Manual (Keyboard)"_i18n, "From Phone / PC"_i18n, 2,
        [done](auto choice) {
            if (choice && *choice == 1) {
                SignInOnConsole(done);
            } else if (choice && *choice == 2) {
                SignInFromPhone(done);
            }
        });
}

OpenPakAccountsMenu::OpenPakAccountsMenu() : MenuBase{"Accounts"_i18n, MenuFlag_None} {
    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            OnSelect();
        }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){
            SetPop();
        }})
    );
    Rebuild();
    MakeList();
}

OpenPakAccountsMenu::~OpenPakAccountsMenu() = default;

void OpenPakAccountsMenu::MakeList() {
    const float h = kBar.y - 14.f - 132.f;
    const auto rows = std::max<s64>(1, static_cast<s64>(h / m_row_h));
    m_list = std::make_unique<List>(1, rows, Vec4{75.f, 132.f, 1145.f, h}, Vec4{75.f, 132.f, 1130.f, m_row_h});
    m_list->SetLayout(List::Layout::GRID);
    m_list->SetPageJump(false);
}

void OpenPakAccountsMenu::Rebuild() {
    m_items.clear();
    for (const auto& a : op::Accounts()) {
        const auto& i = a.info;
        m_items.push_back(SettingsItem{i.name.empty() ? i.handle : i.name, i.email.empty() ? i.handle : i.email,
            [v = a.signed_in ? i.handle : "Sign in again"_i18n](){ return v; },
            [handle = i.handle](){ App::Push<OpenPakAccountMenu>(handle); }});
    }
    Select(m_index, m_items.empty() ? std::max(m_bar, 0) : m_bar);
}

void OpenPakAccountsMenu::OnFocusGained() {
    MenuBase::OnFocusGained();
    Rebuild();
}

void OpenPakAccountsMenu::Select(s64 index, int bar) {
    m_bar = bar;
    m_index = std::clamp<s64>(index, 0, std::max<s64>(0, static_cast<s64>(m_items.size()) - 1));
    if (!m_index && m_list) {
        m_list->SetYoff(0);
    }
    SetTitleSubHeading(m_bar >= 0 ? BarDescription(m_bar) : m_items[m_index].description, true);
    SetSubHeading("");
}

void OpenPakAccountsMenu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);
    for (int i = 0; i < 2; i++) {
        if (touch->is_clicked && touch->in_range(BarHalf(i))) {
            if (m_bar == i) {
                FireAction(Button::A);
            } else {
                App::PlaySoundEffect(SoundEffect_Focus);
                Select(m_index, i);
            }
            return;
        }
    }

    const auto last = static_cast<s64>(m_items.size()) - 1;
    const bool down = controller->GotDown(Button::DOWN);
    if (m_bar >= 0) {
        if (controller->GotDown(Button::LEFT) || controller->GotDown(Button::RIGHT)) {
            App::PlaySoundEffect(SoundEffect_Focus);
            Select(m_index, controller->GotDown(Button::RIGHT) ? 1 : 0);
        } else if (controller->GotDown(Button::UP) && last >= 0) {
            App::PlaySoundEffect(SoundEffect_Focus);
            Select(last, -1);
            return;
        }
    } else if (down && m_index == last) {
        App::PlaySoundEffect(SoundEffect_Focus);
        Select(m_index, 0);
        return;
    }

    // with the cursor on the bar the list still takes touches
    m_list->OnUpdate(m_bar >= 0 ? nullptr : controller, touch, m_index, m_items.size(), [this](bool touch, auto i) {
        if (touch && m_bar < 0 && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            Select(i, -1);
        }
    }, this);
}

void OpenPakAccountsMenu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    if (const auto h = ActionListRowHeight(vg, m_items, 1130.f); h != m_row_h) {
        m_row_h = h;
        MakeList();
    }
    m_list->Draw(vg, theme, m_items.size(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        DrawActionListItem(vg, theme, v, m_items[i], m_bar < 0 && m_index == i);
    });

    gfx::drawRect(vg, kBar, theme->GetColour(ThemeEntryID_GRID), 4.f);
    gfx::drawRect(vg, kBar.x + kBar.w / 2.f, kBar.y, 1.f, kBar.h, theme->GetColour(ThemeEntryID_LINE));
    for (int i = 0; i < 2; i++) {
        const auto half = BarHalf(i);
        if (m_bar == i) {
            gfx::drawRectOutline(vg, theme, 4.f, half);
        }
        gfx::drawText(vg, half.x + half.w / 2.f, half.y + half.h / 2.f, 24.f,
            theme->GetColour(m_bar == i ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT),
            BarLabel(i).c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
}

void OpenPakAccountsMenu::OnSelect() {
    if (m_bar == 0) {
        OpenPakSignIn([](const std::string& handle){ App::Push<OpenPakAccountMenu>(handle); });
    } else if (m_bar == 1) {
        openpak_link::CreateAccount();
    } else if (!m_items.empty()) {
        m_items[m_index].action();
    }
}

} // namespace sphaira::ui::menu::settings
