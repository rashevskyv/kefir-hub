#pragma once

#include "ui/menus/menu_base.hpp"

#include <string>
#include <utility>
#include <vector>

namespace sphaira::ui::menu::nup_games {

// the title id and name of every game the tab would list. Reads the card: not for the UI thread.
auto Titles() -> std::vector<std::pair<u64, std::string>>;

// Switch 2 Games, the "Games from files" tab: the NUP games on the card with their icon, path, RM / SR and whether
// they fit the donor (the game the Hub runs inside). A asks which launcher starts it: N Launcher or NX2
// BreRun (nup_launch.hpp). `games` is the installed games tab under it: L goes back to it, B closes both.
void Open(MenuBase* games);

} // namespace sphaira::ui::menu::nup_games
