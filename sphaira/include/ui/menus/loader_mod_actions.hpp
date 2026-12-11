#pragma once

// Switch 2: what can be done with a game loader's mod. Game Details and the NUP card use it.

#include "mod_loader_store.hpp"

#include <functional>

namespace sphaira::ui::menu {

// switches the mod and says how it went; `done` reloads the caller's list.
void SwitchLoaderMod(const mods::LoaderMod& mod, bool enable, const std::function<void()>& done);
// the "Mod Actions" sidebar.
void ShowLoaderModActions(const mods::LoaderMod& mod, std::function<void()> done);

} // namespace sphaira::ui::menu
