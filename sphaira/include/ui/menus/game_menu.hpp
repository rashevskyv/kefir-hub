#pragma once

#include "ui/menus/grid_menu_base.hpp"
#include "ui/list.hpp"
#include "content_changes.hpp"
#include "title_info.hpp"
#include "fs.hpp"
#include "option.hpp"
#include "gamecard_watch.hpp"
#include "utils/thread.hpp"
#include <atomic>
#include <memory>
#include <vector>
#include <span>

namespace sphaira::ui::menu::save { struct Menu; }

namespace sphaira::ui::menu::game {

struct Entry {
    u64 app_id{};
    u8 last_event{};
    u64 last_updated{};
    NacpLanguageEntry lang{};
    int image{};
    bool selected{};
    bool summary_attempted{};
    // /atmosphere/contents/<tid> exists. an empty one is not a mod, so it does
    // not set layeredfs - it only means there is nothing left to create.
    bool mods_folder{};
    // that folder holds a mod, on or off.
    bool layeredfs{};
    // every one of its mods is off: the LayeredFS badge is grey.
    bool mods_off{};
    bool on_gamecard{};
    // seen on a game card before (card_titles.hpp): with its card out it is not archived, it waits for the card
    bool card_title{};
    // set once the entry is first drawn: asking ns costs an ipc call per entry.
    bool content_loaded{};
    // some content is installed. false for an archived title (see ArchiveGames).
    bool installed{true};
    u32 content_flags{};
    // content_flags without the game card's content: the badges show that as GC.
    u32 installed_flags{};
    u64 nand_size{};
    u64 sd_size{};
    u64 gc_size{};
    // what its mods take on the SD card, counted in the background: see Menu::CountMods()
    u64 mods_size{};
    bool mods_counted{};
    // posix seconds, from pdm. 0 when never played (or pdm is unavailable).
    u64 last_played{};
    // nanoseconds, summed over every user profile. filled by LoadPlaytime().
    u64 playtime{};
    Result summary_result{};
    title::NacpLoadStatus status{title::NacpLoadStatus::None};

    auto GetName() const -> const char* {
        return lang.name;
    }

    // the record is kept but no content is installed, like the system's "Archive Software".
    // a game card title with nothing installed is not archived, it plays from its card.
    auto IsArchived() const -> bool {
        return content_loaded && !installed && !on_gamecard && !card_title;
    }

    // a game card game whose card is not in the slot
    auto CardMissing() const -> bool {
        return card_title && !on_gamecard;
    }

    auto ModsBytes() const -> u64 {
        return layeredfs ? mods_size : 0;
    }

    auto GetAuthor() const -> const char* {
        return lang.author;
    }
};

// appended, never reordered: the index is what gets written to the ini.
enum SortType {
    SortType_Updated,
    SortType_Alphabetical,
    SortType_Publisher,
    SortType_Storage,
    SortType_LastPlayed,
    SortType_PlayTime,
    SortType_Size,
};

enum OrderType {
    OrderType_Descending,
    OrderType_Ascending,
};

using LayoutType = grid::LayoutType;

struct Menu final : grid::Menu {
    Menu(u32 flags);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Games"; };
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;
    void OnFocusLost() override;

    // Switch 2, the "All games" tab (games_menu.cpp) shows and opens the games of this list:
    auto Entries() -> std::vector<Entry>& { return m_entries; }
    // brings the list up to date (scans it the first time); without the search, which would hide games there.
    void Reload(bool drop_search);
    // a game or a card came or went: rescans. true when it did.
    auto Poll() -> bool;
    // counts one mods folder at a time in the background, into Entry::mods_size.
    void CountMods();
    // ends the walk at once, so that B and the details screen never wait for it
    void StopModsCount();
    // the Saves screen: the card of that game, on its Saves tab. false when the list has no such game.
    auto ShowSaves(u64 app_id) -> bool;
    // what `button` does on that entry: A opens its details, L3 starts it.
    void Act(s64 index, Button button) {
        ClearSelection();
        SetIndex(index);
        FireAction(button);
    }

private:
    // walking a big mods folder takes seconds: one game at a time, on its own thread
    struct ModsJob {
        u64 app_id{};
        u64 bytes{};
        std::atomic_bool done{};
        std::atomic_bool stop{};
        std::unique_ptr<utils::Async> thread{}; // last: joined before the fields it writes go away
    };
    std::unique_ptr<ModsJob> m_mods_job{};

