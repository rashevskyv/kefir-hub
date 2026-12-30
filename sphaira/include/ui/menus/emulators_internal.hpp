#pragma once

#include "nanovg.h"
#include "rom_games.hpp"
#include "ui/menus/emulators_covers.hpp"
#include "ui/types.hpp"
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui {
class Sidebar;
} // namespace sphaira::ui

namespace sphaira::ui::menu::emulators {

// a page of tiles in the Icons layout, and the covers fetched for one
inline constexpr size_t PAGE = 12;

// what the pages of the Emulators screen have in common
struct Shared {
    Covers covers;
    int changes{}; // goes up when games, collections or the folder for the games are not the same; a page then reads again
};

// one system, as the page with the folders found it
struct Platform {
    std::string console; // the folder under /roms/
    std::string name, maker;
    rom::PlatformLook look{};
};

auto PlatformOf(const std::string& console) -> Platform;

// the games of one system
void OpenGames(const Platform& platform, const std::vector<rom::Game>& games, std::shared_ptr<Shared> shared);

// the first covers of a folder, before it opens
auto FirstCovers(const std::string& console, const std::vector<rom::Game>& games) -> std::vector<Covers::Item>;

// the radius of an icon or a cover in this layout (grid::LayoutType)
auto TileRadius(const Theme* theme, int layout) -> float;

} // namespace sphaira::ui::menu::emulators
