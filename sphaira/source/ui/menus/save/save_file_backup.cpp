// Switch 2, Saves screen: backup, restore and delete of the saves of a game that runs from a file. The save is a
// plain folder that a launcher keeps on the SD card (nup_saves.hpp). Its backup is the same archive, with the same
// name and place, as that of a console save: it goes to an installed game, also on a Switch 1, and back.

#include "save_file_backup.hpp"
#include "save_restore_zip.hpp"
#include "app.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "nacp_util.hpp"
#include "path_util.hpp"
#include "save_long_paths.hpp"
#include "threaded_file_transfer.hpp"
#include "trash.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/nup_games_internal.hpp"
#include "ui/menus/save/save_locations.hpp"
#include "ui/menus/save/save_paths.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <memory>

namespace sphaira::ui::menu::save {

struct SdSave {
    nup_saves::Place place;
    nup_saves::SaveRules rules;
};

namespace {

using nup_saves::Kind;
using nup_saves::Place;
using nup_games::PlaceLabel;

// the SD card, with the save's folder as the root of the backup
struct SdFolderFs final : fs::FsNative {
    explicit SdFolderFs(const std::string& folder) : FsNative{fsdevGetDeviceFileSystem("sdmc:"), false}, m_root{folder} {
        m_open_result = 0;
    }
    fs::FsPath Root() const override { return m_root; }

private:
    const fs::FsPath m_root;
};

// a launcher works on this folder, or stopped in the middle of it: hands off
auto IsBusy(fs::FsNativeSd& sd, const std::string& folder) -> bool {
    const auto parent = folder.substr(0, folder.find_last_of('/'));
    return std::ranges::any_of(nup_saves::BUSY_MARKERS, [&](const std::string name) {
        return sd.FileExists(fs::FsPath{folder + "/" + name}) || sd.FileExists(fs::FsPath{parent + "/" + name});
    });
}

// the tile as one save of the console would be: the id, the user and the name go into the backup
auto MakeEntry(const Entry& tile, const nup_saves::SaveRules& rules, const Place& place) -> Entry {
    Entry e{};
    e.application_id = nup_saves::SaveTitle(tile.application_id, rules);
    e.save_data_type = nup_saves::IsDevice(place, rules) ? FsSaveDataType_Device : FsSaveDataType_Account;
    e.save_data_space_id = FsSaveDataSpaceId_User;
    e.save_data_rank = FsSaveDataRank_Primary;
    if (place.kind == Kind::User) {
        e.uid = {{place.uid[0], place.uid[1]}};
    }
    e.lang = tile.lang;
    e.image = tile.image;
    e.status = title::NacpLoadStatus::Loaded;
    e.sd_save = std::make_shared<SdSave>(SdSave{place, rules});
    return e;
}

template <typename T, typename Label>
void PickOne(std::string title, std::vector<T> items, Label label, std::function<void(const T&)> picked) {
    if (items.size() < 2) {
        if (!items.empty()) {
            picked(items.front());
        }
        return;
    }
    PopupList::Items rows;
    for (const auto& i : items) {
        rows.push_back(label(i));
    }
    App::Push<PopupList>(std::move(title), rows, [items = std::move(items), picked = std::move(picked)](auto op) {
        if (op && *op >= 0 && *op < static_cast<s64>(items.size())) {
            picked(items[*op]);
        }
    });
}

struct FileSaves {
    Entry game; // the tile, with the game's name as the console gives it: a backup lands in the installed game's folder
    nup_saves::SaveRules rules;
    std::vector<Place> places; // those with files
};

auto ReadFileSaves(const Entry& tile) -> FileSaves {
    FileSaves out{tile};
    const auto nacp = nup_games::ReadNacp(*tile.file_game);
    out.rules = nup_saves::ReadRules(nacp);
    if (out.rules.known) {
        auto plain = std::make_unique<NacpStruct>();
        std::memcpy(plain.get(), nacp.data(), std::min(nacp.size(), sizeof(NacpStruct)));
        NacpLanguageEntry* lang{};
        if (nacp_util::EnsurePlainTitles(*plain) && R_SUCCEEDED(nacpGetLanguageEntry(plain.get(), &lang)) && lang && lang->name[0]) {
            out.game.lang = *lang;
        }
    }
    for (auto& f : nup_games::SaveFolders(tile.application_id)) {
        if (f.files) {
            out.places.push_back(std::move(f.place));
        }
    }
    return out;
}

// where a backup can go: the folder of a present save of its kind, or the one a launcher would make.
// A folder of one user only of `uid`, when the user is chosen already
auto FileSaveTargets(const FileSaves& saves, const Entry& backup, const AccountUid* uid) -> std::vector<Entry> {
    const bool device = backup.save_data_type == FsSaveDataType_Device;
    std::vector<Entry> targets;
    fs::FsNativeSd sd;
    const auto add = [&](const Place& p) {
        const auto key = nup_launch::FolderKey(p.path);
        const bool other_user = uid && p.kind == Kind::User && (p.uid[0] != uid->uid[0] || p.uid[1] != uid->uid[1]);
        if (p.old || other_user || nup_saves::IsDevice(p, saves.rules) != device || std::ranges::any_of(targets, [&](const Entry& t) {
                return nup_launch::FolderKey(t.sd_save->place.path) == key;
            })) {
            return;
        }
        auto e = MakeEntry(saves.game, saves.rules, p);
        // nothing to replace only when the folder is not there: a file count can miss files
        e.is_planned_create = e.skip_recovery = !sd.DirExists(fs::FsPath{p.path});
        if (!device && p.kind == Kind::Flat) {
            const auto accounts = App::GetAccountList();
            const auto i = std::max<s64>(AccountIndexOf(backup.uid, accounts), 0);
            if (uid) {
                e.uid = *uid;
            } else if (i < static_cast<s64>(accounts.size())) {
                e.uid = accounts[i].uid;
            }
        }
        targets.push_back(std::move(e));
    };
    for (const auto& p : saves.places) {
        add(p);
    }
    for (const auto& p : nup_games::DefaultSaves(*saves.game.file_game, device)) {
        add(p);
    }
    return targets;
}

} // namespace

auto SdSaveLabel(const Entry& e) -> std::string {
    return PlaceLabel(e.sd_save->place);
}

auto SdSaveKey(const Entry& e) -> std::string {
    return nup_launch::FolderKey(e.sd_save->place.path);
}

void Menu::PromptFileSaveAction(const Entry& tile) {
    const PopupList::Items items{"Create backup"_i18n, "Restore"_i18n, "Delete"_i18n, "Details"_i18n};
    auto popup = std::make_unique<PopupList>("Save Action"_i18n, items, [this, tile](auto op) {
        if (!op) {
            return;
        }
        if (*op == 3) {
            OpenFileGame(tile);
            return;
        }
        if (BlockedByRunningBackup()) {
            return;
        }

        auto [game, rules, places] = ReadFileSaves(tile);
        if (*op == 1) {
            RestoreFileSave(game, rules, std::move(places));
            return;
        }
        if (places.empty()) {
            App::Push<OptionBox>("No save data found for this title"_i18n, "OK"_i18n);
            return;
        }
        PickOne<Place>("Which save?"_i18n, std::move(places), PlaceLabel, [this, game, rules, del = *op == 2](const Place& place) {
            auto e = MakeEntry(game, rules, place);
            if (del) {
                DeleteFileSave(e);
                return;
            }
            if (e.save_data_type == FsSaveDataType_Device || place.kind == Kind::User) {
                BackupSaves({e});
                return;
            }
            // one folder for whoever plays; a console save, and so its backup, has an owner
            PickOne<AccountProfileBase>("Whose save is it?"_i18n, App::GetAccountList(), [](const auto& a) { return std::string{a.nickname}; }, [this, e](const auto& a) mutable {
                e.uid = a.uid;
                BackupSaves({e});
            });
        });
    });
    popup->SetMenuStyle(true);
    popup->SetIcons({ActionIcon::Save, ActionIcon::Undo, ActionIcon::Delete, ActionIcon::GoTo});
    App::Push(std::move(popup));
}

void Menu::DeleteFileSave(const Entry& e) {
    const auto folder = e.sd_save->place.path;
    const auto prompt = "Are you sure you want to delete save data for "_i18n + e.GetName() + "?\n\n" + SdSaveLabel(e) + "\n" + folder
        + "\n\n" + "The folder goes to the Trash for 30 days."_i18n;
    App::Push<OptionBox>(prompt, "Back"_i18n, "Delete"_i18n, 0, [this, e, folder](auto choice) {
        if (!choice || *choice != 1) {
            return;
        }
        fs::FsNativeSd sd;
        if (IsBusy(sd, folder)) {
            App::PushErrorBox(FsError_TargetLocked, "Delete failed!"_i18n);
            return;
        }
        const auto now = std::time(nullptr);
        const auto item = trash::NewItem(trash::SD, "save", e.GetName(), now);
        if (item.empty() || !trash::Move(trash::SD, item, folder)) {
            App::PushErrorBox(Result_FsInvalidType, "Delete failed!"_i18n);
            return;
        }
        trash::Journal(trash::SD, "delete save", e.GetName(), item, now);
        App::Notify("Delete successful!"_i18n);
        ScanHomebrew();
    }, e.image);
}

// First the backup, then the folder it goes to.
void Menu::RestoreFileSave(const Entry& game, const nup_saves::SaveRules& rules, std::vector<nup_saves::Place> places) {
    PickGameBackup(nup_saves::SaveTitle(game.application_id, rules), [](u8 type) {
        return type == FsSaveDataType_Account || type == FsSaveDataType_Device;
    }, [this, saves = FileSaves{game, rules, std::move(places)}](const Entry& backup) {
        auto targets = FileSaveTargets(saves, backup, nullptr);
        if (targets.empty()) {
            App::Push<OptionBox>("No launcher on this console keeps such a save for this game."_i18n, "OK"_i18n);
            return;
        }
        PickOne<Entry>("Where to restore?"_i18n, std::move(targets), SdSaveLabel, [this, backup](const Entry& target) {
            RestoreSaves({backup}, {target}, MakeSdCardDumpLocation(), DEFAULT_BACKUP_ROOT);
        });
    });
}

auto Menu::FileGameTargets(const Entry& backup, const AccountUid* uid, std::string* game) -> std::vector<Entry> {
    const auto type = backup.save_data_type;
    if ((type != FsSaveDataType_Account && type != FsSaveDataType_Device)
        || backup.save_data_rank != FsSaveDataRank_Primary || backup.save_data_index != 0) {
        return {};
    }
    if (m_installed_app_ids.empty()) {
        BuildInstalledAppIds();
    }
    // an installed game takes a console save, also when a file of it is there
    if (m_installed_app_ids.contains(backup.application_id)) {
        return {};
    }
    const auto file_game = FindFileGame(backup.application_id);
    if (!file_game || m_installed_app_ids.contains(file_game->info.title_id)) { // an installed edition
        return {};
    }
    Entry tile = backup;
    tile.application_id = file_game->info.title_id;
    tile.file_game = file_game;
    std::snprintf(tile.lang.name, sizeof(tile.lang.name), "%s", file_game->name.c_str());
    const auto saves = ReadFileSaves(tile);
    if (game) {
        *game = saves.game.lang.name;
    }
    return FileSaveTargets(saves, backup, uid);
}

bool Menu::RestoreToFileGame(const Entry& backup, const AccountUid* uid, std::function<void(std::optional<Entry>)> cb) {
    std::string name;
    auto targets = FileGameTargets(backup, uid, &name);
    if (targets.empty()) {
        return false; // no launcher here keeps such a save: as for any game that is not installed
    }
    PickOne<Entry>("Where to restore?"_i18n + " " + name, std::move(targets), SdSaveLabel, std::move(cb));
    return true;
}

Result Menu::BackupSdSave(ProgressBox* pbox, const dump::DumpLocation& location, const Entry& e, bool compressed, bool is_auto, const fs::FsPath& backup_root, fs::FsPath* out_path) const {
    const auto& [place, rules] = *e.sd_save;
    fs::FsNativeSd sd;
    R_UNLESS(!IsBusy(sd, place.path), FsError_TargetLocked);
    SdFolderFs folder{place.path};
    filebrowser::FsDirCollections collections;
    R_TRY(filebrowser::FsView::get_collections(&folder, folder.Root(), "", collections, true));
    std::erase_if(collections.front().files, [](const auto& f) { return nup_saves::IsLauncherFile(f.name); });

    // what the console keeps beside a save: with it the backup can also make a new save on a console
    FsSaveDataExtraData extra{};
    std::vector<u64> sizes;
    for (const auto& c : collections) {
        for (const auto& f : c.files) {
            R_TRY(pbox->ShouldExitResult());
            sizes.push_back(f.file_size);
            FsTimeStampRaw ts{};
            if (R_SUCCEEDED(folder.GetFileTimeStampRaw(fs::AppendPath(c.path, f.name), &ts)) && ts.is_valid) {
                extra.timestamp = std::max<u64>(extra.timestamp, ts.modified);
            }
        }
    }
    const bool device = e.save_data_type == FsSaveDataType_Device;
    if (rules.known && (device || accountUidIsValid(&e.uid))) { // else the archive goes without it
        extra.attr.application_id = e.application_id;
        extra.attr.uid = e.uid;
        extra.attr.save_data_type = e.save_data_type;
        extra.attr.save_data_rank = e.save_data_rank;
        extra.owner_id = rules.owner;
        extra.data_size = nup_saves::DataSize(device ? rules.device_size : rules.user_size, sizes);
        extra.journal_size = device ? rules.device_journal : rules.user_journal;
    }
    return WriteBackup(pbox, location, &folder, e, extra, collections, compressed, is_auto, backup_root, out_path, false);
}

Result RestoreSdSave(ProgressBox* pbox, const Entry& e, const fs::FsPath& archive, bool* out_mutation_started, bool allow_empty) {
    const std::string target = e.sd_save->place.path;
    fs::FsNativeSd sd;
    R_TRY(sd.GetFsOpenResult());
    R_UNLESS(!IsBusy(sd, target), FsError_TargetLocked);

    // all is unpacked and checked here first. The folder is where the messages of a restore send the user.
    const auto now = std::time(nullptr);
    char stage[96];
    std::strftime(stage, sizeof(stage), "/dumps/recovery/%Y%m%d_%H%M%S_folder", std::localtime(&now));
    const std::string fresh = std::string{stage} + "/new", old = std::string{stage} + "/old";
    R_UNLESS(!sd.DirExists(stage), FsError_PathAlreadyExists);
    bool keep_stage{};
    ON_SCOPE_EXIT(
        if (!keep_stage) {
            sd.DeleteDirectoryRecursively(stage);
        }
    );
    R_TRY(sd.CreateDirectoryRecursively(fs::FsPath{fresh}));

    {
        SaveReaderContext reader;
        zlib_filefunc64_def file_func;
        reader.InitFileFunc(&file_func);
        auto zfile = unzOpen2_64(archive, &file_func);
        R_UNLESS(zfile, Result_UnzOpen2_64);
        ON_SCOPE_EXIT(unzClose(zfile));

        // a zip with everything in one folder: its filter gives the path from the root of the save
        bool too_long{};
        const auto filter = [save_filter = MakeSaveZipFilter(DetectSaveZipWrapper(zfile)), &fresh, &too_long](const fs::FsPath& name, fs::FsPath& path) {
            if (!save_filter(name, path)) {
                return false;
            }
            too_long = too_long || !path::JoinFits(fresh, name.s, sizeof(fs::FsPath) - 1);
            if (!std::string_view{path.s}.starts_with(fresh + "/")) {
                path = fs::AppendPath(fs::FsPath{fresh}, path);
            }
            return true;
        };

        pbox->NewTransfer("Validating save..."_i18n);
        thread::UnzipPayloadSummary summary{};
        thread::UnzipPayloadInventory inventory{};
        R_TRY(thread::TransferUnzipPreflight(pbox, zfile, fs::FsPath{fresh}, filter, true, &summary, &inventory, allow_empty));
        R_UNLESS(!too_long, FsError_TooLongPath);
        DecodedSaveMetadata meta{};
        Result meta_rc{};
        if (ReadArchiveSaveMetadata(zfile, pbox, meta, &meta_rc) == ArchiveMetaStatus::Invalid) {
            log_write("[SAVE] archive metadata invalid: 0x%X\n", meta_rc);
            return R_FAILED(meta_rc) ? meta_rc : Result_UnzOpen2_64;
        }

        if (!inventory.files.empty() || !inventory.directories.empty()) {
            pbox->NewTransfer("Restoring save..."_i18n);
            R_TRY(thread::TransferUnzipAll(pbox, zfile, &sd, fs::FsPath{fresh}, filter, thread::Mode::SingleThreadedIfSmaller, true));
        }
        pbox->NewTransfer("Verifying restored save..."_i18n);
        R_TRY(thread::VerifyArchiveAgainstNative(pbox, zfile, &sd, fs::FsPath{fresh}, inventory, filter, true, allow_empty));
        R_UNLESS(!reader.HasError(), Result_UnzOpen2_64);
    }
    // a save with folders deeper than the system can walk: only a console save can hold them
    R_UNLESS(!sd.DirExists(fs::FsPath{fresh + save_long::DIR}), FsError_TooLongPath);

    R_TRY(pbox->ShouldExitResult());
    pbox->SetCancelDeferred(true);
    ON_SCOPE_EXIT(pbox->SetCancelDeferred(false));
    const bool replaces = sd.DirExists(fs::FsPath{target});
    if (replaces) {
        R_TRY(sd.RenameDirectory(fs::FsPath{target}, fs::FsPath{old}));
    } else {
        R_TRY(sd.CreateDirectoryRecursivelyWithPath(fs::FsPath{target}));
    }
    if (const auto rc = sd.RenameDirectory(fs::FsPath{fresh}, fs::FsPath{target}); R_FAILED(rc)) {
        if (replaces && R_FAILED(sd.RenameDirectory(fs::FsPath{old}, fs::FsPath{target}))) {
            log_write("[SAVE] the old save stays in %s\n", old.c_str());
            keep_stage = true;
            if (out_mutation_started) {
                *out_mutation_started = true;
            }
        }
        return rc;
    }
    log_write("[SAVE] restored %s from %s\n", target.c_str(), archive.s);
    return sd.Commit();
}

} // namespace sphaira::ui::menu::save
