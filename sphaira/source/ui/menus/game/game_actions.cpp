// Game actions shared by the Games list (Game Options) and Game details (Game Actions).
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game/game_edit.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "repack/repack.hpp"
#include "romfs_pack.hpp"
#include "mod_store.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "yati/nx/ncm.hpp"
#include "firmware_change.hpp"
#include "log.hpp"

#include <minIni.h>
#include <algorithm>
#include <cstdio>
#include <memory>

namespace sphaira::ui::menu::game {
namespace {

#ifdef __SWITCH2__
void RestoreUpdateBackup(u64 app_id, u32 version, std::function<void()> on_changed) {
    if (title::IsHostGame(app_id)) {
        App::Push<OptionBox>("Close this game first: the Hub is running inside it."_i18n, "OK"_i18n);
        return;
    }
    title::MetaEntries base, update;
    const auto rc_base = title::GetMetaEntries(app_id, base, title::ContentFlag_Application);
    const auto rc_update = title::GetMetaEntries(app_id, update, title::ContentFlag_Patch);
    if (R_FAILED(rc_base) || R_FAILED(rc_update) || base.empty() || !update.empty()) {
        App::Push<OptionBox>("The game must be installed and have no update. Delete the installed update first."_i18n, "OK"_i18n);
        return;
    }
    App::Push<ProgressBox>(0, "Restoring"_i18n, "", [app_id, version](auto pbox) -> Result {
        return title::RestoreUpdate(app_id, version, pbox);
    }, [on_changed](Result rc){
        if (R_SUCCEEDED(rc)) {
            App::Notify("Done"_i18n);
        } else if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "Restore failed!"_i18n);
        }
        on_changed();
    });
}
#endif

void BrowseSd(const fs::FsPath& path) {
    constexpr filebrowser::FsEntry sd{"microSD card", "/", filebrowser::FsType::Sd};
    App::Push<filebrowser::Menu>(MenuFlag_None, sd, path);
}

auto Find(std::vector<Entry>* entries, u64 app_id) -> Entry* {
    const auto it = std::ranges::find_if(*entries, [app_id](const auto& e){ return e.app_id == app_id; });
    return it == entries->end() ? nullptr : &*it;
}

} // namespace

auto GameLanguages(u64 app_id) -> std::vector<int> {
    std::vector<int> out;
    auto control = std::make_unique<NsApplicationControlData>();
    u64 size{};
    if (R_SUCCEEDED(nsGetApplicationControlData(NsApplicationControlSource_Storage, app_id, control.get(), sizeof(*control), &size))) {
        for (int i = 0; i < 16; i++) {
            if (control->nacp.supported_language_flag & (1U << i)) {
                out.push_back(i);
            }
        }
    }
    return out;
}

void OpenGameModsFolder(Entry& entry) {
    const auto path = title::GetContentsPath(entry.app_id);
    if (entry.mods_folder) {
        if (mods::IsLocked(entry.app_id)) { // in Files nothing stops a delete, so say it first
            App::Push<OptionBox>(mods::LockedText(), "Back"_i18n, "Open mods folder"_i18n, 0, [path](auto op_index){
                if (op_index && *op_index) {
                    BrowseSd(path);
                }
            });
            return;
        }
        BrowseSd(path);
        return;
    }
    App::Push<OptionBox>("This game has no mods folder yet. Create it?"_i18n,
        "Back"_i18n, "Create"_i18n, 1, [&entry, path](auto op_index){
            if (!op_index || !*op_index) {
                return;
            }
            const auto rc = fs::FsNativeSd().CreateDirectory(path);
            App::PushErrorBox(rc, "Folder create failed!"_i18n);
            if (R_SUCCEEDED(rc)) {
                // an empty folder is not a mod: layeredfs stays off until something is copied in.
                entry.mods_folder = true;
                BrowseSd(path);
            }
        });
}

