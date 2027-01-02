#pragma once

#include "ui/menus/grid_menu_base.hpp"
#include "ui/list.hpp"
#include "title_info.hpp"
#include "fs.hpp"
#include "option.hpp"
#include "dumper.hpp"
#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <vector>
#include <span>
#include <unordered_set>
#include <unordered_map>
#include "ui/menus/save/save_slot_backend.hpp"
#include "nup_saves.hpp"

namespace sphaira::ui { class Sidebar; }
namespace sphaira::ui::menu::nup_games { struct Game; }
namespace sphaira::ui::menu::game { struct Menu; }

namespace sphaira::ui::menu::save {

struct SdSave; // save_file_backup.cpp

enum class BackupSource : u8 {
    KefirHub = 0,
    Dbi,
    Jksv,
    Checkpoint,
    Other,
};

inline auto GetBackupSourceLabel(BackupSource s) -> const char* {
    switch (s) {
        case BackupSource::KefirHub:   return "Kefir Hub";
        case BackupSource::Dbi:        return "DBI";
        case BackupSource::Jksv:       return "JKSV";
        case BackupSource::Checkpoint: return "Checkpoint";
        case BackupSource::Other:      return "Other";
        default:                       return "Other";
    }
}

// one restorable backup archive found for a save, used to build the restore
// picker. ts is the YYYYMMDDHHMMSS key parsed from the file name (for sorting
// and display); source is a stable tie-break for equal timestamps (lower
// wins: dbi format beats sphaira new/legacy; path is the final tie-break).
struct BackupCandidate {
    u64 ts{};
    fs::FsPath path{};
    int source{};
    bool is_directory{false};
};

struct Entry final : FsSaveDataInfo {
    NacpLanguageEntry lang{};
    int image{};
    bool selected{};
    // true for a synthesized tile that stands for a backup archive on disk
    // rather than live save data on the console. drawn with a yellow inner
    // border and grouped below the "Backups" divider.
    bool is_backup{};
    bool backup_rank_known{};
    bool backup_space_known{};
    title::NacpLoadStatus status{title::NacpLoadStatus::None};

    u64 backup_timestamp{};
    size_t backup_count{};
    fs::FsPath backup_path{};
    bool backup_is_directory{false};
    std::string dbi_game_dir{};
    std::string backup_owner_name{}; // nickname stored in the archive, for users not on this console
    u64 source_timestamp{};
    std::optional<AccountUid> restore_to{}; // Restore Options > TO ACCOUNT: no user question
    u64 commit_id{};
    u64 sort_size{}; // live tiles: all saves of the game together (Sort by size)
    std::vector<BackupCandidate> backup_members{};
    BackupSource backup_source{BackupSource::Other};

    bool is_planned_create{};
    // restore target only: replace the live save without the safety copy (the user chose so).
    bool skip_recovery{};
    SaveCreationRequest creation_request{};
    bool is_game_parent{};
    std::vector<Entry> children{};
    u32 save_types_mask{0};
    // Switch 2: the tile of a game that runs from a file. Its saves are a launcher's folders on the card: it has
    // its own action menu, and it takes no mark (save_file_games.cpp, save_file_backup.cpp).
    std::shared_ptr<nup_games::Game> file_game{};
    // one such folder as the save to copy or to restore to; save_data_id is 0 then.
    std::shared_ptr<const SdSave> sd_save{};

    auto GetName() const -> const char* {
        return lang.name;
    }

