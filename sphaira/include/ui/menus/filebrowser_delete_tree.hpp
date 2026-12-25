#pragma once

#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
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

// the file name and the rate under the bar, and a short pause so the UI and the other card users get a turn
// (18k deletes in a row left the console deaf to the buttons, 2026-12-15).
inline void Progress(ProgressBox* pbox, const char* name, s64 done, s64 total) {
    if (done % 16 == 0) {
        const auto seconds = pbox->GetStats().seconds;
        pbox->SetTransfer(name);
        pbox->SetAltLine(std::to_string(done) + " / " + std::to_string(total) + " · " +
            std::to_string(seconds > 0 ? static_cast<s64>(done / seconds) : 0) + " " + "files"_i18n + "/s");
    }
    svcSleepThread(1'000'000);
}

// deletes `path` and everything under it; `done` counts every file and folder removed, `path` included.
// On failure `failed` names the file or folder that could not be deleted, for the error box.
inline Result Delete(ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& path, s64& done, s64 total, fs::FsPath& failed) {
    std::vector<FsDirectoryEntry> entries;
    failed = path;
    R_TRY(List(fs, path, entries));
    for (const auto& e : entries) {
        R_TRY(pbox->ShouldExitResult());
        const auto child = Join(path, e.name);
        if (e.type == FsDirEntryType_Dir) {
            R_TRY(Delete(pbox, fs, child, done, total, failed));
        } else {
            failed = child;
            R_TRY(fs->DeleteFile(child));
            pbox->UpdateTransfer(++done, total);
            Progress(pbox, e.name, done, total);
        }
    }
    failed = path;
    if (const auto rc = fs->DeleteDirectory(path); rc == FsError_DirectoryNotEmpty) {
        // the listing missed some entries (0x1002 on the console, 2026-12-17): the native call removes the rest
        log_write("[DELETE] %s not empty after its listing was deleted, deleting recursively\n", path.s);
        if (R_FAILED(fs->DeleteDirectoryRecursively(path))) {
            return rc;
        }
    } else {
        R_TRY(rc);
    }
    pbox->UpdateTransfer(++done, total);
    R_SUCCEED();
}

// true when a folder that the console calls "not empty" lists nothing: what is inside has a name that the
// console cannot read (its card driver reads names as Shift-JIS), and only a PC can delete it.
inline bool HoldsUnreadableName(fs::Fs* fs, const fs::FsPath& path, Result rc) {
    std::vector<FsDirectoryEntry> entries;
    return rc == FsError_DirectoryNotEmpty && R_SUCCEEDED(List(fs, path, entries)) && entries.empty();
}

} // namespace delete_tree
} // namespace sphaira::ui::menu::filebrowser
