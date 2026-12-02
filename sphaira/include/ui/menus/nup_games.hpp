#pragma once

#include "ui/menus/menu_base.hpp"

namespace sphaira::ui::menu::nup_games {

// Switch 2 Games, the "NUP games" tab: the NUP games on the card with their icon, path, RM / SR and whether
// they fit the donor (the game the Hub runs inside). A asks which launcher starts it: N Launcher or NX2
// BreRun (nup_launch.hpp). `games` is the installed games tab under it: L goes back to it, B closes both.
void Open(MenuBase* games);

} // namespace sphaira::ui::menu::nup_games
