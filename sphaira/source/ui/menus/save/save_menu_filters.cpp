#include "app.hpp"
#include "i18n.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/save/save_menu_detail.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "save_menu_internal.hpp"
#include "ui/marks.hpp"
#include "ui/option_box.hpp"
#include "ui/sidebar.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::save {

void Menu::ToggleCurrentSelection() {
    const auto next = marks::Toggle(m_entries.size(), m_index, marks::Selected(m_entries), [this](size_t i) { return !m_entries[i].file_game; });
    m_selected_count = marks::Count(m_entries.size(), marks::Selected(m_entries));
    const bool moved = next != m_index;
    SetIndex(next); // the A hint follows the marks
    if (moved) {
        const auto g = ComputeGridSections();
        m_list->EnsureVisible(EntryToDisplay(m_index, g), g.display_count);
    }
}

void Menu::InvertSelection() {
    // Backups tab: Y inverts the section under the cursor only (Kefir Hub, DBI...); R2 + Y is the whole list.
    if (m_category == Category::Backups && !marks::WholeList() && m_index >= 0 && m_index < static_cast<s64>(m_entries.size())) {
        const auto source = m_entries[m_index].backup_source;
        for (auto& e : m_entries) {
            if (e.backup_source == source) e.selected = !e.selected; // the other sections keep their marks
        }
        m_selected_count = marks::Count(m_entries.size(), marks::Selected(m_entries));
        return;
    }
    m_selected_count = marks::OnY(m_entries.size(), marks::Selected(m_entries), [this](size_t i) { return !m_entries[i].file_game; });
    SetIndex(m_index);
}

void Menu::ChangeCategory(s64 delta) {
    if (m_app_id_filter) {
        return;
    }

    constexpr std::array<Category, 3> categories{
        Category::Installed,
        Category::Deleted,
        Category::Backups,
    };

    s64 current_idx = -1;
    for (size_t i = 0; i < categories.size(); i++) {
        if (m_category == categories[i]) {
            current_idx = static_cast<s64>(i);
            break;
        }
    }

    s64 next_idx = 0;
    if (current_idx >= 0) {
        const auto count = static_cast<s64>(categories.size());
        next_idx = (current_idx + delta + count) % count;
    } else {
        next_idx = (delta > 0) ? 0 : static_cast<s64>(categories.size() - 1);
    }

    SetCategory(categories[next_idx]);
}

void Menu::ShowTab(Category category) {
    MenuBase::OnFocusGained();
    if (m_category != category) {
        m_category = category;
        if (m_layout.Get() == grid::LayoutType_Grid) {
            OnLayoutChange();
        }
    }
    ScanHomebrew(true); // the Installed tab may have deleted games and saves
}

void Menu::SetCategory(Category category) {
    if (category == Category::Installed && m_on_installed_tab) {
        m_on_installed_tab();
        return;
    }
    if (m_category == category) {
        return;
    }

    m_category = category;
    if (!m_app_id_filter && m_layout.Get() == grid::LayoutType_Grid) {
        OnLayoutChange();
    }
    if (m_app_id_filter) {
        SetTitle(
            (m_category == Category::Installed) ? "Installed Games"_i18n :
            (m_category == Category::Deleted)   ? "Deleted Games"_i18n :
            (m_category == Category::Backups)   ? "Backups"_i18n : "Saves"_i18n
        );
    }
    App::PlaySoundEffect(SoundEffect_Focus);
    ScanHomebrew(true); // only the tab changed: keep the scanned backup library
}

auto Menu::GetAccountSummary() const -> std::string {
    if (m_all_accounts) {
        return "All Accounts"_i18n;
    }

    size_t count{};
    std::string first;
    for (size_t i = 0; i < m_account_enabled.size() && i < m_accounts.size(); i++) {
        if (!m_account_enabled[i]) {
            continue;
        }

        if (first.empty()) {
            first = m_accounts[i].nickname;
        }
        count++;
    }

    if (!count) {
        return "None"_i18n;
    }
    if (count == 1) {
        return first;
    }

    return std::to_string(count) + " accounts";
}

auto Menu::GetAccountName(const AccountUid& uid) const -> std::string {
    for (const auto& account : m_accounts) {
        if (!std::memcmp(&uid, &account.uid, sizeof(uid))) {
            return account.nickname;
        }
    }

    char out[0x40];
    std::snprintf(out, sizeof(out), "%016lX%016lX", uid.uid[0], uid.uid[1]);
    return out;
}

