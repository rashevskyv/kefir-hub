#pragma once

// The mods of one game on the memory card: reads its title folders (the game's and its
// DLCs') and patch folders, and carries out the plans of mod_plan.hpp. All of it is
// renames; only the Delete functions remove files.

#include "mod_plan.hpp"
#include "fs.hpp"

#include <switch.h>

#include <string>
#include <vector>

namespace sphaira::ui { struct ProgressBox; }

namespace sphaira::mods {

// exefs_patches/<title id> <mod name>/ holds the IPS files of a mod.
#ifdef __SWITCH2__
inline constexpr const char* PATCHES_ROOT = "/kaihen/exefs_patches"; // the loaders own it: Kefir Hub writes nothing there
#else
inline constexpr const char* PATCHES_ROOT = "/atmosphere/exefs_patches";
#endif
auto PatchFolderPath(u64 app_id, std::string_view name) -> fs::FsPath;

// Switch 2: a game loader's files are in this title folder (mod_staged.hpp). Nothing in it
// is listed or changed; the functions below answer FsError_TargetLocked.
auto IsLocked(u64 app_id) -> bool;
auto LockedText() -> std::string;

// this Kefir reads the romfs of every enabled_ folder of a game, so mods that are only a
// romfs are on together (mod_plan.hpp, Title::stack). False on any other loader.
auto CanStack() -> bool;
// the romfs folders the loader layers for the game, first wins: "" is the romfs at the top
// of the title folder, the others are mods that are on (mod_merge_plan.hpp, Roots).
auto StackedRoots(u64 app_id) -> std::vector<std::string>;

// sorted by name, the unnamed mod last.
auto Load(u64 app_id) -> std::vector<Mod>;
auto CountCheatFiles(u64 app_id) -> size_t;

// where one mod is on the card, for sending it to another console. `rel` is what a mod source
// calls it (mod_install_plan.hpp): "contents/<id>/romfs" or "exefs_patches/<name>/<id>.ips".
struct ModRoot {
    fs::FsPath path;
    std::string rel; // empty for a mod's folder: its content goes under "contents/<id>"
    u64 tid{};
    bool folder{};   // an enabled_/disabled_ folder
};
auto Roots(u64 app_id, const std::string& name) -> std::vector<ModRoot>;

// FsError_PathAlreadyExists: it cannot be done without overwriting something.
// Switching a mod on switches off the active ones it collides with; their names are
// added to `turned_off` ("" is the unnamed mod).
Result SetEnabled(u64 app_id, const std::string& name, bool enable, std::vector<std::string>* turned_off = nullptr);
// the active mods that switching `name` on would switch off. Changes nothing.
auto WouldTurnOff(u64 app_id, const std::string& name) -> std::vector<std::string>;
Result Rename(u64 app_id, const std::string& name, const std::string& new_name);
// with a progress box the files go one by one with a bar: one recursive delete holds the card for the
// whole tree, and the console answers nothing meanwhile (2026-12-15).
Result Delete(u64 app_id, const std::string& name, ui::ProgressBox* pbox = nullptr);
// the folders (or files) at `paths`, as above.
Result RemoveTrees(ui::ProgressBox* pbox, fs::Fs& fs, const std::vector<fs::FsPath>& paths);
// every patch folder of the game, for "Delete mods".
Result DeletePatchFolders(u64 app_id);

// patch folders put there by hand. Which game they are for shows only in the file names,
// which are the executable's build id.
auto HasLoosePatchFolders() -> bool;
auto LoadLoosePatches(const ModuleId& id) -> std::vector<Mod>;
// renames only the files made for this build.
Result SetLoosePatchEnabled(const std::string& folder, const ModuleId& id, bool enable);

} // namespace sphaira::mods