    auto GetAuthor() const -> const char* {
        return lang.author;
    }
};
auto ExpandGameGroups(const std::vector<Entry>& entries) -> std::vector<Entry>;
// batch restore: groups that differ only by backup source target one save slot; keep the newest.
void KeepNewestPerSlot(std::vector<Entry>& groups);

enum SortType {
    SortType_Updated,
    SortType_Name,
    SortType_Size,
};

enum OrderType {
    OrderType_Descending,
    OrderType_Ascending,
};

using LayoutType = grid::LayoutType;

// a folder the user previously confirmed via "Choose Folder...".
struct RecentBackupDir {
    bool stdio{};
    std::string mount{};
    std::string name{};
    fs::FsPath path{};
};

enum class Category {
    All,
    Installed,
    Deleted,
    Backups,
};

enum class SaveOp {
    Backup,
    Restore,
    Delete,
};

void SignalChange();
Result RestoreSaveZip(ProgressBox* pbox, const Entry& e, const fs::FsPath& path, fs::FsPath* out_recovery_path = nullptr, bool* out_mutation_started = nullptr);
Result RestoreSaveZip(ProgressBox* pbox, const Entry& e, const fs::FsPath& path, fs::FsPath* out_recovery_path, bool* out_mutation_started, bool allow_empty);
Result RestoreSaveZip(ProgressBox* pbox, const Entry& e, const fs::FsPath& path, fs::FsPath* out_recovery_path, bool* out_mutation_started, bool allow_empty, bool* out_created_slot_retained);
Result RestoreSaveFolder(ProgressBox* pbox, const Entry& e, const fs::FsPath& folder_path, fs::FsPath* out_recovery_path = nullptr, bool* out_mutation_started = nullptr);
Result RestoreSaveFolder(ProgressBox* pbox, const Entry& e, const fs::FsPath& folder_path, fs::FsPath* out_recovery_path, bool* out_mutation_started, bool* out_created_slot_retained);

// a save that Console Transfer has put into the backup folder (save_received.cpp).
struct ReceivedSave {
    fs::FsPath path{};
    std::string game{};
    std::string user{}; // its user on the other console, or the save type
    bool was_here{};    // the same backup was on this card before the transfer
};

struct Menu final : grid::Menu {
    // app_id_filter limits the grid to one game's saves (entered from the game
    // details menu); 0 shows everything, as the standalone menu does.
    Menu(u32 flags, u64 app_id_filter = 0, Category category = Category::All);
    ~Menu();

    auto GetShortTitle() const -> const char* override {
        if (!m_app_id_filter) {
            return "Saves";
        }
        switch (m_category) {
            case Category::Installed: return "Installed Games";
            case Category::Deleted:   return "Deleted Games";
            case Category::Backups:   return "Backups";
            default:                  return "Saves";
        }
    }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

    static auto ListAccountSaves(const AccountUid& uid) -> std::vector<Entry>;
    void BackupSaves(std::vector<Entry> entries);
    void DeleteSaves(std::vector<Entry> entries);
    auto BackupSavesOn(ProgressBox* pbox, std::vector<Entry> entries, const fs::FsPath& backup_root = "/dumps") -> Result;
    // a copy of each save goes into the trash item first (trash.hpp); no copy, no delete.
    auto DeleteSavesOn(ProgressBox* pbox, std::vector<Entry> entries, const std::string& trash_item) -> Result;
    // copies every save of these users that changed since its last automatic copy (save_auto_backup.cpp).
    auto AutoBackupChangedOn(ProgressBox* pbox, const std::vector<AccountUid>& uids, size_t* copied) -> Result;
    // Game Details → Saves: the user picks one backup of the game, any user's; it goes to every user in `dests`.
    // dests empty: `type` is a save without a user (device, cache…). The caller keeps this menu alive.
    void RestorePickedBackup(u64 app_id, u8 type, std::vector<AccountUid> dests);
    // Games and Saves (games_saves_menu.cpp): the Installed tab of that page is the Games menu, so this menu only
    // asks for it.
    void SetInstalledTab(std::function<void()> show) { m_on_installed_tab = std::move(show); }
    // the page shows this menu (again) on `category`: reads the saves anew, keeps the scanned backup library.
    void ShowTab(Category category);
    // Games list, + menu: the save actions of this screen for the games chosen there. This menu is not shown: it reads
    // the saves as its Installed tab does and marks the same games. The caller keeps it alive.
    // false: not one of these games has a tile here (a shortcut without saves), nothing was shown.
    auto ShowGameSaves(const std::vector<u64>& app_ids) -> bool;
    // one save as a backup zip under `root`. Success with an empty out_path: there is nothing in the save.
    Result BackupSaveTo(ProgressBox* pbox, Entry e, const fs::FsPath& root, fs::FsPath* out_path) const;
    // asks whose the received saves are here and what to do with those that exist, restores them and shows one
    // summary that starts with `summary`. `then` runs when it is closed. UI thread.
    static void RestoreReceived(std::vector<ReceivedSave> saves, std::string summary, std::function<void()> then = {});

private:
    // the + menu entries for the marked tiles; ShowGameSaves offers the same ones.
    void AddSaveEntries(Sidebar* options);
    void SetIndex(s64 index);
    void ScanHomebrew(bool keep_backup_cache = false); // true only when nothing but the tab changed
    void Sort();
    void SortAndFindLastFile(bool scan);
    void FreeEntries();
#ifdef __SWITCH2__
    void AddFileGames(bool reread); // one tile per game that runs from a file
    void LoadFileGames();
    // the game from a file whose saves a backup of `save_title` holds; null when there is none
    auto FindFileGame(u64 save_title) -> std::shared_ptr<nup_games::Game>;
    // The console has no save for this backup, and the game only runs from a file: a new console save would be
    // of no use, so `cb` gets a launcher's folder. False: not such a game. `uid`: the user, when chosen already.
    bool RestoreToFileGame(const Entry& backup, const AccountUid* uid, std::function<void(std::optional<Entry>)> cb);
    // those folders; `game` gets the game's name. Any thread.
    auto FileGameTargets(const Entry& backup, const AccountUid* uid, std::string* game = nullptr) -> std::vector<Entry>;
    void OpenFileGame(const Entry& e);
    void PromptFileSaveAction(const Entry& tile);
    void DeleteFileSave(const Entry& e);
    void RestoreFileSave(const Entry& game, const nup_saves::SaveRules& rules, std::vector<nup_saves::Place> places);
    Result BackupSdSave(ProgressBox* pbox, const dump::DumpLocation& location, const Entry& e, bool compressed, bool is_auto, const fs::FsPath& backup_root, fs::FsPath* out_path) const;
#endif
    // asks for one backup of the game among those whose save type is wanted
    void PickGameBackup(u64 app_id, std::function<bool(u8 type)> wanted, std::function<void(const Entry& backup)> picked);
    void OnLayoutChange();
    void DisplaySaveOptions();
    void DisplayAccountOptions();
    void DisplayDataTypeOptions();
    void DisplayShowSavesOptions();
    void ToggleCurrentSelection();
    void InvertSelection();
    void ChangeCategory(s64 delta);
    void SetCategory(Category category);
    void DrawCategoryTabs(NVGcontext* vg, Theme* theme);

