// Game Details: tick rows with X / Y, the menu of the rows (+, or A on one row), and deleting components.
#include "ui/menus/game/game_details_internal.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "log.hpp"

#include "ui/marks.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "title_info.hpp"
#include "sw2_dump.hpp"
#include "yati/nx/ncm.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace sphaira::ui::menu::game {

auto DbiDetailsMenu::MarkedCount() const -> size_t {
    return marks::Count(m_marked.size(), [this](size_t i) -> const u8& { return m_marked[i]; });
}

// the buttons of a tab. X marks the row under the cursor and steps on, Y inverts (ui/marks.hpp).
// + opens the menu of the chosen rows, the same one as A.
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

    SetAction(Button::START, Action{m_tab == Tab::Content ? "Component Actions"_i18n : m_tab == Tab::Mods ? "Mod Actions"_i18n : "Save Actions"_i18n,
        [this](){ ShowCurrentActions(); }});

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
    // the row under the cursor counts even when it takes no tick (an interrupted switch). No row has the cursor while the header has it.
    if (out.empty() && !m_header_focus && m_row_index >= 0 && static_cast<size_t>(m_row_index) < rows) {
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

// + and A: the menu of the ticked rows, or of the row under the cursor. Without a row it is the menu of the game.
void DbiDetailsMenu::ShowCurrentActions() {
    if (m_tab == Tab::Content) {
        if (const auto rows = DeleteTargets(); !rows.empty()) {
            ShowComponentActions(rows);
        } else {
            ShowGameActions();
        }
        return;
    }

    const auto rows = RowTargets();
    if (m_header_focus && rows.empty()) {
        ShowGameActions();
        return;
    }
    if (m_tab == Tab::Mods) {
        ShowModActions();
        return;
    }
    if (rows.empty()) {
        auto options = std::make_unique<Sidebar>("Save Actions"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));

        options->Add<SidebarEntryCallback>("Create save slot"_i18n, [this](){
            PromptCreateSaveSlot(CurrentEntry().app_id, CurrentEntry().GetName(), m_saves, [this](){ LoadGame(); });
        }, "Create a new save data slot for a local user."_i18n)->SetIcon(ActionIcon::Save);

        options->Add<SidebarEntryCallback>("Backup and restore"_i18n, [app_id = CurrentEntry().app_id](){
            save::OpenWhenAutoBackupEnds([app_id](){ App::Push<save::Menu>(MenuFlag_None, app_id); });
        }, "Open the saves menu showing only this game."_i18n)->SetIcon(ActionIcon::Folder);

        AddGameActions(options.get());
        return;
    }

    std::vector<GameSaveRow> targets;
    for (const auto row : rows) {
        targets.push_back(m_saves[row]);
    }
    ShowSaveActions(m_save_helper, CurrentEntry().app_id, CurrentEntry().GetName(), targets, m_saves, [this](){
        m_row_marks.clear();
        LoadGame();
    }, [this](Sidebar* options){ AddGameActions(options); });
}

// the last entry of the row menus: what is done with the whole game is one level away from the rows.
void DbiDetailsMenu::AddGameActions(Sidebar* options) {
    auto entry = options->Add<SidebarEntryCallback>("Game actions"_i18n, [this](){ ShowGameActions(); }, true, CurrentEntry().GetName());
    entry->SetIcon(ActionIcon::Launch);
    entry->SetHasSubmenu(true);
}

