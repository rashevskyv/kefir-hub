#pragma once

#include "ui/menus/menu_base.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/progress_box.hpp"
#include "ui/file_icon.hpp"
#include "ui/list.hpp"
#include "fs.hpp"
#include "option.hpp"
#include "hasher.hpp"
#include "nro.hpp"
#include <span>
#include <memory>
#include <functional>
#include <string>
#include <string_view>

namespace sphaira::location {
struct Entry;
}

namespace sphaira::ui {
class Sidebar;
}

#include "ui/menus/filebrowser_entry.hpp"
#include "ui/menus/filebrowser/sources_panel.hpp"

namespace sphaira::ui::menu::filebrowser {

void SignalChange();
void AddNetworkLocationInteractive(std::function<void()> on_success = nullptr);

// session-wide connection status per source url, shown as the badge in the
// list of sources. Updated by connect attempts and Test Connection.
void SetSourceConnectionStatus(const std::string& url, bool connected);
auto GetSourceConnectionStatus(const std::string& url) -> ConnectionStatus;

struct Menu;

struct FsView final : Widget {
    friend class Menu;
    friend struct SourcesPanel;

    FsView(Menu* menu, ViewSide side);
    FsView(Menu* menu, const fs::FsPath& path, const FsEntry& entry, ViewSide side);
    ~FsView();

    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;
    void OpenSource(const FsEntry& entry); // chosen in the list of sources
    void ConnectToLocation(const FsEntry& target_entry);
    void MetadataThreadFunction();
    void PauseRemoteMetadata();

    static auto GetNewPath(const fs::FsPath& root_path, const fs::FsPath& file_path) -> fs::FsPath {
        return fs::AppendPath(root_path, file_path);
    }

    auto GetFs() {
        return m_fs.get();
    }

    auto& GetFsEntry() const {
        return m_fs_entry;
    }

    // where the files come from: for an opened archive, the source it lies on.
    auto& GetSource() const {
        return m_fs_entry.type == FsType::Archive ? m_archive_return_entry : m_fs_entry;
    }

    void SetSide(ViewSide side);

    static Result DeleteAllCollections(ProgressBox* pbox, fs::Fs* fs, const FsDirCollections& collections, u32 mode = FsDirOpenMode_ReadDirs|FsDirOpenMode_ReadFiles, fs::FsPath* failed = nullptr);
    static auto get_collection(fs::Fs* fs, const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollection& out, bool inc_file, bool inc_dir, bool inc_size) -> Result;
    // Fails with FsError_TooLongPath when an entry's full path does not fit in FsPath.
    static auto get_collections(fs::Fs* fs, const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollections& out, bool inc_size = false) -> Result;

private:
    void SetIndex(s64 index);
    void ToggleSelection();
    void InvertSelection();
    void InstallForwarder();
    void ShowNoLauncherHint();

    void InstallFiles();
#ifdef __SWITCH2__
    void SendSwitch1Files(bool start = false); // the picked Switch 1 game files go to a launcher on the card, or start (A)
#endif
    void InstallFolderRecursively();
    void RestoreSaveFile(const FileEntry& entry);
    // own_folder: each archive into folder/<archive name without extension>. Files already there are
    // asked about without stopping the unpack (filebrowser_ops_extract.cpp).
    void UnzipFiles(fs::FsPath folder, bool own_folder = false);
    void ExtractFiles(fs::FsPath folder, bool own_folder, std::vector<FileEntry> targets);
    // files and folders (whole trees) in m_fs, behind a progress box with cancel
    void DeletePaths(std::vector<fs::FsPath> paths);
    void ZipFiles(fs::FsPath zip_path);
    void UploadFiles();
    void ShareFolder();
    // "Pack into romfs.bin" for mod folders under /atmosphere/contents.
    void AddRomfsPackOption(Sidebar* options);
    // "Install as mod" for an archive or a folder (filebrowser_mod_install.cpp).
    void AddModInstallOption(Sidebar* options);
    // "Properties": created / modified / last used time (filebrowser_properties.cpp).
    void AddPropertiesOption(Sidebar* options);
    // after the listing is read: adds the "Install as mod" row when the folder looks like a mod.
    void AddModRow();
    void PinRows(); // puts the synthetic rows above the sorted listing
    void InstallCurrentFolderAsMod();