    // populates m_installed_app_ids from the console's application records, used
    // to tell installed-game saves apart from orphaned (deleted-game) saves.
    void BuildInstalledAppIds();
    // scans the SD card for backup archives and appends one tile per game that
    // has a backup (deduped by application id). is_backup is set on each.
    // progress(done, total, path) is called before each candidate is opened; false stops the scan.
    using BackupScanProgress = std::function<bool(size_t done, size_t total, const fs::FsPath& path)>;
    void ReadBackupEntries(std::vector<Entry>& out, const BackupScanProgress& progress = {}, fs::Fs* custom_fs = nullptr, const fs::FsPath& custom_root = {}) const;
    // game names by title id from backup folder names (DBI, /dumps): lists folders, opens no archive.
    void ReadBackupNames(std::unordered_map<u64, std::string>& out) const;
    void StartBackupScan(); // reads the backup library on a thread; Update() collects it
    void PollBackupScan();
    void StopBackupScan();
    void DrawBackupScan(NVGcontext* vg, Theme* theme);

    // the saves grid keeps all live saves first, then all backup tiles. a full
    // empty row is inserted between the two so the "Backups" divider label has
    // somewhere to live. because List is a uniform grid, that gap is expressed
    // as extra "display" slots the cursor steps over; the helpers below map
    // between entry indices (into m_entries) and those display slots.
    struct GridSections {
        struct Section {
            std::string label;
            s64 entry_start{};
            s64 entry_count{};
            s64 first_display{};
            bool has_divider{false};
        };

        s64 row{1};
        s64 live_count{};
        s64 backup_count{};
        s64 base_fill{};            // fillers padding the last live row
        s64 pad{};                  // base_fill + one empty divider row
        s64 first_backup_display{}; // display index of the first backup tile
        s64 display_count{};
        bool has_backups{};
        std::vector<Section> sections{};
    };
    auto ComputeGridSections() const -> GridSections;
    auto EntryToDisplay(s64 entry, const GridSections& g) const -> s64;
    auto DisplayToEntry(s64 display, const GridSections& g) const -> s64; // -1 == filler
    auto ResolveDisplay(s64 display, s64 from, const GridSections& g) const -> s64;
    void DrawCategoryBorder(NVGcontext* vg, Theme* theme, const Vec4& v, const Entry& e);
    void DrawSectionDivider(NVGcontext* vg, Theme* theme, const Vec4& first_v, const GridSections& g, const std::string& label, bool align_above_tile) const;
    struct BackupColumnLayout {
        float max_title_w{0.f};
        float max_account_w{0.f};
        float max_date_w{0.f};
    };
    void DrawBackupSecondaryColumns(NVGcontext* vg, Theme* theme, const Vec4& v, const Vec4& image_v, const Entry& e, const BackupColumnLayout& layout, const char* info, float extra_right = 0.f) const;

