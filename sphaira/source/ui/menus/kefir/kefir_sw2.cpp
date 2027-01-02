// The Updater of Switch 2. See kefir_sw2.hpp.
#include "ui/menus/kefir/kefir_sw2.hpp"
#include "ui/menus/kefir/kefir_apps.hpp"
#include "ui/menus/kefir/kefir_internal.hpp"
#include "ui/nvg_util.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "kaihen_plugins.hpp"
#include "mod_update.hpp"

#include <algorithm>

namespace sphaira::ui::menu::kefir {
namespace {

constexpr float BUILD_ROW_H = 110.f;
constexpr float BUILD_ROW_GAP = 8.f;
constexpr s64 TAB_COUNT = 2;

} // namespace

Sw2Menu::Sw2Menu() : MenuBase{"Updater"_i18n, MenuFlag_None} {
    this->SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){
            if (m_tab == 1) {
                m_apps->Activate();
            } else if (!m_builds.empty()) {
                kaihen_update::InstallFrom(m_builds[m_index].repo);
            }
        }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){ SetPop(); }}),
        std::make_pair(Button::L, Action{"Previous tab"_i18n, [this](){ SetTab((m_tab + TAB_COUNT - 1) % TAB_COUNT); }}),
        std::make_pair(Button::R, Action{"Next tab"_i18n, [this](){ SetTab((m_tab + 1) % TAB_COUNT); }}),
        std::make_pair(Button::START, Action{"Options"_i18n, [this](){ DisplayOptions(); }})
    );

    const auto& page = UPDATER_KEFIR_PAGE;
    const Vec4 v{page.x + 35.f, page.y, page.w - 70.f, BUILD_ROW_H};
    m_list = std::make_unique<List>(1, 4, page, v, Vec2{0.f, BUILD_ROW_GAP});
    m_list->SetScrollBarPos(page.x + page.w - 10.f, page.y, page.h);
    Reload();
}

Sw2Menu::~Sw2Menu() = default;

void Sw2Menu::Reload() {
    m_builds = kaihen_update::Builds();
    m_version = kaihen_update::InstalledVersion();
    // the build on the card is always the first row; when it changes, the cursor goes with it
    if (auto repo = kaihen_update::SelectedRepo(); repo != m_selected_repo) {
        m_selected_repo = std::move(repo);
        m_index = 0;
        m_list->SetYoff(0);
    }
    std::ranges::stable_partition(m_builds, [this](const auto& b){ return b.repo == m_selected_repo; });
    m_index = std::clamp<s64>(m_index, 0, static_cast<s64>(m_builds.size()) - 1);
}

// an install changes the card while this menu is under its boxes: read it again when they close
void Sw2Menu::OnFocusGained() {
    MenuBase::OnFocusGained();
    Reload();
}

void Sw2Menu::SetTab(s64 tab) {
    m_tab = tab;
    if (m_tab == 1) {
        if (!m_apps) {
            m_apps = std::make_unique<AppsTab>(UPDATER_KEFIR_PAGE);
        }
        SetAction(Button::X, Action{"Refresh"_i18n, [this](){
            mods::ForgetCatalogs(); // the user asks for what is new now
            m_apps->Refresh();
        }});
        SetAction(Button::Y, Action{"Update all"_i18n, [this](){ m_apps->UpdateAll(); }});
    } else {
        RemoveAction(Button::X);
        RemoveAction(Button::Y);
    }
    App::PlaySoundEffect(SoundEffect_Focus);
}

