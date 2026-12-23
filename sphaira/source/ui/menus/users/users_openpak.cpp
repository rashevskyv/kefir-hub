// The OpenPak view of the Users page: console profiles on the left, OpenPak accounts on the right, a linked
// profile and its account on one row, "Sign in | Create account" below.

#include "ui/menus/users_menu.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "openpak_apply.hpp"
#include "ui/menus/settings_menu.hpp"
#include "ui/nvg_util.hpp"
#include "ui/openpak_link_box.hpp"
#include "ui/option_box.hpp"
#include "ui/sidebar.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::users {
namespace {

namespace op = ::sphaira::openpak;

constexpr Vec4 kBar{75.f, 560.f, 1130.f, 70.f};
constexpr float kHalfW = 545.f;
constexpr float kRightX = 585.f; // the account cell inside a row
constexpr float kAvatar = 60.f;

auto BarHalf(int i) -> Vec4 {
    return {kBar.x + i * kBar.w / 2.f, kBar.y, kBar.w / 2.f, kBar.h};
}

auto Initial(const std::string& s) -> std::string {
    // the first UTF-8 character, upper case when it is ASCII
    size_t n = 1;
    while (n < s.size() && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) {
        n++;
    }
    auto out = s.substr(0, n);
    if (out.size() == 1 && out[0] >= 'a' && out[0] <= 'z') {
        out[0] = static_cast<char>(out[0] - 32);
    }
    return out;
}

// two lines next to a picture, centred in the row
void DrawCellText(NVGcontext* vg, Theme* theme, const Vec4& cell, const std::string& title, const std::string& sub, bool selected) {
    const float x = cell.x + 10.f + kAvatar + 14.f;
    nvgSave(vg);
    nvgIntersectScissor(vg, x, cell.y, cell.x + cell.w - 12.f - x, cell.h);
    gfx::drawTextArgs(vg, x, cell.y + cell.h / 2.f - 11.f, 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE,
        theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT), "%s", title.c_str());
    gfx::drawTextArgs(vg, x, cell.y + cell.h / 2.f + 13.f, 14.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE,
        theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", sub.c_str());
    nvgRestore(vg);
}

void DrawAccount(NVGcontext* vg, Theme* theme, const Vec4& cell, const std::string& name, const std::string& sub, bool selected) {
    const float cx = cell.x + 10.f + kAvatar / 2.f;
    const float cy = cell.y + cell.h / 2.f;
    nvgBeginPath(vg);
    nvgCircle(vg, cx, cy, kAvatar / 2.f - 1.f);
    nvgFillColor(vg, theme->GetColour(ThemeEntryID_LINE_SEPARATOR));
    nvgFill(vg);
    nvgStrokeColor(vg, theme->GetColour(ThemeEntryID_LINE));
    nvgStrokeWidth(vg, 2.f);
    nvgStroke(vg);
    gfx::drawTextArgs(vg, cx, cy, 25.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
        theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", Initial(name).c_str());
    DrawCellText(vg, theme, cell, name, sub, selected);
}

// the empty side of a row: a thin frame with what is missing
void DrawEmpty(NVGcontext* vg, Theme* theme, const Vec4& cell, const std::string& text, NVGcolor colour) {
    nvgBeginPath(vg);
    nvgRoundedRect(vg, cell.x + 6.f, cell.y + 6.f, cell.w - 12.f, cell.h - 12.f, 5.f);
    nvgStrokeColor(vg, theme->GetColour(ThemeEntryID_LINE));
    nvgStrokeWidth(vg, 1.f);
    nvgStroke(vg);
    nvgSave(vg);
    nvgIntersectScissor(vg, cell.x + 12.f, cell.y, cell.w - 24.f, cell.h);
    gfx::drawTextArgs(vg, cell.x + cell.w / 2.f, cell.y + cell.h / 2.f, 15.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
        colour, "%s", text.c_str());
    nvgRestore(vg);
}

auto AccountLine(const op::AccountSummary& a) -> std::string {
    if (!a.signed_in) {
        return "Sign in again"_i18n;
    }
    return a.info.email.empty() ? a.info.handle : a.info.handle + "  ·  " + a.info.email;
}

auto AccountName(const op::AccountSummary& a) -> std::string {
    return a.info.name.empty() ? a.info.handle : a.info.name;
}

void ConfirmSignOut(const std::string& handle) {
    App::Push<OptionBox>("Remove this account from this console? Profiles stay linked."_i18n, "Cancel"_i18n, "Sign out"_i18n, 0,
        [handle](auto choice){
            if (choice && *choice == 1) {
                op::AccountSignOut(handle); // the page reloads when it gets the focus back
            }
        });
}

void SignIn() {
    menu::settings::OpenPakSignIn([](const std::string& handle){
        App::Push<menu::settings::OpenPakAccountMenu>(handle);
    });
}

} // namespace

auto Menu::FindAccount(const std::string& handle) const -> const op::AccountSummary* {
    for (const auto& a : m_accounts) {
        if (a.info.handle == handle) {
            return &a;
        }
    }
    return nullptr;
}

auto Menu::FreeAccount() const -> const op::AccountSummary& {
    return m_accounts[m_free_accounts[m_index - m_items.size()]];
}

void Menu::LoadOpenPak() {
    m_accounts = op::Accounts();
    m_free_accounts.clear();
    const auto links = op::AccountProfiles();
    for (auto& item : m_items) {
        item.mark = openpak_link::MarkOf(item);
        item.account.clear();
        if (op::RowRank(item.mark) != 0) {
            continue;
        }
        for (const auto& link : links) {
            if (link.uid_hex == item.uid_hex) {
                item.account = link.handle;
            }
        }
    }
    for (size_t i = 0; i < m_accounts.size(); i++) {
        const auto& handle = m_accounts[i].info.handle;
        if (std::none_of(m_items.begin(), m_items.end(), [&](const auto& u){ return u.account == handle; })) {
            m_free_accounts.push_back(i);
        }
    }
}

void Menu::SelectBar(int bar) {
    m_bar = bar;
    if (bar < 0) {
        SetIndex(m_index);
        return;
    }
    SetTitleSubHeading(bar ? "Open the OpenPak sign-up page: scan the QR code, or open it in the console's browser."_i18n
                           : "Sign in with the e-mail and password of an existing OpenPak account."_i18n, true);
    SetSubHeading("");
}

// true: the bar used this frame
auto Menu::UpdateBar(Controller* controller, TouchInfo* touch) -> bool {
    for (int i = 0; i < 2; i++) {
        if (touch->is_clicked && touch->in_range(BarHalf(i))) {
            if (m_bar == i) {
                RunBar();
            } else {
                App::PlaySoundEffect(SoundEffect_Focus);
                SelectBar(i);
            }
            return true;
        }
    }
    const auto last = RowCount() - 1;
    if (m_bar < 0) {
        if (controller->GotDown(Button::DOWN) && m_index >= last) {
            App::PlaySoundEffect(SoundEffect_Focus);
            SelectBar(0);
            return true;
        }
        return false;
    }
    if (controller->GotDown(Button::LEFT) || controller->GotDown(Button::RIGHT)) {
        App::PlaySoundEffect(SoundEffect_Focus);
        SelectBar(controller->GotDown(Button::RIGHT) ? 1 : 0);
    } else if (controller->GotDown(Button::UP) && last >= 0) {
        App::PlaySoundEffect(SoundEffect_Focus);
        m_index = last;
        SelectBar(-1);
    }
    // the list still takes touches
    m_list->OnUpdate(nullptr, touch, m_index, RowCount(), [this](bool, auto i) {
        App::PlaySoundEffect(SoundEffect_Focus);
        m_bar = -1;
        SetIndex(i);
    }, this);
    return true;
}

void Menu::RunBar() {
    if (m_bar == 0) {
        SignIn();
    } else {
        openpak_link::CreateAccount();
    }
}

void Menu::DrawPairRow(NVGcontext* vg, Theme* theme, const Vec4& v, s64 i) {
    const bool selected = m_bar < 0 && m_index == i;
    const bool profile = i < static_cast<s64>(m_items.size());
    const bool pair = profile && op::RowRank(m_items[i].mark) == 0;
    const Vec4 left{v.x, v.y, kHalfW, v.h};
    const Vec4 right{v.x + kRightX, v.y, kHalfW, v.h};
    const auto panel = theme->GetColour(ThemeEntryID_GRID);

    if (selected) {
        gfx::drawRect(vg, v, theme->GetColour(ThemeEntryID_SELECTED_BACKGROUND), 5.f);
        gfx::drawRectOutline(vg, theme, 4.f, v);
    } else if (pair) {
        gfx::drawRect(vg, v, panel, 5.f);
    } else {
        gfx::drawRect(vg, profile ? left : right, panel, 5.f);
    }

    if (!profile) {
        const auto& a = m_accounts[m_free_accounts[i - m_items.size()]];
        DrawEmpty(vg, theme, left, "No profile linked"_i18n, theme->GetColour(ThemeEntryID_TEXT_INFO));
        DrawAccount(vg, theme, right, AccountName(a), AccountLine(a), selected);
        return;
    }

    auto& item = m_items[i];
    if (item.selected) {
        gfx::drawMarkedRow(vg, theme, v);
    }
    gfx::drawImage(vg, Vec4{v.x + 10.f, v.y + (v.h - kAvatar) / 2.f, kAvatar, kAvatar}, item.image ?: App::GetDefaultImage(), 5);
    DrawCellText(vg, theme, left, item.nickname, item.uid_hex, selected);

    if (pair) {
        if (const auto* a = FindAccount(item.account)) {
            DrawAccount(vg, theme, right, AccountName(*a), AccountLine(*a), selected);
        } else if (!item.account.empty()) {
            DrawAccount(vg, theme, right, item.account, "Not saved on this console"_i18n, selected);
        } else {
            DrawEmpty(vg, theme, right, "Linked to OpenPak"_i18n, theme->GetColour(ThemeEntryID_TEXT_INFO));
        }
        for (const float x : {v.x + kHalfW + 4.f, v.x + kHalfW + 18.f}) {
            nvgBeginPath(vg);
            nvgRoundedRect(vg, x, v.y + v.h / 2.f - 6.f, 20.f, 12.f, 6.f);
            nvgStrokeColor(vg, nvgRGBA(80, 200, 120, 255));
            nvgStrokeWidth(vg, 3.f);
            nvgStroke(vg);
        }
    } else if (item.mark == op::AccountMark::OtherLink) {
        DrawEmpty(vg, theme, right, "Linked to another account: unlink it first"_i18n, theme->GetColour(ThemeEntryID_ERROR));
    } else {
        DrawEmpty(vg, theme, right, "Not linked"_i18n, theme->GetColour(ThemeEntryID_TEXT_INFO));
    }
}

void Menu::DrawOpenPak(NVGcontext* vg, Theme* theme) {
    const auto info = theme->GetColour(ThemeEntryID_TEXT_INFO);
    gfx::drawText(vg, 93.f, 100.f, 15.f, info, "Console profiles"_i18n.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
    gfx::drawText(vg, 75.f + kRightX + 18.f, 100.f, 15.f, info, "OpenPak accounts"_i18n.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_TOP);

    m_list->Draw(vg, theme, RowCount(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        if (i < static_cast<s64>(m_items.size())) {
            TryLoadAvatar(m_items[i]);
        }
        DrawPairRow(vg, theme, v, i);
    });

    gfx::drawRect(vg, kBar, theme->GetColour(ThemeEntryID_GRID), 4.f);
    gfx::drawRect(vg, kBar.x + kBar.w / 2.f, kBar.y, 1.f, kBar.h, theme->GetColour(ThemeEntryID_LINE));
    for (int i = 0; i < 2; i++) {
        const auto half = BarHalf(i);
        if (m_bar == i) {
            gfx::drawRectOutline(vg, theme, 4.f, half);
        }
        const auto label = i ? "Create account"_i18n : "Sign in"_i18n;
        gfx::drawText(vg, half.x + half.w / 2.f, half.y + half.h / 2.f, 24.f,
            theme->GetColour(m_bar == i ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT),
            label.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
}

// the OPENPAK section of the options: what can be done with the row under the cursor
void Menu::AddOpenPakOptions(Sidebar& options) {
    const auto details = [&options](const std::string& handle) {
        options.Add<SidebarEntryCallback>("Account details"_i18n, [handle](){
            App::Push<menu::settings::OpenPakAccountMenu>(handle);
        }, true)->SetIcon(ThemeEntryID_ICON_FILE);
    };
    options.Add<SidebarEntryHeader>("OPENPAK");

    if (!OnProfileRow()) {
        const auto handle = FreeAccount().info.handle;
        details(handle);
        for (const auto& item : m_items) {
            if (!op::CanSignIn(item.mark)) {
                continue;
            }
            options.Add<SidebarEntryCallback>(openpak_link::Fill("Link profile %s"_i18n, {item.nickname}), [this, user = account_link::User{item}, handle](){
                openpak_link::LinkTo(user, handle, [this](){ Refresh(); });
            }, true, openpak_link::LinkNote(handle))->SetIcon(ActionIcon::Join);
        }
        options.Add<SidebarEntryCallback>("Sign out"_i18n, [handle](){ ConfirmSignOut(handle); }, true)->SetIcon(ActionIcon::Cut);
        return;
    }

    const auto& item = m_items[m_index];
    if (op::RowRank(item.mark) == 0) {
        if (FindAccount(item.account)) {
            details(item.account);
        }
        options.Add<SidebarEntryCallback>("Unlink from OpenPak"_i18n, [this](){
            ConfirmUnlinkNintendoAccount();
        }, true, "Remove Nintendo Account link data from the selected profiles, or from the current profile if none are selected. Console will reboot."_i18n)->SetIcon(ActionIcon::Cut);
    } else if (item.mark == op::AccountMark::OtherLink) {
        options.Add<SidebarEntryCallback>("Unlink Nintendo Account"_i18n, [this](){
            ConfirmUnlinkNintendoAccount();
        }, true, "Remove Nintendo Account link data from the selected profiles, or from the current profile if none are selected. Console will reboot."_i18n)->SetIcon(ActionIcon::Cut);
    } else {
        for (const auto& a : m_accounts) {
            const auto handle = a.info.handle;
            options.Add<SidebarEntryCallback>(openpak_link::Fill("Link to %s"_i18n, {handle}), [this, user = account_link::User{item}, handle](){
                openpak_link::LinkTo(user, handle, [this](){ Refresh(); });
            }, true, openpak_link::LinkNote(handle))->SetIcon(ActionIcon::Join);
        }
        if (m_accounts.empty()) {
            options.Add<SidebarEntryCallback>("Sign in"_i18n, [](){ SignIn(); }, true)->SetIcon(ActionIcon::Join);
            options.Add<SidebarEntryCallback>("Create OpenPak account"_i18n, [](){
                openpak_link::CreateAccount();
            }, true)->SetIcon(ActionIcon::Insert);
        }
    }
}

} // namespace sphaira::ui::menu::users