    auto GetSelectedEntries() const {
        std::vector<Entry> out;
        for (auto& e : m_entries) {
            if (e.selected) {
                out.emplace_back(e);
            }
        }

        if (!m_entries.empty() && out.empty() && !m_entries[m_index].file_game) {
            out.emplace_back(m_entries[m_index]);
        }

        return out;
    }

    void ClearSelection() {
        for (auto& e : m_entries) {
            e.selected = false;
        }

        m_selected_count = 0;
    }

    void BackupSaves(std::vector<std::reference_wrapper<Entry>>& entries);
    void BackupSaves(std::vector<Entry> entries, const dump::DumpLocation& location, const fs::FsPath& backup_root);
    void RestoreSaves(std::vector<Entry> entries);
    void RestoreSaves(std::vector<Entry> entries, const dump::DumpLocation& location, const fs::FsPath& backup_root);
    // copy: the answer to the batch question (make a safety copy?); none = not asked yet, ShowRestoreConfirm asks.
    void RestoreSaves(std::vector<Entry> sources, std::vector<Entry> targets, const dump::DumpLocation& location, const fs::FsPath& backup_root, std::optional<bool> copy = std::nullopt);
    void ShowRestoreConfirm(
        std::shared_ptr<std::vector<Entry>> sources,
        std::shared_ptr<std::vector<Entry>> targets,
        const dump::DumpLocation& location,
        const fs::FsPath& backup_root,
        std::optional<bool> copy = std::nullopt);
    void ExecuteRestore(
        std::shared_ptr<std::vector<Entry>> sources,
        std::shared_ptr<std::vector<Entry>> targets,
        const dump::DumpLocation& location,
        const fs::FsPath& backup_root,
        bool make_safety_copy = true);
    // several saves: ask first, then run the slow backup scan in `scan` with the answer; it skips ShowRestoreConfirm.
    void ConfirmBatchRestore(const std::vector<Entry>& seeds, std::function<void(bool copy)> scan);
    // entry point from "Start Restore": handles the optional remote pre-sync,
    // and shows the backup picker for a single selected save.
    void StartRestore(std::vector<Entry> entries, const dump::DumpLocation& location, const fs::FsPath& backup_root, std::optional<BackupSource> source_filter = std::nullopt, std::optional<bool> copy = std::nullopt, const std::vector<AccountUid>& dests = {});
    // collect (off the UI thread, via ProgressBox) + show the picker for one
    // save, then restore the chosen archive. remote_names are archive file
    // names just downloaded from WebDAV (flagged with a cloud marker); empty
    // when remote restore is off.
    auto MakeBackupGroupFromLiveEntry(const Entry& live, const dump::DumpLocation& location, const fs::FsPath& backup_root, std::optional<BackupSource> source_filter = std::nullopt) const -> Entry;
    auto MakeBackupGroupFromLiveEntry(const Entry& live, const fs::FsPath& backup_root, std::optional<BackupSource> source_filter = std::nullopt) const -> Entry;
    void ShowRestorePickerPopup(Entry e, const Entry& group, const dump::DumpLocation& location, const fs::FsPath& backup_root, std::vector<std::string> remote_names, std::vector<BackupCandidate> candidates);
    void RestoreSavesPicked(Entry e, const Entry& group, const dump::DumpLocation& location, const fs::FsPath& backup_root, fs::FsPath chosen);
    Result DownloadRemoteBackupsForEntry(ProgressBox* pbox, const location::Entry& loc, const dump::DumpLocation& location, Entry e, const fs::FsPath& backup_root, std::vector<std::string>* out_downloaded) const;
    // A on a tile: an installed game opens its card, all else the save actions.
    void Accept();
    auto OpensCard() const -> bool;
    std::shared_ptr<game::Menu> m_games{}; // owns the list the game card works on
    bool m_card_open{}; // the card can change saves or delete the game: rescan when it closes
    std::function<void()> m_on_installed_tab{};
    struct ReceivedJob; // save_received.cpp
    // set: ExecuteRestore shows no result of its own, this gets the text and the indexes of the restored saves
    std::function<void(const std::string& result, const std::vector<size_t>& restored)> m_on_restored{};
    void PromptSaveAction();
    void PromptLiveSaveAction(const std::vector<Entry>& seeds);
    void PromptBackupGroupAction(const std::vector<Entry>& seeds);
    void OpenGameBackupGroup(const Entry& game);
    // true when the newest backup in backup_root has the live save's commit id and timestamp.
    auto IsBackupUpToDate(fs::Fs* fs, const Entry& e, const fs::FsPath& backup_root) const -> bool;
    void VerifyIntegrity(const std::vector<Entry>& seeds);
    void DeleteOlderBackups(const std::vector<Entry>& seeds);
    void RestoreSingleBackupGroup(Entry group, const AccountUid* explicit_dest_uid = nullptr, bool force_user_picker = false);
    void RestoreSingleBackupGroup(Entry group, const AccountUid* explicit_dest_uid, bool force_user_picker, const dump::DumpLocation& location, const fs::FsPath& backup_root, bool return_to_actions = false);
    void RestoreBackupGroups(std::vector<Entry> groups, bool force_user_picker = false, bool return_to_actions = false, std::optional<bool> copy = std::nullopt);
    void RestoreBackupGroups(std::vector<Entry> groups, bool force_user_picker, const dump::DumpLocation& location, const fs::FsPath& backup_root, bool return_to_actions = false, std::optional<bool> copy = std::nullopt, const std::vector<AccountUid>& dests = {});
    void PromptBatchRestoreTargets(std::shared_ptr<std::vector<Entry>> seeds, size_t step, std::shared_ptr<std::vector<AccountProfileBase>> accounts, std::shared_ptr<std::vector<Entry>> resolved_targets, std::shared_ptr<std::set<std::string>> seen_target_keys, const dump::DumpLocation& location, const fs::FsPath& backup_root, bool return_to_actions = false, std::shared_ptr<std::optional<AccountUid>> shared_uid = nullptr, bool auto_match = true, std::optional<bool> copy = std::nullopt);
    void DeleteBackupGroups(const std::vector<Entry>& groups);
    void PromptSaveTypeOptions(SaveOp op);
    void SyncSavesRemote();
    void SyncSavesRemoteWithLocation(const location::Entry& loc);

