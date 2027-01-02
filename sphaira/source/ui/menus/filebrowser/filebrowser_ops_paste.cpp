#include "ui/menus/filebrowser.hpp"
#include "ui/menus/filebrowser/filebrowser_internal.hpp"
#include "ui/folder_icon.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/error_box.hpp"
#include "fs_diag.hpp"
#include "path_util.hpp"
#include "sd_name.hpp"
#include "move_merge.hpp"
#include "log.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include <memory>

namespace sphaira::ui::menu::filebrowser {

namespace {

// the error box only has the code: errors.txt names the step and the path that failed.
Result Logged(const char* step, const fs::FsPath& path, Result rc) {
    if (R_FAILED(rc) && rc != Result_TransferCancelled) {
        log_write_error("[FB] %s failed 0x%X: %s", step, rc, path.s);
    }
    return fs_diag::ExplainLocked(path, rc);
}

// what MergeMove (move_merge.hpp) needs from a file system.
struct MergeOps {
    fs::Fs* fs;
    ProgressBox* pbox;

    Result Cancelled() { return pbox ? pbox->ShouldExitResult() : Result{}; }
    Result List(const std::string& path, std::vector<std::pair<std::string, bool>>& out) {
        fs::Dir dir;
        std::vector<FsDirectoryEntry> entries;
        R_TRY(Logged("list folder", path, fs->OpenDirectory(path, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir)));
        R_TRY(Logged("list folder", path, dir.ReadAll(entries)));
        for (const auto& e : entries) {
            out.emplace_back(e.name, e.type == FsDirEntryType_Dir);
        }
        R_SUCCEED();
    }
    bool DirExists(const std::string& path) { return fs->DirExists(path); }
    bool FileExists(const std::string& path) { return fs->FileExists(path); }
    Result RenameDirectory(const std::string& from, const std::string& to) { return Logged("move", from, fs->RenameDirectory(from, to)); }
    Result RenameFile(const std::string& from, const std::string& to) { return Logged("move", from, fs->RenameFile(from, to)); }
    Result DeleteFile(const std::string& path) { return Logged("replace", path, fs->DeleteFile(path)); }
    Result DeleteDirectory(const std::string& path) { return Logged("delete the moved folder", path, fs->DeleteDirectory(path)); }
};

// a folder that is already at the target: the two are merged, not renamed. Only on the card and the
// other native file systems (move_merge.hpp says why).
// ponytail: USB and network drives keep the "already exists" error; add them when someone asks.
bool NeedsMerge(fs::Fs* fs, const FileEntry& entry, const fs::FsPath& dst_path) {
    return fs->IsNative() && entry.IsDir() && fs->DirExists(dst_path);
}

// renames keep going after a failure: the other files still move, the first error is shown.
Result MoveOnSameFs(fs::Fs* fs, const FileEntry& entry, const fs::FsPath& src_path, const fs::FsPath& dst_path, bool replace_existing, ProgressBox* pbox = nullptr) {
    if (NeedsMerge(fs, entry, dst_path)) {
        MergeOps ops{fs, pbox};
        R_TRY(Logged("merge folders", src_path, MergeMove(ops, src_path.s, dst_path.s, replace_existing)));
    } else if (entry.IsDir()) {
        // a network or USB drive answers a rename onto a folder with "read or write failed": say what is wrong.
        const auto rc = fs->DirExists(dst_path) ? static_cast<Result>(FsError_PathAlreadyExists) : fs->RenameDirectory(src_path, dst_path);
        R_TRY(Logged("move", src_path, rc));
    } else {
        if (replace_existing && fs->FileExists(dst_path)) {
            R_TRY(Logged("replace", dst_path, fs->DeleteFile(dst_path)));
        }
        R_TRY(Logged("move", src_path, fs->RenameFile(src_path, dst_path)));
    }
    fs_diag::AppChanged(src_path.s, dst_path.s);
    R_SUCCEED();
}

// a folder that is already there is fine, any other failure is not.
Result EnsureDirectory(fs::Fs* fs, const fs::FsPath& path) {
    const auto rc = fs->CreateDirectory(path);
    return R_FAILED(rc) && fs->DirExists(path) ? Result{} : rc;
}

} // namespace

// The one way to paste: the Paste option and the copy between the two panels.
void FsView::Paste() {
    const auto& selected = m_menu->m_selected;
    if (selected.Empty()) {
        return;
    }

    App::PopToMenu();
    if (IsReadOnly(m_path)) {
        App::Notify("Destination folder is read-only"_i18n);
        return;
    }

    // Replace deletes the old file first, which here is the source itself.
    if (m_menu->m_selected.SameFs(this)) {
        for (const auto& e : selected.m_files) {
            if (path::IsSubpathOf(GetNewPath(e), GetNewPath(selected.m_path, e.name))) {
                App::Push<OptionBox>("This is the source folder, or a folder inside it. Choose another folder."_i18n + "\n" + e.GetName(), "OK"_i18n);
                return;
            }
        }
    }

    if (!HasPasteConflicts()) {
        OnPasteCallback(false);
        return;
    }
    App::Push<OptionBox>(
        "One or more files already exist in the destination. Replace existing files?"_i18n,
        "Cancel"_i18n, "Replace"_i18n, 0, [this](auto replace_op){
            if (replace_op && *replace_op) {
                OnPasteCallback(true);
            }
        }
    );
}

void FsView::SendToOtherPanel(SelectedType type) {
    m_menu->AddSelectedEntries(type);
    m_menu->OtherView(this)->Paste();
}

auto FsView::HasPasteConflicts() -> bool {
    auto& selected = m_menu->m_selected;
    if (selected.Empty()) {
        return false;
    }

    auto src_fs = selected.SrcFs();
    if (!src_fs || !m_fs) {
        return false;
    }

    // a move renames a folder whole, unless it is already there: then the two are merged, file by file.
    const bool rename_only = selected.SameFs(this) && selected.m_type == SelectedType::Cut;

    for (const auto& p : selected.m_files) {
        if (p.IsFile()) {
            const auto dst_path = GetNewPath(m_path, p.name);
            if (m_fs->FileExists(dst_path)) {
                return true;
            }
        } else if (p.IsDir() && (!rename_only || NeedsMerge(m_fs.get(), p, GetNewPath(m_path, p.name)))) {
            const auto full_path = GetNewPath(selected.m_path, p.name);
            FsDirCollections collections;
            if (R_SUCCEEDED(get_collections(src_fs, full_path, p.name, collections, false))) {
                for (const auto& c : collections) {
                    const auto base_dst_path = GetNewPath(m_path, c.parent_name);
                    for (const auto& f : c.files) {
                        const auto dst_path = GetNewPath(base_dst_path, f.name);
                        if (m_fs->FileExists(dst_path)) {
                            return true;
                        }
                    }
                }
            }
        }
    }

    return false;
}

void FsView::OnPasteCallback(bool replace_existing) {
    // check if we only have 1 file / folder and is cut (rename). a merge renames many files: off this thread.
    if (m_menu->m_selected.SameFs(this) && m_menu->m_selected.m_files.size() == 1 && m_menu->m_selected.m_type == SelectedType::Cut
            && !NeedsMerge(m_fs.get(), m_menu->m_selected.m_files[0], GetNewPath(m_menu->m_selected.m_files[0]))) {
        const auto& entry = m_menu->m_selected.m_files[0];
        const auto src_path = GetNewPath(m_menu->m_selected.m_path, entry.name);
        if (const auto rc = MoveOnSameFs(m_fs.get(), entry, src_path, GetNewPath(entry), replace_existing); R_FAILED(rc)) {
            App::PushErrorBox(rc, "Failed to copy or move files"_i18n);
        } else if (entry.IsDir()) {
            folder_icon::Moved(folder_icon::KeyOf(m_menu->m_selected.m_source, src_path), folder_icon::KeyOf(m_fs_entry, GetNewPath(entry)));
        }

        m_menu->RefreshViews();
    } else {
        // the folders that have gone to their new place: their icons follow when the thread is done
        const auto moved = std::make_shared<std::vector<std::string>>();
        App::Push<ProgressBox>(0, "Pasting"_i18n, "", [this, replace_existing, moved](auto pbox) -> Result {
            auto& selected = m_menu->m_selected;
            auto src_fs = selected.SrcFs();
            const auto is_same_fs = selected.SameFs(this);

            // without this, a move of two files with one card name loses one of them.
            std::set<std::string> taken;
            const auto claim = [this, &taken](const fs::FsPath& dst) -> Result {
                if (IsSd() && !sd_name::Claim(taken, sd_name::OnCard(dst.toString()))) {
                    log_write("[FB] two files get one name on the card: %s\n", dst.s);
                    R_THROW(FsError_PathAlreadyExists);
                }
                R_SUCCEED();
            };

            if (is_same_fs && selected.m_type == SelectedType::Cut) {
                Result first_error{};
                for (const auto& p : selected.m_files) {
                    pbox->Yield();
                    R_TRY(pbox->ShouldExitResult());

                    const auto src_path = GetNewPath(selected.m_path, p.name);
                    const auto dst_path = GetNewPath(m_path, p.name);

                    pbox->SetTitle(p.name);
                    pbox->NewTransfer("Pasting "_i18n + src_path);

                    auto rc = claim(dst_path);
                    if (R_SUCCEEDED(rc)) {
                        rc = MoveOnSameFs(m_fs.get(), p, src_path, dst_path, replace_existing, pbox);
                    }
                    if (R_FAILED(rc)) {
                        first_error = R_FAILED(first_error) ? first_error : rc;
                    } else if (p.IsDir()) {
                        moved->emplace_back(p.name);
                    }
                }
                return first_error;
            } else {
                FsDirCollections collections;

                const auto on_paste_file = [&](auto& src_path, auto& dst_path) -> Result {
                    if (selected.m_type == SelectedType::Cut) {
                        // update timestamp if possible.
                        if (!m_fs->IsNative()) {
                            FsTimeStampRaw ts;
                            if (R_SUCCEEDED(src_fs->GetFileTimeStampRaw(src_path, &ts))) {
                                m_fs->SetTimestamp(dst_path, &ts);
                            }
                        }

                        // delete src file. folders are removed after.
                        R_TRY(Logged("delete the moved file", src_path, src_fs->DeleteFile(src_path)));
                    }

                    R_SUCCEED();
                };

                // a failed copy names its files: the error box only has the code
                const auto copy_file = [&](const fs::FsPath& src_path, const fs::FsPath& dst_path) -> Result {
                    const auto rc = pbox->CopyFile(src_fs, m_fs.get(), src_path, dst_path, is_same_fs);
                    if (R_FAILED(rc) && rc != Result_TransferCancelled) {
                        // the code first: two long paths may be cut off
                        log_write_error("[FB] copy failed 0x%X: %s -> %s", rc, src_path.s, dst_path.s);
                    }
                    return rc;
                };

                // build list of dirs / files
                for (const auto&p : selected.m_files) {
                    pbox->Yield();
                    R_TRY(pbox->ShouldExitResult());

                    const auto full_path = GetNewPath(selected.m_path, p.name);
                    if (p.IsDir()) {
                        pbox->NewTransfer("Scanning "_i18n + full_path);
                        R_TRY(Logged("list folder", full_path, get_collections(src_fs, full_path, p.name, collections)));
                    }
                }

                for (const auto& p : selected.m_files) {
                    pbox->Yield();
                    R_TRY(pbox->ShouldExitResult());

                    const auto src_path = GetNewPath(selected.m_path, p.name);
                    const auto dst_path = GetNewPath(p);

                    if (p.IsDir()) {
                        pbox->SetTitle(p.name);
                        pbox->NewTransfer("Creating "_i18n + dst_path);
                        R_TRY(Logged("create folder", dst_path, EnsureDirectory(m_fs.get(), dst_path)));
                    } else {
                        pbox->SetTitle(p.name);
                        pbox->NewTransfer("Copying "_i18n + src_path);
                        R_TRY(claim(dst_path));
                        if (replace_existing && m_fs->FileExists(dst_path)) {
                            R_TRY(Logged("delete the old file", dst_path, m_fs->DeleteFile(dst_path)));
                        }
                        R_TRY(copy_file(src_path, dst_path));
                        R_TRY(on_paste_file(src_path, dst_path));
                    }
                }

                // copy everything in collections
                for (const auto& c : collections) {
                    const auto base_dst_path = GetNewPath(m_path, c.parent_name);

                    for (const auto& p : c.dirs) {
                        pbox->Yield();
                        R_TRY(pbox->ShouldExitResult());

                        // const auto src_path = GetNewPath(c.path, p.name);
                        const auto dst_path = GetNewPath(base_dst_path, p.name);

                        pbox->SetTitle(p.name);
                        pbox->NewTransfer("Creating "_i18n + dst_path);
                        R_TRY(Logged("create folder", dst_path, EnsureDirectory(m_fs.get(), dst_path)));
                    }

                    for (const auto& p : c.files) {
                        pbox->Yield();
                        R_TRY(pbox->ShouldExitResult());

                        const auto src_path = GetNewPath(c.path, p.name);
                        const auto dst_path = GetNewPath(base_dst_path, p.name);

                        pbox->SetTitle(p.name);
                        pbox->NewTransfer("Copying "_i18n + src_path);
                        R_TRY(claim(dst_path));
                        if (replace_existing && m_fs->FileExists(dst_path)) {
                            R_TRY(Logged("delete the old file", dst_path, m_fs->DeleteFile(dst_path)));
                        }
                        R_TRY(copy_file(src_path, dst_path));
                        R_TRY(on_paste_file(src_path, dst_path));
                    }
                }

                // moving accross fs is not possible, thus files have to be copied.
                // this leaves the files on the src_fs.
                // the files are deleted one by one after a successfull copy (see above)
                // however this leaves the folders.
                // the folders cannot be deleted until the end as they have to be removed in
                // reverse order so that the folder can be deleted (it must be empty).
                if (selected.m_type == SelectedType::Cut) {
                    R_TRY(DeleteAllCollectionsWithSelected(pbox, src_fs, selected, collections, FsDirOpenMode_ReadDirs));
                    for (const auto& p : selected.m_files) {
                        if (p.IsDir()) {
                            moved->emplace_back(p.name);
                        }
                    }
                }
            }

            R_SUCCEED();
        }, [this, moved, from = m_menu->m_selected.m_source, from_path = m_menu->m_selected.m_path, to_path = m_path](Result rc){
            if (rc != Result_TransferCancelled) {
                App::PushErrorBox(rc, "Failed to copy or move files"_i18n);
            }
            for (const auto& name : *moved) {
                folder_icon::Moved(folder_icon::KeyOf(from, GetNewPath(from_path, name)), folder_icon::KeyOf(m_fs_entry, GetNewPath(to_path, name)));
            }

            m_menu->RefreshViews();
            log_write("did paste\n");
        });
    }
}

} // namespace sphaira::ui::menu::filebrowser
