#include "ui/menus/game/game_details_internal.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/menus/console_games_transfer.hpp"
#include "ui/menus/console_updates_transfer.hpp"
#include "forced_language.hpp"
#ifdef __SWITCH2__
#include "sw2_dump.hpp"
#endif
#include "romfs_pack.hpp"
#include "repack/repack.hpp"
#include "control_patch.hpp"
#include "ui/menus/game/game_edit.hpp"
#include "ui/list.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/nvg_util.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "yati/nx/es.hpp"
#include "yati/nx/ncm.hpp"
#include "utils/utils.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <vector>

namespace sphaira::ui::menu::game {

using grid::FormatBytes;
using title::ContentInfoEntry;
using title::BuildContentEntry;

void DbiDetailsMenu::ActivateHeaderItem() {
        switch (m_header_index) {
            case HeaderItem_Languages: {
                if (m_language_list.empty()) {
                    App::Notify("No language data"_i18n);
                    break;
                }
#ifdef __SWITCH2__
                App::Notify("Not available"_i18n); // a language cannot be forced under kaiHEN
#else
                ShowForceLanguage();
#endif
            }   break;
            case HeaderItem_Mods: OpenModsFolder(); break;
            case HeaderItem_Components: SetTab(Tab::Content); break;
            case HeaderItem_Tickets: ShowTickets(); break;
            case HeaderItem_Saves: {
                if (m_tab == Tab::Saves) {
                    PromptCreateSaveSlot(CurrentEntry().app_id, CurrentEntry().GetName(), m_saves, [this](){ LoadGame(); });
                } else {
                    SetTab(Tab::Saves);
                }
            } break;
        }
    }


auto DbiDetailsMenu::ForcedLanguageText() const -> std::string {
    const auto idx = forced_language::IndexOf(m_forced_language);
    if (idx < 0) {
        return {};
    }
    return "Forced: "_i18n + i18n::get(forced_language::LANGS[idx].name);
}

void DbiDetailsMenu::ShowForceLanguage() {
    ShowGameLanguage(CurrentEntry().app_id, m_language_idx, [this](){
        m_forced_language = forced_language::Get(CurrentEntry().app_id);
    });
}

void DbiDetailsMenu::LoadGame() {
        auto& entry = CurrentEntry();
        LoadControlEntry(entry, true);
        LoadGameSummary(entry);
        // walks the folder, so only for the open card, never for the whole list.
        m_mods_size = entry.layeredfs ? ModsFolderSize(entry.app_id) : 0;

        m_components.clear();
        m_marked.clear();
        m_row_marks.clear();
        m_tickets.clear();
        m_saves.clear();
        m_save_allocated_size = 0;
        m_row_index = 0;
        m_list->SetYoff(0);
        m_display_version[0] = '\0';
        m_languages.clear();
        m_language_list.clear();
        m_language_idx.clear();
        m_forced_language = forced_language::Get(entry.app_id);
        m_language_scroll.Reset();
        m_title_scroll.Reset();
        for (auto& scroll : m_stat_label_scrolls) {
            scroll.Reset();
        }
        m_save_size = 0;
        m_save_journal_size = 0;
#ifdef __SWITCH2__
        m_memory = sw2dump::MemoryText(entry.app_id);
#endif

        auto control = std::make_unique<NsApplicationControlData>();
        u64 actual_size{};
        bool have_nacp = R_SUCCEEDED(nsGetApplicationControlData(NsApplicationControlSource_Storage, entry.app_id, control.get(), sizeof(*control), &actual_size));
#ifdef __SWITCH2__
        // ns gives control data for few games there; read the installed Control NCA instead.
        if (!have_nacp) {
            have_nacp = R_SUCCEEDED(title::LoadNacp(entry.app_id, control->nacp));
        }
#endif
        if (have_nacp) {
            std::snprintf(m_display_version, sizeof(m_display_version), "%s", control->nacp.display_version);
            m_save_size = control->nacp.user_account_save_data_size;
            m_save_journal_size = control->nacp.user_account_save_data_journal_size;

            constexpr std::array<const char*, 16> language_names{
                "US English", "UK English", "Japanese", "French", "German", "Latin Spanish", "Spanish", "Italian",
                "Dutch", "Canadian French", "Portuguese", "Russian", "Korean", "Traditional Chinese", "Simplified Chinese", "Brazilian Portuguese"
            };
            for (size_t i = 0; i < language_names.size(); i++) {
                if (control->nacp.supported_language_flag & (1U << i)) {
                    if (!m_languages.empty()) m_languages += ", ";
                    m_languages += language_names[i];
                    m_language_list.emplace_back(language_names[i]);
                    m_language_idx.emplace_back(static_cast<int>(i));
                }
            }
        }

        std::vector<FsRightsId> personalized_ids;
        s32 personalized_count{};
        if (R_SUCCEEDED(es::CountPersonalizedTicket(&personalized_count)) && personalized_count > 0) {
            personalized_ids.resize(personalized_count);
            s32 written{};
            if (R_FAILED(es::ListPersonalizedTicket(&written, personalized_ids.data(), personalized_ids.size()))) {
                personalized_ids.clear();
            } else {
                personalized_ids.resize(written);
            }
        }

        title::MetaEntries entries;
        m_load_result = GetMetaEntries(entry, entries);
        if (R_SUCCEEDED(m_load_result)) {
            for (const auto& status : entries) {
                ContentInfoEntry info;
                if (const auto rc = BuildContentEntry(status, info); R_FAILED(rc)) {
                    m_load_result = rc;
                    continue;
                }

                GameComponentRow component{};
                component.status = status;
                component.content_count = info.content_infos.size();
                component.rights_count = info.ncm_rights_id.size();
                component.display_version = title::ReadDisplayVersion(info); // of this very key, not of the newest one
                for (const auto& content : info.content_infos) {
                    u64 size{};
                    ncmContentInfoSizeToU64(&content, &size);
                    component.size += size;
                }
                m_components.emplace_back(component);

                for (const auto& rights : info.ncm_rights_id) {
                    const auto duplicate = std::ranges::find_if(m_tickets, [&rights](const auto& ticket){
                        return !std::memcmp(&ticket.id, &rights.rights_id, sizeof(ticket.id));
                    });
                    if (duplicate != m_tickets.end()) continue;

                    GameTicketRow ticket{};
                    ticket.id = rights.rights_id;
                    ticket.key_generation = rights.key_generation;
                    ticket.meta_type = status.meta_type;
                    es::GetCommonTicketSize(&ticket.ticket_size, &ticket.id);
                    ticket.personalized = std::ranges::any_of(personalized_ids, [&ticket](const auto& id){
                        return !std::memcmp(&id, &ticket.id, sizeof(id));
                    });
                    m_tickets.emplace_back(ticket);
                }
            }
        }

        LoadSaves(entry.app_id);
        LoadMods();
        SetTitleSubHeading(entry.GetName(), true);
        SetSubHeading(std::to_string(m_game_index + 1) + " / " + std::to_string(m_entries->size()));
        SetStorageHighlight(entry.nand_size, entry.sd_size);
    }

void DbiDetailsMenu::OpenComponentInBrowser(const GameComponentRow& component) {
        filebrowser::FsEntry entry{};
        entry.name = ncm::GetMetaTypeStr(component.status.meta_type);
        entry.root = "/";
        entry.type = filebrowser::FsType::Content;
        entry.flags = filebrowser::FsEntryFlag_ReadOnly;
        entry.content_app_id = component.status.application_id;
        entry.content_meta_type = component.status.meta_type;
        entry.content_storage_id = component.status.storageID;
        App::Push<filebrowser::Menu>(MenuFlag_None, entry, "/");
    }

void DbiDetailsMenu::OpenModsFolder() {
    OpenGameModsFolder(CurrentEntry());
}

// moves only these components; each one is copied and registered on the target before its source is removed.
void DbiDetailsMenu::MoveComponentRows(std::vector<GameComponentRow> rows, NcmStorageId target) {
    std::vector<NsApplicationContentMetaStatus> statuses;
    for (const auto& r : rows) {
        statuses.push_back(r.status);
    }
    const auto title = rows.size() == 1 ? i18n::get(ncm::GetReadableMetaTypeStr(rows[0].status.meta_type)) : CurrentEntry().GetName();
    App::Push<ProgressBox>(0, MovingToLabel(target), title, [statuses, target](auto pbox) -> Result {
        return title::MoveComponents(statuses, target, pbox);
    }, [this, target](Result rc){
        if (R_SUCCEEDED(rc)) {
            App::Notify(MovedToLabel(target));
        } else if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "Move failed!"_i18n);
        }
        // reload on failure too: components moved before the failing one are on the target now.
        LoadGame();
    }, 1, PRIO_PREEMPTIVE, 1024*128, false);
}