void ConfirmDeleteMods(u64 app_id, const std::string& name, std::function<void()> on_done) {
    App::Push<OptionBox>("Delete the mods of "_i18n + name + "?\n" + "Mods that are off are deleted too. Cheats are kept."_i18n,
        "Back"_i18n, "Delete"_i18n, 0, [app_id, name, on_done](auto op_index){
            if (!op_index || !*op_index) {
                return;
            }
            App::Push<ProgressBox>(0, "Deleting"_i18n, name, [app_id](auto) -> Result {
                return DeleteGameMods(app_id);
            }, [on_done](Result rc){
                App::PushErrorBox(rc, "Delete failed!"_i18n);
                on_done();
                if (R_SUCCEEDED(rc)) {
                    App::Notify("Mods deleted"_i18n);
                }
            });
        });
}

void ShowRepackOptions(const Entry& entry, std::function<void(Entry, u32)> on_create) {
    const auto flags = entry.content_flags;
    const bool has_base = flags & title::ContentFlag_Application;
    const bool has_patch = flags & title::ContentFlag_Patch;
    const bool has_dlc = flags & title::ContentFlag_AddOnContent;
    const bool has_mod = repack::HasRomfsMod(entry.app_id);

    if (!has_base && !has_patch && !has_dlc) {
        App::Notify("No repackable content available"_i18n);
        return;
    }

    struct State {
        bool base{true};
        bool patch{true};
        bool dlc{true};
        bool mod{true};
    };
    auto state = std::make_shared<State>();

    auto options = std::make_unique<Sidebar>("Create repack"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    if (has_base) {
        options->Add<SidebarEntryCheckbox>("Application/BASE"_i18n, [state](){ return state->base; }, [state](bool val){ state->base = val; }, "Include base application."_i18n);
    }
    if (has_patch) {
        options->Add<SidebarEntryCheckbox>("Patch/Update"_i18n, [state](){ return state->patch; }, [state](bool val){ state->patch = val; }, "Include highest installed update."_i18n);
    }
    if (has_dlc) {
        options->Add<SidebarEntryCheckbox>("AddOnContent/DLC"_i18n, [state](){ return state->dlc; }, [state](bool val){ state->dlc = val; }, "Include all installed DLC."_i18n);
    }
    if (has_mod) {
        options->Add<SidebarEntryCheckbox>("Bake in the mod"_i18n, [state](){ return state->mod; }, [state](bool val){ state->mod = val; }, "Put the LayeredFS mod of this game (romfs folder or romfs.bin) into the update, or into the base when the update is left out. The repack then installs only with sigpatches."_i18n);
    }

    options->Add<SidebarEntryCallback>("Create repack"_i18n, [entry, state, has_base, has_patch, has_dlc, has_mod, on_create](){
        u32 selected_flags = 0;
        if (has_base && state->base) {
            selected_flags |= title::ContentFlag_Application;
        }
        if (has_patch && state->patch) {
            selected_flags |= title::ContentFlag_Patch;
        }
        if (has_dlc && state->dlc) {
            selected_flags |= title::ContentFlag_AddOnContent;
        }

        if (selected_flags == 0) {
            App::Notify("No components selected"_i18n);
            return;
        }
        if (has_mod && state->mod) {
            if (!(selected_flags & (title::ContentFlag_Application | title::ContentFlag_Patch))) {
                App::Notify("The mod needs the base or the update in the repack"_i18n);
                return;
            }
            selected_flags |= repack::FLAG_WITH_MOD;
        }

        on_create(entry, selected_flags);
    }, "Start creating the merged NSP."_i18n);
}

void ShowMetaRecords(const Entry& entry) {
    title::MetaEntries meta_entries;
    if (const auto rc = GetMetaEntries(entry, meta_entries); R_FAILED(rc)) {
        App::PushErrorBox(rc, "Failed to list application meta entries"_i18n);
        return;
    }
    if (meta_entries.empty()) {
        App::Notify("No meta entries found...\n"_i18n);
        return;
    }
    PopupList::Items items;
    for (const auto& e : meta_entries) {
        char buf[256];
        std::snprintf(buf, sizeof(buf), "Type: %s Storage: %s [%016lX][v%u]", ncm::GetMetaTypeStr(e.meta_type), ncm::GetStorageIdStr(e.storageID), e.application_id, e.version);
        items.emplace_back(buf);
    }
    App::Push<PopupList>("Entries"_i18n, items, [](auto){});
}

void ShowCreateSave(u64 app_id, std::function<void()> on_done) {
    PopupList::Items items;
    const auto accounts = App::GetAccountList();
    for (const auto& p : accounts) {
        items.emplace_back(p.nickname);
    }
    App::Push<PopupList>("Select user to create save for"_i18n, items, [app_id, accounts, on_done](auto op_index){
        if (!op_index) {
            return;
        }
        const auto none = std::make_shared<bool>(false);
        App::Push<ProgressBox>(0, "Creating"_i18n, "", [app_id, uid = accounts[*op_index].uid, none](auto) -> Result {
            const auto rc = CreateSave(app_id, uid, *none);
            // an existing save is not an error.
            return rc == FsError_PathAlreadyExists ? 0 : rc;
        }, [on_done, none](Result rc){
            App::PushErrorBox(rc, "Save create failed!"_i18n);
            save::SignalChange();
            on_done();
            if (R_SUCCEEDED(rc)) {
                App::Notify(*none ? save::GetBackendStatusMessage(save::SaveBackendStatus::NoUserSaves) : "Save create successful!"_i18n);
            }
        });
    });
}

void ConfirmArchiveGame(const Entry& entry, std::function<void()> on_done) {
    App::Push<OptionBox>("Are you sure you want to archive "_i18n + entry.GetName() + "?",
        "Back"_i18n, "Archive"_i18n, 0, [app_id = entry.app_id, on_done](auto op_index){
            if (!op_index || !*op_index) {
                return;
            }
            App::Push<ProgressBox>(0, "Archiving"_i18n, "", [app_id](auto) -> Result {
                R_UNLESS(!title::IsHostGame(app_id), Result_UpdateGameRunning);
                const auto rc = nsDeleteApplicationEntity(app_id);
                if (R_FAILED(rc)) {
                    LogTitleState("archive", app_id, rc);
                }
                return rc;
            }, [on_done](Result rc){
                App::PushErrorBox(rc, "Archive failed!"_i18n);
                if (R_SUCCEEDED(rc)) {
                    App::Notify("Archive successful!"_i18n);
                    on_done();
                }
            });
        }, entry.image);
}

// what deleting the game removes, a line each: the base game and its update with their versions, then the number of DLC.
static auto InstalledParts(const Entry& entry) -> std::string {
    title::MetaEntries metas;
    GetMetaEntries(entry, metas); // empty for an archived game: the question then names the game only
    std::string out;
    size_t dlc{};
    for (const auto& m : metas) {
        if (m.storageID != NcmStorageId_SdCard && m.storageID != NcmStorageId_BuiltInUser) {
            continue; // game card content stays
        }
        if (m.meta_type == NcmContentMetaType_AddOnContent) {
            dlc++;
        } else if (m.meta_type == NcmContentMetaType_Application || m.meta_type == NcmContentMetaType_Patch) {
            const GameComponentRow row{.status = m, .display_version = title::ReadDisplayVersion(m)};
            // not GetReadableMetaTypeStr: its "Update" is translated as the verb
            out += (m.meta_type == NcmContentMetaType_Application ? "Application"_i18n : "Updates"_i18n) + ": " + row.VersionText() + "\n";
        }
    }
    return dlc ? out + "DLC"_i18n + ": " + std::to_string(dlc) + "\n" : out;
}

void ConfirmDeleteGame(Entry entry, std::function<void()> on_done) {
    ProbeModsFolder(entry);
    const bool has_mods = entry.layeredfs && !mods::IsLocked(entry.app_id);
    const auto buf = "Are you sure you want to delete "_i18n + entry.GetName() + "?\n\n" + InstalledParts(entry) + "The save data stays."_i18n;
    const auto on_pick = [app_id = entry.app_id, with_mods_ok = has_mods, on_done](auto op_index){
        if (!op_index || !*op_index) {
            return;
        }
        const bool with_mods = with_mods_ok && *op_index == 2;
        App::Push<ProgressBox>(0, "Deleting"_i18n, "", [app_id, with_mods](auto) -> Result {
            R_TRY(DeleteApplicationKeepSave(app_id));
            if (with_mods) {
                R_TRY(DeleteGameMods(app_id));
            }
            R_SUCCEED();
        }, [on_done](Result rc){
            App::PushErrorBox(rc, "Delete failed!"_i18n);
            if (R_SUCCEEDED(rc)) {
                App::Notify("Delete successful!"_i18n);
                on_done();
            }
        });
    };
    if (has_mods) {
        App::Push<OptionBox>(buf, "Back"_i18n, "Delete"_i18n, "Delete with mods"_i18n, 0, on_pick, entry.image);
    } else {
        App::Push<OptionBox>(buf, "Back"_i18n, "Delete"_i18n, 0, on_pick, entry.image);
    }
}

void ResetRequiredVersions(std::vector<Entry> targets) {
    // DLC that asked for a newer game than the installed one are lowered too: the user is told which
    const auto lowered = std::make_shared<std::vector<title::LoweredDlc>>();
    App::Push<ProgressBox>(0, "Reset required version"_i18n, "", [targets, lowered](auto pbox) mutable -> Result {
        Result first_error{};
        size_t done{};
        const bool has_title = R_SUCCEEDED(title::Init());
        ON_SCOPE_EXIT(if (has_title) { title::Exit(); });
        for (auto& e : targets) {
            R_TRY(pbox->ShouldExitResult());
            LoadControlEntry(e); // entries made after a firmware update carry the id only
            pbox->SetTitle(e.GetName());
            // an archived game or a DLC alone has no installed version: it does not stop the others
            if (const auto rc = title::ResetRequiredVersion(e.app_id, lowered.get()); R_SUCCEEDED(rc)) {
                done++;
            } else {
                LogTitleState("reset required version", e.app_id, rc);
                if (R_SUCCEEDED(first_error)) {
                    first_error = rc;
                }
            }
        }
        // with several games the ones that cannot be reset are skipped silently
        return done || targets.size() > 1 ? 0 : first_error;
    }, [lowered](Result rc){
        if (R_SUCCEEDED(rc)) {
            App::Notify("Done"_i18n);
        } else if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "Reset required version"_i18n);
        }
        if (!lowered->empty()) {
            std::string text = "A DLC was made for a newer version of the game than the installed one. Its demand was lowered to the installed version, so it may not work until you install the game update. The original values are saved in /config/kefir/dlc_required.txt."_i18n + "\n";
            for (const auto& d : *lowered) {
                char line[96];
                std::snprintf(line, sizeof(line), "\n%016lX: v%u -> v%u", d.id, d.required, d.installed);
                text += line;
            }
            App::Push<OptionBox>(text, "OK"_i18n);
        }
    });
}

