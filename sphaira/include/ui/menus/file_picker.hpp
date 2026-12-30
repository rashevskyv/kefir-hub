#pragma once

#include "ui/file_icon.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/menu_base.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/list.hpp"
#include "fs.hpp"
#include "option.hpp"
#include <span>
#include <utility>

namespace sphaira::ui::menu::filepicker {

enum FsEntryFlag {
    FsEntryFlag_None,
    // write protected.
    FsEntryFlag_ReadOnly = 1 << 0,
    // supports file assoc.
    FsEntryFlag_Assoc = 1 << 1,
    // doesn't support file stat.
    FsEntryFlag_NoStatFile = 1 << 2,
    // doesn't support dir stat.
    FsEntryFlag_NoStatDir = 1 << 3,
};

enum SortType {
    SortType_Size,
    SortType_Alphabetical,
};

enum OrderType {
    OrderType_Descending,
    OrderType_Ascending,
};

using FsType = filebrowser::FsType;
using FsEntry = filebrowser::FsEntry;
using FileEntry = filebrowser::FileEntry;
using LastFile = filebrowser::LastFile;

using Callback = std::function<bool(const fs::FsPath& path)>;
using LocationCallback = std::function<bool(const fs::FsPath& path, const FsEntry& fs_entry)>;

struct Menu final : MenuBase {
    explicit Menu(const Callback& cb, const std::vector<std::string>& filter = {}, const fs::FsPath& path = {});
    explicit Menu(const LocationCallback& cb, const std::vector<std::string>& filter = {}, const fs::FsPath& path = {}, bool pick_directory = false);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Picker"; };
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

    // the saved network folders and the phones are in the list of storages too
    void OfferEverySource() { m_every_source = true; }

    static auto GetNewPath(const fs::FsPath& root_path, const fs::FsPath& file_path) -> fs::FsPath {
        return fs::AppendPath(root_path, file_path);
    }

private:
    auto GetFs() {
        return m_fs.get();
    }

    auto& GetFsEntry() const {
        return m_fs_entry;
    }

    void SetIndex(s64 index);

    auto Scan(const fs::FsPath& new_path, bool is_walk_up = false) -> Result;

    auto GetNewPath(const FileEntry& entry) const -> fs::FsPath {
        return GetNewPath(m_path, entry.name);
    }

    auto GetNewPath(s64 index) const -> fs::FsPath {
        return GetNewPath(m_path, GetEntry(index).name);
    }

    auto GetNewPathCurrent() const -> fs::FsPath {
        return GetNewPath(m_index);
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

    void Sort();
    void SortAndFindLastFile(bool scan = false);
    void SetIndexFromLastFile(const LastFile& last_file);

    void SetFs(const fs::FsPath& new_path, const FsEntry& new_entry);
    void OpenSource(const FsEntry& entry);
    auto IsNetwork() const -> bool { return m_fs_entry.type == FsType::Network; }

    auto GetNative() -> fs::FsNative* {
        return (fs::FsNative*)m_fs.get();
    }

    void DisplayOptions();
    void ApplyLayout();
    void FreeThumbs();
    auto IsImagePicker() const -> bool;
    auto TryLoadThumb(u32 entry_index) -> bool;
    auto OwnIcon(const FileEntry& folder) -> int; // see folder_icon::Get()
    auto IsIconLayout() -> bool { return m_image_layout.Get() == 1; }
    void OpenPreview();
    void UseCurrentFile();
    auto CollectFolderImages() const -> std::pair<std::vector<fs::FsPath>, s64>;

    void UpdateSubheading();
    void PromptIfShouldExit();

private:
    static constexpr inline const char* INI_SECTION = "filepicker";

    LocationCallback m_callback;
    std::vector<std::string> m_filter;
    bool m_pick_directory{};
    bool m_every_source{};

    std::shared_ptr<void> m_share{}; // see HoldSmbShare(): goes after the file system
    std::unique_ptr<fs::Fs> m_fs{};
    FsEntry m_fs_entry{};
    fs::FsPath m_path{};
    std::vector<FileEntry> m_entries{};
    std::vector<u32> m_entries_index{}; // files not including hidden
    std::vector<u32> m_entries_index_hidden{}; // includes hidden files
    std::span<u32> m_entries_current{};

    std::unique_ptr<List> m_list{};
    std::vector<int> m_thumbs{};
    std::vector<file_icon::Mosaic> m_mosaics{};
    media::Thumbs m_pictures{};
    option::OptionLong m_image_layout{INI_SECTION, "image_layout", 1, false};

    // this keeps track of the highlighted file before opening a folder
    // if the user presses B to go back to the previous dir
    // this vector is popped, then, that entry is checked if it still exists
    // if it does, the index becomes that file.
    std::vector<LastFile> m_previous_highlighted_file{};
    s64 m_index{};
    ScrollingText m_scroll_name{};

    option::OptionLong m_sort{INI_SECTION, "sort", SortType::SortType_Alphabetical, false};
    option::OptionLong m_order{INI_SECTION, "order", OrderType::OrderType_Descending, false};
    option::OptionBool m_show_hidden{INI_SECTION, "show_hidden", false, false};
    option::OptionBool m_folders_first{INI_SECTION, "folders_first", true, false};
    option::OptionBool m_hidden_last{INI_SECTION, "hidden_last", false, false};
    option::OptionBool m_ignore_read_only{INI_SECTION, "ignore_read_only", false, false};
};

} // namespace sphaira::ui::menu::filepicker