// the whole game, in the order of the Games list menu (Menu::DisplayOptions).
// Switch 2: no keys, ES or sigpatches, so sending and editing stay hidden there.
void DbiDetailsMenu::ShowGameActions() {
        const auto& entry = CurrentEntry();
        auto options = std::make_unique<Sidebar>(entry.GetName(), Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        options->Add<SidebarEntryCallback>("Launch"_i18n, [this](){ LaunchEntry(CurrentEntry()); }, "Launch this game."_i18n)->SetIcon(ActionIcon::Launch);

        u32 flags{};
        for (const auto& row : m_components) {
            flags |= ContentFlagFromMetaType(row.status.meta_type);
        }
        if (flags) {
#ifdef __SWITCH2__
            options->Add<SidebarEntryCallback>("Dump"_i18n, [this](){ m_dump_callback(CurrentEntry(), {}); },
                true, "Dump the selected games: base, update and DLC."_i18n)->SetIcon(ActionIcon::Dump);
#else
            AddDumpEntries(options.get(), flags, [this](u32 wanted){
                std::vector<u64> ids; // empty: everything
                for (const auto& row : m_components) {
                    if (wanted != title::ContentFlag_All && (ContentFlagFromMetaType(row.status.meta_type) & wanted)) {
                        ids.push_back(row.status.application_id);
                    }
                }
                m_dump_callback(CurrentEntry(), std::move(ids));
            });
#endif
        }

        // only offer the direction that has something to move: a title entirely
        // on one storage has no "move here" to speak of, and one that is split
        // gets both entries plus a breakdown of what each one would do.
        const auto add_move = [this, app_id = entry.app_id, name = entry.GetName(), &options](NcmStorageId target, const std::string& label, const std::string& hint){
            title::MovePlan plan;
            if (R_FAILED(title::GetMovePlan(app_id, target, plan)) || plan.move.empty()) {
                return;
            }

            options->Add<SidebarEntryCallback>(label, [this, app_id, name, target, plan](){
                App::Push<OptionBox>(BuildMoveSummary(plan, target), "Back"_i18n, "Move"_i18n, 1, [this, app_id, name, target](auto op_index){
                    if (!op_index || !*op_index) {
                        return;
                    }

                    App::Push<ProgressBox>(0, MovingToLabel(target), name, [app_id, target](auto pbox) -> Result {
                        return title::MoveApplication(app_id, target, pbox);
                    }, [this, target](Result rc){
                        if (R_SUCCEEDED(rc)) {
                            App::Notify(MovedToLabel(target));
                            LoadGame();
                        } else if (rc != Result_TransferCancelled) {
                            App::PushErrorBox(rc, "Move failed!"_i18n);
                        }
                    }, 1, PRIO_PREEMPTIVE, 1024*128, false);
                });
            }, true, hint)->SetIcon(ActionIcon::Move);
        };

        add_move(NcmStorageId_SdCard, "Move to SD"_i18n, "Move game components from NAND to SD card."_i18n);
        add_move(NcmStorageId_BuiltInUser, "Move to NAND"_i18n, "Move game components from SD card to NAND system memory."_i18n);

#ifndef __SWITCH2__
        options->Add<SidebarEntryCallback>("Send to another console"_i18n, [app_id = entry.app_id](){
            games_transfer::Send({app_id});
        }, true, "Send this game to another Switch 1 over USB cable or Wi-Fi."_i18n)->SetIcon(ActionIcon::Move);
        AddEditGameEntries(options.get(), m_entries, entry.app_id);
#endif
        const bool has_update = std::ranges::any_of(m_components, [](const auto& row){
            return row.status.meta_type == NcmContentMetaType_Patch && row.status.storageID != NcmStorageId_None;
        });
        if (has_update) {
            options->Add<SidebarEntryCallback>("Send game update"_i18n, [app_id = entry.app_id, name = entry.GetName()](){
                updates_transfer::Send(app_id, name);
            }, true, "Give an installed game update to another console on the same network, also from a Switch 1 to a Switch 2. The other console must have the game."_i18n)->SetIcon(ActionIcon::Move);
        }

        options->Add<SidebarEntryCallback>("Create save"_i18n, [this](){
            ShowCreateSave(CurrentEntry().app_id, [this](){ LoadGame(); });
        }, "Create the save data of this game for a user."_i18n)->SetIcon(ActionIcon::Save);
        AddGameToolEntries(options.get(), m_entries, entry.app_id, m_repack_callback, [this](){
            ProbeModsFolder(CurrentEntry());
            LoadGame();
        });
        // after Archive or Delete the Games list rescans (its records changed), so this screen,
        // which points into the list, closes first.
        if (!CurrentEntry().IsArchived()) {
            options->Add<SidebarEntryCallback>("Archive"_i18n, [this](){
                ConfirmArchiveGame(CurrentEntry(), [this](){ SetPop(); });
            }, true, "Frees up the space used by the game, its updates and DLC. The game stays in the list with its save data, reinstall it to play again."_i18n)->SetIcon(ActionIcon::Delete);
        }
        // the rows are deleted in ShowComponentActions; a plain "Delete" here once took the whole game instead of a row.
        options->Add<SidebarEntryCallback>("Delete the whole game"_i18n, [this](){
            ConfirmDeleteGame(CurrentEntry(), [this](){ SetPop(); });
        }, true, "Delete the game, its updates and DLC. The save data stays."_i18n)->SetIcon(ActionIcon::Delete);
    }


} // namespace sphaira::ui::menu::game
