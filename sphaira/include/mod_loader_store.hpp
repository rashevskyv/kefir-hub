#pragma once

// Switch 2: the game loaders' mods of one game on the memory card. Reads the loaders' game
// folders and carries out mod_loaders.hpp.

#include "mod_loaders.hpp"
#include "fs.hpp"

#include <switch.h>

#include <string>
#include <vector>

namespace sphaira::mods {

struct LoaderMod {
    Loader loader{};
    std::string home; // the loader's folder of the game
    std::string name; // "" and ".": the mods/ folder itself
    bool on{};
};

// the loaders on the card, each with the folder it uses for the game (it may not exist yet).
auto LoaderHomes(u64 tid) -> std::vector<LoaderMod>;
// what they hold for the game.
auto LoadLoaderMods(u64 tid) -> std::vector<LoaderMod>;

auto LoaderModLabel(const LoaderMod& mod) -> std::string;
auto LoaderModPath(const LoaderMod& mod) -> std::string;

// the loader has a game's files out and brings them back later: nothing may change there.
auto IsLoaderLocked(const LoaderMod& mod) -> bool;
// FsError_TargetLocked: see above.
Result SetLoaderMod(const LoaderMod& mod, bool enable);
Result DeleteLoaderMod(const LoaderMod& mod);

} // namespace sphaira::mods
