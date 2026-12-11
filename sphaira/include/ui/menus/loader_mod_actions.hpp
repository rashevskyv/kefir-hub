#pragma once

// Switch 2: what can be done with a game loader's mods. Game Details and the NUP card use it.

#include "mod_loader_store.hpp"

#include <functional>
#include <vector>

namespace sphaira::ui::menu {

// switches the mods that are not there yet and says how it went; `done` reloads the caller's
// list. Copies: the reload replaces the caller's vector.
void SwitchLoaderMods(std::vector<mods::LoaderMod> targets, bool enable, const std::function<void()>& done);
// the "Mod Actions" sidebar of one mod, or of several.
void ShowLoaderModActions(std::vector<mods::LoaderMod> targets, std::function<void()> done);

} // namespace sphaira::ui::menu
