#include "ui/menus/filebrowser.hpp"
#include "path_util.hpp"
#include "ui/menus/filebrowser_assoc.hpp"
#include "ui/menus/filebrowser_delete_tree.hpp"
#include "ui/menus/filebrowser/filebrowser_internal.hpp"
#include "download.hpp"
#include "ui/folder_icon.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#if ENABLE_NETWORK_INSTALL
#include "ui/menus/dbi_menu.hpp"
#endif
#include "ui/error_box.hpp"
#include "log.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "nro.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "threaded_file_transfer.hpp"
#include "minizip_helper.hpp"
#include "web.hpp"
#include "yati/yati.hpp"
#include "ui/menus/homebrew.hpp"
#include "title_info.hpp"
#ifdef __SWITCH2__
#include "nup_launch.hpp"
#include "ui/menus/nup_games.hpp"
#endif
#include <cstring>
#include <cstdio>
#include <ctime>
#include <memory>
#include <ranges>
#include <algorithm>
#include <vector>
#include <string>

namespace sphaira::ui::menu::filebrowser {

using namespace detail;

void FsView::OnDeleteCallback() {
    bool use_progress_box{true};
    std::vector<std::string> icons; // of the folders that go
    for (const auto& p : m_menu->m_selected.m_files) {
        if (p.IsDir() && folder_icon::Any()) {
            icons.push_back(folder_icon::KeyOf(m_fs_entry, GetNewPath(m_menu->m_selected.m_path, p.name)));
        }
    }
    if (IsSd()) {
        m_fs->SetIgnoreReadOnly(m_menu->m_ignore_read_only.Get());
    }

    // check if we only have 1 file / folder
    if (m_menu->m_selected.m_files.size() == 1) {
        const auto& entry = m_menu->m_selected.m_files[0];
        const auto full_path = GetNewPath(m_menu->m_selected.m_path, entry.name);

        if (entry.IsDir()) {
            if (!m_fs->IsNative()) {
                bool empty{};
                m_fs->IsDirEmpty(full_path, &empty);
                if (empty) {
                    if (auto rc = m_fs->DeleteDirectory(full_path); R_FAILED(rc)) {
                        App::PushErrorBox(rc, "Failed to delete directory"_i18n);
                    } else {
                        std::ranges::for_each(icons, folder_icon::Deleted);
                    }
                    use_progress_box = false;
                }
            }
        } else {
            if (auto rc = delete_tree::DeleteOne(m_fs.get(), full_path); R_FAILED(rc)) {
                log_write_error("[FB] delete failed 0x%X: %s", rc, full_path.s);
                App::PushErrorBox(rc, "Failed to delete file"_i18n);
            }
            use_progress_box = false;
        }
    }

    if (!use_progress_box) {
        m_menu->RefreshViews();
        log_write("did delete\n");
    } else {
        // the file or folder that failed, named in the error box
        auto failed = std::make_shared<fs::FsPath>();
        App::Push<ProgressBox>(0, "Deleting"_i18n, "", [this, failed](auto pbox) -> Result {
            auto& selected = m_menu->m_selected;
            auto src_fs = m_fs.get(); // the files were chosen in this very view

            if (src_fs->IsNative()) {
                s64 total{}, done{};
                for (const auto& p : selected.m_files) {
                    total++;
                    if (p.IsDir()) {
                        pbox->NewTransfer("Scanning "_i18n + GetNewPath(selected.m_path, p.name));
                        R_TRY(delete_tree::Count(pbox, src_fs, GetNewPath(selected.m_path, p.name), total));
                    }
                }
                pbox->SetHideSpeed(true);

                for (const auto& p : selected.m_files) {
                    pbox->Yield();
                    R_TRY(pbox->ShouldExitResult());

                    const auto full_path = GetNewPath(selected.m_path, p.name);
                    pbox->SetTitle(p.name);
                    pbox->NewTransfer("Deleting "_i18n + full_path.toString());

                    if (p.IsDir()) {
                        log_write("deleting dir: %s\n", full_path.s);
                        R_TRY(delete_tree::Delete(pbox, src_fs, full_path, done, total, *failed));
                    } else {
                        log_write("deleting file: %s\n", full_path.s);
                        *failed = full_path;
                        R_TRY(delete_tree::DeleteOne(src_fs, full_path));
                        pbox->UpdateTransfer(++done, total); // DeleteTree counts a folder itself
                    }
                }
                R_SUCCEED();
            }

            FsDirCollections collections;
            // build list of dirs / files
            for (const auto& p : selected.m_files) {
                pbox->Yield();
                R_TRY(pbox->ShouldExitResult());

                const auto full_path = GetNewPath(selected.m_path, p.name);
                if (p.IsDir()) {
                    pbox->NewTransfer("Scanning "_i18n + full_path);
                    if (const auto rc = get_collections(src_fs, full_path, p.name, collections); R_FAILED(rc)) {
                        return delete_tree::Failed("list folder", src_fs, full_path, rc, failed.get());
                    }
                }
            }

            return DeleteAllCollectionsWithSelected(pbox, src_fs, selected, collections, FsDirOpenMode_ReadDirs|FsDirOpenMode_ReadFiles, failed.get());
        }, [this, failed, icons](Result rc){
            if (R_SUCCEEDED(rc)) {
                std::ranges::for_each(icons, folder_icon::Deleted);
            }
            if (!failed->empty() && delete_tree::HoldsUnreadableName(m_fs.get(), *failed, rc)) {
                log_write("[DELETE] %s holds an entry with an unreadable name\n", failed->s);
                App::Push<OptionBox>(failed->toString() + "\n\n" + delete_tree::UnreadableNameText(), "OK"_i18n);
            } else if (rc != Result_TransferCancelled) {
                App::PushErrorBox(rc, failed->empty() ? "Failed to delete files"_i18n : "Failed to delete files"_i18n + "\n" + failed->toString());
            }

            m_menu->RefreshViews();
            log_write("did delete\n");
        });
    }
}

#ifdef __SWITCH2__
void FsView::SendSwitch1Files(bool start) {
    std::vector<std::string> listing;
    for (const auto& e : m_entries) {
        if (e.IsFile()) {
            listing.emplace_back(e.name);
        }
    }

    // with each picked file go its split parts and "<it>.update.nsp"
    std::vector<fs::FsPath> files;
    bool all_nsp = m_fs_entry.type != FsType::Network; // the system reads a share too slowly for an update
    for (const auto& entry : GetSelectedEntries()) {
        all_nsp &= path::EqualsIC(entry.GetExtension(), "nsp");
        for (const auto& name : nup_launch::Switch1Set(listing, entry.name)) {
            const auto file = GetNewPath(m_path, name);
            if (std::ranges::none_of(files, [&file](const auto& f) { return !std::strcmp(f, file); })) {
                files.emplace_back(file);
            }
        }
    }
    if (files.empty()) {
        return;
    }

    PauseRemoteMetadata();
    std::function<void()> update;
    if (all_nsp) {
        update = [this] { App::ConfirmInstall([this] { InstallFiles(); }, true); };
    }
    nup_games::SendSwitch1(m_fs.get(), std::move(files), IsSd(), std::move(update), start, [this] { m_menu->RefreshViews(); });
}
#endif

void FsView::InstallFiles() {
    const auto targets = GetSelectedEntries();

#if ENABLE_NETWORK_INSTALL
    PauseRemoteMetadata();
    std::vector<fs::FsPath> paths;
    std::vector<s64> source_sizes;
    paths.reserve(targets.size());
    source_sizes.reserve(targets.size());
    for (const auto& entry : targets) {
        paths.emplace_back(GetNewPath(entry));
        source_sizes.emplace_back(entry.file_size);
    }
    App::Push<ui::menu::dbi::Menu>(MenuFlag_None, m_fs.get(), std::move(paths), std::move(source_sizes),
        m_fs_entry.type == FsType::Network);
    return;
#else
    // stop background metadata requests competing with the installer for
    // the remote filesystem. Resumed on focus gained.
    PauseRemoteMetadata();
    auto failures = std::make_shared<std::vector<std::pair<std::string, Result>>>();

    auto question = "Install Selected files?"_i18n;
    if (m_fs_entry.type == FsType::Archive) {
        question += "\n\n" + "These files are inside an archive and install straight from it. That is slower than a plain file, and a damaged archive stops the install. If you have the space, extract them first."_i18n;
    }

    App::Push<OptionBox>(question, "No"_i18n, "Yes"_i18n, 0, [this, targets, failures](auto op_index){
        if (op_index && *op_index) {
            App::PopToMenu();

            App::Push<ui::ProgressBox>(0, "Installing "_i18n, "", [this, targets, failures](auto pbox) -> Result {
                for (auto& e : targets) {
                    R_TRY(pbox->ShouldExitResult());
                    pbox->SetTitle(e.GetName());

                    const auto rc = yati::InstallFromFile(pbox, m_fs.get(), GetNewPath(e));
                    if (R_FAILED(rc)) {
                        if (pbox->ShouldExit()) {
                            return rc;
                        }

                        log_write("failed to install %s: 0x%X\n", e.name, rc);
                        failures->emplace_back(e.GetName(), rc);
                        continue;
                    }

                    App::Notify("Installed "_i18n + e.GetName());
                }

                R_SUCCEED();
            }, [this, targets, failures](Result rc){
                if (R_FAILED(rc)) {
                    App::PushErrorBox(rc, "File install failed!"_i18n);
                    return;
                }

                for (auto& entry : m_entries) {
                    const auto is_target = std::ranges::any_of(targets, [&entry](const auto& target){
                        return !std::strcmp(entry.name, target.name);
                    });
                    if (!is_target) {
                        continue;
                    }

                    entry.selected = std::ranges::any_of(*failures, [&entry](const auto& failure){
                        return failure.first == entry.name;
                    });
                }

                m_selected_count = 0;
                for (const auto& entry : m_entries) {
                    if (entry.selected) {
                        m_selected_count++;
                    }
                }
                m_menu->UpdateSubheading();

                if (!failures->empty()) {
                    PopupList::Items items;
                    items.reserve(failures->size());

                    for (const auto& [name, fail_rc] : *failures) {
                        char rc_buf[32]{};
                        std::snprintf(rc_buf, sizeof(rc_buf), "0x%X", fail_rc);
                        items.emplace_back(name + " (" + rc_buf + ")");
                    }

                    App::Push<PopupList>("Install errors"_i18n, std::move(items), [](auto){});
                }
            });
        }
    });
#endif
}

auto FsView::CheckIfUpdateFolder() -> Result {
    R_UNLESS(IsSd(), Result_FileBrowserDirNotDaybreak);
    R_UNLESS(m_fs->IsNative(), Result_FileBrowserDirNotDaybreak);

    // check that we have enough ncas and not too many
    R_UNLESS(m_entries.size() > 150 && m_entries.size() < 300, Result_FileBrowserDirNotDaybreak);

    // check that all entries end in .nca
    for (auto& e : m_entries) {
        // check that we are at the bottom level
        R_UNLESS(e.type == FsDirEntryType_File, Result_FileBrowserDirNotDaybreak);

        const auto ext = std::strrchr(e.name, '.');
        R_UNLESS(ext && path::EqualsIC(ext, ".nca"), Result_FileBrowserDirNotDaybreak);
    }

    R_SUCCEED();
}

auto FsView::get_collection(fs::Fs* fs, const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollection& out, bool inc_file, bool inc_dir, bool inc_size) -> Result {
    out.path = path;
    out.parent_name = parent_name;

    const auto fetch = [fs, &path](std::vector<FsDirectoryEntry>& out, u32 flags) -> Result {
        fs::Dir d;
        R_TRY(fs->OpenDirectory(path, flags, &d));
        return d.ReadAll(out);
    };

    if (inc_file) {
        u32 flags = FsDirOpenMode_ReadFiles;
        if (!inc_size) {
            flags |= FsDirOpenMode_NoFileSize;
        }
        R_TRY(fetch(out.files, flags));
    }

    if (inc_dir) {
        R_TRY(fetch(out.dirs, FsDirOpenMode_ReadDirs));
    }

    R_SUCCEED();
}

auto FsView::get_collections(fs::Fs* fs, const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollections& out, bool inc_size) -> Result {
    // get a list of all the files / dirs
    FsDirCollection collection;
    R_TRY(get_collection(fs, path, parent_name, collection, true, true, inc_size));

    // a cut-off join names a missing entry; say what is wrong instead.
    const auto fits = [&path](const FsDirectoryEntry& e) {
        return path::JoinFits(path.s, e.name, sizeof(fs::FsPath) - 1);
    };
    R_UNLESS(std::ranges::all_of(collection.files, fits) && std::ranges::all_of(collection.dirs, fits), FsError_TooLongPath);

    log_write("got collection: %s parent_name: %s files: %zu dirs: %zu\n", path.s, parent_name.s, collection.files.size(), collection.dirs.size());
    out.emplace_back(collection);

    for (const auto&p : collection.dirs) {
        // use heap as to not explode the stack
        const auto new_path = std::make_unique<fs::FsPath>(FsView::GetNewPath(path, p.name));
        const auto new_parent_name = std::make_unique<fs::FsPath>(FsView::GetNewPath(parent_name, p.name));
        log_write("trying to get nested collection: %s parent_name: %s\n", new_path->s, new_parent_name->s);
        R_TRY(get_collections(fs, *new_path, *new_parent_name, out, inc_size));
    }

    R_SUCCEED();
}

auto FsView::get_collection(const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollection& out, bool inc_file, bool inc_dir, bool inc_size) -> Result {
    return get_collection(m_fs.get(), path, parent_name, out, true, true, inc_size);
}

auto FsView::get_collections(const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollections& out, bool inc_size) -> Result {
    return get_collections(m_fs.get(), path, parent_name, out, inc_size);
}

Result FsView::DeleteAllCollections(ProgressBox* pbox, fs::Fs* fs, const FsDirCollections& collections, u32 mode, fs::FsPath* failed) {
    // delete everything in collections, reversed
    for (const auto& c : std::views::reverse(collections)) {
        const auto delete_func = [&](auto& array) -> Result {
            for (const auto& p : array) {
                pbox->Yield();
                R_TRY(pbox->ShouldExitResult());

                const auto full_path = FsView::GetNewPath(c.path, p.name);
                pbox->SetTitle(p.name);
                pbox->NewTransfer("Deleting "_i18n + full_path.toString());
                if ((mode & FsDirOpenMode_ReadDirs) && p.type == FsDirEntryType_Dir) {
                    log_write("deleting dir: %s\n", full_path.s);
                    if (const auto rc = fs->DeleteDirectory(full_path); R_FAILED(rc)) {
                        return delete_tree::Failed("delete folder", fs, full_path, rc, failed);
                    }
                    svcSleepThread(1e+5);
                } else if ((mode & FsDirOpenMode_ReadFiles) && p.type == FsDirEntryType_File) {
                    log_write("deleting file: %s\n", full_path.s);
                    if (const auto rc = fs->DeleteFile(full_path); R_FAILED(rc)) {
                        return delete_tree::Failed("delete file", fs, full_path, rc, failed);
                    }
                    svcSleepThread(1e+5);
                }
            }

            R_SUCCEED();
        };

        R_TRY(delete_func(c.files));
        R_TRY(delete_func(c.dirs));
    }

    R_SUCCEED();
}

Result DeleteAllCollectionsWithSelected(ProgressBox* pbox, fs::Fs* fs, const SelectedStash& selected, const FsDirCollections& collections, u32 mode, fs::FsPath* failed) {
    R_TRY(FsView::DeleteAllCollections(pbox, fs, collections, mode, failed));

    for (const auto& p : selected.m_files) {
        pbox->Yield();
        R_TRY(pbox->ShouldExitResult());

        const auto full_path = FsView::GetNewPath(selected.m_path, p.name);
        pbox->SetTitle(p.name);
        pbox->NewTransfer("Deleting "_i18n + full_path.toString());

        if ((mode & FsDirOpenMode_ReadDirs) && p.type == FsDirEntryType_Dir) {
            log_write("deleting dir: %s\n", full_path.s);
            if (const auto rc = fs->DeleteDirectory(full_path); R_FAILED(rc)) {
                return delete_tree::Failed("delete folder", fs, full_path, rc, failed);
            }
        } else if ((mode & FsDirOpenMode_ReadFiles) && p.type == FsDirEntryType_File) {
            log_write("deleting file: %s\n", full_path.s);
            if (const auto rc = fs->DeleteFile(full_path); R_FAILED(rc)) {
                return delete_tree::Failed("delete file", fs, full_path, rc, failed);
            }
        }
    }

    R_SUCCEED();
}

auto FsView::IsReadOnly(const fs::FsPath& path) const -> bool {
    if (m_fs_entry.IsReadOnly()) {
        return true;
    }
    if (m_menu->m_ignore_read_only.Get()) {
        return false;
    }
    return fs::is_read_only(path);
}

auto FsView::AnySelectedReadOnly() const -> bool {
    const auto entries = GetSelectedEntries();
    for (const auto& e : entries) {
        if (IsReadOnly(GetNewPath(e))) {
            return true;
        }
    }
    return false;
}

} // namespace sphaira::ui::menu::filebrowser
