#include "ui/menus/games_saves_menu.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/menus/save_menu.hpp"
#include "app.hpp"
#include "i18n.hpp"

#include <memory>
#include <optional>

namespace sphaira::ui::menu::games_saves {
namespace {

enum { Tab_Installed, Tab_Deleted, Tab_Backups };

// The page itself: the first tab is the Games menu, the other two are the Saves menu. It stays while the tabs
// change, so the tab row does not move. Both menus keep their cursor; the shown one draws and has the buttons.
struct Shell final : Widget {
    Shell() {
        m_games = std::make_unique<game::Menu>(MenuFlag_TabBar);
        m_games->SetTitle("Games and Saves"_i18n);
        m_games->SetTabBar({"Installed Games"_i18n, "Deleted Games"_i18n, "Backups"_i18n}, Tab_Installed,
            [this](s64 tab) { m_next = tab; });
        // the saves tabs wrap around, so L on the first tab goes to the last one
        m_games->SetAction(Button::L, Action{"Previous tab"_i18n, [this]() { m_next = Tab_Backups; }});
        m_current = m_games.get();
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        m_current->Update(controller, touch);
        if (m_current->ShouldPop()) {
            SetPop();
        } else if (m_next) {
            const auto tab = *m_next;
            m_next.reset();
            Show(tab);
        }
    }

    void Draw(NVGcontext* vg, Theme* theme) override { m_current->Draw(vg, theme); }

    void OnFocusGained() override {
        Widget::OnFocusGained();
        m_current->OnFocusGained();
    }

    void OnFocusLost() override {
        Widget::OnFocusLost();
        m_current->OnFocusLost();
    }

    auto IsMenu() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Page; }
    auto GetFooterOwner() -> Widget* override { return m_current; }
    auto GetChromeOwner() -> MenuBase* override { return m_current; }

private:
    void Show(s64 tab) {
        if (tab == Tab_Installed) {
            m_current->OnFocusLost();
            m_current = m_games.get();
            m_current->OnFocusGained();
            return;
        }
        // a running auto backup writes the files these tabs list
        save::OpenWhenAutoBackupEnds([this, tab]() { ShowSaves(tab == Tab_Deleted ? save::Category::Deleted : save::Category::Backups); });
    }

    void ShowSaves(save::Category category) {
        if (!m_saves) {
            m_saves = std::make_unique<save::Menu>(MenuFlag_None, 0, category);
            m_saves->SetTitle("Games and Saves"_i18n);
            m_saves->SetInstalledTab([this]() { m_next = Tab_Installed; });
        }
        m_current->OnFocusLost();
        m_current = m_saves.get();
        m_saves->ShowTab(category);
    }

    std::unique_ptr<game::Menu> m_games{};
    std::unique_ptr<save::Menu> m_saves{};
    MenuBase* m_current{};
    std::optional<s64> m_next{};
};

} // namespace

void Open() {
    App::Push<Shell>();
}

} // namespace sphaira::ui::menu::games_saves
