// The mods folder of a game (/atmosphere/contents/<id>, kaiHEN's on Switch 2): what is in
// it for the badge, how big it is, and "Delete mods".
#include "ui/menus/game/game_internal.hpp"

#include "defines.hpp"
#include "fs.hpp"
#include "mod_store.hpp"
#include "title_info.hpp"

#include <algorithm>
#include <strings.h>
#include <vector>

namespace sphaira::ui::menu::game {
namespace {

auto IsCheatsDir(const FsDirectoryEntry& e) -> bool {
    return e.type == FsDirEntryType_Dir && !strcasecmp(e.name, "cheats");
}

auto ReadEntries(fs::Fs& fs, const fs::FsPath& path, std::vector<FsDirectoryEntry>& out) -> Result {
    fs::Dir dir;
    R_TRY(fs.OpenDirectory(path, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir));
    return dir.ReadAll(out);
}

auto TreeSize(fs::Fs& fs, const fs::FsPath& path, const std::atomic_bool* stop) -> s64 {
    std::vector<FsDirectoryEntry> entries;
    if ((stop && *stop) || R_FAILED(ReadEntries(fs, path, entries))) {
        return 0;
    }
    s64 total{};
    for (const auto& e : entries) {
        total += e.type == FsDirEntryType_Dir ? TreeSize(fs, fs::AppendPath(path, e.name), stop) : e.file_size;
    }
    return total;
}

} // namespace

// a mods folder holding only config.ini or cheats/ is not a mod, so the badge (and the
// details stat) distinguish "no folder", "no mods in it" and "mods present".
// ponytail: the game's own folder only; a mod made only of DLC files or patches gets no badge.
void ProbeModsFolder(Entry& entry) {
    fs::FsNativeSd sd;
    const auto path = title::GetContentsPath(entry.app_id);
    entry.mods_folder = sd.DirExists(path);
    entry.layeredfs = false;
    entry.mods_off = false;
    entry.mods_counted = false; // the folder may have changed: its size is counted again

    std::vector<FsDirectoryEntry> list;
    if (!entry.mods_folder || R_FAILED(ReadEntries(sd, path, list))) {
        return;
    }
    entry.layeredfs = std::ranges::any_of(list, [](const FsDirectoryEntry& e) {
        return mods::IsModEntry(e.name, e.type == FsDirEntryType_Dir);
    });
    // the game reads the parts at the top of the folder and, on a Kefir that stacks mods, the
    // romfs of the enabled_ folders: none of them means nothing is on.
    entry.mods_off = entry.layeredfs && std::ranges::none_of(list, [&](const FsDirectoryEntry& e) {
        const bool dir = e.type == FsDirEntryType_Dir;
        if (mods::IsPartEntry(e.name, dir)) {
            return true;
        }
        const auto folder = dir && mods::CanStack() ? mods::ParseFolderName(e.name) : std::nullopt;
        return folder && folder->enabled && sd.DirExists(fs::AppendPath(fs::AppendPath(path, e.name), "romfs"));
    });
}

auto ModsFolderSize(u64 app_id, const std::atomic_bool* stop) -> s64 {
    fs::FsNativeSd sd;
    const auto root = title::GetContentsPath(app_id);
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(ReadEntries(sd, root, entries))) {
        return 0;
    }
    s64 total{};
    for (const auto& e : entries) {
        if (!IsCheatsDir(e)) {
            total += e.type == FsDirEntryType_Dir ? TreeSize(sd, fs::AppendPath(root, e.name), stop) : e.file_size;
        }
    }
    return total;
}

Result DeleteGameMods(u64 app_id) {
    fs::FsNativeSd sd;
    const auto root = title::GetContentsPath(app_id);
    R_UNLESS(!mods::IsLocked(app_id), FsError_TargetLocked);
    // what lives outside the game's folder: mods in DLC folders, and patch folders.
    for (const auto& mod : mods::Load(app_id)) {
        mods::Delete(app_id, mod.name); // what is left in the game's folder goes below
    }
#ifndef __SWITCH2__ // there they are Switch 1 patches, not kaiHEN's
    R_TRY(mods::DeletePatchFolders(app_id));
#endif
    if (!sd.DirExists(root)) {
        R_SUCCEED();
    }
    std::vector<FsDirectoryEntry> entries;
    R_TRY(ReadEntries(sd, root, entries));
    bool kept_cheats{};
    for (const auto& e : entries) {
        const auto path = fs::AppendPath(root, e.name);
        if (IsCheatsDir(e)) {
            kept_cheats = true;
        } else if (e.type == FsDirEntryType_Dir) {
            R_TRY(sd.DeleteDirectoryRecursively(path));
        } else {
            R_TRY(sd.DeleteFile(path));
        }
    }
    // an empty contents folder would still read as "Mods folder: Empty".
    if (!kept_cheats) {
        R_TRY(sd.DeleteDirectory(root));
    }
    R_SUCCEED();
}

} // namespace sphaira::ui::menu::game
