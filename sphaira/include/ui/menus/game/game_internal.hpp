#pragma once

#include <source_location>

#include "ui/menus/game_menu.hpp"
#include "ui/menus/game_list_info.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "dumper.hpp"
#include "title_info.hpp"
#include "title_nsp.hpp"
#include "ui/types.hpp"
#include "ui/badge_capsule.hpp"
#include "ui/sidebar.hpp"
#include "ui/menus/game/game_save_manager.hpp"

#include <array>
#include <atomic>
#include <functional>
#include <string>
#include <vector>

namespace sphaira::ui::menu::game {

using title::NspEntry;

struct NspSource final : dump::BaseSource {
    NspSource(const std::vector<NspEntry>& entries);

    Result Read(const std::string& path, void* buf, s64 off, s64 size, u64* bytes_read) override;
    auto GetName(const std::string& path) const -> std::string;
    auto GetSize(const std::string& path) const -> s64;
    auto GetIcon(const std::string& path) const -> int override;

private:
    std::vector<NspEntry> m_entries{};
    bool m_is_file_based_emummc{};
};

// `loc` is the caller: the error report names it, not this wrapper.
Result Notify(Result rc, const std::string& error_message, std::source_location loc = std::source_location::current());
Result GetMetaEntries(const Entry& e, title::MetaEntries& out, u32 flags = title::ContentFlag_All);
bool LoadControlImage(Entry& e, title::ThreadResultData* result);
void LoadResultIntoEntry(Entry& e, title::ThreadResultData* result);
void LoadControlEntry(Entry& e, bool force_image_load = false);
void LoadContentState(Entry& e);
Result BuildNspEntries(Entry& e, u32 flags, std::vector<NspEntry>& out);
void FreeEntry(NVGcontext* vg, Entry& e);
void LaunchEntry(const Entry& e);
// `none`: the title declares no user save, so nothing was made.
Result CreateSave(u64 app_id, AccountUid uid, bool& none);

struct GameComponentRow {
    NsApplicationContentMetaStatus status{};
    u64 size{};
    u32 content_count{};
    u32 rights_count{};
    std::string display_version{}; // "1.4.3"; empty for add-on content or if unreadable

