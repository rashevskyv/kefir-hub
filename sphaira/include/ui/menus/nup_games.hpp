#pragma once

#include "fs.hpp"

#include <switch.h>

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace sphaira::ui::menu::nup_games {

// the title id and name of every game the "Games from files" tab would list. Reads the card: not for the UI thread.
auto Titles() -> std::vector<std::pair<u64, std::string>>;

// Switch 2 cannot install a Switch 1 game, so its files are copied to the folder of a launcher that runs it.
// `files` are paths on `src` (on_sd: `src` is the card). install_update: the system's own update install,
// empty when it cannot take these files.
void SendSwitch1(fs::Fs* src, std::vector<fs::FsPath> files, bool on_sd, std::function<void()> install_update);

} // namespace sphaira::ui::menu::nup_games
