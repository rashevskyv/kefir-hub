#include "ui/menus/filebrowser.hpp"
#include "archive_extract_plan.hpp"
#include "text_helper.hpp"
#include "rom_collections_ui.hpp"
#include "fs_diag.hpp"
#include "path_util.hpp"
#include "zip_extract_plan.hpp"
#include "ui/menus/filebrowser_assoc.hpp"
#include "ui/menus/filebrowser_forwarder.hpp"
#include "ui/folder_icon.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/error_box.hpp"
#include "ui/menus/file_viewer.hpp"
#include "ui/menus/console_files_transfer.hpp"
#include "ui/menus/console_updates_transfer.hpp"
#include "ui/menus/appstore.hpp"
#include "ui/menus/settings_menu.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "utils/devoptab_smb2.hpp"
#include "utils/smb_path.hpp"
#include "utils/utils.hpp"
#include "log.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "defines.hpp"
#include "swkbd.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "haze_helper.hpp"
#include "ui/menus/filebrowser/filebrowser_internal.hpp"

#include <cstring>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>
#include <ranges>
#include <optional>
#include <algorithm>

namespace sphaira::ui::menu::filebrowser {
using namespace detail;

auto FsView::AllSelectedHaveExt(std::span<const std::string_view> exts) const -> bool {
    const auto entries = GetSelectedEntries();
    return !entries.empty() && std::ranges::all_of(entries, [&](const auto& e){
        return e.IsFile() && path::IsAnyOfIC(e.GetExtension(), exts);
    });
}

// what the chosen files are for: play, install, restore, unpack, read, run.
void FsView::AddOpenOptions(Sidebar* options) {
#ifndef __SWITCH2__ // external player (NXMP): not available on Switch 2; Switch 1 shows it only when installed
    if (HasNxmp() && (IsSd() || m_fs_entry.type == FsType::Network) && m_entries_current.size() && !m_selected_count) {
        if (AllSelectedHaveExt(VIDEO_EXTENSIONS) || AllSelectedHaveExt(AUDIO_EXTENSIONS)) {
            options->Add<SidebarEntryCallback>("Play with NXMP"_i18n, [this](){
                if (HasNxmp()) {
                    std::string play_url;
                    if (m_fs_entry.type == FsType::Network) {
                        std::string raw_url = m_fs_entry.url.toString();
                        std::string user = m_fs_entry.user.toString();
                        std::string pass = m_fs_entry.pass.toString();
#ifdef BUILD_SMB2
                        std::string server;
                        std::string share;
                        sphaira::smb::SplitUrl(raw_url, server, share);
                        raw_url = "smb://";
                        if (!user.empty()) {
                            std::string creds = UrlEncode(user);
                            if (!pass.empty()) {
                                creds += ":" + UrlEncode(pass);
                            }
                            creds += "@";
                            raw_url += creds;
                        }
                        raw_url += server;
                        if (!share.empty()) {
                            raw_url += "/" + UrlEncode(share, true);
                        }
                        std::string rel_path = GetNewPathCurrent().toString();
                        if (rel_path.starts_with("smb2:")) {
                            rel_path = rel_path.substr(5);
                        }
                        play_url = raw_url + UrlEncode(rel_path, true);
#else
                        if (!user.empty()) {
                            std::string creds = user;
                            if (!pass.empty()) {
                                creds += ":" + pass;
                            }
                            creds += "@";
                            raw_url.insert(6, creds);
                        }
                        std::string rel_path = GetNewPathCurrent().toString();
                        play_url = raw_url + rel_path;
#endif
                        nro_launch(GetNxmpPath(), nro_add_arg(play_url));
                    } else {
                        play_url = GetNewPathCurrent().toString();
                        nro_launch(GetNxmpPath(), nro_add_arg_file(play_url));
                    }
                }
            }, "Play the selected media file using NXMP player."_i18n)->SetIcon(ActionIcon::Launch);
        }
    }
#endif

#ifdef __SWITCH2__ // installing games needs Switch 1 keys: a launcher runs them, the system takes only an update
    if (m_entries_current.size() && AllSelectedHaveExt(INSTALL_EXTENSIONS)) {
        options->Add<SidebarEntryCallback>("Copy to a launcher"_i18n, [this](){ SendSwitch1Files(); },
            "Switch 2 cannot install Switch 1 games. The file is copied to the folder of a launcher that runs it. An NSP update can be installed here too."_i18n)->SetIcon(ActionIcon::Insert);
    }
#else
    if (m_entries_current.size()) {
        if (AllSelectedHaveExt(INSTALL_EXTENSIONS)) {
            options->Add<SidebarEntryCallback>("Install"_i18n, [this](){
                App::ConfirmInstall([this](){ InstallFiles(); });
            }, "Install the selected NSP/XCI file(s) to the console."_i18n)->SetIcon(ActionIcon::Insert);
        }
#if ENABLE_NETWORK_INSTALL
        if (!GetRecursiveInstallTargets().empty()) {
            options->Add<SidebarEntryCallback>("Install all from folder"_i18n, [this](){
                App::ConfirmInstall([this](){ InstallFolderRecursively(); });
            }, "Scan the selected folder(s) and install what is there: games, updates, DLC, ports, mods, game data and saves."_i18n)->SetIcon(ActionIcon::Insert);
        }
#endif
    }
#endif
    AddModInstallOption(options);

    if (m_entries_current.size() && !m_selected_count && GetEntry().IsFile()) {
        const auto new_path = GetNewPathCurrent();
        const auto name = std::string_view{GetEntry().name};
        if (name.ends_with(".disa") || name.ends_with(".bin") || name.ends_with(".zip") || name.size() == 16 || save::IsDisaSaveFile(m_fs.get(), new_path)) {
            options->Add<SidebarEntryCallback>("Restore save data"_i18n, [this](){
                RestoreSaveFile(GetEntry());
            }, "Restore this save data file to the console."_i18n)->SetIcon(ActionIcon::Undo);
        }
    }

    if (IsSd() && m_entries_current.size() && !m_selected_count && !IsParentEntry(m_index) && GetEntry().IsDir()) {
        options->Add<SidebarEntryCallback>("Restore save data"_i18n, [this](){
            RestoreSaveFile(GetEntry());
        }, "Restore this save backup directory to the console."_i18n)->SetIcon(ActionIcon::Undo);

        const auto folder = GetNewPathCurrent();
        if (IsWiiUFolder(folder)) {
            options->Add<SidebarEntryCallback>("Launch game"_i18n, [this, folder](){
                LaunchWiiUFolder(m_menu->m_assoc_entries, folder);
            },"Start this unpacked Wii U game (folders code, content and meta) in Cachalote."_i18n)->SetIcon(ActionIcon::Launch);
        }
    }
    AddExtractOptions(options);

    if (m_entries_current.size() && !m_selected_count && GetEntry().IsFile()) {
        if (IsSd() && path::IsAnyOfIC(GetEntry().GetExtension(), IMAGE_EXTENSIONS)) {
            options->Add<SidebarEntryCallback>("View Image"_i18n, [this](){
                OpenImageViewer();
            }, "Open the selected image in the built-in viewer."_i18n)->SetIcon(ThemeEntryID_ICON_IMAGE);
        }

        options->Add<SidebarEntryCallback>("View as text"_i18n, [this](){
            App::Push<fileview::Menu>(m_fs.get(), GetNewPathCurrent(), fileview::TextMode::View, !IsReadOnly(GetNewPathCurrent()));
        }, "Open the selected file in read-only text view mode."_i18n)->SetIcon(ThemeEntryID_ICON_FILE);

        if (text_helper::IsTextFile(GetEntry().GetName())) {
            auto edit_entry = options->Add<SidebarEntryCallback>("Edit"_i18n, [this](){
                App::Push<fileview::Menu>(m_fs.get(), GetNewPathCurrent(), fileview::TextMode::Edit, true);
            }, "Open the selected file in text editor mode."_i18n);
            auto remote_entry = options->Add<SidebarEntryCallback>("Edit on PC / phone"_i18n, [this](){
                auto menu = std::make_unique<fileview::Menu>(m_fs.get(), GetNewPathCurrent(), fileview::TextMode::Edit, true);
                menu->QueueRemoteEdit();
                App::Push(std::move(menu));
            }, "Open this file in a browser, edit it there, then Save to send it back."_i18n);
            edit_entry->SetIcon(ActionIcon::Edit);
            remote_entry->SetIcon(ActionIcon::Edit);
            const auto can_edit = [this](){
                return !IsReadOnly(GetNewPathCurrent()) && GetEntry().file_size <= 4 * 1024 * 1024;
            };
            const auto edit_reason = IsReadOnly(GetNewPathCurrent()) ? "File is read-only"_i18n : "File is too large to edit"_i18n;
            edit_entry->Depends(can_edit, edit_reason);
            remote_entry->Depends(can_edit, edit_reason);
        }
    }

#ifndef __SWITCH2__ // forwarders need install; payloads need hekate: neither exists on Switch 2
    if (IsSd() && m_entries_current.size() && !m_selected_count) {
        if (GetEntry().IsFile() && (path::EqualsIC(GetEntry().GetExtension(), "nro") || !m_menu->FindFileAssocFor().empty())) {
            options->Add<SidebarEntryCallback>("Install Forwarder"_i18n, [this](){
                App::ConfirmInstall([this](){ InstallForwarder(); });
            }, "Install a forwarder shortcut for this file."_i18n)->SetIcon(ActionIcon::Insert);
        }
        if (GetEntry().IsFile() && path::EqualsIC(GetEntry().GetExtension(), "bin")) {
            auto launch_entry = options->Add<SidebarEntryCallback>("Launch payload"_i18n, [this](){
                const auto path = GetNewPathCurrent();
                const auto entry_name = GetEntry().GetName();
                App::Push<OptionBox>("Reboot to payload "_i18n + entry_name + "?\n\n" + path.s,
                    "Cancel"_i18n, "Reboot"_i18n, 1, [path](auto op_index) {
                        if (op_index && *op_index == 1) {
                            fs::FsPath launch_path = path;
                            const bool prepared = !utils::isTegraExplorerPayload(path) ||
                                utils::ensureTegraExplorerPayload(launch_path, path);
                            if (!prepared || !utils::rebootToPayload(launch_path)) {
                                App::Push<OptionBox>("Failed to prepare payload launch!"_i18n + "\n" +
                                    "Hekate payload API is not available or payload is invalid."_i18n, "OK"_i18n);
                            }
                        }
                    });
            }, "Reboot console into this payload via Hekate."_i18n);
            launch_entry->SetIcon(ActionIcon::Launch);
        }
    }
#endif
    if (IsSd() && m_entries_current.size()) rom::AddFrontendOptionsFor(options, m_path.s, GetSelectedEntries());
}

// with the cursor on ".." and no ticks there is nothing to cut, copy, delete or pack
auto FsView::HasTargets() const -> bool {
    return !m_entries_current.empty() && !GetSelectedEntries().empty();
}

void FsView::AddClipboardOptions(Sidebar* options) {
    if (!m_menu->m_selected.Empty() && (m_menu->m_selected.Type() == SelectedType::Cut || m_menu->m_selected.Type() == SelectedType::Copy)) {
        auto paste_entry = options->Add<SidebarEntryCallback>("Paste"_i18n, [this](){
            Paste();
        }, "Paste the clipboard contents into the current folder."_i18n);
        paste_entry->SetIcon(ActionIcon::Paste);
        paste_entry->Depends([this](){ return !IsReadOnly(m_path); }, "Destination folder is read-only"_i18n);
    }

    if (HasTargets() && m_menu->IsSplitScreen()) {
        // the other panel is the place to put them: no clipboard in between.
        options->Add<SidebarEntryCallback>("Copy to the other panel"_i18n, [this](){
            SendToOtherPanel(SelectedType::Copy);
        }, "Copy the selected files into the folder that the other panel shows."_i18n)->SetIcon(ActionIcon::FolderCopy);

        auto move_entry = options->Add<SidebarEntryCallback>("Move to the other panel"_i18n, [this](){
            SendToOtherPanel(SelectedType::Cut);
        }, "Move the selected files into the folder that the other panel shows."_i18n);
        move_entry->SetIcon(ActionIcon::FolderMove);
        move_entry->Depends([this](){ return !AnySelectedReadOnly(); }, "Cannot cut read-only files"_i18n);
    } else if (HasTargets()) {
        auto cut_entry = options->Add<SidebarEntryCallback>("Cut"_i18n, [this](){
            m_menu->AddSelectedEntries(SelectedType::Cut);
        }, true, "Move the selected files to the clipboard."_i18n);
        cut_entry->SetIcon(ActionIcon::Cut);
        cut_entry->Depends([this](){ return !AnySelectedReadOnly(); }, "Cannot cut read-only files"_i18n);

        auto copy_entry = options->Add<SidebarEntryCallback>("Copy"_i18n, [this](){
            m_menu->AddSelectedEntries(SelectedType::Copy);
        }, true, "Copy the selected files to the clipboard."_i18n);
        copy_entry->SetIcon(ActionIcon::Copy);
    }
}

void FsView::AddDeleteOption(Sidebar* options) {
    // not on "..": nothing is selected there, and OnDeleteCallback would delete the files of an earlier Copy or Cut.
    if (HasTargets()) {
        auto delete_entry = options->Add<SidebarEntryCallback>("Delete"_i18n, [this](){
            const auto targets = GetSelectedEntries();
            m_menu->AddSelectedEntries(SelectedType::Delete);

            log_write("clicked on delete\n");
            const auto question = targets.size() == 1
                ? "Are you sure you want to delete "_i18n + targets[0].GetName() + "?"
                : "Delete Selected files?"_i18n + " (" + std::to_string(targets.size()) + ")";
            App::Push<OptionBox>(
                question, "No"_i18n, "Yes"_i18n, 0, [this](auto op_index){
                    if (op_index && *op_index) {
                        App::PopToMenu();
                        OnDeleteCallback();
                    }
                }
            );
            log_write("pushed delete\n");
        }, "Permanently delete the selected file(s) or folder(s)."_i18n);
        delete_entry->SetIcon(ActionIcon::Delete);
        delete_entry->Depends([this](){ return !AnySelectedReadOnly(); }, "Cannot delete read-only files"_i18n);
    }
}

void FsView::AddRenameOption(Sidebar* options) {
    if (m_entries_current.size() && !m_selected_count && !IsParentEntry(m_index)) {
        const auto icon_key = GetEntry().IsDir() ? folder_icon::KeyOf(m_fs_entry, GetNewPathCurrent()) : std::string{};
        const bool own_icon = folder_icon::Has(icon_key);
        auto rename_entry = options->Add<SidebarEntryCallback>("Rename"_i18n, [this](){
            std::string out;
            const auto& entry = GetEntry();
            const auto name = entry.GetName();
            if (R_SUCCEEDED(swkbd::ShowText(out, "Set New File Name"_i18n.c_str(), name.c_str())) && !out.empty() && out != name) {
                App::PopToMenu();

                const auto src_path = GetNewPath(entry);
                const auto dst_path = GetNewPath(m_path, out);

                Result rc;
                if (entry.IsFile()) {
                    rc = m_fs->RenameFile(src_path, dst_path);
                } else {
                    rc = m_fs->RenameDirectory(src_path, dst_path);
                }

                if (R_SUCCEEDED(rc)) {
                    fs_diag::AppChanged(src_path.s, dst_path.s);
                    if (entry.IsDir()) {
                        folder_icon::Moved(folder_icon::KeyOf(m_fs_entry, src_path), folder_icon::KeyOf(m_fs_entry, dst_path));
                    }
                    SortAndFindLastFile(true);
                } else {
                    fs_diag::LogFailure("rename", dst_path, m_fs.get(), src_path, rc);
                    const auto msg = fs_diag::ListedButMissing(m_fs.get(), src_path)
                        ? "The console lists this name but cannot open it. Rename it on a computer."_i18n
                        : std::string("Failed to rename file: ") + entry.name;
                    App::PushErrorBox(fs_diag::ExplainLocked(src_path, rc), msg);
                }
            }
        }, own_icon ? "Give the folder another name. Its icon stays."_i18n : "Rename the selected file or folder."_i18n);
        rename_entry->SetIcon(ActionIcon::Edit);
        rename_entry->Depends([this](){ return !AnySelectedReadOnly(); }, "Cannot rename read-only files"_i18n);
        folder_icon::AddOptions(options, icon_key, GetEntry().name);
    }
}

void FsView::DisplayViewOptions() {
    auto options = std::make_unique<Sidebar>("View Options"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    SidebarEntryArray::Items layout_items;
    layout_items.push_back("List"_i18n);
    layout_items.push_back("Icon"_i18n);
    options->Add<SidebarEntryArray>("Layout"_i18n, layout_items, [this](s64& index_out){
        m_menu->SetIconLayout(index_out);
    }, m_menu->IsIconLayout() ? 1 : 0, "Icon shows file thumbnails and folder previews."_i18n)->SetIcon(ActionIcon::Layout);

    SidebarEntryArray::Items sort_items;
    sort_items.push_back("Size"_i18n);
    sort_items.push_back("Alphabetical"_i18n);

    SidebarEntryArray::Items order_items;
    order_items.push_back("Descending"_i18n);
    order_items.push_back("Ascending"_i18n);

    options->Add<SidebarEntryArray>("Sort"_i18n, sort_items, [this](s64& index_out){
        m_menu->m_sort.Set(index_out);
        SortAndFindLastFile();
    }, m_menu->m_sort.Get(), "Select which field to sort files and folders by."_i18n)->SetIcon(ActionIcon::Sort);

    options->Add<SidebarEntryArray>("Order"_i18n, order_items, [this](s64& index_out){
        m_menu->m_order.Set(index_out);
        SortAndFindLastFile();
    }, m_menu->m_order.Get(), "Sort entries from largest to smallest or A to Z."_i18n)->SetIcon(ActionIcon::Sort);

    options->Add<SidebarEntryBool>("Show Hidden"_i18n, m_menu->m_show_hidden.Get(), [this](bool& v_out){
        m_menu->m_show_hidden.Set(v_out);
        SortAndFindLastFile();
    }, "Show files and folders that start with a dot (hidden)."_i18n)->SetIcon(ActionIcon::Toggle);

    options->Add<SidebarEntryBool>("Folders First"_i18n, m_menu->m_folders_first.Get(), [this](bool& v_out){
        m_menu->m_folders_first.Set(v_out);
        SortAndFindLastFile();
    }, "Place folders before files in the listing."_i18n)->SetIcon(ActionIcon::Folder);

    options->Add<SidebarEntryBool>("Hidden Last"_i18n, m_menu->m_hidden_last.Get(), [this](bool& v_out){
        m_menu->m_hidden_last.Set(v_out);
        SortAndFindLastFile();
    }, "Push hidden entries to the bottom of the listing."_i18n)->SetIcon(ActionIcon::Sort);
}

void FsView::AddExtractOptions(Sidebar* options) {
    // extract writes next to the .zip through the SD filesystem: a zip opened from a network share has no such folder.
    if (m_fs_entry.type == FsType::Archive && m_entries_current.size() && m_archive_return_entry.type == FsType::Sd) {
        auto extract_sel = options->Add<SidebarEntryCallback>("Extract selection"_i18n, [this](){
            const auto targets = GetSelectedEntries();
            const auto src_path = m_path;               // current dir inside the archive
            const auto dst_dir = m_archive_return_path; // SD folder the .zip lives in
            App::Push<ProgressBox>(0, "Extracting"_i18n, "", [this, targets, src_path, dst_dir](auto pbox) -> Result {
                auto src_fs = m_fs.get();
                auto dst_fs = std::make_unique<fs::FsNativeSd>(true);

                FsDirCollections collections;
                for (const auto& p : targets) {
                    pbox->Yield();
                    R_TRY(pbox->ShouldExitResult());
                    if (p.IsDir()) {
                        const auto full = GetNewPath(src_path, p.name);
                        pbox->NewTransfer("Scanning "_i18n + full);
                        R_TRY(get_collections(src_fs, full, p.name, collections));
                    }
                }

                for (const auto& p : targets) {
                    pbox->Yield();
                    R_TRY(pbox->ShouldExitResult());
                    const auto src = GetNewPath(src_path, p.name);
                    const auto dst = GetNewPath(dst_dir, p.name);
                    if (p.IsDir()) {
                        pbox->SetTitle(p.name);
                        pbox->NewTransfer("Creating "_i18n + dst);
                        dst_fs->CreateDirectory(dst);
                    } else {
                        pbox->SetTitle(p.name);
                        pbox->NewTransfer("Extracting "_i18n + src);
                        R_TRY(pbox->CopyFile(src_fs, dst_fs.get(), src, dst));
                    }
                }

                for (const auto& c : collections) {
                    const auto base_dst = GetNewPath(dst_dir, c.parent_name);
                    for (const auto& p : c.dirs) {
                        pbox->Yield();
                        R_TRY(pbox->ShouldExitResult());
                        dst_fs->CreateDirectory(GetNewPath(base_dst, p.name));
                    }
                    for (const auto& p : c.files) {
                        pbox->Yield();
                        R_TRY(pbox->ShouldExitResult());
                        const auto src = GetNewPath(c.path, p.name);
                        const auto dst = GetNewPath(base_dst, p.name);
                        pbox->SetTitle(p.name);
                        pbox->NewTransfer("Extracting "_i18n + src);
                        R_TRY(pbox->CopyFile(src_fs, dst_fs.get(), src, dst));
                    }
                }
                R_SUCCEED();
            }, [this](Result rc){
                App::PushErrorBox(rc, "Extract failed!"_i18n);
                if (R_SUCCEEDED(rc)) {
                    App::Notify("Extract success!"_i18n);
                }
            });
        }, "Copy the selected files and folders out of the archive to where the .zip lives."_i18n);
        extract_sel->SetHasSubmenu(false);
        extract_sel->SetIcon(ThemeEntryID_ICON_ZIP);
    }

    if (m_fs_entry.type != FsType::Archive && m_entries_current.size()) {
        if (AllSelectedHaveExt(ZIP_EXTENSIONS) || AllSelectedHaveExt(archive::EXTENSIONS)) {
            auto extract_entry = options->Add<SidebarEntryCallback>("Extract"_i18n, [this](){
                auto options = std::make_unique<Sidebar>("Extract Options"_i18n, Sidebar::Side::RIGHT);
                ON_SCOPE_EXIT(App::Push(std::move(options)));

                auto here_entry = options->Add<SidebarEntryCallback>("Extract here"_i18n, [this](){
                    UnzipFiles("");
                }, "Extract the archive contents into the current folder."_i18n);
                here_entry->SetIcon(ThemeEntryID_ICON_ZIP);
                here_entry->Depends([this](){ return !IsReadOnly(m_path); }, "Destination folder is read-only"_i18n);

                const auto selected = GetSelectedEntries();
                const auto folder_label = selected.size() == 1
                    ? "Extract to "_i18n + zip_extract::FileStem(selected[0].GetName()) + "/"
                    : "Extract to folders named after the archives"_i18n;
                auto folder_entry = options->Add<SidebarEntryCallback>(folder_label, [this](){
                    UnzipFiles("", true);
                }, "Extract the archive into a new folder with its name, in the current folder."_i18n);
                folder_entry->SetIcon(ThemeEntryID_ICON_ZIP);
                folder_entry->Depends([this](){ return !IsReadOnly(m_path); }, "Destination folder is read-only"_i18n);

                auto root_entry = options->Add<SidebarEntryCallback>("Extract to root"_i18n, [this](){
                    App::Push<OptionBox>("Are you sure you want to extract to root?"_i18n,
                        "No"_i18n, "Yes"_i18n, 0, [this](auto op_index){
                        if (op_index && *op_index) {
                            UnzipFiles(m_fs->Root());
                        }
                    });
                }, "Extract the archive contents to the root of this storage."_i18n);
                root_entry->SetIcon(ThemeEntryID_ICON_ZIP);
                root_entry->Depends([this](){ return !IsReadOnly(m_fs->Root()); }, "Destination folder is read-only"_i18n);

                auto to_entry = options->Add<SidebarEntryCallback>("Extract to..."_i18n, [this](){
                    std::string out;
                    if (R_SUCCEEDED(swkbd::ShowText(out, "Enter the path to the folder to extract into"_i18n.c_str(), fs::AppendPath(m_path, ""))) && !out.empty()) {
                        UnzipFiles(out);
                    }
                }, "Extract the archive to a custom path you specify."_i18n);
                to_entry->SetIcon(ThemeEntryID_ICON_ZIP);
            }, "Extract the contents of the selected archive (zip, rar, 7z, tar, gz, xz)."_i18n);
            extract_entry->SetHasSubmenu(true);
            extract_entry->SetIcon(ThemeEntryID_ICON_ZIP);
        }
    }
}

void FsView::AddCompressOption(Sidebar* options) {
    if (m_fs_entry.type == FsType::Archive || !HasTargets() || (AllSelectedHaveExt(ZIP_EXTENSIONS) && !m_selected_count)) {
        return;
    }

    auto compress_entry = options->Add<SidebarEntryCallback>("Compress to zip"_i18n, [this](){
        auto options = std::make_unique<Sidebar>("Compress Options"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));

        auto comp_here = options->Add<SidebarEntryCallback>("Compress"_i18n, [this](){
            ZipFiles("");
        }, "Compress the selected file(s) into a zip in the current folder."_i18n);
        comp_here->SetIcon(ThemeEntryID_ICON_ZIP);
        comp_here->Depends([this](){ return !IsReadOnly(m_path); }, "Destination folder is read-only"_i18n);

        auto comp_to = options->Add<SidebarEntryCallback>("Compress to..."_i18n, [this](){
            std::string out;
            if (R_SUCCEEDED(swkbd::ShowText(out, "Set File Name"_i18n.c_str(), fs::AppendPath(m_path, "Archive.zip"))) && !out.empty()) {
                ZipFiles(out);
            }
        }, "Compress the selected file(s) to a custom output path."_i18n);
        comp_to->SetIcon(ThemeEntryID_ICON_ZIP);
    }, "Compress the selected file(s) into a ZIP archive."_i18n);
    compress_entry->SetHasSubmenu(true);
    compress_entry->SetIcon(ThemeEntryID_ICON_ZIP);
}

// the chosen files first (open, change, send, delete), then the folder they are in.
void FsView::DisplayOptions() {
    if (m_menu->IsFolderPicker()) {
        DisplayPickerOptions();
        return;
    }

    // the title names what the actions work on
    auto title = "File Options"_i18n;
    if (!m_entries_current.empty()) {
        if (const auto targets = GetSelectedEntries(); targets.size() == 1) {
            title = targets.front().GetName();
        } else if (!targets.empty()) {
            title = std::to_string(targets.size()) + " " + "selected"_i18n;
        }
    }

    auto options = std::make_unique<Sidebar>(title, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    AddOpenOptions(options.get());
    AddClipboardOptions(options.get());
    AddRenameOption(options.get());
    AddCompressOption(options.get());
    AddRomfsPackOption(options.get());

    // files and folders to another console over Wi-Fi: folders are packed first.
    if (IsSd() && !GetSendTargets().empty()) {
        options->Add<SidebarEntryCallback>("Send to another console"_i18n, [this](){
            std::vector<std::string> targets;
            for (const auto& e : GetSendTargets()) {
                targets.push_back(e.toString());
            }
            console_files::Send(std::move(targets));
        }, "Send the selected files and folders to another console on the same Wi-Fi. Folders are packed first."_i18n)->SetIcon(ActionIcon::Move);
    }
    if (m_entries_current.size() && !m_selected_count && GetEntry().IsFile() && path::EqualsIC(GetEntry().GetExtension(), "nsp") && m_fs_entry.type != FsType::Network) {
        options->Add<SidebarEntryCallback>("Send update to another console"_i18n, [this](){
            updates_transfer::SendFile(m_fs.get(), GetNewPathCurrent());
        }, true, "For an update file (NSP). The other console opens Console Transfer → Receive game update. It must have the game."_i18n)->SetIcon(ActionIcon::Move);
    }
    if (HasTargets()) {
        options->Add<SidebarEntryCallback>("Upload to network location"_i18n, [this](){
            UploadFiles();
        }, "Upload the selected file(s) to a configured network storage."_i18n)->SetIcon(ActionIcon::Dump);
    }
    // expose the current folder or virtual mount (content / archive) to a PC
    // over MTP, FTP or HTTP (chosen from a popup).
    if (IsSd() || m_fs_entry.type == FsType::Content || m_fs_entry.type == FsType::Archive) {
        options->Add<SidebarEntryCallback>("Mount"_i18n, [this](){
            ShareCurrentFolder();
        }, "Expose the selected folder to a PC over MTP, FTP or HTTP."_i18n)->SetIcon(ActionIcon::FolderMove);
    }
    AddPropertiesOption(options.get());
    AddDeleteOption(options.get());

    options->Add<SidebarEntryHeader>("THIS FOLDER"_i18n);
    AddCreateFolderOption(options.get(), fs::AppendPath(m_path, "").toString());

    auto view_entry = options->Add<SidebarEntryCallback>("View"_i18n, [this](){
        DisplayViewOptions();
    }, "Change display order and visibility settings for files."_i18n);
    view_entry->SetIcon(ActionIcon::Layout);
    view_entry->SetHasSubmenu(true);

    options->Add<SidebarEntryCallback>("Sources"_i18n, [this](){
        m_menu->FocusSources(true, true);
    }, true, "Quickly switch this pane's file source."_i18n)->SetIcon(ActionIcon::Folder);

    // one entry for the one mount: it is what FTP exposes as a root device, what
    // the web root page lists next to the card, and what MTP pinned. leaving
    // only "Unmount MTP" here would strand the other two with no way back to a
    // plain card listing.
    if (sphaira::haze::HasPinned() || !App::GetMountedFolders().empty()) {
        options->Add<SidebarEntryCallback>("Unmount"_i18n, [](){
            sphaira::haze::UnmountPinned();
            App::SetMountedFolders({});
            App::Notify("Unmounted"_i18n);
        }, "Stop sharing the mounted folder over MTP, FTP and HTTP."_i18n)->SetIcon(ActionIcon::FolderOut);
    }

#ifdef __SWITCH2__
    AddGameFolderOption(options.get());
#endif

    auto adv_entry = options->Add<SidebarEntryCallback>("Advanced"_i18n, [this](){
        DisplayAdvancedOptions();
    }, "Access file browser advanced tools."_i18n);
    adv_entry->SetIcon(ActionIcon::Toggle);
    adv_entry->SetHasSubmenu(true);
}

} // namespace sphaira::ui::menu::filebrowser