    // "v720896 (1.4.3)"
    auto VersionText() const -> std::string {
        auto text = "v" + std::to_string(status.version);
        return display_version.empty() ? text : text + " (" + display_version + ")";
    }
};

struct GameTicketRow {
    FsRightsId id{};
    u8 key_generation{};
    u8 meta_type{};
    u64 ticket_size{};
    bool personalized{};
};


auto ContentFlagFromMetaType(u8 meta_type) -> u32;
void ProbeModsFolder(Entry& entry);
Result LoadGameSummary(Entry& entry);

auto StorageName(u8 storage_id) -> std::string;
auto MovingToLabel(u8 target) -> std::string;
auto MovedToLabel(u8 target) -> std::string;
auto BuildMoveSummary(const title::MovePlan& plan, NcmStorageId target) -> std::string;
// Game Actions > Compress game (game_compress.cpp). on_done runs after a successful compress.
void ShowCompressGame(u64 app_id, const std::string& name, std::function<void()> on_done);

// game actions shared by the Games list and Game details (game_actions.cpp).
// NACP indexes of the languages the game lists (empty when its control data cannot be read).
auto GameLanguages(u64 app_id) -> std::vector<int>;
void OpenGameModsFolder(Entry& entry);
void ConfirmDeleteMods(u64 app_id, const std::string& name, std::function<void()> on_done);
void ShowRepackOptions(const Entry& entry, std::function<void(Entry, u32)> on_create);
void ShowMetaRecords(const Entry& entry);
void ShowCreateSave(u64 app_id, std::function<void()> on_done);
// on_done runs only after a success: the caller leaves screens that hold the entry.
void ConfirmArchiveGame(const Entry& entry, std::function<void()> on_done);
void ConfirmDeleteGame(Entry entry, std::function<void()> on_done);
// "Dump" with a submenu: all content, or only base / update / DLC / DLC update (those in flags).
void AddDumpEntries(Sidebar* options, u32 flags, std::function<void(u32)> dump);
// "the installed version is the newest" for every game given, with a progress box.
void ResetRequiredVersions(std::vector<Entry> targets);
void AddResetRequiredVersion(Sidebar* options, std::vector<Entry> targets);
// puts back the game version one DLC asked for before the reset lowered it (the DLC's own menu).
void RestoreDlcRequiredVersion(u64 app_id, u64 dlc_id);
// one game: its mods folder, the "Tools" submenu (required version, repack, compress, language,
// restrictions, meta records) and "Delete mods".
void AddGameToolEntries(Sidebar* options, std::vector<Entry>* entries, u64 app_id,
    std::function<void(Entry, u32)> on_repack, std::function<void()> on_changed);

auto CollectEntryBadgeLabels(const Entry& e, bool include_storage,
    std::array<const char*, kMaxGameBadges>& out) -> std::size_t;
auto GameBadgeColour(const char* label) -> NVGcolor; // the flat pills of Switch 2
auto GameBadgeInk(const char* label) -> gfx::CapsuleInk;
void DrawGameCardOutline(NVGcontext* vg, const Vec4& v);
// `foot` is the part at the bottom of the cover that the pills must leave free
void DrawGameBadges(NVGcontext* vg, Theme*, const Vec4& image, const Entry& entry, float foot = 0.f);
// the list column of a game: the pills on the name line, the Title ID under them
auto MeasureListBadges(NVGcontext* vg, const Entry& e) -> float;
void DrawListBadges(NVGcontext* vg, Theme* theme, const Vec4& row, const Entry& e, bool has_size);

// the summary block above the tab bar is a second focus region: these cells are
// entered with Up from the first list row and opened with A (or a touch).
// everything else up there is read-only text.
enum HeaderItem : u8 {
    HeaderItem_Languages,
    HeaderItem_Mods,
    HeaderItem_Components,
    HeaderItem_Tickets,
    HeaderItem_Saves,
    HeaderItem_Count,
};

auto FormatPlaytime(u64 nanoseconds) -> std::string;
auto FormatLastPlayed(u64 posix_seconds) -> std::string;

// Shared with the NUP details card.
inline constexpr float STAT_ROW_Y[]{178.f, 207.f, 236.f, 265.f};
// the game icon on Game details; a tap opens Edit name and icon.
inline constexpr Vec4 COVER{50.f, 108.f, 190.f, 190.f};
inline constexpr Vec4 HEADER_CELL[HeaderItem_Count]{
    {252.f, 198.f, 538.f, 48.f}, // languages, including its hint
    {252.f, 252.f, 538.f, 48.f}, // mods folder, including its hint
    {804.f, 172.f, 436.f, 28.f}, // components
    {804.f, 204.f, 436.f, 28.f}, // tickets
    {804.f, 236.f, 436.f, 28.f}, // saves
};

// the tab bar, and the visible rows of the tab body below it. both are tappable,
// so their geometry is shared between Draw and Update.
inline constexpr float BAR_X = 40.f;
inline constexpr float BAR_W = 1200.f;
inline constexpr float TAB_TOP = 306.f;
inline constexpr float TAB_H = 46.f;
inline constexpr float TAB_GAP = 4.f;
inline constexpr float TAB_COUNT = 3.f;
inline constexpr float TAB_W = (BAR_W - TAB_GAP * (TAB_COUNT - 1.f)) / TAB_COUNT;
inline constexpr Vec4 TAB_BAR{BAR_X, TAB_TOP, BAR_W, TAB_H};
inline constexpr Vec4 LIST_AREA{BAR_X, TAB_TOP + TAB_H, BAR_W, 634.f - (TAB_TOP + TAB_H)};

// neighbour tables indexed by HeaderItem. movement stays inside its column;
// -1 means "leave the summary and hand focus back to the list".
inline constexpr s8 HEADER_UP[]   {  0,  0,  2,  2,  3 };
inline constexpr s8 HEADER_DOWN[] {  1, -1,  3,  4, -1 };
inline constexpr s8 HEADER_LEFT[] {  0,  1,  0,  1,  1 };
inline constexpr s8 HEADER_RIGHT[]{  2,  3,  2,  3,  4 };

Result DeleteApplicationKeepSave(u64 app_id);
// errors.txt gets what ns and ncm know about the title: whether it has a record, and its content on each storage
void LogTitleState(const char* step, u64 app_id, Result rc);

// mods = everything in /atmosphere/contents/<tid> except cheats/, which the cheats menu owns.
// `stop`, when set by another thread, ends the walk (the sum is then partial).
auto ModsFolderSize(u64 app_id, const std::atomic_bool* stop = nullptr) -> s64;
Result DeleteGameMods(u64 app_id);

} // namespace sphaira::ui::menu::game
