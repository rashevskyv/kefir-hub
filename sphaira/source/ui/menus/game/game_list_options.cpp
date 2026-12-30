// Games list: the + menu. The chosen games come first, in the order of Game details → Game actions; then the list itself.
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game/game_edit.hpp"
#include "ui/menus/console_games_transfer.hpp"
#include "ui/menus/console_updates_transfer.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "yati/nx/ncm.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::game {

void Menu::DisplayOptions() {
    // the title names what the actions work on
    const auto targets = GetSelectedEntries();
    const auto heading = targets.empty() ? "Game Options"_i18n : targets.size() == 1 ? std::string{targets.front().GetName()}
        : std::to_string(targets.size()) + " " + "selected"_i18n;
    auto options = std::make_unique<Sidebar>(heading, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    if (!targets.empty()) {
        [[maybe_unused]] u32 common_flags = title::ContentFlag_All;
        bool all_have_content = true;
        for (const auto& target : targets) {
            const auto entry = std::ranges::find_if(m_entries, [&target](const auto& candidate){
                return candidate.app_id == target.app_id;
            });
            if (entry == m_entries.end()) {
                all_have_content = false;
                common_flags = 0;
                continue;
            }
            LoadGameSummary(*entry);
            if (R_FAILED(entry->summary_result) || !entry->content_flags) {
                all_have_content = false;
            }
            common_flags &= entry->content_flags;
        }

        if (targets.size() == 1) {
            options->Add<SidebarEntryCallback>("Launch"_i18n, [entry = targets.front()](){ LaunchEntry(entry); },
                "Launch this game."_i18n)->SetIcon(ActionIcon::Launch);
        }

#ifndef __SWITCH2__ // Switch 2 has these on the Saves tabs of its Games page
        std::vector<u64> save_ids;
        for (const auto& e : targets) save_ids.push_back(e.app_id);
        auto saves_entry = options->Add<SidebarEntryCallback>("Saves"_i18n, [this, save_ids](){
            if (!m_saves) m_saves = std::make_shared<save::Menu>(MenuFlag_None);
            save::OpenWhenAutoBackupEnds([this, saves = m_saves, save_ids](){
                if (saves->ShowGameSaves(save_ids)) {
                    return;
                }
                if (save_ids.size() == 1) { // a shortcut without saves: its card says there are none
                    App::PopToMenu(); // the + menu closes under the card
                    ShowSaves(save_ids.front());
                } else {
                    App::Push<OptionBox>("No matching saves found."_i18n, "OK"_i18n);
                }
            });
        }, "Back up, restore, sync or delete the saves of the selected games."_i18n);
        saves_entry->SetIcon(ActionIcon::Save);
        saves_entry->SetHasSubmenu(true);
#endif

        if (all_have_content) {
#ifdef __SWITCH2__
            // the dump covers what is selected; the format is asked next.
            options->Add<SidebarEntryCallback>("Dump"_i18n, [this](){ DumpGames(title::ContentFlag_All); },
                true, "Dump the selected games: base, update and DLC."_i18n)->SetIcon(ActionIcon::Dump);
#else
            AddDumpEntries(options.get(), common_flags, [this](u32 flags){ DumpGames(flags); });
#endif
        }

        // same rule as the single-game menu: a direction is only offered
        // when at least one selected title actually has something there
        // to move.
        const auto add_move = [this, &targets, &options](NcmStorageId target_storage, const std::string& label, const std::string& hint){
            const auto movable = std::ranges::any_of(targets, [target_storage](const auto& e){
                title::MetaEntries meta;
                title::GetMetaEntries(e.app_id, meta);
                return std::ranges::any_of(meta, [target_storage](const auto& s){
                    return s.storageID != target_storage &&
                        (s.storageID == NcmStorageId_SdCard || s.storageID == NcmStorageId_BuiltInUser);
                });
            });

            if (!movable) {
                return;
            }

            options->Add<SidebarEntryCallback>(label, [this, targets, target_storage](){
                App::Push<ProgressBox>(0, MovingToLabel(target_storage), "", [targets, target_storage](auto pbox) -> Result {
                    for (const auto& target : targets) {
                        R_TRY(pbox->ShouldExitResult());
                        pbox->SetTitle(target.GetName());
                        R_TRY(title::MoveApplication(target.app_id, target_storage, pbox));
                    }
                    return 0;
                }, [this, target_storage](Result rc){
                    m_dirty = true;
                    if (R_SUCCEEDED(rc)) {
                        App::Notify(MovedToLabel(target_storage));
                    } else if (rc != Result_TransferCancelled) {
                        App::PushErrorBox(rc, "Move failed!"_i18n);
                    }
                }, 1, PRIO_PREEMPTIVE, 1024*128, false);
            }, true, hint)->SetIcon(ActionIcon::Move);
        };

        add_move(NcmStorageId_SdCard, "Move to SD"_i18n, "Move all selected games to SD card."_i18n);
        add_move(NcmStorageId_BuiltInUser, "Move to NAND"_i18n, "Move all selected games to NAND system memory."_i18n);

#ifndef __SWITCH2__ // sending reads tickets through ES, which Switch 2 does not give
        options->Add<SidebarEntryCallback>("Send to another console"_i18n, [targets](){
            std::vector<u64> ids;
            for (const auto& e : targets) ids.push_back(e.app_id);
            games_transfer::Send(std::move(ids));
        }, true, "Send the selected games to another Switch 1 over USB cable or Wi-Fi."_i18n)->SetIcon(ActionIcon::Move);

        if (targets.size() == 1) { // editing the control data needs sigpatches
            AddEditGameEntries(options.get(), &m_entries, targets.front().app_id);
        }
#endif
        if (targets.size() == 1 && (common_flags & title::ContentFlag_Patch)) {
            options->Add<SidebarEntryCallback>("Send game update"_i18n, [entry = targets.front()](){
                updates_transfer::Send(entry.app_id, entry.GetName());
            }, true, "Give an installed game update to another console on the same network, also from a Switch 1 to a Switch 2. The other console must have the game."_i18n)->SetIcon(ActionIcon::Move);
        }

        options->Add<SidebarEntryCallback>("Create save"_i18n, [this](){
            PopupList::Items items{};
            const auto accounts = App::GetAccountList();
            for (auto& p : accounts) {
                items.emplace_back(p.nickname);
            }

            App::Push<PopupList>(
                "Select user to create save for"_i18n, items, [this, accounts](auto op_index){
                    if (op_index) {
                        CreateSaves(accounts[*op_index].uid);
                    }
                }
            );
        }, "Manually create save data entries for all selected games."_i18n)->SetIcon(ActionIcon::Save);

        if (targets.size() == 1) {
            AddGameToolEntries(options.get(), &m_entries, targets.front().app_id,
                [this](Entry e, u32 flags){ CreateRepack(e, flags); }, [this](){ m_dirty = true; });
        } else {
            options->Add<SidebarEntryCallback>("Create mods folders"_i18n, [this](){
                CreateContentsFolders();
#ifdef __SWITCH2__
            }, "Create kaiHEN LayeredFS folders for all selected games."_i18n)->SetIcon(ActionIcon::Folder);
#else
            }, "Create Atmosphere LayeredFS folders for all selected games."_i18n)->SetIcon(ActionIcon::Folder);
#endif
            AddResetRequiredVersion(options.get(), targets);
        }

        // removes the content but keeps the record, icon and saves.
        auto archive = options->Add<SidebarEntryCallback>("Archive"_i18n, [this](){
            const auto targets = GetSelectedEntries();
            const auto buf = targets.size() == 1
                ? "Are you sure you want to archive "_i18n + targets.front().GetName() + "?"
                : "Are you sure you want to archive the selected games?"_i18n;
            App::Push<OptionBox>(buf, "Back"_i18n, "Archive"_i18n, 0, [this](auto op_index){
                if (op_index && *op_index) {
                    ArchiveGames();
                }
            }, targets.front().image);
        }, true, "Frees up the space used by the game, its updates and DLC. The game stays in the list with its save data, reinstall it to play again."_i18n);
        archive->SetIcon(ActionIcon::Delete);

        // with a selection, the titles with nothing installed are skipped.
        if (targets.size() == 1 && targets.front().IsArchived()) {
            archive->Depends([]{ return false; }, "This game is already archived."_i18n);
        }

        // completely deletes the application record and all data.
        options->Add<SidebarEntryCallback>("Delete"_i18n, [this](){
            const auto targets = GetSelectedEntries();
            const auto buf = targets.size() == 1
                ? "Are you sure you want to delete "_i18n + targets.front().GetName() + "?"
                : "Are you sure you want to delete the selected games?"_i18n;
            const bool has_mods = std::ranges::any_of(targets, [](auto e){ ProbeModsFolder(e); return e.layeredfs; });
            const auto on_pick = [this](auto op_index){
                if (op_index && *op_index) {
                    DeleteGames(*op_index == 2);
                }
            };
            if (has_mods) {
                App::Push<OptionBox>(buf, "Back"_i18n, "Delete"_i18n, "Delete with mods"_i18n, 0, on_pick, targets.front().image);
            } else {
                App::Push<OptionBox>(buf, "Back"_i18n, "Delete"_i18n, 0, on_pick, targets.front().image);
            }
        }, true, "Delete the game, its updates and DLC. The save data stays."_i18n)->SetIcon(ActionIcon::Delete);
    }

    // shown for an empty list too: a search without a match is cleared here.
    options->Add<SidebarEntryHeader>("LIBRARY"_i18n);

    if (!m_entries.empty()) {
        options->Add<SidebarEntryCallback>("Launch random game"_i18n, [this](){
            const auto random_index = randomGet64() % std::size(m_entries);
            auto& e = m_entries[random_index];
            LoadControlEntry(e, true);

            App::Push<OptionBox>(
                "Launch "_i18n + e.GetName(),
                "Back"_i18n, "Launch"_i18n, 1, [this, &e](auto op_index){
                    if (op_index && *op_index) {
                        LaunchEntry(e);
                    }
                }, e.image
            );
        }, "Pick and launch a random game from your library."_i18n)->SetIcon(ActionIcon::Random);
    }

    options->Add<SidebarEntryCallback>("Search"_i18n, [this](){
        SetSearch();
    }, m_search_query.empty()
        ? "Show only games whose name contains what you type."_i18n
        : "Searching for: "_i18n + m_search_query)->SetIcon(ActionIcon::Search);

    if (!m_search_query.empty()) {
        options->Add<SidebarEntryCallback>("Clear search"_i18n, [this](){
            m_search_query.clear();
            m_dirty = true;
        }, "Show every game again."_i18n)->SetIcon(ActionIcon::Undo);
    }

    auto view_entry = options->Add<SidebarEntryCallback>("View"_i18n, [this](){
        DisplayViewOptions();
    }, "Change display order for games."_i18n);
    view_entry->SetIcon(ActionIcon::Layout);
    view_entry->SetHasSubmenu(true);

    auto advanced_entry = options->Add<SidebarEntryCallback>("Advanced"_i18n, [this](){
        DisplayAdvancedOptions();
    }, "Access developer and maintenance tools."_i18n);
    advanced_entry->SetIcon(ActionIcon::Toggle);
    advanced_entry->SetHasSubmenu(true);
}

