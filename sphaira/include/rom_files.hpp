#pragma once

#include "rom_games.hpp"
#include <functional>
#include <string>
#include <vector>

namespace sphaira::rom {

// the games in the folder of a system on the card, by name
auto ListGames(const std::string& folder) -> std::vector<Game>;

// "Games: 3, 1.20 MB"
auto Describe(const std::vector<Game>& games) -> std::string;

// asks, then deletes every file of these games. `done` runs after the delete, a cancelled or a failed one too.
void ConfirmDelete(const std::string& folder, const std::vector<Game>& targets, std::function<void()> done);

// the emulators that open the game (the same list as the file browser), then it starts in the one picked.
// A folder is an unpacked Wii U game for Cachalote; any other one opens in the file browser.
void Launch(const std::string& folder, const Game& game);

} // namespace sphaira::rom
