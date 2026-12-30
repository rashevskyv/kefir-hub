#pragma once

#include "ui/menus/homebrew_delete.hpp"
#include "ui/menus/homebrew_flight.hpp"
#include "ui/menus/homebrew_tiles.hpp"

#include "ui/menus/grid_menu_base.hpp"
#include "ui/list.hpp"
#include "ui/pages.hpp"
#include "nro.hpp"
#include "fs.hpp"
#include "option.hpp"
#include "owo.hpp"
#include "homebrew_vfolders.hpp"
#include "homebrew_autosort.hpp"
#include "utils/thread.hpp"

#include <atomic>
#include <functional>
#include <memory>
#include <optional>

namespace sphaira::ui {
class Sidebar;
}

namespace sphaira::ui::menu::homebrew {

enum Filter {
    Filter_All,
    Filter_HideHidden,
    Filter_MAX,
};

enum SortType {
    SortType_Updated,
    SortType_Alphabetical,
    SortType_Size,
    SortType_UpdatedStar,
    SortType_AlphabeticalStar,
    SortType_SizeStar,
};

enum OrderType {
    OrderType_Descending,
    OrderType_Ascending,
};

using LayoutType = grid::LayoutType;

auto GetNroEntries() -> std::span<const NroEntry>;
void SignalChange();
auto ShouldSignalChange(std::string_view path, bool is_directory = false) -> bool;
void NotifyFileCreated(std::string_view path);
void NotifyFileDeleted(std::string_view path);
void NotifyDirectoryCreated(std::string_view path);
void NotifyDirectoryDeleted(std::string_view path);
void NotifyRename(std::string_view old_path, std::string_view new_path, bool is_directory = false);
void NotifyPathChanged(std::string_view path, bool is_directory = false);
auto GetSearchPaths() -> std::vector<std::string>;
// the nro files the Homebrew menu shows: /switch and the added search paths (no Kefir Updater tile)
auto ScanInstalledNros() -> std::vector<NroEntry>;
// hash of the .nro files (path + size) in the folders ScanInstalledNros reads; lists folders, opens no file
auto FingerprintInstalledNros(const std::vector<std::string>& search_paths) -> u64;
auto GetShareableHomebrewRoots() -> std::vector<std::string>;
auto IsSearchPath(const fs::FsPath& path) -> bool;
auto AddSearchPath(const fs::FsPath& path) -> bool;
auto RemoveSearchPath(const fs::FsPath& path) -> bool;

struct Menu final : grid::Menu {
    Menu();
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Apps"; };
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

    auto GetHomebrewList() const -> const std::vector<NroEntry>& {
        return m_entries;
    }

    static Result InstallHomebrew(const fs::FsPath& path, const std::vector<u8>& icon);
    static Result InstallHomebrewFromPath(const fs::FsPath& path);

    // a row is an app (index into m_entries) or a folder (index m_entries.size() + n into m_folders)
    auto Entry(u32 index) -> NroEntry& {
        return index < m_entries.size() ? m_entries[index] : m_folders[index - m_entries.size()];
    }

    auto GetEntry(s64 i) -> NroEntry& {
        return Entry(m_entries_current[i]);
    }

    auto GetEntry() -> NroEntry& {
        return GetEntry(m_index);
    }

    // A on the Kefir Updater tile: MainMenu shows the way to Tools → Updater. Unset: the updater opens at once.
    std::function<void()> on_open_updater{};
    // the Kefir Updater tile stays off the list from now on
    void HideUpdaterStub();

    auto InFolder() const -> bool {
        return m_folder != hb_folders::ROOT;
    }

private:
    void SetIndex(s64 index);
    void InstallHomebrew();
    void CustomizeHomebrew();
    void ScanHomebrew();
    // virtual folders (homebrew_folders.cpp): tags kept in homebrew_folders.txt, no file on the card moves
    // false: the file is there but cannot be read. Also before each change of the user: Onyx Shell writes the same file
    // while the Hub waits in the background
    auto LoadFolders() -> bool;
    auto ArrangementChanged() -> bool; // the folders or the sort on the card are not the ones on screen
    // saves `store`, then takes it. false: not saved, m_store is as before and an error box says so
    auto SaveFolders(hb_folders::Store store) -> bool;
    // the rows of m_folder: its folders (top level only) and its apps
    void BuildView();
    // focus: the folder row to select after going up
    void Enter(u32 folder, u32 focus = hb_folders::ROOT);
    void UpdateActions();
    // starts an app; the Hub comes back to this folder and row
    void Launch(const fs::FsPath& path);
    // A on a download tile: download it, or ask to cancel its download
    void PressTile(const kefir::GithubApp& app);
    void HideTile(const kefir::GithubApp& app);
    auto IsFolderFocused() -> bool {
        return !m_entries_current.empty() && GetEntry().is_dir;
    }
    void AddFolderOptions(Sidebar* options);
    void AddAppFolderOptions(Sidebar* options);
    void AddNewFolderOption(Sidebar* options); // "New folder", on the top level only
    // asks for a folder: the top level, every folder but `skip`, or a new one
    void PickFolder(const std::string& title, u32 skip, std::function<void(u32)> on_pick);
    void NewFolder(std::function<void(u32)> on_created = {});
    void EditFolder(u32 id);
    void DeleteFolder(u32 id);
    // copy: the apps stay where they are; move: they leave the folder on screen
    void PutInFolder(u32 to, bool move);
    // "Sort by category" (homebrew_autosort.cpp)
    enum class SortNext { None, Ask, Tidy };
    auto SortState() -> hb_autosort::State&;
    auto SortApps() const -> std::vector<hb_autosort::App>;
    void FillCategories(std::vector<hb_autosort::App>& apps) const;
    // The one place where rows move by the sort: saves `store`, then shows it. `paths` are the apps that move.
    // false: not saved, nothing changed.
    auto Rearrange(const std::vector<std::string>& paths, hb_folders::Store store, const hb_flight::Look& look = hb_flight::QUICK) -> bool;
    auto RowKey(s64 i) const -> Flight::Key;
    auto RowsAtRest() const -> std::vector<Flight::Row>; // every row of the view, also off screen
    void DrawFlight(NVGcontext* vg, Theme* theme, Flight::Layer layer = Flight::Layer::All);
    void SortTick();
    void TidyUp(bool first);
    void SortNewApps();
    void AskKeep(bool again);
    void AskSortAgain();
    void SortByCategory();
    void AddSortOptions(Sidebar* options);
    void ForgetSortFolder(u32 id);
    // stars: look on the SD card which apps have one. false: only for the apps not asked before
    void Sort(bool stars = true);
    void SortAndFindLastFile(bool scan = false);
    void FreeEntries();
    void OnLayoutChange();
    void DisplayOptions();
    void ToggleCurrentSelection();
    void InvertSelection();
    void ClearSelection();
    auto GetSelectedEntries() const -> std::vector<NroEntry>;
    void StarHomebrew(bool star);
    void DeleteHomebrew(const DeletePlan& plan = {}, bool with_folder = false);
    // Kefir Hub is the Homebrew Menu and this entry is a second copy of it: offer to delete it.
    // Returns true when the question was asked (the caller must not launch the entry).
    auto OfferDeleteHubCopy(const NroEntry& e) -> bool;

