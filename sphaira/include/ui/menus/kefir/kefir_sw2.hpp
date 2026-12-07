#pragma once

// The Updater of Switch 2: the kaiHEN builds (official, forks, the user's own links) and the Apps tab.
// Kefir and the firmware of the Switch 1 Updater do not apply here.

#include "ui/list.hpp"
#include "ui/menus/menu_base.hpp"
#include "kaihen_update.hpp"

#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::kefir {

class AppsTab;

struct Sw2Menu final : MenuBase {
    Sw2Menu();
    ~Sw2Menu();

    auto GetShortTitle() const -> const char* override { return "Updater"; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

private:
    void SetTab(s64 tab);
    void Reload(); // the builds and the one on the card
    void DisplayOptions();

    std::unique_ptr<List> m_list;
    std::unique_ptr<AppsTab> m_apps; // made when its tab is first opened: its check reads the whole card
    std::vector<kaihen_update::Build> m_builds;
    std::string m_selected_repo;
    std::string m_version;
    s64 m_index{};
    s64 m_tab{}; // 0 kaiHEN, 1 Apps
};

} // namespace sphaira::ui::menu::kefir
