#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/menus/save_menu.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "dumper.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "mod_store.hpp"
#include "ui/progress_box.hpp"
#include "ui/error_box.hpp"
#include "repack/repack.hpp"
#include "sw2_dump.hpp"
#include "ui/option_box.hpp"

#include <algorithm>
#include <memory>
#include <utility>

namespace sphaira::ui::menu::game {

void Menu::CreateContentsFolders() {
    const auto targets = GetSelectedEntries();
    size_t created{};
    for (const auto& target : targets) {
        const auto path = title::GetContentsPath(target.app_id);
        auto rc = fs::FsNativeSd().CreateDirectory(path);
        if (rc == FsError_PathAlreadyExists) {
            rc = 0;
        }
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Mods folder create failed!"_i18n);
            return;
        }

        const auto entry = std::ranges::find_if(m_entries, [&target](const auto& candidate){
            return candidate.app_id == target.app_id;
        });
        if (entry != m_entries.end()) {
            entry->mods_folder = true;
        }
        created++;
    }

    ClearSelection();
    App::Notify(std::to_string(created) + " " + "mods folder(s) ready"_i18n);
}

// removes the content of each selected game but keeps its record, icon and saves, same as the system's "Archive Software".
void Menu::ArchiveGames() {
    App::Push<ProgressBox>(0, "Archiving"_i18n, "", [this](auto pbox) -> Result {
        auto targets = GetSelectedEntries();

        for (s64 i = 0; i < std::size(targets); i++) {
            auto& e = targets[i];

            // the selection may not have been drawn yet. nothing installed covers archived titles and game card only ones.
            LoadContentState(e);
            if (!e.installed) {
                continue;
            }

            LoadControlEntry(e);
            pbox->SetTitle(e.GetName());
            pbox->UpdateTransfer(i + 1, std::size(targets));
            R_UNLESS(!title::IsHostGame(e.app_id), Result_UpdateGameRunning);
            if (const auto rc = nsDeleteApplicationEntity(e.app_id); R_FAILED(rc)) {
                LogTitleState("archive", e.app_id, rc);
                return rc;
            }
        }

        R_SUCCEED();
    }, [this](Result rc){
        App::PushErrorBox(rc, "Archive failed!"_i18n);

        ClearSelection();
        m_dirty = true;

        if (R_SUCCEEDED(rc)) {
            App::Notify("Archive successful!"_i18n);
        }
    });
}

void Menu::DeleteGames(bool with_mods) {
    App::Push<ProgressBox>(0, "Deleting"_i18n, "", [this, with_mods](auto pbox) -> Result {
        auto targets = GetSelectedEntries();

        for (s64 i = 0; i < std::size(targets); i++) {
            auto& e = targets[i];

            LoadControlEntry(e);
            pbox->SetTitle(e.GetName());
            pbox->UpdateTransfer(i + 1, std::size(targets));
            R_TRY(DeleteApplicationKeepSave(e.app_id));
            if (with_mods) {
                ProbeModsFolder(e);
                if (e.layeredfs && !mods::IsLocked(e.app_id)) { // a loader's files stay
                    R_TRY(DeleteGameMods(e.app_id));
                }
            }
        }

        R_SUCCEED();
    }, [this](Result rc){
        App::PushErrorBox(rc, "Delete failed!"_i18n);

        ClearSelection();
        m_dirty = true;

        if (R_SUCCEEDED(rc)) {
            App::Notify("Delete successful!"_i18n);
        }
    });
}

void Menu::DumpGames(u32 flags) {
    DumpEntries(GetSelectedEntries(), flags, {}, true);
}