void ResetRequiredVersionsAfterFirmwareUpdate() {
#if !DOCS_DEMO
    // sysMMC and emuMMC share /config/kefir and may run different system software
    const char* key = App::IsEmummc() ? "last_firmware_emummc" : "last_firmware";
    const long before = ini_getl("config", key, 0, App::CONFIG_PATH);
    const long now = hosversionGet();
    if (before == now) {
        return;
    }
    // remembered before the work, so a crash or a Stop does not run it again at every start
    ini_putl("config", key, now, App::CONFIG_PATH);
    if (!FirmwareRaised(before, now) || R_FAILED(nsInitialize())) {
        return;
    }
    ON_SCOPE_EXIT(nsExit());

    std::vector<Entry> targets;
    title::ForEachApplicationRecord([&](std::span<const NsApplicationRecord> records) {
        for (const auto& record : records) {
            targets.emplace_back().app_id = record.application_id;
        }
    });
    log_write("[launch version] system software 0x%lX -> 0x%lX: reset for %zu games\n", before, now, targets.size());
    if (!targets.empty()) {
        App::Notify("The system software was updated. Resetting the required version of the games."_i18n);
        ResetRequiredVersions(std::move(targets));
    }
#endif
}

void RestoreDlcRequiredVersion(u64 app_id, u64 dlc_id) {
    std::optional<u32> restored;
    if (const auto rc = title::RestoreDlcRequiredVersion(app_id, dlc_id, restored); R_FAILED(rc)) {
        App::PushErrorBox(rc, "Restore required version"_i18n);
    } else if (!restored) {
        App::Notify("The Hub did not lower this DLC. Nothing to restore."_i18n);
    } else {
        char text[96];
        std::snprintf(text, sizeof(text), "The DLC asks for game version v%u again."_i18n.c_str(), *restored);
        App::Notify(text);
    }
}