    // report: false when the caller shows its own message for a listing that failed
    auto Scan(const fs::FsPath& new_path, bool is_walk_up = false, bool report = true) -> Result;
    // Scan of a source just opened; when it cannot be listed: says why and goes back to the card.
    void ScanSource();
    // the folder that the other panel shows.
    void OpenSameAs(const FsView& other);
    // is the cursor in the first (last) column? LEFT (RIGHT) then goes to the list next to this one.
    auto AtEdge(bool right) const -> bool;

    // /atmosphere/contents is one folder per title id, which says nothing about
    // what the mod or sysmodule inside belongs to. Names the rows that we can.
    void LoadTitleLabels();
    // the resolved game/module name for a title id row, empty for every other row.
    auto GetTitleLabel(FileEntry& e) -> std::string;

    auto GetNewPath(const FileEntry& entry) const -> fs::FsPath {
        return GetNewPath(m_path, entry.name);
    }

    auto GetNewPath(s64 index) const -> fs::FsPath {
        return GetNewPath(m_path, GetEntry(index).name);
    }

    auto GetNewPathCurrent() const -> fs::FsPath {
        return GetNewPath(m_index);
    }

    auto GetSelectedEntries() const -> std::vector<FileEntry> {
        std::vector<FileEntry> out;

        if (!m_selected_count) {
            // ".." is a navigation action, not a file: with the cursor on it
            // there is nothing for install / delete / copy to act on.
            if (IsParentEntry(m_index)) {
                return out;
            }
            out.emplace_back(GetEntry());
        } else {
            for (auto&e : m_entries) {
                if (e.IsSelected()) {
                    out.emplace_back(e);
                }
            }
        }

        return out;
    }

    auto GetEntry(u32 index) -> FileEntry& {
        return m_entries[m_entries_current[index]];
    }

    auto GetEntry(u32 index) const -> const FileEntry& {
        return m_entries[m_entries_current[index]];
    }

    auto GetEntry() -> FileEntry& {
        return GetEntry(m_index);
    }

    auto GetEntry() const -> const FileEntry& {
        return GetEntry(m_index);
    }

    auto IsSd() const -> bool {
        return m_fs_entry.type == FsType::Sd;
    }

    // is the row at this view index one of the synthetic rows (".." or "Install as mod")?
    // Neither is a file: nothing but opening it acts on it.
    auto IsParentEntry(s64 index) const -> bool {
        return (m_has_parent_entry && index == 0) || IsModRow(index);
    }

    // "Install as mod", pinned under "..": the folder being browsed looks like a mod.
    auto IsModRow(s64 index) const -> bool {
        return m_has_mod_row && index == (m_has_parent_entry ? 1 : 0);
    }

    // what "Send to another console" acts on: every selected file and folder, else the one under the cursor
    // (never the ".." row).
    auto GetSendTargets() const -> std::vector<fs::FsPath> {
        std::vector<fs::FsPath> out;
        for (const auto& e : m_entries) {
            if (e.IsSelected()) {
                out.emplace_back(GetNewPath(e));
            }
        }
        if (out.empty() && m_index >= 0 && m_index < (s64)m_entries_current.size() && !IsParentEntry(m_index)) {
            out.emplace_back(GetNewPath(m_index));
        }
        return out;
    }

    // what "Mount" acts on:
    //   selected folders     -- every one of them, an explicit pick beats the cursor
    //   ".." under the cursor -- the folder being viewed
    //   any other folder     -- that folder
    // a file under the cursor has nothing to mount, so it falls back to the
    // folder being viewed. selected *files* are ignored: there is nothing to
    // share about a file that sharing its folder does not already cover.
    auto GetMountTargets() const -> std::vector<fs::FsPath> {
        std::vector<fs::FsPath> out;

        for (const auto& e : m_entries) {
            if (e.IsSelected() && e.IsDir()) {
                out.emplace_back(GetNewPath(e));
            }
        }

        if (!out.empty()) {
            return out;
        }

        if (m_index >= 0 && m_index < (s64)m_entries_current.size()
            && !IsParentEntry(m_index) && GetEntry().IsDir()) {
            out.emplace_back(GetNewPath(m_index));
        } else {
            out.emplace_back(m_path);
        }

        return out;
    }

