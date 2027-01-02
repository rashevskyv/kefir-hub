#pragma once

#include "defines.hpp"
#include "fs.hpp"
#include "fs_diag.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/progress_box.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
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
    if (R_FAILED(List(fs, path, entries))) {
        // only the bar counts less. Delete meets this folder again: it gets there by a shorter path, or it
        // logs the folder and names it (report 59: a failed count said only "path not found").
        R_SUCCEED();
    }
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

using fs_diag::RetryLocked;

// errors.txt gets the entry that stopped the job, and `failed` gets it for the error box.
// A path that is too long is not the end: Delete tries again.
inline Result Failed(const char* step, fs::Fs* fs, const fs::FsPath& path, Result rc, fs::FsPath* failed = nullptr) {
    if (failed) {
        *failed = path;
    }
    if (rc != FsError_TooLongPath) {
        fs_diag::LogFailure("delete", step, fs, path, rc);
    }
    return fs_diag::ExplainLocked(path, rc);
}

inline Result DeleteOne(fs::Fs* fs, const fs::FsPath& file) {
    if (const auto rc = RetryLocked([&] { return fs->DeleteFile(file); }); R_FAILED(rc)) {
        return Failed("delete file", fs, file, rc);
    }
    fs_diag::AppChanged(file.s);
    R_SUCCEED();
}

inline Result Delete(ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& path, s64& done, s64 total, fs::FsPath& failed);

inline Result DeleteAsNamed(ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& path, s64& done, s64 total, fs::FsPath& failed) {
    std::vector<FsDirectoryEntry> entries;
    failed = path;
    if (const auto rc = List(fs, path, entries); R_FAILED(rc)) {
        return Failed("list folder", fs, path, rc);
    }
    for (const auto& e : entries) {
        R_TRY(pbox->ShouldExitResult());
        const auto child = Join(path, e.name);
        if (e.type == FsDirEntryType_Dir) {
            R_TRY(Delete(pbox, fs, child, done, total, failed));
        } else {
            failed = child;
            R_TRY(DeleteOne(fs, child));
            ++done;
            pbox->UpdateTransfer(done, std::max(done, total));
            Progress(pbox, e.name, done, std::max(done, total));
        }
    }
    failed = path;
    if (const auto rc = RetryLocked([&] { return fs->DeleteDirectory(path); }); rc == FsError_DirectoryNotEmpty) {
        // the listing missed some entries (0x1002 on the console, 2026-12-17): the native call removes the rest
        log_write("[DELETE] %s not empty after its listing was deleted, deleting recursively\n", path.s);
        if (const auto native_rc = fs->DeleteDirectoryRecursively(path); R_FAILED(native_rc)) {
            log_write_error("[FS] delete: the native call failed too: 0x%X", native_rc);
            return Failed("delete folder", fs, path, rc);
        }
    } else if (R_FAILED(rc)) {
        return Failed("delete folder", fs, path, rc);
    }
    fs_diag::AppChanged(path.s);
    ++done;
    pbox->UpdateTransfer(done, std::max(done, total));
    R_SUCCEED();
}

// deletes `path` and everything under it; `done` counts every file and folder removed, `path` included.
// On failure `failed` names the file or folder that could not be deleted, for the error box.
// A PC or a torrent app can leave files whose full path is longer than the console accepts (about 255
// characters, 0x2EE602). The folder that holds them moves to a short name in the root and is deleted there.
inline Result Delete(ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& path, s64& done, s64 total, fs::FsPath& failed) {
    const auto rc = DeleteAsNamed(pbox, fs, path, done, total, failed);
    if (rc != FsError_TooLongPath) {
        return rc;
    }

    fs::FsPath moved;
    int n = 0;
    do {
        std::snprintf(moved, sizeof(moved), "/.khub_del%03d", n);
    } while (fs->DirExists(moved) && ++n < 1000);
    // no gain (one name alone is too long), or the folder's own path is too long: then its parent moves.
    if (std::strlen(path) <= std::strlen(moved) || R_FAILED(fs->RenameDirectory(path, moved))) {
        return rc;
    }

    log_write("[DELETE] path too long, deleting %s as %s\n", path.s, moved.s);
    const auto moved_rc = Delete(pbox, fs, moved, done, total, failed);
    if (R_FAILED(moved_rc)) {
        if (const auto back = RetryLocked([&] { return fs->RenameDirectory(moved, path); }); R_FAILED(back)) {
            // a cancel shows no error box: the move back must report, or the files stay hidden under a dot name.
            failed = moved;
            return back;
        }
        // what is left is back where the user knows it. A folder deeper down that stayed hidden keeps its name.
        if (!std::strncmp(failed, moved, std::strlen(moved))) {
            failed = path;
        }
    }
    return moved_rc;
}

// true when a folder that the console calls "not empty" lists nothing: what is inside has a name that the
// console cannot read (its card driver reads names as Shift-JIS), and only a PC can delete it.
// The card only: a USB drive or a network mount has another driver, and the message below names the card.
inline bool HoldsUnreadableName(fs::Fs* fs, const fs::FsPath& path, Result rc) {
    std::vector<FsDirectoryEntry> entries;
    return rc == FsError_DirectoryNotEmpty && fs->IsNative() && R_SUCCEEDED(List(fs, path, entries)) && entries.empty();
}

inline auto UnreadableNameText() -> std::string {
    return "Could not delete this folder. It looks empty, but it holds a file or folder with a name that the console cannot read (for example, with Cyrillic letters).\n\nConnect the microSD card to a PC and delete the folder there."_i18n;
}

} // namespace delete_tree
} // namespace sphaira::ui::menu::filebrowser
