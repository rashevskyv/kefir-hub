#pragma once

#include "fs.hpp"
#include "ui/progress_box.hpp"
#include <vector>

namespace sphaira::ui::menu::filebrowser {

// One DeleteDirectoryRecursively call holds the card for the whole tree (minutes for a 37k-file mod
// pack, 2026-12-04): the Hub, HOME and every other card user waited behind it with no way to cancel.
// Entry by entry, the card is free between calls and cancel is checked after each file.
namespace delete_tree {

inline fs::FsPath Join(const fs::FsPath& dir, const char* name) {
    return fs::AppendPath(dir, name);
}

// the entries of one folder; the handle is closed before the caller deletes any of them.
inline Result List(fs::Fs* fs, const fs::FsPath& path, std::vector<FsDirectoryEntry>& out) {
    fs::Dir d;
    R_TRY(fs->OpenDirectory(path, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &d));
    return d.ReadAll(out);
}

// adds the number of files and folders under `path` (not `path` itself) to `count`.
inline Result Count(ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& path, s64& count) {
    std::vector<FsDirectoryEntry> entries;
    R_TRY(List(fs, path, entries));
    for (const auto& e : entries) {
        R_TRY(pbox->ShouldExitResult());
        count++;
        if (e.type == FsDirEntryType_Dir) {
            R_TRY(Count(pbox, fs, Join(path, e.name), count));
        }
    }
    R_SUCCEED();
}

// deletes `path` and everything under it; `done` counts every file and folder removed, `path` included.
inline Result Delete(ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& path, s64& done, s64 total) {
    std::vector<FsDirectoryEntry> entries;
    R_TRY(List(fs, path, entries));
    for (const auto& e : entries) {
        R_TRY(pbox->ShouldExitResult());
        const auto child = Join(path, e.name);
        if (e.type == FsDirEntryType_Dir) {
            R_TRY(Delete(pbox, fs, child, done, total));
        } else {
            R_TRY(fs->DeleteFile(child));
            pbox->UpdateTransfer(++done, total);
        }
    }
    R_TRY(fs->DeleteDirectory(path));
    pbox->UpdateTransfer(++done, total);
    R_SUCCEED();
}

} // namespace delete_tree
} // namespace sphaira::ui::menu::filebrowser
