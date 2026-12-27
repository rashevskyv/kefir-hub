#pragma once

#include "ui/menus/game/game_details.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game/game_save_actions.hpp"
#include "ui/list.hpp"
#include "ui/popup_list.hpp"
#include "ui/scrolling_text.hpp"
#include "mod_build_info.hpp"
#include "mod_merge_store.hpp"
#include "mod_store.hpp"
#include "mod_loader_store.hpp"

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::game {

struct DbiDetailsMenu final : MenuBase {
    enum class Tab : u8 { Content, Saves, Mods };
    static constexpr s64 TABS = 3;
#ifdef __SWITCH2__
    static constexpr s64 CHEAT_ROWS = 0; // kaiHEN reads no cheats
#else
    static constexpr s64 CHEAT_ROWS = 1; // the last row of the Mods tab
#endif

    DbiDetailsMenu(std::vector<Entry>* entries, s64 index,
        std::function<void(Entry, std::vector<u64>)> dump_callback,
        std::function<void(Entry, u32)> repack_callback,
        std::function<void(s64)> selection_callback);

    auto GetShortTitle() const -> const char* override { return "Game Details"; }
    void OnFocusGained() override;
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

    void ChangeGame(s64 delta);
    void ChangeTab(s64 delta);
    void SetTab(Tab tab);
    void SetHeaderFocus(bool focus);
    void FireA();
    void SyncActionHint();
    void ActivateHeaderItem();
    void OpenModsFolder();
    void LoadGame();
    void LoadSaves(u64 app_id);
    void OpenComponentInBrowser(const GameComponentRow& component);
    // the menus of the rows end with "Game actions": the menu of the whole game.
    void ShowCurrentActions();
    void ShowComponentActions(const std::vector<GameComponentRow>& rows);
    void ShowGameActions();
    void AddGameActions(Sidebar* options);
    // X / Y tick rows on every tab, + opens the tab's menu (game_details_delete.cpp).
    void SyncSelectActions();
    auto IsMarkRow() -> bool override {
        return !m_header_focus && CanMark(m_row_index) && std::ranges::any_of(Marks(), [](u8 m) { return m; });
    }
    auto Marks() -> std::vector<u8>& { return m_tab == Tab::Content ? m_marked : m_row_marks; }
    auto CanMark(size_t row) const -> bool {
        return m_tab != Tab::Mods || (row < m_mods.size() && m_mods[row].state != mods::State::Blocked && m_mods[row].state != mods::State::Fix && !m_mods[row].generated);
    }
    // the ticked rows of the Saves or Mods tab, or the one under the cursor when none is ticked.
    auto RowTargets() const -> std::vector<size_t>;
    // Content tab: the ticked components can be dumped, moved or deleted.
    auto MarkedCount() const -> size_t;
    auto DeleteTargets() const -> std::vector<GameComponentRow>;
    void ConfirmDeleteComponents(std::vector<GameComponentRow> rows);
#ifdef __SWITCH2__
    void ConfirmBackupAndDelete(GameComponentRow row);
#endif
    void MoveComponentRows(std::vector<GameComponentRow> rows, NcmStorageId target);
    auto CurrentCount() const -> size_t;
    auto TabHeaderItem() const -> u8;
    static auto HeaderItemHint(u8 item) -> std::string;
    // Mods tab (game_details_mods.cpp): the mods, then one Cheats row.
    void LoadMods();
    void DrawModRow(NVGcontext* vg, Theme* theme, const Vec4& v, s64 index, bool selected);
    void ShowModActions();
    void SwitchMods(const std::vector<size_t>& rows, bool enable);
    void ConfirmDeleteModRows(const std::vector<size_t>& rows);
    auto ModKey(size_t row) const -> std::string; // a tick follows its mod through a reload
    void RenameMod(const std::string& name);
#ifndef __SWITCH2__
    // the files several mods changed, merged for the game (mod_merge_store.hpp).
    void AfterModsChanged();
    void StartMerge();
    void SetMerge(bool on);
    void ShowMergeActions();
    mods::merge::Status m_merge{};
#endif
    void ShowTickets();
    // saves that exist: the other rows of the Saves tab are users without one.
    auto SaveCount() const -> size_t {
        return std::ranges::count_if(m_saves, [](const GameSaveRow& r) { return !r.missing; });
    }

    auto CurrentEntry() -> Entry& { return (*m_entries)[m_game_index]; }
    auto CurrentEntry() const -> const Entry& { return (*m_entries)[m_game_index]; }

    std::vector<Entry>* m_entries{};
    s64 m_game_index{};
    s64 m_row_index{};
    Tab m_tab{};
    std::unique_ptr<List> m_list{};
    std::vector<GameComponentRow> m_components{};
    std::vector<u8> m_marked{}; // ticked rows of m_components
    std::vector<u8> m_row_marks{}; // ticked rows of the Saves or Mods tab
    std::shared_ptr<save::Menu> m_save_helper{}; // does the work of the Saves tab
    std::vector<GameTicketRow> m_tickets{};
    std::vector<GameSaveRow> m_saves{};
    std::shared_ptr<int> m_lifetime{std::make_shared<int>()};
    std::vector<mods::Mod> m_mods{};
    std::vector<mods::LoaderMod> m_loader_mods{}; // Switch 2: the loaders' mods, the last rows of m_mods
    auto LoaderModAt(s64 row) const -> const mods::LoaderMod* {
        const auto i = row - static_cast<s64>(m_mods.size() - m_loader_mods.size());
        return i >= 0 && i < static_cast<s64>(m_loader_mods.size()) ? &m_loader_mods[i] : nullptr;
    }
    bool m_mods_locked{}; // a game loader's files are in the mods folder: none are listed
    mods::ModuleId m_module_id{}; // build id of m_module_id_game, for patches put there by hand
    u64 m_module_id_game{};
    size_t m_cheat_files{};
    std::optional<mods::BuildInfo> m_build_info{}; // how Kefir built the mods at the game's last start
    std::function<void(Entry, std::vector<u64>)> m_dump_callback{};
    std::function<void(Entry, u32)> m_repack_callback{};
    std::function<void(s64)> m_selection_callback{};
    Result m_load_result{};
    char m_display_version[sizeof(NacpStruct::display_version) + 1]{};
    std::string m_languages{};
    PopupList::Items m_language_list{};
    ScrollingText m_language_scroll{};
    ScrollingText m_title_scroll{};
    std::array<ScrollingText, 10> m_stat_label_scrolls{};
    bool m_header_focus{};
    motion::Cursor m_header_cursor{};
    motion::Cursor m_tab_cursor{};
    bool m_hint_is_header{};
    u8 m_header_index{};
    u64 m_save_size{};
    u64 m_save_journal_size{};
    u64 m_save_allocated_size{};
    s64 m_mods_size{};
    std::string m_memory{}; // Switch 2: "RM 128 MiB · SR 64 MiB" from main.npdm
    // NACP indexes of the game's languages, and the Atmosphère override if one is set.
    std::vector<int> m_language_idx{};
    std::string m_forced_language{};
    // "Forced: English" when an override is set, else empty.
    auto ForcedLanguageText() const -> std::string;
    void ShowForceLanguage();
};

} // namespace sphaira::ui::menu::game