    auto GetRecursiveInstallTargets() const -> std::vector<fs::FsPath>;

    auto IsReadOnly(const fs::FsPath& path) const -> bool;
    auto AnySelectedReadOnly() const -> bool;

    void WalkUp();
    void Sort();
    void SortAndFindLastFile(bool scan = false);
    void SetIndexFromLastFile(const LastFile& last_file);

    void OnDeleteCallback();
    void Paste();
    // two panels: straight into the folder of the other one, no clipboard in between.
    void SendToOtherPanel(SelectedType type);
    void OnPasteCallback(bool replace_existing = false);
    auto HasPasteConflicts() -> bool;
    auto CheckIfUpdateFolder() -> Result;

    auto get_collection(const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollection& out, bool inc_file, bool inc_dir, bool inc_size) -> Result;
    auto get_collections(const fs::FsPath& path, const fs::FsPath& parent_name, FsDirCollections& out, bool inc_size = false) -> Result;

    void SetFs(const fs::FsPath& new_path, const FsEntry& new_entry);

    auto GetNative() -> fs::FsNative* {
        return (fs::FsNative*)m_fs.get();
    }

    void OpenImageViewer();
    // mounts the highlighted .zip as a read-only Archive fs, remembering the
    // current view so B at the archive root returns to it.
    void OpenArchive();
    // exposes the current view (an SD folder or a virtual mount) as an MTP
    // storage so a PC can access it.
    void MountCurrentOverMtp();
    // lets the user pick how to expose the current folder to a PC (MTP/FTP/HTTP).
    void ShareCurrentFolder();
    // turns on the FTP server and reports its address (serves the whole SD card).
    void ShareCurrentOverFtp();
    void DisplayHash(hash::Type type);

    // the + menu, and the groups of its entries in the order they are shown.
    void DisplayOptions();
    void AddOpenOptions(Sidebar* options);
    void AddExtractOptions(Sidebar* options);
    void AddClipboardOptions(Sidebar* options);
    void AddRenameOption(Sidebar* options);
    void AddCompressOption(Sidebar* options);
    void AddDeleteOption(Sidebar* options);
    void AddCreateFolderOption(Sidebar* options, const std::string& initial);
    void DisplayViewOptions();
    auto AllSelectedHaveExt(std::span<const std::string_view> exts) const -> bool;
    auto HasTargets() const -> bool;
    void FreeThumbs();
    auto TryLoadThumb(u32 entry_index) -> bool;
    auto OwnIcon(const FileEntry& folder) -> int; // see folder_icon::Get()
    auto PictureReader() -> media::Thumbs*; // null: the lists show only the pictures that read fast
    void DisplayPickerOptions();
    void AddTitleIdFolderOption(Sidebar* options);
    void DisplayAdvancedOptions();
#ifdef __SWITCH2__
    void AddGameFolderOption(Sidebar* options);
#endif
    // brings up usb host storage on demand and opens the drive it finds.
    void MountUsbStorage();
    void QueueRemoteMetadata();
    void ApplyRemoteMetadata();
    void SetShrink(float px); // the left edge moves by px into the room a narrower sources panel left

    struct MetadataJob {
        u64 generation{};
        size_t entry_index{};
        s64 view_index{}; // position in the sorted view, for prioritisation
        fs::FsPath path{};
        bool is_dir{};
    };

    struct MetadataUpdate {
        u64 generation{};
        size_t entry_index{};
        s64 file_size{};
        s64 file_count{-1};
        s64 dir_count{-1};
        FsTimeStampRaw timestamp{};
        bool success{};
    };

private:
    Menu* m_menu{};
    ViewSide m_side{};