void Sw2Menu::DisplayOptions() {
    if (m_tab == 1) {
        m_apps->DisplayOptions(); // the menu of the selected row
        return;
    }
    auto options = std::make_unique<Sidebar>("Updater Options"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    if (kaihen_update::CanReload()) {
        options->Add<SidebarEntryCallback>("Reload kaiHEN"_i18n, [](){
            kaihen_update::Reload();
        }, true, "Start the kaiHEN on the microSD card without a console restart. The Hub closes after that."_i18n)->SetIcon(ActionIcon::Refresh);
    }
    if (kaihen_plugins::IsSupported()) {
        auto* settings = options->Add<SidebarEntryCallback>("kaiHEN settings"_i18n, [](){
            kaihen_plugins::ShowSettings();
        }, "Turn parts of kaiHEN on or off."_i18n);
        settings->SetIcon(ActionIcon::Toggle);
        settings->SetHasSubmenu();
        auto* plugins = options->Add<SidebarEntryCallback>("kaiHEN plugins"_i18n, [](){
            kaihen_plugins::ShowPlugins();
        }, "Start, stop or restart the plugins in /kaihen/plugins."_i18n);
        plugins->SetIcon(ActionIcon::Launch);
        plugins->SetHasSubmenu();
    }
    options->Add<SidebarEntryCallback>("Add fork link"_i18n, [this](){
        kaihen_update::AddFork(this->GetToken(), [this](){ Reload(); });
    }, "Add your own kaiHEN fork: a GitHub repository whose releases have a kaiHEN zip."_i18n)->SetIcon(ActionIcon::Insert);
    options->Add<SidebarEntryCallback>("Remove fork link"_i18n, [this](){
        kaihen_update::RemoveFork([this](){ Reload(); });
    }, "Remove a link you added. The files on the card stay."_i18n)->SetIcon(ActionIcon::Delete);
}

void Sw2Menu::Update(Controller* controller, TouchInfo* touch) {
    MenuBase::Update(controller, touch);

    if (touch && touch->is_clicked && touch->in_range(UPDATER_TAB_BAR)) {
        if (const auto tab = gfx::tabAt(UPDATER_TAB_BAR, TAB_COUNT, touch->cur.x); tab >= 0 && tab != m_tab) {
            SetTab(tab);
        }
        return;
    }
    if (m_tab == 1) {
        m_apps->Update(controller, touch);
        return;
    }
    m_list->OnUpdate(controller, touch, m_index, m_builds.size(), [this](bool touch, auto i) {
        if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            m_index = i;
        }
    }, this);
}

void Sw2Menu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);

    const std::string apps = "Apps"_i18n;
    const char* labels[TAB_COUNT]{"kaiHEN", apps.c_str()};
    gfx::drawTabBar(vg, theme, UPDATER_TAB_BAR, labels, TAB_COUNT, m_tab);

    if (m_tab == 1) {
        m_apps->Draw(vg, theme);
        return;
    }

    m_list->Draw(vg, theme, m_builds.size(), m_index, [this](auto* vg, auto* theme, Vec4 v, auto i) {
        const auto& build = m_builds[i];
        const bool selected = m_index == i;
        const bool on_card = build.repo == m_selected_repo;
        if (selected) {
            gfx::drawRectOutline(vg, theme, 4.f, v);
        } else if (i != static_cast<s64>(m_builds.size()) - 1) {
            gfx::drawRect(vg, v.x, v.y + v.h, v.w, 1.f, theme->GetColour(ThemeEntryID_LINE_SEPARATOR));
        }
        gfx::drawTextBox(vg, v.x + 20.f, v.y + 11.f, 23.f, v.w - 300.f,
            theme->GetColour(on_card ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT), build.repo.c_str());
        gfx::drawTextBox(vg, v.x + 20.f, v.y + 45.f, 16.f, v.w - 40.f,
            theme->GetColour(ThemeEntryID_TEXT_INFO), build.description.c_str());
        if (on_card) {
            const auto status = "On the card:"_i18n + " " + m_version + (build.repo == kaihen_update::FORK_REPO ? " + nx2" : "");
            gfx::drawTextArgs(vg, v.x + v.w - 15.f, v.y + 24.f, 17.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE,
                theme->GetColour(ThemeEntryID_TEXT_SELECTED), "%s", status.c_str());
        }
    });
}

} // namespace sphaira::ui::menu::kefir