    void SetIndex(s64 index);
    void OpenDetails(bool on_saves);
    void ScanHomebrew();
    void AppendGameCardEntries();
    // a card went in or out: drop the names that came from (or failed on) a card, then rescan
    void OnGameCardChanged();
    // fills last_played from pdm and playtime from the cache, on every scan.
    void LoadPlayStats();
    // queries pdm for total playtime per title and caches it in playlog.ini.
    void LoadPlaytime();
    void SetSearch();
    void Sort();
    void SortAndFindLastFile(bool scan);
    void FreeEntries();
    void OnLayoutChange();

    auto GetSelectedEntries() const {
        std::vector<Entry> out;
        for (auto& e : m_entries) {
            if (e.selected) {
                out.emplace_back(e);
            }
        }

        if (!m_entries.empty() && out.empty()) {
            out.emplace_back(m_entries[m_index]);
        }

        return out;
    }

    void ClearSelection() {
        for (auto& e : m_entries) {
            e.selected = false;
        }

        m_selected_count = 0;
        UpdateStorageHighlight();
    }

    void DeleteGames(bool with_mods);
    void ArchiveGames();
    void DumpGames(u32 flags);
    void DumpEntries(std::vector<Entry> targets, u32 flags, std::vector<u64> ids, bool clear_selection);
    void CreateRepack(Entry entry, u32 flags);
    void CreateSaves(AccountUid uid);
    void ToggleCurrentSelection();
    void InvertSelection();
    void UpdateStorageHighlight();
    void CreateContentsFolders();
    // the + menu and its two submenus (game_list_options.cpp).
    void DisplayOptions();
    void DisplayViewOptions();
    void DisplayAdvancedOptions();

private:
    static constexpr inline const char* INI_SECTION = "games";
    static constexpr inline const char* INI_SECTION_DUMP = "dump";

    std::vector<Entry> m_entries{};
    s64 m_index{}; // where i am in the array
    s64 m_selected_count{};
    auto IsMarkRow() -> bool override { return m_selected_count > 0; }
    std::unique_ptr<List> m_list{};
    bool m_dirty{};
    GameCardWatch m_card_watch{}; // a card put in or taken out while the list is open: rescan
    u64 m_card_recheck_tick{}; // a second rescan: a new card mounts a moment after the event
    // the application records as one number at the last scan: a game installed, updated or deleted while another
    // screen was on top (the USB install over this list) changes it, and the list rescans when it gets the focus back
    u64 m_records_fp{};
    static auto RecordsFingerprint() -> u64;
    ContentWatch m_content{}; // installs and transfers since the list was read

    // the badges and sizes of the mods, read again
    void ReadModFolders();
    bool m_pdm_initialized{};
    // applied while scanning, so there is no second copy of the list to keep
    // in sync with selection, sizes and deletes.
    std::string m_search_query{};
    std::shared_ptr<save::Menu> m_saves{}; // does the work of + menu → Saves

    option::OptionLong m_sort{INI_SECTION, "sort", SortType::SortType_Updated};
    option::OptionLong m_order{INI_SECTION, "order", OrderType::OrderType_Descending};
    option::OptionLong m_layout{INI_SECTION, "layout", LayoutType::LayoutType_Grid};
    option::OptionBool m_show_unavailable{INI_SECTION, "show_unavailable", true};
    option::OptionBool m_hide_forwarders{INI_SECTION, "hide_forwarders", false};
    option::OptionBool m_title_cache{INI_SECTION, "title_cache", true};
};

// on Hub start: the system software is newer than at the last run → "Reset required version" for every game.
void ResetRequiredVersionsAfterFirmwareUpdate();

} // namespace sphaira::ui::menu::game
