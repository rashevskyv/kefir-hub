#pragma once
// The Saves tab of a game card: what can be done with the chosen saves.

#include "ui/menus/game/game_save_manager.hpp"

#include <functional>
#include <memory>

namespace sphaira::ui {
class Sidebar;
}

namespace sphaira::ui::menu::save {
struct Menu;
}

namespace sphaira::ui::menu::game {

// one more row per console user who has no save of this game yet, so a backup can be restored there.
void AddMissingUserRows(u64 app_id, std::vector<GameSaveRow>& rows);

// the + menu. `targets`: the marked rows, or the one under the cursor; `all`: every row of the game.
// `helper` does the work: it is made on first use, and the caller keeps it as long as its own menu.
// `add_last` puts the caller's own entries at the end.
void ShowSaveActions(std::shared_ptr<save::Menu>& helper, u64 app_id, const std::string& game_name,
    const std::vector<GameSaveRow>& targets, const std::vector<GameSaveRow>& all, std::function<void()> on_refresh,
    const std::function<void(Sidebar*)>& add_last = {});

} // namespace sphaira::ui::menu::game