void Menu::DisplayViewOptions() {
    auto options = std::make_unique<Sidebar>("View Options"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    // item order matches LayoutType: List, Grid(Icon), GridDetail(Grid).
    SidebarEntryArray::Items layout_items;
    layout_items.push_back("List"_i18n);
    layout_items.push_back("Icon"_i18n);
    layout_items.push_back("Grid"_i18n);

    options->Add<SidebarEntryArray>("Layout"_i18n, layout_items, [this](s64& index_out){
        m_layout.Set(index_out);
        OnLayoutChange();
    }, m_layout.Get(), "Choose how games are displayed on screen."_i18n)->SetIcon(ActionIcon::Layout);

    SidebarEntryArray::Items sort_items;
    sort_items.push_back("Updated"_i18n);
    sort_items.push_back("Alphabetical"_i18n);
    sort_items.push_back("Publisher"_i18n);
    sort_items.push_back("Storage"_i18n);
    sort_items.push_back("Last played"_i18n);
    sort_items.push_back("Play time"_i18n);
    sort_items.push_back("Size"_i18n);

    SidebarEntryArray::Items order_items;
    order_items.push_back("Descending"_i18n);
    order_items.push_back("Ascending"_i18n);

    options->Add<SidebarEntryArray>("Sort"_i18n, sort_items, [this](s64& index_out){
        m_sort.Set(index_out);
        SortAndFindLastFile(false);
    }, m_sort.Get(), "Select which field to sort games by."_i18n)->SetIcon(ActionIcon::Sort);

    options->Add<SidebarEntryArray>("Order"_i18n, order_items, [this](s64& index_out){
        m_order.Set(index_out);
        SortAndFindLastFile(false);
    }, m_order.Get(), "Sort games from newest to oldest or A to Z."_i18n)->SetIcon(ActionIcon::Sort);

    options->Add<SidebarEntryCallback>("Update play time"_i18n, [this](){
        LoadPlaytime();
    }, "Read total play time for every game from the console's play log, then sort by it."_i18n)->SetIcon(ActionIcon::Refresh);

    options->Add<SidebarEntryBool>("Show unavailable games"_i18n, m_show_unavailable.Get(), [this](bool& v_out){
        m_show_unavailable.Set(v_out);
        m_dirty = true;
    }, "Show application records that have no installed content or readable metadata."_i18n)->SetIcon(ActionIcon::Toggle);

    options->Add<SidebarEntryBool>("Hide forwarders"_i18n, m_hide_forwarders.Get(), [this](bool& v_out){
        m_hide_forwarders.Set(v_out);
        m_dirty = true;
    }, "Hide game forwarder shortcuts from the list."_i18n)->SetIcon(ActionIcon::Toggle);
}

void Menu::DisplayAdvancedOptions() {
    auto options = std::make_unique<Sidebar>("Advanced Options"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

#ifndef __SWITCH2__
    options->Add<SidebarEntryCallback>("Dump options"_i18n, [this](){
        App::DisplayDumpOptions(false);
    }, "Configure dump output settings such as folder structure and ticket handling."_i18n)->SetIcon(ActionIcon::Dump);
#endif

    options->Add<SidebarEntryCallback>("Refresh"_i18n, [this](){
        m_dirty = true;
        App::PopToMenu();
    }, "Rescan the game library and reload the list."_i18n)->SetIcon(ActionIcon::Refresh);

    options->Add<SidebarEntryBool>("Title cache"_i18n, m_title_cache.Get(), [this](bool& v_out){
        m_title_cache.Set(v_out);
    }, "Cache game names and icons to speed up loading."_i18n)->SetIcon(ActionIcon::Save);

    options->Add<SidebarEntryCallback>("Delete title cache"_i18n, [this](){
        App::Push<OptionBox>(
            "Are you sure you want to delete the title cache?"_i18n,
            "Back"_i18n, "Delete"_i18n, 0, [this](auto op_index){
                if (op_index && *op_index) {
                    m_dirty = true;
                    title::Clear();
                    App::PopToMenu();
                }
            }
        );
    }, "Clear cached game metadata to force a fresh reload."_i18n)->SetIcon(ActionIcon::Delete);
}

} // namespace sphaira::ui::menu::game