auto Menu::GetDataTypeSummary() const -> std::string {
    if (m_save_type_enabled[SaveTypeIndex(FsSaveDataType_System)]) {
        return "System"_i18n;
    }

    size_t count{};
    std::string first;
    for (size_t i = 0; i < SAVE_TYPES.size(); i++) {
        const auto type = SAVE_TYPES[i];
        if (type == FsSaveDataType_System || !m_save_type_enabled[i]) {
            continue;
        }

        if (first.empty()) {
            first = FormatSaveTypeLabel(type);
        }
        count++;
    }

    if (!count) {
        return "None"_i18n;
    }
    if (count == 1) {
        return first;
    }

    return std::to_string(count) + " types";
}

void Menu::DisplayAccountOptions() {
    auto options = std::make_unique<Sidebar>("Accounts"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    options->Add<SidebarEntryCheckbox>(
        "All Accounts"_i18n,
        [this](){ return m_all_accounts; },
        [this](bool enabled) {
            m_all_accounts = enabled;
            if (!m_all_accounts && std::ranges::none_of(m_account_enabled, [](auto v){ return v; }) && !m_account_enabled.empty()) {
                m_account_enabled[m_account_index] = true;
            }
            MarkFiltersChanged();
        }, "Show saves from all user accounts."_i18n);

    for (size_t i = 0; i < m_accounts.size(); i++) {
        auto* entry = options->Add<SidebarEntryCheckbox>(
            m_accounts[i].nickname,
            [this, i](){ return i < m_account_enabled.size() && m_account_enabled[i]; },
            [this, i](bool enabled) {
                if (i >= m_account_enabled.size()) {
                    return;
                }

                m_all_accounts = false;
                m_account_enabled[i] = enabled;
                if (std::ranges::none_of(m_account_enabled, [](auto v){ return v; })) {
                    m_account_enabled[i] = true;
                }
                MarkFiltersChanged();
            }, "Filter saves by this user account."_i18n);

        entry->Depends(
            [this](){ return !m_all_accounts; },
            "All Accounts is enabled."_i18n,
            [this, i]() {
                if (i < m_account_enabled.size()) {
                    m_all_accounts = false;
                    m_account_enabled[i] = true;
                    MarkFiltersChanged();
                }
            });
    }
}

void Menu::DisplayDataTypeOptions() {
    auto options = std::make_unique<Sidebar>("Data Types"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    const auto system_index = SaveTypeIndex(FsSaveDataType_System);
    for (size_t i = 0; i < SAVE_TYPES.size(); i++) {
        const auto type = SAVE_TYPES[i];
        auto* entry = options->Add<SidebarEntryCheckbox>(
            FormatSaveTypeLabel(type),
            [this, i](){ return m_save_type_enabled[i]; },
            [this, i, type, system_index](bool enabled) {
                if (type == FsSaveDataType_System) {
                    m_save_type_enabled[i] = enabled;
                    if (!enabled) {
                        const auto account_index = SaveTypeIndex(FsSaveDataType_Account);
                        bool any{};
                        for (size_t n = 0; n < SAVE_TYPES.size(); n++) {
                            if (n != system_index && m_save_type_enabled[n]) {
                                any = true;
                                break;
                            }
                        }
                        if (!any) {
                            m_save_type_enabled[account_index] = true;
                        }
                    }
                } else {
                    m_save_type_enabled[system_index] = false;
                    m_save_type_enabled[i] = enabled;
                    bool any{};
                    for (size_t n = 0; n < SAVE_TYPES.size(); n++) {
                        if (n != system_index && m_save_type_enabled[n]) {
                            any = true;
                            break;
                        }
                    }
                    if (!any) {
                        m_save_type_enabled[i] = true;
                    }
                }

                MarkFiltersChanged();
            }, "Show or hide saves of this data type."_i18n);

        if (type != FsSaveDataType_System) {
            entry->Depends(
                [this, system_index](){ return !m_save_type_enabled[system_index]; },
                "System is enabled."_i18n,
                [this, i, system_index]() {
                    m_save_type_enabled[system_index] = false;
                    m_save_type_enabled[i] = true;
                    MarkFiltersChanged();
                });
        }
    }
}

void Menu::DisplayShowSavesOptions() {
    auto options = std::make_unique<Sidebar>("Show saves"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    options->Add<SidebarEntryCheckbox>(
        "Installed game saves"_i18n,
        [this](){ return App::GetSaveShowInstalled(); },
        [this](bool enabled){ App::SetSaveShowInstalled(enabled); MarkFiltersChanged(); },
        "Show saves belonging to games that are currently installed."_i18n);

    options->Add<SidebarEntryCheckbox>(
        "Deleted game saves"_i18n,
        [this](){ return App::GetSaveShowDeleted(); },
        [this](bool enabled){ App::SetSaveShowDeleted(enabled); MarkFiltersChanged(); },
        "Show orphaned saves whose game is no longer installed (marked with a grey border)."_i18n);

    options->Add<SidebarEntryCheckbox>(
        "Backups"_i18n,
        [this](){ return App::GetSaveShowBackups(); },
        [this](bool enabled){ App::SetSaveShowBackups(enabled); MarkFiltersChanged(); },
        "Show a tile for every game that has a save backup on the SD card, listed below the divider (marked with a yellow border)."_i18n);
}

void Menu::AddSaveEntries(Sidebar* options) {
    if (m_category == Category::Backups) {
        // the same menu as A: Restore, Restore for a specific user, Verify integrity...
        options->Add<SidebarEntryCallback>("Backup actions"_i18n, [this](){
            PromptSaveAction();
        }, "Restore, check or delete the selected backups."_i18n)->SetIcon(ActionIcon::Refresh);
    } else {
        options->Add<SidebarEntryCallback>("Create backup"_i18n, [this](){
            PromptSaveTypeOptions(SaveOp::Backup);
        }, "Backup selected saves."_i18n)->SetIcon(ActionIcon::Save);
        options->Add<SidebarEntryCallback>("Restore"_i18n, [this](){
            PromptSaveTypeOptions(SaveOp::Restore);
        }, "Restore selected saves."_i18n)->SetIcon(ActionIcon::Undo);
    }

    options->Add<SidebarEntryCallback>("Sync with remote"_i18n, [this](){
        SyncSavesRemote();
    }, "Two-way sync of backup ZIPs for the currently selected saves with a WebDAV location. Only the backup library on the microSD card is synced: the standard /dumps folder and the DBI folder /switch/DBI/saves. Backups saved to other folders or storage devices are not covered. Every archive missing on the other side is copied: new local backups are uploaded to WebDAV, new remote backups are downloaded to the SD card. Files with the same name are never overwritten and are not compared by date or content. After downloading from remote, use Restore to apply a backup."_i18n)->SetIcon(ActionIcon::Refresh);

    if (m_category == Category::Backups) {
        options->Add<SidebarEntryCallback>("Delete"_i18n, [this](){
            const auto groups = ExpandGameGroups(GetSelectedEntries());
            if (!groups.empty()) DeleteBackupGroups(groups);
        }, true, "Move the selected backups to the Trash."_i18n)->SetIcon(ActionIcon::Delete);
    } else {
        options->Add<SidebarEntryCallback>("Delete"_i18n, [this](){
            PromptSaveTypeOptions(SaveOp::Delete);
        }, true, "Permanently delete save data for selected games."_i18n)->SetIcon(ActionIcon::Delete);
    }
}

void Menu::ShowGameSaves(const std::vector<u64>& app_ids) {
    m_category = Category::Installed;
    ScanHomebrew(true); // drops the old marks
    for (auto& e : m_entries) {
        e.selected = !e.file_game && std::ranges::find(app_ids, e.application_id) != app_ids.end();
        if (e.selected) {
            detail::LoadControlEntry(e); // the confirmations name the games
            m_selected_count++;
        }
    }
    if (!m_selected_count) { // else GetSelectedEntries takes the tile under the cursor: another game
        App::Push<OptionBox>("No matching saves found."_i18n, "OK"_i18n);
        return;
    }

    auto options = std::make_unique<Sidebar>("Saves"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));
    AddSaveEntries(options.get());
}

void Menu::DisplaySaveOptions() {
    // the title names what the actions work on
    const auto picked = GetSelectedEntries();
    const auto heading = picked.empty() ? "Save Options"_i18n : picked.size() == 1 ? std::string{picked.front().GetName()}
        : std::to_string(picked.size()) + " " + "selected"_i18n;
    auto options = std::make_unique<Sidebar>(heading, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    if (!picked.empty()) {
        options->Add<SidebarEntryHeader>("ACTIONS"_i18n);
        AddSaveEntries(options.get());
    }

    options->Add<SidebarEntryHeader>("VIEW"_i18n);

    SidebarEntryArray::Items layout_items;
    layout_items.push_back("Grid"_i18n);
    layout_items.push_back("List"_i18n);

    static const int layout_map_inv[] = {
        1, // LayoutType_List -> index 1
        0, // LayoutType_Grid -> index 0
        0, // LayoutType_GridDetail -> index 0
    };
    const auto cur_layout = m_layout.Get();
    const auto cur_idx = (cur_layout >= 0 && cur_layout < 3) ? layout_map_inv[cur_layout] : 0;

    options->Add<SidebarEntryArray>("Layout"_i18n, layout_items, [this](s64& index_out){
        const int layout_map_local[] = {
            grid::LayoutType_Grid,
            grid::LayoutType_List,
        };
        const auto new_layout = layout_map_local[std::clamp<s64>(index_out, 0, 1)];
        m_layout.Set(new_layout);
        OnLayoutChange();
    }, cur_idx, "Choose how saves are displayed on screen."_i18n)->SetIcon(ActionIcon::Layout);

    options->Add<SidebarEntryArray>("Sort"_i18n, SidebarEntryArray::Items{"Updated"_i18n, "Alphabetical"_i18n, "Size"_i18n}, [this](s64& index_out){
        m_sort.Set(index_out);
        ScanHomebrew(true); // back to "Updated" needs the scan order again; the backup library stays cached
    }, m_sort.Get(), "Select which field to sort saves by."_i18n)->SetIcon(ActionIcon::Sort);

    options->Add<SidebarEntryArray>("Order"_i18n, SidebarEntryArray::Items{"Descending"_i18n, "Ascending"_i18n}, [this](s64& index_out){
        m_order.Set(index_out);
        SortAndFindLastFile(false);
    }, m_order.Get(), "Sort saves from newest to oldest or oldest to newest."_i18n)->SetIcon(ActionIcon::Sort);

    // these three and "Advanced" below open a panel of their own
    const auto add_panel = [&options](const std::string& title, std::function<void()> open, const std::string& info) {
        auto* entry = options->Add<SidebarEntryCallback>(title, std::move(open), info);
        entry->SetIcon(ActionIcon::Toggle);
        entry->SetHasSubmenu(true);
    };

    add_panel("Accounts"_i18n, [this](){
        DisplayAccountOptions();
    }, "Filter saves by user account."_i18n);

    add_panel("Data Types"_i18n, [this](){
        DisplayDataTypeOptions();
    }, "Choose which save data types to display."_i18n);

    add_panel("Show saves"_i18n, [this](){
        DisplayShowSavesOptions();
    }, "Choose which categories of saves are shown: installed games, deleted games and backups."_i18n);

    add_panel("Advanced"_i18n, [this](){
        auto options = std::make_unique<Sidebar>("Advanced Options"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));

        options->Add<SidebarEntryBool>("Compress backup"_i18n, App::GetSaveCompressBackup(), [](bool& v_out){
            App::SetSaveCompressBackup(v_out);
        }, "Save backups as compressed ZIP archives to reduce disk space."_i18n);
    }, "Access advanced backup and restore settings."_i18n);
}

auto Menu::GetSelectedAccountIndexes() const -> std::vector<s64> {
    std::vector<s64> out;
    if (m_all_accounts) {
        for (s64 i = 0; i < static_cast<s64>(m_accounts.size()); i++) {
            out.emplace_back(i);
        }
        return out;
    }

    for (s64 i = 0; i < static_cast<s64>(m_account_enabled.size()); i++) {
        if (m_account_enabled[i]) {
            out.emplace_back(i);
        }
    }

    if (out.empty() && !m_accounts.empty()) {
        out.emplace_back(m_account_index);
    }
    return out;
}

auto Menu::GetSelectedSaveTypes() const -> std::vector<u8> {
    std::vector<u8> out;
    if (m_save_type_enabled[SaveTypeIndex(FsSaveDataType_System)]) {
        out.emplace_back(FsSaveDataType_System);
        return out;
    }

    for (size_t i = 0; i < SAVE_TYPES.size(); i++) {
        if (SAVE_TYPES[i] != FsSaveDataType_System && m_save_type_enabled[i]) {
            out.emplace_back(SAVE_TYPES[i]);
        }
    }

    if (out.empty()) {
        out.emplace_back(FsSaveDataType_Account);
    }
    return out;
}

} // namespace sphaira::ui::menu::save
