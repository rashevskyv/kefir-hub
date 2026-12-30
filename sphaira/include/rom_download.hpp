#pragma once

#include "rom_library.hpp"
#include <functional>
#include <string>
#include <vector>

namespace sphaira::rom {

// The user's archive.org collections of the Emulators screen. `changed` runs each time the list of collections, the folder
// for the games or the games in it are not the same any more; the page behind counts again when it is back on screen.

// as kept on the card
auto Collections() -> std::vector<Collection>;

// asks for the folder for the games, reads the item and shows its files
void OpenCollection(const Collection& c, std::function<void()> changed);

// asks, then takes it from the list; the downloaded games stay
void RemoveCollection(const Collection& c, std::function<void()> changed);

// popular items, a search or an item id. No console: that is the first question
void AddCollection(const std::string& console, std::function<void()> changed);

} // namespace sphaira::rom
