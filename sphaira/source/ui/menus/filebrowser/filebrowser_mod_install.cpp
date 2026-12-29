// "Install as mod" in the file browser: on an archive or a folder of the memory card, on a
// folder inside an archive opened from it, and as a row of its own where the folder looks
// like a mod. The install itself is mod_install.cpp.
#include "ui/menus/filebrowser.hpp"
#include "ui/sidebar.hpp"

#include "mod_install.hpp"
#include "mod_install_plan.hpp"
#include "pack_extras.hpp"
#include "sd_bundle_rules.hpp"
#include "i18n.hpp"

#include <cstring>

namespace sphaira::ui::menu::filebrowser {

void FsView::AddModRow() {
    m_has_mod_row = false;
    const bool in_archive = m_fs_entry.type == FsType::Archive && m_archive_return_entry.type == FsType::Sd;
    if (m_menu->IsFolderPicker() || (!IsSd() && !in_archive)) {
        return;
    }
    // the card's root, /atmosphere and /kaihen hold the installed mods, not ones to install.
    if (IsSd() && (m_path == m_fs->Root() || !strncasecmp(m_path.s, "/atmosphere", 11) || !strncasecmp(m_path.s, "/kaihen", 7))) {
        return;
    }
    const auto looks = [in_archive](const FileEntry& e) {
        return mods::LooksLikeMod(e.name, e.IsDir(), in_archive);
    };
    if (std::ranges::none_of(m_entries, looks)) {
        return;
    }

    FileEntry row{};
    // named like "..": whatever is safe to do with that row is safe with this one.
    std::strcpy(row.name, ".."); // literal, bounded
    row.type = FsDirEntryType_Dir;
    row.metadata_loaded = true;
    row.file_count = 0;
    row.dir_count = 0;
    m_mod_entry_index = static_cast<u32>(m_entries.size());
    m_entries.emplace_back(row);
    m_has_mod_row = true;
}

// prepend the pinned synthetic rows so they are always first, whatever the sort order:
// "select current folder" in picker mode, ".." and "Install as mod" otherwise.
void FsView::PinRows() {
    std::vector<u32> pinned;
    if (m_menu->IsFolderPicker()) {
        if (m_picker_entry_index < m_entries.size()) {
            pinned.push_back(m_picker_entry_index);
        }
    } else {
        if (m_has_parent_entry && m_parent_entry_index < m_entries.size()) {
            pinned.push_back(m_parent_entry_index);
        }
        if (m_has_mod_row && m_mod_entry_index < m_entries.size()) {
            pinned.push_back(m_mod_entry_index);
        }
    }

    if (!pinned.empty()) {
        pinned.insert(pinned.end(), m_entries_current.begin(), m_entries_current.end());
        m_pinned_view = std::move(pinned);
        m_entries_current = m_pinned_view;
    }
}

void FsView::InstallCurrentFolderAsMod() {
    if (m_fs_entry.type == FsType::Archive) {
        mods::StartInstall(m_fs_entry.root, true, m_path.s);
    } else {
        mods::StartInstall(m_path, false);
    }
}

void FsView::AddModInstallOption(Sidebar* options) {
    const bool in_archive = m_fs_entry.type == FsType::Archive && m_archive_return_entry.type == FsType::Sd;
    if ((!IsSd() && !in_archive) || m_menu->IsFolderPicker() || m_selected_count || m_entries_current.empty() || IsParentEntry(m_index)) {
        return;
    }
    const auto& entry = GetEntry();
    if (const auto path = GetNewPathCurrent(); IsSd() && entry.IsFile() && pack_extras::HasMods(path)) {
        options->Add<SidebarEntryCallback>("Install the mod from this package"_i18n, [path](){
            pack_extras::StartInstall(path);
        }, true, "Installs only the mod, for example a translation. The installed game files are not changed."_i18n)->SetIcon(ActionIcon::Insert);
        return;
    }
    if (!entry.IsDir() && (in_archive || !sd_bundle::IsDropArchive(entry.name))) {
        return;
    }

    const fs::FsPath source = in_archive ? fs::FsPath{m_fs_entry.root} : GetNewPathCurrent();
    const std::string inner = in_archive ? std::string{GetNewPathCurrent().s} : std::string{};
    const bool archive = in_archive || !entry.IsDir();
    options->Add<SidebarEntryCallback>("Install as mod"_i18n, [source, archive, inner](){
        mods::StartInstall(source, archive, inner);
    }, true, "Add this archive or folder as a named mod of a game. You can turn the mod on and off in Games."_i18n)->SetIcon(ActionIcon::Insert);
}

} // namespace sphaira::ui::menu::filebrowser