// Content tab: never touches more than the given rows.
void DbiDetailsMenu::ShowComponentActions(const std::vector<GameComponentRow>& rows) {
    const auto counted = [](const std::string& label, size_t n) {
        return n > 1 ? label + " (" + std::to_string(n) + ")" : label;
    };
    const auto& component = rows.front();
    const bool one = rows.size() == 1;
    auto options = std::make_unique<Sidebar>(one ? std::string{ncm::GetMetaTypeStr(component.status.meta_type)} + " " + component.VersionText()
        : std::to_string(rows.size()) + " " + "selected"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    std::vector<u64> ids;
    std::vector<GameComponentRow> on_sd, on_nand, ours; // game card content cannot be moved or deleted
    for (const auto& r : rows) {
        ids.push_back(r.status.application_id);
        if (r.status.storageID == NcmStorageId_SdCard) {
            on_sd.push_back(r);
            ours.push_back(r);
        } else if (r.status.storageID == NcmStorageId_BuiltInUser) {
            on_nand.push_back(r);
            ours.push_back(r);
        }
    }

    if (one && component.status.meta_type == NcmContentMetaType_Application) {
        options->Add<SidebarEntryCallback>("Launch game"_i18n, [this](){ LaunchEntry(CurrentEntry()); },
            "Launch this game."_i18n)->SetIcon(ActionIcon::Launch);
    }

    options->Add<SidebarEntryCallback>(counted("Dump"_i18n, ids.size()), [this, ids](){
        m_dump_callback(CurrentEntry(), ids);
    }, true, "Dump the selected content."_i18n)->SetIcon(ActionIcon::Dump);

    if (!on_nand.empty()) {
        options->Add<SidebarEntryCallback>(counted("Move to SD"_i18n, on_nand.size()), [this, on_nand](){
            MoveComponentRows(on_nand, NcmStorageId_SdCard);
        }, true, "Move game components from NAND to SD card."_i18n)->SetIcon(ActionIcon::Move);
    }
    if (!on_sd.empty()) {
        options->Add<SidebarEntryCallback>(counted("Move to NAND"_i18n, on_sd.size()), [this, on_sd](){
            MoveComponentRows(on_sd, NcmStorageId_BuiltInUser);
        }, true, "Move game components from SD card to NAND system memory."_i18n)->SetIcon(ActionIcon::Move);
    }

    if (one) {
#ifndef __SWITCH2__ // mounting NCA files needs keys
        options->Add<SidebarEntryCallback>("Open in file browser"_i18n, [this, component](){
            OpenComponentInBrowser(component);
        }, "Mount this component's NCA files and browse them in the file browser."_i18n)->SetIcon(ActionIcon::Folder);
#else
        options->Add<SidebarEntryCallback>("Open in file browser"_i18n, [this, component](){
            sw2dump::Browse(CurrentEntry().app_id, component.status.application_id, CurrentEntry().GetName());
        }, true, "Browse the ExeFS and RomFS of this content."_i18n)->SetIcon(ActionIcon::Folder); // closes the sidebar: this page then unmounts
#endif
        if (component.status.meta_type == NcmContentMetaType_AddOnContent) {
            options->Add<SidebarEntryCallback>("Restore required version"_i18n, [this, component](){
                RestoreDlcRequiredVersion(CurrentEntry().app_id, component.status.application_id);
            }, "Puts back the game version this DLC asked for before the Hub lowered it."_i18n)->SetIcon(ActionIcon::Undo);
        }
        options->Add<SidebarEntryCallback>("Content information"_i18n, [component](){
            char message[512];
            std::snprintf(message, sizeof(message),
                "Title ID: %016lX\nType: %s\nVersion: %u\nStorage: %s\nSize: %s\nContent files: %u\nRights IDs: %u",
                component.status.application_id, ncm::GetMetaTypeStr(component.status.meta_type), component.status.version,
                ncm::GetStorageIdStr(component.status.storageID), grid::FormatBytes(component.size).c_str(),
                component.content_count, component.rights_count);
            App::Push<OptionBox>(message, "OK"_i18n);
        }, "Show installed content metadata."_i18n)->SetIcon(ThemeEntryID_ICON_FILE);
#ifdef __SWITCH2__
        if (component.status.meta_type == NcmContentMetaType_Patch && !ours.empty()) {
            options->Add<SidebarEntryCallback>("Back up and delete update"_i18n, [this, component](){
                ConfirmBackupAndDelete(component);
            }, true, "Copies this update to /config/kefir/update_backup/ on the memory card, then deletes it. The game starts in its older version."_i18n)->SetIcon(ActionIcon::Delete);
        }
#endif
    }

    if (!ours.empty()) {
        options->Add<SidebarEntryCallback>(counted("Delete selected components"_i18n, ours.size()), [this, ours](){
            ConfirmDeleteComponents(ours);
        }, true, one ? "Delete this installed component. The save data stays."_i18n
            : "Delete the ticked components. The save data stays."_i18n)->SetIcon(ActionIcon::Delete);
    }
    AddGameActions(options.get());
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
            App::Push<ProgressBox>(0, "Deleting"_i18n, "", [rows, app_id = CurrentEntry().app_id](ProgressBox* pbox) -> Result {
                for (const auto& r : rows) {
                    R_UNLESS(!pbox->ShouldExit(), pbox->ShouldExitResult());
                    pbox->NewTransfer(ncm::GetMetaTypeStr(r.status.meta_type));
                    if (const auto rc = title::DeleteComponent(r.status); R_FAILED(rc)) {
                        log_write_error("[TITLE] delete of %s %016lX v%u on storage %u failed", ncm::GetMetaTypeStr(r.status.meta_type),
                            r.status.application_id, r.status.version, r.status.storageID);
                        LogTitleState("delete a component", app_id, rc);
                        R_THROW(rc);
                    }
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
