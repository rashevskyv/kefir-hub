#include "ui/menus/save_menu.hpp"
#include "app.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "ui/progress_box.hpp"
#include "ui/error_box.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "ui/menus/save/save_locations.hpp"
#include "ui/menus/save/save_menu_detail.hpp"
#include "ui/menus/save/save_orphans.hpp"
#include "trash.hpp"
#include <ctime>
#include <vector>
#include <cstring>

namespace sphaira::ui::menu::save {
namespace {

auto DeleteLiveSaveEntry(const Entry& e) -> Result {
    if (e.save_data_id == 0) {
        return MAKERESULT(Module_Libnx, LibnxError_BadInput);
    }
    const auto space_id = static_cast<FsSaveDataSpaceId>(e.save_data_space_id);
    const Result rc = fsDeleteSaveDataFileSystemBySaveDataSpaceId(space_id, e.save_data_id);
    log_write("[SAVE] fsDeleteSaveDataFileSystemBySaveDataSpaceId(0x%x, 0x%016lX): 0x%x\n", space_id, e.save_data_id, rc);
    // the record is there, its file on the user partition is not (USER was formatted).
    if (R_VALUE(rc) == FsError_TargetNotFound && space_id == FsSaveDataSpaceId_User) {
        return DeleteRecordWithoutData(e.save_data_id);
    }
    return rc;
}

// Delete without a backup only when the save has no data to copy: the same error code can also
// come from a later backup step, and then the save must stay.
auto CanDeleteWithoutBackup(const Entry& e, Result backup_rc) -> bool {
    return R_VALUE(backup_rc) == FsError_TargetNotFound
        && static_cast<FsSaveDataSpaceId>(e.save_data_space_id) == FsSaveDataSpaceId_User
        && IsSaveDataFileMissing(e.save_data_id);
}

// no copy, no delete: name the save that stays, so a report says which one (issue 74).
void LogKeptSave(const Entry& e, Result rc) {
    if (rc == Result_TransferCancelled) {
        return; // the user pressed Stop: nothing went wrong
    }
    log_write_error("[SAVE] delete: copy failed 0x%X, save kept: app %016lX type %u space %u id %016lX",
        rc, e.application_id, e.save_data_type, e.save_data_space_id, e.save_data_id);
}

} // namespace

auto Menu::DeleteSavesOn(ProgressBox* pbox, std::vector<Entry> entries, const std::string& trash_item) -> Result {
    R_UNLESS(!trash_item.empty(), Result_FsInvalidType);
    const fs::FsPath copy_root{trash::InItem(trash_item, DEFAULT_BACKUP_ROOT)};
    for (size_t i = 0; i < entries.size(); i++) {
        R_TRY(pbox->ShouldExitResult());
        auto& e = entries[i];
        detail::LoadControlEntry(e);
        pbox->SetTitle(e.GetName());
        pbox->UpdateTransfer(i + 1, entries.size());
        // a copy into the trash first: no copy, no delete.
        pbox->SetActionName("Backing up before deleting..."_i18n);
        const Result backup_rc = BackupSaveInternal(pbox, MakeSdCardDumpLocation(), e, true, true, copy_root);
        if (R_FAILED(backup_rc)) {
            if (CanDeleteWithoutBackup(e, backup_rc)) {
                log_write("[SAVE] save data missing on USER before delete (0x%016lX), skipping backup\n", e.save_data_id);
            } else {
                LogKeptSave(e, backup_rc);
                return backup_rc;
            }
        }
        pbox->SetActionName("Deleting save data..."_i18n);
        R_TRY(DeleteLiveSaveEntry(e));
    }
    R_SUCCEED();
}

void Menu::DeleteSaves(std::vector<Entry> entries) {
    entries = ExpandGameGroups(entries);
    if (entries.empty() || BlockedByRunningBackup()) {
        return;
    }

    auto deleted_count = std::make_shared<size_t>(0);

    App::Push<ProgressBox>(0, "Deleting saves..."_i18n, "", [this, entries, deleted_count](auto pbox) mutable -> Result {
        fs::FsNativeSd sd_fs;
        const fs::FsPath backup_root{DEFAULT_BACKUP_ROOT};

        for (size_t i = 0; i < entries.size(); i++) {
            R_TRY(pbox->ShouldExitResult());
            auto& e = entries[i];
            detail::LoadControlEntry(e);
            pbox->SetTitle(e.GetName());
            if (e.image) {
                pbox->SetImage(e.image);
            } else if (auto data = title::Get(e.application_id); data && !data->icon.empty()) {
                pbox->SetImageDataConst(data->icon);
            } else {
                pbox->SetImage(0);
            }
            pbox->UpdateTransfer(i + 1, entries.size());

            if (e.is_backup) {
                pbox->SetActionName("Deleting backup files..."_i18n);
                const auto backups = CollectBackups(&sd_fs, e, backup_root);
                const auto item = backups.empty() ? std::string{} : trash::NewItem(trash::SD, "backup", e.GetName(), std::time(nullptr));
                R_UNLESS(backups.empty() || !item.empty(), Result_FsInvalidType);
                for (const auto& b : backups) {
                    R_TRY(pbox->ShouldExitResult());
                    // into the trash, not gone: Kefir Settings → Trash puts it back.
                    R_UNLESS(trash::Move(trash::SD, item, b.path.s), Result_FsInvalidType);
                    (*deleted_count)++;
                }
                if (!item.empty()) {
                    trash::Journal(trash::SD, "delete save backup", e.GetName(), item, std::time(nullptr));
                }

                // Also clean up empty game directories in DBI and dumps
                if (!IsSystemLikeSave(e.save_data_type)) {
                    const auto dbi_game_dir = fs::AppendPath(sd_fs.Root(), fs::AppendPath(fs::FsPath{GetDbiSavesPath()}, BuildDbiGameFolderName(e)));
                    sd_fs.DeleteDirectory(dbi_game_dir);
                }
                const auto sphaira_dir = fs::AppendPath(sd_fs.Root(), BuildSaveBasePath(e, false, backup_root));
                sd_fs.DeleteDirectory(sphaira_dir);
                const auto sphaira_id_dir = fs::AppendPath(sd_fs.Root(), BuildSaveBasePath(e, true, backup_root));
                sd_fs.DeleteDirectory(sphaira_id_dir);

                // Custom search paths clean up
                for (const auto& custom_path_str : GetBackupSearchPaths()) {
                    const fs::FsPath custom_root{custom_path_str};
                    const auto custom_sphaira_dir = fs::AppendPath(sd_fs.Root(), BuildSaveBasePath(e, false, custom_root));
                    sd_fs.DeleteDirectory(custom_sphaira_dir);
                    const auto custom_sphaira_id_dir = fs::AppendPath(sd_fs.Root(), BuildSaveBasePath(e, true, custom_root));
                    sd_fs.DeleteDirectory(custom_sphaira_id_dir);
                }
            } else {
                // a deleted save cannot come back, so keep an automatic backup first (DBI "foolproof delete").
                pbox->SetActionName("Backing up before deleting..."_i18n);
                const Result backup_rc = BackupSaveInternal(pbox, MakeSdCardDumpLocation(), e, true, true, backup_root);
                if (R_FAILED(backup_rc)) {
                    if (CanDeleteWithoutBackup(e, backup_rc)) {
                        log_write("[SAVE] save data missing on USER before delete (0x%016lX), skipping backup\n", e.save_data_id);
                    } else {
                        LogKeptSave(e, backup_rc);
                        return backup_rc;
                    }
                }
                pbox->SetActionName("Deleting save data..."_i18n);
                R_TRY(DeleteLiveSaveEntry(e));
                (*deleted_count)++;
            }
        }
        R_SUCCEED();
    }, [this](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Delete failed!"_i18n);
        } else {
            App::Notify("Delete successful!"_i18n);
        }

        ClearSelection();
        ScanHomebrew();
    });
}

} // namespace sphaira::ui::menu::save