void AddDumpEntries(Sidebar* options, u32 flags, std::function<void(u32)> dump) {
    auto dump_entry = options->Add<SidebarEntryCallback>("Dump"_i18n, [flags, dump](){
        auto sub = std::make_unique<Sidebar>("Select content to dump"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(sub)));

        const auto add = [&](u32 flag, const std::string& label, const std::string& hint){
            if (flag == title::ContentFlag_All || (flags & flag)) {
                sub->Add<SidebarEntryCallback>(label, [dump, flag](){ dump(flag); }, true, hint)->SetIcon(ActionIcon::Dump);
            }
        };
        add(title::ContentFlag_All, "Dump All"_i18n, "Dump all content: base game, updates, and DLC."_i18n);
        add(title::ContentFlag_Application, "Dump Application"_i18n, "Dump the base application NSP only."_i18n);
        add(title::ContentFlag_Patch, "Dump Patch"_i18n, "Dump the game update/patch NSP only."_i18n);
        add(title::ContentFlag_AddOnContent, "Dump AddOnContent"_i18n, "Dump downloadable content (DLC) NSP only."_i18n);
        add(title::ContentFlag_DataPatch, "Dump DataPatch"_i18n, "Dump data patch NSP only."_i18n);
    }, true, "Export content shared by all selected games as NSP files."_i18n);
    dump_entry->SetIcon(ActionIcon::Dump);
    dump_entry->SetHasSubmenu(true);
}

