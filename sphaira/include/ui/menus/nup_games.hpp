#pragma once

#include <switch.h>

#include <string>
#include <utility>
#include <vector>

namespace sphaira::ui::menu::nup_games {

// the title id and name of every game the "Games from files" tab would list. Reads the card: not for the UI thread.
auto Titles() -> std::vector<std::pair<u64, std::string>>;

} // namespace sphaira::ui::menu::nup_games
