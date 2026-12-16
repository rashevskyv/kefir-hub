#pragma once

namespace sphaira::ui::menu::hats {

// "Download Kefir Cheats" and "Download 60FPS/GFX Cheats": downloads the whole pack into memory,
// then lists only the installed games it has cheats for; the user ticks games and only their
// cheats are added, by name, to the files there. Nothing is unpacked for games not on the console.
// tick_installed_version: games with a file for the installed version start ticked.
void PromptCheatPackDownload(const char* title, const char* url, bool tick_installed_version);

} // namespace sphaira::ui::menu::hats