void Menu::DumpEntries(std::vector<Entry> targets, u32 flags, std::vector<u64> ids, bool clear_selection) {
#ifdef __SWITCH2__
    // no NSP there (no keys, no tickets): the system decrypts, the files are copied out.
    std::vector<sw2dump::Job> jobs;
    for (auto& e : targets) {
        LoadControlEntry(e);
        jobs.push_back({e.app_id, e.GetName(), ids});
    }
    const auto image = targets.size() == 1 ? targets.front().image : 0;
    App::Push<OptionBox>("Dump format"_i18n + "\n" + "Extracted: ExeFS and RomFS files. NUP: one archive."_i18n,
        "Back"_i18n, "Extracted"_i18n, "NUP"_i18n, 1, [this, jobs, clear_selection](auto op_index){
            if (!op_index || !*op_index) {
                return;
            }
            sw2dump::Dump(jobs, *op_index == 2 ? sw2dump::Format::Nup : sw2dump::Format::Extracted);
            if (clear_selection) {
                ClearSelection();
            }
        }, image);
    return;
#endif
    std::vector<NspEntry> nsp_entries;
    for (auto& e : targets) {
        if (const auto rc = BuildNspEntries(e, flags, nsp_entries); R_FAILED(rc)) {
            App::PushErrorBox(rc, "Failed to prepare NSP dump"_i18n);
            return;
        }
    }
    // the details Content tab passes the ticked rows; keep only those.
    if (!ids.empty()) {
        std::erase_if(nsp_entries, [&ids](const NspEntry& e){
            return std::ranges::find(ids, e.status.application_id) == ids.end();
        });
    }

    if (nsp_entries.empty()) {
        App::Notify("No matching installed content to dump"_i18n);
        return;
    }

    std::vector<fs::FsPath> paths;
    for (auto& e : nsp_entries) {
        paths.emplace_back(fs::AppendPath("/dumps/NSP", e.path));
    }

    auto source = std::make_shared<NspSource>(nsp_entries);
    const auto on_done = [this, clear_selection](Result rc){
        if (clear_selection) {
            ClearSelection();
        }
    };
#ifdef __SWITCH2__
    // only the SD card is tested there: no location picker (USB, network targets).
    dump::DumpLocation location{};
    location.entry = {dump::DumpLocationType_SdCard, 0};
    dump::Dump(source, location, paths, on_done);
#else
    dump::Dump(source, paths, on_done);
#endif
}

namespace {

// the merged NSP goes to /games on the SD card.
void DumpRepack(const Entry& entry, title::NspEntry&& nsp_entry) {
    nsp_entry.icon = entry.image;

    std::vector<title::NspEntry> entries;
    entries.emplace_back(std::move(nsp_entry));

    std::vector<fs::FsPath> paths;
    paths.emplace_back(fs::AppendPath("/games", entries[0].path));

    auto source = std::make_shared<NspSource>(entries);

    dump::DumpLocation location{};
    location.entry = {dump::DumpLocationType_SdCard, 0};

    dump::Dump(source, location, paths, [](Result){});
}

} // namespace

void Menu::CreateRepack(Entry entry, u32 flags) {
    LoadControlEntry(entry);

    if (flags & repack::FLAG_WITH_MOD) {
        repack::PrepareModRepack(entry.app_id, entry.GetName(), flags, [entry](title::NspEntry&& nsp) {
            DumpRepack(entry, std::move(nsp));
        });
        return;
    }

    title::NspEntry nsp_entry;
    if (const auto rc = title::BuildMergedNspEntry(entry.app_id, entry.GetName(), flags, nsp_entry); R_FAILED(rc)) {
        App::PushErrorBox(rc, "Failed to prepare repack NSP"_i18n);
        return;
    }
    DumpRepack(entry, std::move(nsp_entry));
}

void Menu::CreateSaves(AccountUid uid) {
    const auto made = std::make_shared<bool>(false); // false at the end: no chosen title uses user saves
    App::Push<ProgressBox>(0, "Creating"_i18n, "", [this, uid, made](auto pbox) -> Result {
        auto targets = GetSelectedEntries();

        for (s64 i = 0; i < std::size(targets); i++) {
            auto& e = targets[i];

            LoadControlEntry(e);
            pbox->SetTitle(e.GetName());
            pbox->UpdateTransfer(i + 1, std::size(targets));
            bool none{};
            const auto rc = CreateSave(e.app_id, uid, none);
            *made |= !none;

            // don't error if the save already exists.
            if (R_FAILED(rc) && rc != FsError_PathAlreadyExists) {
                R_THROW(rc);
            }
        }

        R_SUCCEED();
    }, [this, made](Result rc){
        App::PushErrorBox(rc, "Save create failed!"_i18n);

        ClearSelection();
        save::SignalChange();

        if (R_SUCCEEDED(rc)) {
            App::Notify(*made ? "Save create successful!"_i18n : save::GetBackendStatusMessage(save::SaveBackendStatus::NoUserSaves));
        }
    });
}

} // namespace sphaira::ui::menu::game