    std::shared_ptr<void> m_share{}; // HoldSmbShare(). before m_fs: the files close first
    std::unique_ptr<fs::Fs> m_fs{};
    FsEntry m_fs_entry{};
    fs::FsPath m_path{};
    std::vector<FileEntry> m_entries{};
    std::vector<u32> m_entries_index{}; // files not including hidden
    std::vector<u32> m_entries_index_hidden{}; // includes hidden files
    std::vector<u32> m_entries_index_search{}; // files found via search
    std::span<u32> m_entries_current{};

    std::unique_ptr<List> m_list{};
    Vec4 m_list_clip{};
    Vec4 m_side_pos{}; // as SetSide() laid it out, see SetShrink()
    std::vector<int> m_thumbs{};
    std::vector<file_icon::Mosaic> m_mosaics{};
    media::Thumbs m_pictures{};

    // synthetic rows pinned to the top of the listing: ".." and "Install as mod"
    // normally, or "select current folder" in folder-picker mode (where row 0
    // already means the current folder, so ".." would be a second name for it).
    // m_pinned_view owns the view indices (span target) so the synthetic entries
    // can precede the real, sorted ones.
    std::vector<u32> m_pinned_view{};
    u32 m_picker_entry_index{};
    u32 m_parent_entry_index{};
    u32 m_mod_entry_index{};
    bool m_has_parent_entry{};
    bool m_has_mod_row{};

    // this keeps track of the highlighted file before opening a folder
    // if the user presses B to go back to the previous dir
    // this vector is popped, then, that entry is checked if it still exists
    // if it does, the index becomes that file.
    std::vector<LastFile> m_previous_highlighted_file{};
    s64 m_index{};
    s64 m_selected_count{};
    ScrollingText m_scroll_name{};
    ScrollingText m_scroll_title_label{};

    bool m_is_update_folder{};

    // where to return when leaving an Archive mount (the view that opened it).
    FsEntry m_archive_return_entry{};
    fs::FsPath m_archive_return_path{};

    Thread m_metadata_thread{};
    Mutex m_metadata_mutex{};
    Mutex m_metadata_io_mutex{};
    CondVar m_metadata_cond{};
    std::vector<MetadataJob> m_metadata_jobs{};
    std::vector<MetadataUpdate> m_metadata_updates{};
    u64 m_metadata_generation{};
    s64 m_metadata_focus{}; // guarded by m_metadata_mutex
    bool m_title_service{}; // title:: background lookup thread is open (ref held)
    bool m_metadata_thread_created{};
    bool m_metadata_thread_exit{};
    bool m_metadata_paused{};
};

// contains all selected files for a command, such as copy, delete, cut etc.
struct SelectedStash {
    auto SrcFs() const -> fs::Fs* {
        return m_fs.get();
    }

    auto SameFs(const FsView* view) const -> bool {
        return m_fs && m_entry.IsSame(view->GetFsEntry());
    }

    auto Type() const -> SelectedType {
        return m_type;
    }

    auto Empty() const -> bool {
        return m_files.empty();
    }

    void Reset() {
        m_fs.reset(); // before the share it reads from
        *this = {};
    }

// private:
    FsEntry m_entry{};
    FsEntry m_source{}; // FsView::GetSource()
    std::vector<FileEntry> m_files{};
    fs::FsPath m_path{};
    SelectedType m_type{SelectedType::None};
    std::shared_ptr<void> m_share{}; // HoldSmbShare()
    // opened for these files alone, so the view may go to another source before the paste.
    std::unique_ptr<fs::Fs> m_fs{};
};

struct Menu final : MenuBase {
    friend class FsView;
    friend struct SourcesPanel;

    Menu(u32 flags, const ::sphaira::location::Entry* launch_location = nullptr);
    // launch the browser already mounted on a specific fs (e.g. a component's
    // content) at initial_path.
    Menu(u32 flags, const FsEntry& initial_entry, const fs::FsPath& initial_path);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Files"; };
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;
    // pop this browser if it is currently showing `mount` (e.g. "ums0:").
    void OnUsbMountRemoved(std::string_view mount) override;

