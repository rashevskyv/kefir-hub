// Console Transfer, installed games: the saves. The sender packs each chosen save into a backup zip before it
// offers anything; the receiver puts the zips into its backup folder, and save::Menu::RestoreReceived does the rest.
#include "console_games_transfer_internal.hpp"

#include "ui/menus/game/game_save_manager.hpp"
#include "ui/menus/save/save_orphans.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/option_box.hpp"

#include "app.hpp"
#include "app_paths.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <algorithm>
#include <memory>
#include <utility>

namespace sphaira::ui::menu::games_transfer {
namespace {

// the zips of one send; they are of no use when it ends.
auto PackDir() -> fs::FsPath {
    return fs::FsPath{paths::DATA_ROOT + "/console_send_saves"};
}

Result PackOne(ProgressBox* pbox, const save::Menu& menu, const SaveItem& item, u64 app_id, std::vector<PackedSave>& packed) {
    save::Entry e{};
    static_cast<FsSaveDataInfo&>(e) = item.info;
    fs::FsPath path{};
    R_TRY(menu.BackupSaveTo(pbox, e, PackDir(), &path));
    if (path.empty()) {
        R_SUCCEED(); // nothing in it
    }

    fs::FsNativeSd sd;
    fs::File file;
    s64 size{};
    R_TRY(sd.OpenFile(path, FsOpenMode_Read, &file));
    R_TRY(file.GetSize(&size));
    const std::string full{path.s};
    packed.push_back({app_id, item.nick, full, full.substr(PackDir().toString().size() + 1), size});
    R_SUCCEED();
}

auto JoinLines(std::string text, const std::vector<std::string>& lines) -> std::string {
    for (const auto& line : lines) {
        text += (text.empty() ? "" : "\n") + line;
    }
    return text;
}

Result ReceiveSave(ProgressBox* pbox, const Fetch& fetch, const PackedSave& save, const fs::FsPath& target, bool& was_here) {
    fs::FsNativeSd sd;
    if (sd.FileExists(target)) {
        fs::File file;
        s64 have{};
        R_TRY(sd.OpenFile(target, FsOpenMode_Read, &file));
        R_TRY(file.GetSize(&have));
        R_UNLESS(have == save.size, FsError_PathAlreadyExists); // a backup of this card is never replaced
        was_here = true;
        R_SUCCEED();
    }

    const fs::FsPath part{target.toString() + ".part"};
    R_TRY(sd.CreateDirectoryRecursivelyWithPath(part));
    sd.DeleteFile(part);
    ON_SCOPE_EXIT(sd.DeleteFile(part)); // gone already when the rename worked
    R_TRY(fetch(pbox, sd, {save.path, save.size}, part));
    return sd.RenameFile(part, target);
}

} // namespace

auto ListSaves(u64 app_id) -> std::vector<SaveItem> {
    std::vector<game::GameSaveRow> rows;
    u64 allocated{};
    game::LoadGameSaves(app_id, rows, allocated);

    std::vector<FsSaveDataInfo> infos;
    for (const auto& row : rows) {
        if (!row.missing && row.info.save_data_space_id == FsSaveDataSpaceId_User) {
            infos.push_back(row.info);
        }
    }
    const auto gone = save::FindRecordsWithoutData(infos);

    std::vector<SaveItem> out;
    for (const auto& row : rows) {
        const auto type = row.info.save_data_type;
        if (row.missing || (type != FsSaveDataType_Account && type != FsSaveDataType_Device && type != FsSaveDataType_Bcat)) {
            continue;
        }
        if (std::ranges::any_of(gone, [&row](const auto& g) {
                return row.info.save_data_space_id == FsSaveDataSpaceId_User && g.save_data_id == row.info.save_data_id; })) {
            continue;
        }
        out.push_back({save::SaveEntryKey(row.info), row.account, row.info});
    }
    return out;
}

void DeletePackedSaves() {
    fs::FsNativeSd().DeleteDirectoryRecursively(PackDir());
}

void PackSaves(std::vector<Pick> picks, std::function<void(std::vector<PackedSave> packed)> then) {
    if (std::ranges::none_of(picks, [](const Pick& p) { return p.whole || !p.saves.empty(); })) {
        then({});
        return;
    }
    if (save::BlockedByRunningBackup()) {
        return;
    }
    save::OpenWhenAutoBackupEnds([picks = std::move(picks), then = std::move(then)] {
        auto menu = std::make_shared<save::Menu>(MenuFlag_None);
        auto packed = std::make_shared<std::vector<PackedSave>>();
        auto failed = std::make_shared<std::vector<std::string>>();
        App::Push<ProgressBox>(0, "Preparing saves"_i18n, "", [picks, menu, packed, failed](ProgressBox* pbox) -> Result {
            DeletePackedSaves(); // of a send that was cut
            for (const auto& pick : picks) {
                if (!pick.whole && pick.saves.empty()) {
                    continue;
                }
                for (const auto& item : ListSaves(pick.app_id)) {
                    if (!pick.HasSave(item.key)) {
                        continue;
                    }
                    const auto before = packed->size();
                    const auto rc = PackOne(pbox, *menu, item, pick.app_id, *packed);
                    R_TRY(pbox->ShouldExitResult());
                    if (R_FAILED(rc)) {
                        log_write("[GAMES] save %s of %016lX not packed: 0x%X\n", item.key.c_str(), pick.app_id, rc);
                        failed->push_back(item.nick + ": " + (rc == FsError_TargetLocked
                            ? "the save is in use: close the game"_i18n : "could not read the save"_i18n));
                    } else if (!pick.whole && packed->size() == before) {
                        failed->push_back(item.nick + ": " + "the save is empty"_i18n);
                    }
                }
            }
            R_SUCCEED();
        }, [picks, packed, failed, then](Result rc) {
            if (R_FAILED(rc)) {
                DeletePackedSaves();
                App::PushErrorBox(rc, "Backup failed!"_i18n);
                return;
            }
            if (failed->empty()) {
                then(std::move(*packed));
                return;
            }
            const auto message = JoinLines("These saves are not sent:"_i18n, *failed);
            if (packed->empty() && std::ranges::none_of(picks, [](const Pick& p) { return p.whole || !p.parts.empty() || !p.mods.empty(); })) {
                App::Push<OptionBox>(message, "OK"_i18n); // nothing else was chosen
                return;
            }
            App::Push<OptionBox>(message, "Cancel"_i18n, "Continue"_i18n, 1, [packed, then](auto op_index) {
                if (op_index && *op_index) {
                    then(std::move(*packed));
                } else {
                    DeletePackedSaves();
                }
            });
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    });
}

Result ReceiveSaves(ProgressBox* pbox, const Fetch& fetch, const RemoteGame& game, std::vector<save::ReceivedSave>& out, std::vector<std::string>& report) {
    for (const auto& save : game.saves) {
        R_TRY(pbox->ShouldExitResult());
        pbox->SetTitle(game.name + ": " + save.name);
        pbox->NewTransfer("Save data"_i18n);

        const fs::FsPath target{std::string{save::DEFAULT_BACKUP_ROOT} + "/" + save.rel};
        if (std::ranges::any_of(out, [&target](const auto& s) { return s.path == target; })) {
            continue; // it came before the cable was lost
        }
        bool was_here{};
        const auto rc = ReceiveSave(pbox, fetch, save, target, was_here);
        R_TRY(pbox->ShouldExitResult());
        if (IsCableLost(rc)) {
            return rc;
        }
        if (R_FAILED(rc)) {
            log_write("[GAMES] save %s of %s failed: 0x%X\n", save.rel.c_str(), game.id.c_str(), rc);
            report.push_back(game.name + ", " + save.name + ": " + "the save did not arrive"_i18n);
            continue;
        }
        out.push_back({target, game.name, save.name, was_here});
    }
    R_SUCCEED();
}

void FinishReceive(std::string done, std::vector<save::ReceivedSave> saves, const std::vector<std::string>& report, std::function<void()> then) {
    if (!saves.empty()) {
        save::Menu::RestoreReceived(std::move(saves), JoinLines(std::move(done), report), std::move(then));
        return;
    }
    if (!done.empty()) {
        App::Notify(done);
    }
    if (!report.empty()) {
        App::Push<OptionBox>(JoinLines({}, report), "OK"_i18n);
    }
    if (then) {
        then();
    }
}

} // namespace sphaira::ui::menu::games_transfer
