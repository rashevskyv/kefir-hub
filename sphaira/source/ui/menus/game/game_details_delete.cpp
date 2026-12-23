// Game Details → Content tab: tick components with X / Y and delete them (START → Game actions, or A on one row).
#include "ui/menus/game/game_details_internal.hpp"

#include "ui/marks.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "title_info.hpp"
#include "yati/nx/ncm.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace sphaira::ui::menu::game {

auto DbiDetailsMenu::MarkedCount() const -> size_t {
    return marks::Count(m_marked.size(), [this](size_t i) -> const u8& { return m_marked[i]; });
}

// the buttons of a tab. X marks the row under the cursor and steps on, Y inverts (ui/marks.hpp).
// + opens the game's menu on Content, and the menu of the chosen rows elsewhere.
// On Mods, right switches the chosen mods on and left switches them off.
void DbiDetailsMenu::SyncSelectActions() {
    SetAction(Button::X, Action{"Select"_i18n, [this](){
        auto& ticks = Marks();
        ticks.resize(CurrentCount(), 0);
        m_row_index = marks::Toggle(ticks.size(), m_row_index, [&ticks](size_t i) -> u8& { return ticks[i]; },
            [this](size_t i) { return CanMark(i); });
        m_list->EnsureVisible(m_row_index, ticks.size());
    }});
    SetAction(Button::Y, Action{"Invert"_i18n, [this](){
        auto& ticks = Marks();
        ticks.resize(CurrentCount(), 0);
        marks::OnY(ticks.size(), [&ticks](size_t i) -> u8& { return ticks[i]; }, [this](size_t i) { return CanMark(i); });
    }});

    if (m_tab == Tab::Content) {
        SetAction(Button::START, Action{"Game actions"_i18n, [this](){ ShowGameActions(); }});
    } else {
        SetAction(Button::START, Action{m_tab == Tab::Mods ? "Mod Actions"_i18n : "Save Actions"_i18n, [this](){ ShowCurrentActions(); }});
    }

    // left / right switch mods, so the list must not page with them.
    m_list->SetPageJump(m_tab != Tab::Mods);
    if (m_tab == Tab::Mods) {
        SetAction(Button::LEFT, Action{"Disable"_i18n, [this](){
            if (!m_header_focus) SwitchMods(RowTargets(), false);
        }});
        SetAction(Button::RIGHT, Action{"Enable"_i18n, [this](){
            if (!m_header_focus) SwitchMods(RowTargets(), true);
        }});
    } else {
        RemoveAction(Button::LEFT);
        RemoveAction(Button::RIGHT);
    }
}

auto DbiDetailsMenu::RowTargets() const -> std::vector<size_t> {
    const auto rows = m_tab == Tab::Mods ? m_mods.size() : m_saves.size();
    auto out = marks::Marked(rows, [this](size_t i) -> bool { return i < m_row_marks.size() && m_row_marks[i]; });
    // the row under the cursor counts even when it takes no tick (an interrupted switch).
    if (out.empty() && m_row_index >= 0 && static_cast<size_t>(m_row_index) < rows) {
        out.push_back(m_row_index);
    }
    return out;
}

// the ticked rows, or just the one under the cursor when none is ticked. No row has the cursor while the header has it.
auto DbiDetailsMenu::DeleteTargets() const -> std::vector<GameComponentRow> {
    std::vector<GameComponentRow> out;
    const auto rows = m_components.size();
    const auto mark = [this](size_t i) { return i < m_marked.size() && m_marked[i]; };
    for (const auto i : marks::Targets(rows, m_header_focus ? -1 : m_row_index, mark)) {
        out.push_back(m_components[i]);
    }
    return out;
}

// Content tab, + and A: deletes the ticked rows or the row under the cursor, never the whole game.
void DbiDetailsMenu::AddDeleteSelected(Sidebar* options) {
    auto rows = DeleteTargets();
    // game card content has no storage of ours to delete from.
    std::erase_if(rows, [](const GameComponentRow& r) {
        return r.status.storageID != NcmStorageId_SdCard && r.status.storageID != NcmStorageId_BuiltInUser;
    });
    if (rows.empty()) {
        return;
    }
    const auto label = "Delete selected components"_i18n + " (" + std::to_string(rows.size()) + ")";
    options->Add<SidebarEntryCallback>(label, [this, rows](){
        ConfirmDeleteComponents(rows);
    }, true, MarkedCount() ? "Delete the ticked components. The save data stays."_i18n
        : "Delete this installed component. The save data stays."_i18n)->SetIcon(ActionIcon::Delete);
}

void DbiDetailsMenu::ConfirmDeleteComponents(std::vector<GameComponentRow> rows) {
    std::string list;
    for (const auto& r : rows) {
        list += std::string{ncm::GetMetaTypeStr(r.status.meta_type)} + " " + r.VersionText() + "\n";
    }

    App::Push<OptionBox>(
        "Delete these components?"_i18n + "\n\n" + list + "\n" + "The save data stays."_i18n,
        "Back"_i18n, "Delete"_i18n, 0, [this, rows = std::move(rows)](auto op_index){
            if (!op_index || *op_index != 1) {
                return;
            }
            App::Push<ProgressBox>(0, "Deleting"_i18n, "", [rows](ProgressBox* pbox) -> Result {
                for (const auto& r : rows) {
                    R_UNLESS(!pbox->ShouldExit(), pbox->ShouldExitResult());
                    pbox->NewTransfer(ncm::GetMetaTypeStr(r.status.meta_type));
                    R_TRY(title::DeleteComponent(r.status));
                }
                R_SUCCEED();
            }, [this](Result rc){
                if (R_FAILED(rc) && rc != Result_TransferCancelled) {
                    App::PushErrorBox(rc, "Delete failed!"_i18n);
                }
                LoadGame();
            });
        });
}

#ifdef __SWITCH2__
void DbiDetailsMenu::ConfirmBackupAndDelete(GameComponentRow row) {
    const auto app_id = CurrentEntry().app_id;
    if (title::IsHostGame(app_id)) {
        App::Push<OptionBox>("Close this game first: the Hub is running inside it."_i18n, "OK"_i18n);
        return;
    }
    App::Push<OptionBox>(
        "Back up this update to the memory card, then delete it?\n\nThe older version may not read saves made after the update. Back up your saves first."_i18n,
        "Back"_i18n, "Delete"_i18n, 0, [this, row, app_id](auto op_index){
            if (!op_index || *op_index != 1) {
                return;
            }
            // which step failed: the error title must not claim a lost backup after the delete
            const auto step = std::make_shared<std::atomic<int>>(0);
            App::Push<ProgressBox>(0, "Backing up"_i18n, "", [row, app_id, step](ProgressBox* pbox) -> Result {
                R_TRY(title::BackupUpdate(row.status, pbox));
                *step = 1;
                R_TRY(title::DeleteComponent(row.status));
                *step = 2;
                return title::ResetRequiredVersion(app_id);
            }, [this, step](Result rc){
                if (R_FAILED(rc) && rc != Result_TransferCancelled) {
                    App::PushErrorBox(rc, *step == 0 ? "Backup failed!"_i18n : *step == 1 ? "Delete failed!"_i18n : "Reset required version"_i18n);
                }
                LoadGame();
            });
        });
}
#endif

} // namespace sphaira::ui::menu::game