    // folder-picker mode: run the browser purely to choose a folder (e.g. a
    // firmware dump). the callback receives the chosen folder path. selection
    // is by pressing START, or by opening any file inside the target folder.
    using FolderPickCallback = std::function<void(const fs::FsPath&)>;
    // with `file_confirm`, A on a file picks the file itself and asks that; else it picks the folder.
    void SetFolderPicker(FolderPickCallback cb, std::string title = {}, std::string confirm = {}, std::string create_name = {}, std::string file_confirm = {});
    auto IsFolderPicker() const -> bool { return static_cast<bool>(m_on_folder_picked); }
    // the view's buttons are dispatched by this menu, so it answers for the view.
    auto IsMarkRow() -> bool override;
    // confirm and commit the chosen folder (asks first, then closes the picker).
    void ConfirmFolderPick(const fs::FsPath& folder, const std::string& question = {});

    static auto GetNewPath(const fs::FsPath& root_path, const fs::FsPath& file_path) -> fs::FsPath {
        return fs::AppendPath(root_path, file_path);
    }

private:
    auto IsSplitScreen() const {
        return m_split_screen;
    }

    auto IsIconLayout() -> bool {
        return m_layout.Get() == 1;
    }

    void SetIconLayout(s64 index) {
        m_layout.Set(index);
        if (view_left) {
            view_left->SetSide(ViewSide::Left);
        }
        if (view_right) {
            view_right->SetSide(ViewSide::Right);
        }
    }

    void SetSplitScreen(bool enable);
    void SetView(FsView* new_view); // the other panel becomes the active one

    auto OtherView(const FsView* v) const -> FsView* {
        return v == view_left.get() ? view_right.get() : view_left.get();
    }

    void FocusSources(bool focus, bool images = false);
    void LeaveSource(); // B at the top of a source
    void BackFromSources();
    void UpdateLayout();
    // LEFT / RIGHT and a finger go from one list to the next. true: this frame is used up.
    auto MoveFocus(Controller* controller, TouchInfo* touch) -> bool;

    auto GetActive() const -> Widget* {
        return m_sources_focus ? static_cast<Widget*>(m_sources.get()) : view;
    }

    void RefreshViews();
    void ConnectToLocation(const ::sphaira::location::Entry& e);

    void LoadAssocEntries();
    auto FindFileAssocFor() -> std::vector<FileAssocEntry>;

    void AddSelectedEntries(SelectedType type);

    void ResetSelection() {
        m_selected.Reset();
    }

    void UpdateSubheading();

    void PromptIfShouldExit();

private:
    static constexpr inline const char* INI_SECTION = "filebrowser";

    std::unique_ptr<SourcesPanel> m_sources{};
    bool m_sources_focus{}; // the buttons go to the sources, not to the files
    bool m_sources_exit{};  // they were opened by B at the top of a source: one more B leaves
    bool m_docked{};        // they have their own place on the left; else they open over the files
    bool m_touching{};
    float m_files_focus{1.f};// docked: 0 = the sources are used, 1 = the files are. Animates their widths and shade.
    Actions m_borrowed{};   // the buttons of the part in use, set on this page too

    FsView* view{};
    std::unique_ptr<FsView> view_left{};
    std::unique_ptr<FsView> view_right{};

    std::vector<FileAssocEntry> m_assoc_entries{};
    SelectedStash m_selected{};
    FolderPickCallback m_on_folder_picked{};
    std::string m_folder_pick_confirm{};
    std::string m_picker_create_name{};
    std::string m_picker_file_confirm{};
    std::function<void()> m_pending_launch_connect{};

    option::OptionLong m_sort{INI_SECTION, "sort", SortType::SortType_Alphabetical};
    option::OptionLong m_order{INI_SECTION, "order", OrderType::OrderType_Descending};
    option::OptionBool m_show_hidden{INI_SECTION, "show_hidden", false};
    option::OptionBool m_folders_first{INI_SECTION, "folders_first", true};
    option::OptionBool m_hidden_last{INI_SECTION, "hidden_last", false};
    option::OptionBool m_ignore_read_only{INI_SECTION, "ignore_read_only", false};
    option::OptionLong m_layout{INI_SECTION, "layout", 0};

    bool m_loaded_assoc_entries{};
    bool m_split_screen{};
};

} // namespace sphaira::ui::menu::filebrowser