    auto BuildSavePath(const Entry& e, bool is_auto, const fs::FsPath& backup_root) const -> fs::FsPath;
    Result RestoreSaveInternal(ProgressBox* pbox, const Entry& e, const fs::FsPath& path, fs::FsPath* out_recovery_path = nullptr, bool* out_mutation_started = nullptr) const;
    Result RestoreSaveInternal(ProgressBox* pbox, const Entry& e, const fs::FsPath& path, fs::FsPath* out_recovery_path, bool* out_mutation_started, bool* out_created_slot_retained) const;
    Result BackupSaveInternal(ProgressBox* pbox, const dump::DumpLocation& location, const Entry& e, bool compressed, bool is_auto = false, const fs::FsPath& backup_root = "/dumps", fs::FsPath* out_path = nullptr) const;
    // the last step of a backup: `save_fs` is the opened save, `collections` its files
    Result WriteBackup(ProgressBox* pbox, const dump::DumpLocation& location, fs::Fs* save_fs, const Entry& e, const FsSaveDataExtraData& extra,
        const filebrowser::FsDirCollections& collections, bool compressed, bool is_auto, const fs::FsPath& backup_root, fs::FsPath* out_path, bool flattened) const;
    // every restorable archive for e across all backup formats/locations,
    // newest first.
    auto CollectBackups(fs::Fs* fs, const Entry& e, const fs::FsPath& backup_root) const -> std::vector<BackupCandidate>;
    auto CollectGroupArchives(fs::Fs* fs, const Entry& group, const fs::FsPath& backup_root = "/dumps") const -> std::vector<BackupCandidate>;
    static auto FindLiveRestoreCandidates(const Entry& backup, const AccountUid* explicit_uid) -> std::vector<Entry>;
    static void ResolveRestoreTarget(const Entry& backup, const AccountUid* explicit_uid, std::function<void(std::optional<Entry>)> cb);
    static void ResolveRestoreTarget(const Entry& backup, std::function<void(std::optional<Entry>)> cb) {
        ResolveRestoreTarget(backup, nullptr, std::move(cb));
    }
    auto GetAccountName(const AccountUid& uid) const -> std::string;
    auto GetAccountSummary() const -> std::string;
    auto GetDataTypeSummary() const -> std::string;
    auto GetSelectedAccountIndexes() const -> std::vector<s64>;
    auto GetSelectedSaveTypes() const -> std::vector<u8>;
    auto CollectActionEntries(const std::vector<Entry>& seeds, const std::vector<u8>& types, const std::vector<s64>& account_indexes) -> std::vector<Entry>;
    auto CollectBackupEntriesForRestore(const std::vector<Entry>& seeds, const dump::DumpLocation& location, const fs::FsPath& backup_root, std::optional<BackupSource> source_filter = std::nullopt) const -> std::vector<Entry>;
    auto GetAvailableBackupSources(const std::vector<Entry>& seeds, const dump::DumpLocation& location, const fs::FsPath& backup_root) const -> std::vector<BackupSource>;
    void ReadSaveEntries(u8 data_type, s64 account_index, std::vector<Entry>& out) const;
    void MarkFiltersChanged();
    auto GetRecentBackupDirs() -> std::vector<RecentBackupDir>;
    void AddRecentBackupDir(const RecentBackupDir& dir);

private:
    static constexpr inline const char* INI_SECTION = "saves";
    static constexpr inline std::array<u8, 7> SAVE_TYPES{
        FsSaveDataType_System,
        FsSaveDataType_Account,
        FsSaveDataType_Bcat,
        FsSaveDataType_Device,
        FsSaveDataType_Temporary,
        FsSaveDataType_Cache,
        FsSaveDataType_SystemBcat,
    };

