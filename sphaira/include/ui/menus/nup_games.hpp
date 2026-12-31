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
// empty when it cannot take these files. start: A on a file — one game is started at once.
// changed: files of the card were made or deleted, the caller reads its list again.
void SendSwitch1(fs::Fs* src, std::vector<fs::FsPath> files, bool on_sd, std::function<void()> install_update, bool start = false, std::function<void()> changed = {});

// A on a .nup file of the card: starts it. False when the file is no NUP
bool StartNupFile(const std::string& path);

// NX2 Flow needs three modules of the console to start a Switch 1 game. While the Hub is open over a
// Switch 1 game they are in its memory: then they are written to the card, once, and `done` runs.
// False when there is nothing to take; with `done` (the user waits for a game) a box then says what to do.
bool TakeSwitch1Modules(std::function<void()> done = {});
bool HasSwitch1Modules();

// the folders the user added to the ones "Games from files" always searches
auto GameFolders() -> std::vector<std::string>;
bool SetGameFolder(const std::string& folder, bool add); // false: the list did not change
auto StandardFolders(fs::FsNativeSd& sd) -> std::vector<std::string>; // the ones it always searches
void OpenGameFolders(); // the page that shows both lists and changes the user's

} // namespace sphaira::ui::menu::nup_games