    auto IsStarEnabled() -> bool {
        return m_sort.Get() >= SortType_UpdatedStar;
    }

private:
    std::shared_ptr<bool> m_alive{std::make_shared<bool>(true)};
    static constexpr inline const char* INI_SECTION = "homebrew";
    // the top level as it was when a folder opened: the folder lies on glass over it (ui/pages.hpp)
    struct Behind {
        std::vector<NroEntry> folders{}; // its folder rows, with their pictures
        std::vector<std::vector<u32>> previews{};
        std::vector<u32> rows{}; // like m_entries_current
    };
    Behind m_behind{};
    // without a cursor
    void DrawBehind(NVGcontext* vg, Theme* theme);
    // one icon a frame when the ones on screen are there: the next page, the apps in the folders, the level behind.
    // false: all of them are there
    auto PreloadIcons(NVGcontext* vg) -> bool;
    void DropBehind();

    std::vector<NroEntry> m_entries{}; // every app found, whatever the folder
    std::vector<NroEntry> m_folders{}; // the folder rows of m_folder
    std::vector<std::vector<u32>> m_folder_previews{}; // per folder row: its m_entries, the first are drawn as its picture
    hb_folders::Store m_store{};
    u32 m_folder{hb_folders::ROOT};
    // the Hub started inside a folder: the glass needs a new picture when the icons behind it are there
    bool m_glass_waits{};
    bool m_icons_ready{};
    std::unique_ptr<List> m_root_list{}; // the list of the top level while a folder is open: keeps its scroll
    std::vector<u32> m_entries_index[Filter_MAX]{};
    std::span<u32> m_entries_current{};

    s64 m_index{}; // where i am in the array
    s64 m_selected_count{};
    auto IsMarkRow() -> bool override;
    std::unique_ptr<List> m_list{};
    Tiles m_tiles{};
    bool m_dirty{};
    u64 m_scan_fp{}; // FingerprintInstalledNros() at the last scan
    u64 m_next_check{}; // system tick of the next fingerprint check

    std::optional<hb_autosort::State> m_sort_state{}; // read at the first use
    SortNext m_sort_next{SortNext::None}; // waits until the menu is in front again
    bool m_sort_check{}; // a scan ended: first tidy, or new apps
    Flight m_flight{};   // the rows and icons on their way, and the rows of the last frame
    bool m_folders_unread{}; // homebrew_folders.txt is there but cannot be read: do not save over it

    option::OptionLong m_sort{INI_SECTION, "sort", SortType::SortType_AlphabeticalStar};
    option::OptionLong m_order{INI_SECTION, "order", OrderType::OrderType_Descending};
    option::OptionLong m_layout{INI_SECTION, "layout", LayoutType::LayoutType_GridDetail};
    option::OptionBool m_show_hidden{INI_SECTION, "show_hidden", false};
    option::OptionBool m_updater_stub_hidden{INI_SECTION, "kefir_updater_hidden", false};
    option::OptionBool m_sort_new{INI_SECTION, "sort_new", true}; // new apps go into category folders

    // FingerprintInstalledNros() on its own thread, see CheckFolders
    void CheckFolders();
    std::atomic_bool m_fp_done{};
    u64 m_fp{};      // written by the thread
    u64 m_fp_base{}; // m_scan_fp when the thread started
    std::unique_ptr<utils::Async> m_fp_job{}; // last: joined before the fields it writes go away
};

// deletes a second copy of Kefir Hub (and its star file); the Hub HOME icon is pointed at /hbmenu.nro first.
Result DeleteHubCopy(const fs::FsPath& path);
// started as /hbmenu.nro with a Kefir Hub copy in /switch: asks Cancel / Delete / Don't remind.
void OfferDeleteHubNro();

} // namespace sphaira::ui::menu::homebrew
