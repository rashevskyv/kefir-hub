#pragma once

#include "fs.hpp"
#include "path_util.hpp"
#include <algorithm>
#include <optional>
#include <span>
#include <vector>
#include <memory>
#include <functional>
#include <switch.h>

namespace sphaira::ui {
    struct ProgressBox;
}

namespace sphaira::title {

constexpr u32 ContentMetaTypeToContentFlag(u8 meta_type) {
    if (meta_type & 0x80) {
        return 1 << (meta_type - 0x80);
    }

    return 0;
}

enum ContentFlag {
    ContentFlag_Application = ContentMetaTypeToContentFlag(NcmContentMetaType_Application),
    ContentFlag_Patch = ContentMetaTypeToContentFlag(NcmContentMetaType_Patch),
    ContentFlag_AddOnContent = ContentMetaTypeToContentFlag(NcmContentMetaType_AddOnContent),
    ContentFlag_DataPatch = ContentMetaTypeToContentFlag(NcmContentMetaType_DataPatch),

    // nca locations where a control.nacp can exist.
    ContentFlag_Nacp = ContentFlag_Application | ContentFlag_Patch,
    // all of the above.
    ContentFlag_All = ContentFlag_Application | ContentFlag_Patch | ContentFlag_AddOnContent | ContentFlag_DataPatch,
};

enum class NacpLoadStatus {
    // not yet attempted to be loaded.
    None,
    // started loading.
    Progress,
    // loaded, ready to parse.
    Loaded,
    // failed to load, do not attempt to load again!
    Error,
};

struct ThreadResultData {
    u64 id{};
    std::vector<u8> icon;
    NacpLanguageEntry lang{};
    NacpLoadStatus status{NacpLoadStatus::None};
};

using MetaEntries = std::vector<NsApplicationContentMetaStatus>;

// an archived game keeps its record and its entries, but no storage holds them: nothing to send or dump.
inline bool HasContent(const MetaEntries& entries) {
    return std::ranges::any_of(entries, [](const auto& e) { return e.storageID != NcmStorageId_None; });
}

// Leaves only what is on a storage: the metas of an archived game go.
inline void DropArchived(MetaEntries& entries) {
    std::erase_if(entries, [](const auto& e) { return e.storageID == NcmStorageId_None; });
}

// starts background thread (ref counted).
Result Init();
// closes the background thread.
void Exit();
// clears cache and empties the result array.
void Clear();
// drops one game, so its next Get() reads the control data again (after a name or icon change).
// fresh: read it through ns, past the title cache (a name the Hub just changed).
void Forget(u64 app_id, bool fresh = true);
// a new version was installed: the next PushAsync() reads its name and icon again. Any thread.
void NoteInstalled(u64 app_id);
// the game card ncm handles die when a card goes in or out (0xE401): open them again.
void ReopenGameCard();

// adds new entry to queue.
void PushAsync(u64 app_id);
// gets entry without removing it from the queue.
auto GetAsync(u64 app_id) -> ThreadResultData*;
// single threaded title info fetch.
auto Get(u64 app_id, bool* cached = nullptr) -> ThreadResultData*;

// reads the game's NACP from its installed Control NCA (Switch 2: ns has no control data for most games).
Result LoadNacp(u64 app_id, NacpStruct& out);

#ifdef __SWITCH2__
// fsp-srv 206 (OpenDataStorageByPath): the raw data storage of an NCA by its content path.
// type: 1 = program RomFS, FsFileSystemType_ContentControl, FsFileSystemType_ContentData.
Result OpenDataStorageByPath(FsStorage* out, const char* path, u8 attributes, u32 type);
#endif

auto GetNcmCs(u8 storage_id) -> NcmContentStorage&;
auto GetNcmDb(u8 storage_id) -> NcmContentMetaDatabase&;

// walks every installed application record, a chunk at a time: ns pages the call,
// and each caller has its own per-chunk work to do with the batch.
Result ForEachApplicationRecord(const std::function<void(std::span<const NsApplicationRecord>)>& callback);

// gets all meta entries for an id.
Result GetMetaEntries(u64 id, MetaEntries& out, u32 flags = ContentFlag_All);

// returns the nca path of a control nca.
Result GetControlPathFromStatus(const NsApplicationContentMetaStatus& status, u64* out_program_id, fs::FsPath* out_path);

// the same, against a database and storage the caller opened itself: for a
// caller that doesn't hold title::Init.
Result GetControlPath(NcmContentMetaDatabase* db, NcmContentStorage* cs, u64 id, u64* out_program_id, fs::FsPath* out_path);

// taken from nxdumptool.
void utilsReplaceIllegalCharacters(char *str, bool ascii_only);

// /atmosphere/contents/xxx
auto GetContentsPath(u64 app_id) -> fs::FsPath;

struct MoveEntry {
    NsApplicationContentMetaStatus status{};
    u64 size{};
};

// what a move of app_id to target_storage would actually do.
struct MovePlan {
    // components that would be copied then removed from their current storage.
    std::vector<MoveEntry> move{};
    // components already on the target (or on gamecard, which can't be moved).
    std::vector<MoveEntry> stay{};
    u64 move_size{};
    // total bytes this title occupies per storage, before the move.
    u64 nand_size{};
    u64 sd_size{};
};

Result GetMovePlan(u64 app_id, NcmStorageId target_storage, MovePlan& out);

// moves a single component or entire application between storages (NAND <-> SD)
Result MoveComponents(const std::vector<NsApplicationContentMetaStatus>& statuses, NcmStorageId target_storage, ui::ProgressBox* pbox = nullptr);
// removes one installed component (an update, a DLC) with its files. The save data stays.
Result DeleteComponent(const NsApplicationContentMetaStatus& status);
// copies an installed update to /config/kefir/update_backup/ (title_backup.cpp).
Result BackupUpdate(const NsApplicationContentMetaStatus& status, ui::ProgressBox* pbox);
// installs a backed up update again; the caller checks that no update is installed.
Result RestoreUpdate(u64 app_id, u32 version, ui::ProgressBox* pbox);
// true when this process runs inside that game (kaiHEN): its content must not change under it.
bool IsHostGame(u64 app_id);
// versions of this game's complete update backups, oldest first.
std::vector<u32> ListUpdateBackups(u64 app_id);
Result MoveApplication(u64 app_id, NcmStorageId target_storage, ui::ProgressBox* pbox = nullptr);

// at start-up: a game whose launch-required version (avm) is above its newest installed base or update asks
// "update the game?" at every launch. The system raises it on its own (a version list after going online or a
// firmware update); set it back to 0, as an install does. Returns how many games were reset.
int ResetRaisedLaunchVersions();
// one game: the system's "newest version" list and the launch-required version point at the installed
// version, so the launch does not offer "a new update is available" (what DBI's "Reset required version" does).
// A DLC that asks for a newer game than the installed one gets that demand lowered too; it is listed in
// `lowered` (when given) and its original value is kept in dlc_required.txt.
struct LoweredDlc {
    u64 id;
    u32 required;
    u32 installed;
};
Result ResetRequiredVersion(u64 app_id, std::vector<LoweredDlc>* lowered = nullptr);
// puts back the game version a DLC asked for before the reset lowered it (dlc_required.txt).
// `restored` is that version, or empty when the Hub never lowered this DLC.
Result RestoreDlcRequiredVersion(u64 app_id, u64 dlc_id, std::optional<u32>& restored);

// no real name: the record could not be read, or the name is only the title id again.
inline bool IsPlaceholderName(const char* name) {
    return name && (__builtin_strcmp(name, "Corrupted") == 0 || path::ParseTitleIdName(name) != 0);
}

} // namespace sphaira::title