    std::vector<Entry> m_entries{};
    const u64 m_app_id_filter{};
    s64 m_index{}; // where i am in the array
    s64 m_selected_count{};
    auto IsMarkRow() -> bool override { return m_selected_count > 0; }
    // index in m_entries where the backup tiles begin; live saves occupy
    // [0, m_backup_start), backup tiles occupy [m_backup_start, size).
    s64 m_backup_start{};
    // application ids currently installed on the console (base title ids).
    std::unordered_set<u64> m_installed_app_ids{};
    std::vector<u64> m_installed_apps{};
    std::unique_ptr<List> m_list{};
    ScrollingText m_owner_strip_scroll{}; // the owner strip under a backup tile
    bool m_is_reversed{};
    bool m_dirty{};
    mutable std::vector<Entry> m_backup_cache{}; // last ReadBackupEntries() result, see ScanHomebrew()
    mutable bool m_backup_cache_valid{};
    // a manual backup that ended in the badge wrote files the cache does not have
    void DropStaleBackupCache() const;
    mutable u32 m_backups_seen{};
    bool m_backup_scan_pending{}; // the current view needs the library; Update() starts the scan
    struct BackupScanJob; // thread + progress, see save_menu_scan.cpp
    std::unique_ptr<BackupScanJob> m_backup_scan{};
#ifdef __SWITCH2__
    struct FileGames;
    std::shared_ptr<FileGames> m_file_games{}; // kept while only the tab changes
#endif

    std::vector<AccountProfileBase> m_accounts{};
    s64 m_account_index{};
    bool m_all_accounts{true};
    std::vector<u8> m_account_enabled{};
    std::array<u8, SAVE_TYPES.size()> m_save_type_enabled{};

    option::OptionLong m_sort{INI_SECTION, "sort", SortType::SortType_Updated};
    option::OptionLong m_order{INI_SECTION, "order", OrderType::OrderType_Descending};
    mutable option::OptionLong m_layout{INI_SECTION, "layout", LayoutType::LayoutType_Grid};
    Category m_category{Category::All};
};

// on Hub start: a corner badge copies the saves that changed since their last backup (Saves settings → Auto backup;
// the settings page is settings::BuildAutoBackupItems in save_auto_backup.cpp).
void StartAutoBackup();
// opens the saves list now, or, while the auto backup runs, after it ends (a box says so; B gives up).
void OpenWhenAutoBackupEnds(std::function<void()> open);
// asks a running auto backup to stop after the save it copies now; false when none runs.
auto StopAutoBackup() -> bool;
// a manual backup runs (maybe as a corner badge): says so and returns true. Backup, restore and delete wait for it.
auto BlockedByRunningBackup() -> bool;
// backups were written or removed: every save menu reads the library again (any thread).
void BackupLibraryChanged();

} // namespace sphaira::ui::menu::save