void AddResetRequiredVersion(Sidebar* options, std::vector<Entry> targets) {
    options->Add<SidebarEntryCallback>("Reset required version"_i18n, [targets = std::move(targets)](){
        ResetRequiredVersions(targets);
    }, "Stops the 'A new update is available' question when the game starts. The installed update counts as the newest."_i18n)->SetIcon(ActionIcon::Undo);
}

// the "Tools" submenu of one game: what is done once, not every day.
static void ShowGameTools(std::vector<Entry>* entries, u64 app_id,
    const std::function<void(Entry, u32)>& on_repack, const std::function<void()>& on_changed) {
    const Entry* const e = Find(entries, app_id);
    if (!e) {
        return;
    }
    auto options = std::make_unique<Sidebar>(e->GetName(), Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    AddResetRequiredVersion(options.get(), {*e});
#ifndef __SWITCH2__ // Switch 2: repack, compress, language, restrictions and romfs.bin need keys or Atmosphere.
    options->Add<SidebarEntryCallback>("Create repack"_i18n, [entries, app_id, on_repack](){
        if (auto* e = Find(entries, app_id)) {
            ShowRepackOptions(*e, on_repack);
        }
    }, true, "Export selected installed components as one merged NSP."_i18n)->SetIcon(ActionIcon::Compress);
    options->Add<SidebarEntryCallback>("Compress game"_i18n, [app_id, name = std::string{e->GetName()}, on_changed](){
        ShowCompressGame(app_id, name, on_changed);
    }, true, "Estimate the saving, then store the game data LZ4-compressed. The game plays the same and takes less space."_i18n)->SetIcon(ActionIcon::Compress);
    if (auto langs = GameLanguages(app_id); !langs.empty()) {
        options->Add<SidebarEntryCallback>("Force language"_i18n, [app_id, langs](){
            ShowGameLanguage(app_id, langs);
        }, "Start this game in the chosen language instead of the console language. Applies on the next launch."_i18n)->SetIcon(ActionIcon::Edit);
    }
    options->Add<SidebarEntryCallback>("Restrictions"_i18n, [app_id](){
        ShowGameRestrictions(app_id);
    }, "Linked Nintendo Account, screenshots and video capture. Changing them needs sigpatches."_i18n)->SetIcon(ActionIcon::Edit);
    if (e->layeredfs && romfs_pack::CanPack(title::GetContentsPath(app_id))) {
        options->Add<SidebarEntryCallback>("Pack into romfs.bin"_i18n, [app_id, on_changed](){
            romfs_pack::PackTitles({title::GetContentsPath(app_id)}, on_changed);
        }, true, "Pack the mod's romfs folder into one romfs.bin file. Atmosphere then reads one file instead of thousands."_i18n)->SetIcon(ActionIcon::Compress);
    }
#endif
    options->Add<SidebarEntryCallback>("List meta records"_i18n, [entries, app_id](){
        if (auto* e = Find(entries, app_id)) {
            ShowMetaRecords(*e);
        }
    }, "Show all installed content meta records for the selected game."_i18n)->SetIcon(ThemeEntryID_ICON_FILE);
#ifdef __SWITCH2__
    for (const auto version : title::ListUpdateBackups(app_id)) {
        options->Add<SidebarEntryCallback>("Restore update"_i18n + " v" + std::to_string(version), [app_id, version, on_changed](){
            RestoreUpdateBackup(app_id, version, on_changed);
        }, true, "Installs the update saved by \"Back up and delete update\". The backup stays on the card."_i18n)->SetIcon(ActionIcon::Undo);
    }
#endif
}

void AddGameToolEntries(Sidebar* options, std::vector<Entry>* entries, u64 app_id,
    std::function<void(Entry, u32)> on_repack, std::function<void()> on_changed) {
    Entry* const e = Find(entries, app_id);
    if (!e) {
        return;
    }
    ProbeModsFolder(*e);

    options->Add<SidebarEntryCallback>(e->mods_folder ? "Open mods folder"_i18n : "Create mods folder"_i18n, [entries, app_id](){
        if (auto* e = Find(entries, app_id)) {
            OpenGameModsFolder(*e);
        }
#ifdef __SWITCH2__
    }, "LayeredFS uses this kaiHEN folder to replace game files with mods. Creating an empty folder does not install a mod."_i18n)->SetIcon(ActionIcon::Folder);
#else
    }, "LayeredFS uses this Atmosphere folder to replace game files with mods. Creating an empty folder does not install a mod."_i18n)->SetIcon(ActionIcon::Folder);
#endif

    auto tools = options->Add<SidebarEntryCallback>("Tools"_i18n, [entries, app_id, on_repack, on_changed](){
        ShowGameTools(entries, app_id, on_repack, on_changed);
    }, true, "Access developer and maintenance tools."_i18n);
    tools->SetIcon(ActionIcon::Toggle);
    tools->SetHasSubmenu(true);

    if (e->layeredfs && !mods::IsLocked(app_id)) { // a loader's files stay
        options->Add<SidebarEntryCallback>("Delete mods"_i18n, [app_id, name = std::string{e->GetName()}, on_changed](){
            ConfirmDeleteMods(app_id, name, on_changed);
        }, true, "Remove this game's mods from the memory card. Cheats are kept."_i18n)->SetIcon(ActionIcon::Delete);
    }
}

} // namespace sphaira::ui::menu::game
