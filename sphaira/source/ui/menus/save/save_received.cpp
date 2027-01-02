// Console Transfer: saves of another console, which the transfer has put into the backup folder. One question per
// user of that console, one about the saves that are here already, then the restore and one summary.
// A save with no place here stays in the backups.

#include "save_menu_internal.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "haze_helper.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/save/save_locations.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#ifdef __SWITCH2__
#include "save_file_backup.hpp"
#endif

#include <algorithm>
#include <cstring>
#include <memory>
#include <numeric>

namespace sphaira::ui::menu::save {
namespace {

auto SameUid(const AccountUid& a, const AccountUid& b) -> bool {
    return a.uid[0] == b.uid[0] && a.uid[1] == b.uid[1];
}

} // namespace

struct Menu::ReceivedJob : std::enable_shared_from_this<ReceivedJob> {
    struct Item {
        ReceivedSave save{};
        Entry backup{};
        std::vector<Entry> targets{}; // more than one: launchers that can take it
    };
    struct Owner { // a user of the other console
        std::string name{};
        Entry backup{}; // one of the saves: tells who it is here
        std::optional<AccountUid> to{};
    };

    // the steps need a save menu that is not shown. It holds this job while it restores.
    std::shared_ptr<Menu> menu{std::make_shared<Menu>(MenuFlag_None)};
    const std::vector<AccountProfileBase> accounts{App::GetAccountList()};
    std::vector<Item> items{};
    std::vector<Owner> owners{};
    std::vector<std::string> left{}; // the saves that stay in the backups, and why
    std::string summary{};
    std::function<void()> then{};

    static auto Label(const ReceivedSave& save) -> std::string {
        return save.game + " (" + save.user + ")";
    }

    void Leave(const Item& item, const std::string& why) {
        log_write("[SAVE] received %s is not restored: %s\n", item.save.path.s, why.c_str());
        left.push_back(Label(item.save) + (why.empty() ? "" : ": " + why));
    }

    // `next` runs on the UI thread. After a stop all the saves stay in the backups.
    void Work(const std::string& title, std::function<void(ProgressBox*)> work, std::function<void()> next) {
        App::Push<ProgressBox>(0, title, "", [self = shared_from_this(), work](ProgressBox* pbox) -> Result {
            pbox->SetHideSpeed(true);
            work(pbox);
            return pbox->ShouldExitResult();
        }, [self = shared_from_this(), next](Result rc) {
            if (R_FAILED(rc)) {
                for (const auto& item : self->items) {
                    self->Leave(item, "Stopped before the end."_i18n);
                }
                self->items.clear();
                self->Finish({}, {});
                return;
            }
            next();
        });
    }

    void Start(std::vector<ReceivedSave> saves) {
        for (auto& save : saves) {
            items.push_back({std::move(save)});
        }
        Work("Checking backups..."_i18n, [this](ProgressBox* pbox) {
            fs::FsNativeSd sd;
            std::erase_if(items, [&](Item& item) {
                pbox->SetTitle(item.save.game);
                const char* name = std::strrchr(item.save.path.s, '/');
                BackupArchiveInfo info{};
                if (!InspectBackupArchive(&sd, item.save.path, name ? name + 1 : item.save.path.s, "", info)) {
                    Leave(item, "Invalid or corrupt save backup archive."_i18n);
                    return true;
                }
                item.backup = MakeBackupEntry(info, item.save.path, 0, false);
                if (item.backup.backup_owner_name.empty()) {
                    item.backup.backup_owner_name = item.save.user;
                }
                if (!item.backup.lang.name[0]) {
                    std::snprintf(item.backup.lang.name, sizeof(item.backup.lang.name), "%s", item.save.game.c_str());
                }
                if (info.save_data_type == FsSaveDataType_Account && !FindOwner(item.backup)) {
                    owners.push_back({item.save.user, item.backup});
                }
                return false;
            });
        }, [this] { AskUser(0); });
    }

    auto FindOwner(const Entry& backup) -> Owner* {
        const auto it = std::ranges::find_if(owners, [&](const Owner& o) { return SameUid(o.backup.uid, backup.uid); });
        return it == owners.end() ? nullptr : &*it;
    }

    void AskUser(size_t i) {
        if (i >= owners.size() || accounts.empty()) {
            FindTargets();
            return;
        }
        // the same user goes first
        std::vector<size_t> order(accounts.size());
        std::iota(order.begin(), order.end(), 0);
        if (const auto match = MatchedUser(owners[i].backup, accounts)) {
            std::ranges::stable_partition(order, [&](size_t a) { return SameUid(accounts[a].uid, *match); });
        }
        const auto names = AccountPickerItems(accounts);
        PopupList::Items rows;
        for (const auto a : order) {
            rows.push_back(names[a]);
        }
        rows.push_back("Do not restore"_i18n);

        auto list = std::make_unique<PopupList>("Restore for user"_i18n + " (" + owners[i].name + ")", rows, [self = shared_from_this(), i, order](auto op) {
            if (op && *op >= 0 && static_cast<size_t>(*op) < order.size()) {
                self->owners[i].to = self->accounts[order[*op]].uid;
            }
            self->AskUser(i + 1);
        });
        list->SetOnCancel([self = shared_from_this(), i] { self->AskUser(i + 1); });
        App::Push(std::move(list));
    }

    void FindTargets() {
        Work("Checking backups..."_i18n, [this](ProgressBox* pbox) {
            std::erase_if(items, [&](Item& item) {
                if (pbox->ShouldExit()) {
                    return false;
                }
                pbox->SetTitle(item.save.game);
                std::string why;
                if (FindTarget(pbox, item, why)) {
                    return false;
                }
                Leave(item, why);
                return true;
            });
        }, [this] { AskPlace(); });
    }

    auto FindTarget(ProgressBox* pbox, Item& item, std::string& why) -> bool {
        const auto& backup = item.backup;
        const AccountUid* user{};
        if (backup.save_data_type == FsSaveDataType_Account) {
            const auto* owner = FindOwner(backup);
            if (!owner || !owner->to) {
                why = accounts.empty() ? "No user accounts found on this console."_i18n : "";
                return false;
            }
            user = &*owner->to;
        }
        for (auto& live : FindLiveRestoreCandidates(backup, user)) {
            if (live.save_data_index == backup.save_data_index && (!backup.backup_rank_known || live.save_data_rank == backup.save_data_rank)) {
                item.targets.push_back(std::move(live));
                return true;
            }
        }
#ifdef __SWITCH2__
        item.targets = menu->FileGameTargets(backup, user);
        if (!item.targets.empty()) {
            return true;
        }
#endif
        Entry target;
        if (R_FAILED(PlanRestoreTarget(pbox, backup, user ? *user : AccountUid{}, item.save.path, target, why))) {
            return false;
        }
        item.targets.push_back(std::move(target));
        return true;
    }

    // a game that runs from a file: more than one launcher can keep its save.
    void AskPlace() {
#ifdef __SWITCH2__
        const auto it = std::ranges::find_if(items, [](const Item& i) { return i.targets.size() > 1; });
        if (it != items.end()) {
            PopupList::Items rows;
            for (const auto& t : it->targets) {
                rows.push_back(SdSaveLabel(t));
            }
            rows.push_back("Do not restore"_i18n);
            const size_t i = it - items.begin();
            const auto choose = [self = shared_from_this(), i](size_t row) {
                auto& item = self->items[i];
                if (row < item.targets.size()) {
                    item.targets = {Entry{item.targets[row]}};
                } else {
                    self->Leave(item, "");
                    self->items.erase(self->items.begin() + i);
                }
                self->AskPlace();
            };
            auto list = std::make_unique<PopupList>("Where to restore?"_i18n + " " + Label(it->save), rows, [choose](auto op) {
                choose(op ? static_cast<size_t>(*op) : SIZE_MAX);
            });
            list->SetOnCancel([choose] { choose(SIZE_MAX); });
            App::Push(std::move(list));
            return;
        }
#endif
        AskReplace();
    }

    // two users of the other console given to one user here: the first save wins, or the second would replace it.
    void DropSameTarget() {
        std::vector<Entry> taken;
        std::erase_if(items, [&](const Item& item) {
            const auto& t = item.targets.front();
            if (std::ranges::any_of(taken, [&t](const Entry& o) {
                    return o.application_id == t.application_id && SameUid(o.uid, t.uid) && o.save_data_type == t.save_data_type
                        && o.save_data_index == t.save_data_index; })) {
                Leave(item, "another received save goes to this user"_i18n);
                return true;
            }
            taken.push_back(t);
            return false;
        });
    }

    static auto Exists(const Item& item) -> bool {
        return !item.targets.front().is_planned_create;
    }

    void AskReplace() {
        DropSameTarget();
        constexpr s64 MAX_LINES = 6; // the box has no scrolling
        const auto count = std::ranges::count_if(items, Exists);
        if (!count) {
            Restore();
            return;
        }
        std::string text = "These saves are on this console already:"_i18n + "\n";
        s64 line{};
        for (const auto& item : items) {
            if (Exists(item) && line++ < MAX_LINES) {
                text += "• " + Label(item.save) + "\n";
            }
        }
        if (count > MAX_LINES) {
            text += "… +" + std::to_string(count - MAX_LINES) + "\n";
        }
        text += "\n" + "Replace them? The old saves go to the backups."_i18n;
        App::Push<OptionBox>(text, "Keep"_i18n, "Replace"_i18n, 0, [self = shared_from_this()](auto op) {
            if (op && *op == 1) {
                self->BackUpOld();
                return;
            }
            std::erase_if(self->items, [&](const Item& item) {
                if (Exists(item)) {
                    self->Leave(item, "the save of this console is kept"_i18n);
                    return true;
                }
                return false;
            });
            self->Restore();
        });
    }

    // no backup of the old save, no replacing.
    void BackUpOld() {
        Work("Backup"_i18n, [this](ProgressBox* pbox) {
            haze::ReleaseSaveMounts();
            std::erase_if(items, [&](const Item& item) {
                if (!Exists(item) || pbox->ShouldExit()) {
                    return false;
                }
                if (const auto rc = menu->BackupSaveInternal(pbox, MakeSdCardDumpLocation(), item.targets.front(),
                        App::GetSaveCompressBackup(), false, DEFAULT_BACKUP_ROOT); R_FAILED(rc)) {
                    Leave(item, rc == FsError_TargetLocked ? "the save is in use: close the game"_i18n : "the old save could not be backed up"_i18n);
                    return true;
                }
                return false;
            });
        }, [this] { Restore(); });
    }

    void Restore() {
        if (!items.empty() && !haze::ReleaseSaveMounts()) { // the PC has a save open over MTP
            for (const auto& item : items) {
                Leave(item, "the save is in use: close the game"_i18n);
            }
            items.clear();
        }
        if (items.empty()) {
            Finish({}, {});
            return;
        }
        auto sources = std::make_shared<std::vector<Entry>>();
        auto targets = std::make_shared<std::vector<Entry>>();
        for (const auto& item : items) {
            sources->push_back(item.backup);
            targets->push_back(item.targets.front());
        }
        menu->m_on_restored = [self = shared_from_this()](const std::string& result, const std::vector<size_t>& restored) {
            self->Finish(result, restored);
        };
        menu->ExecuteRestore(sources, targets, MakeSdCardDumpLocation(), DEFAULT_BACKUP_ROOT, false); // backed up above
    }

    void Finish(const std::string& result, const std::vector<size_t>& restored) {
        // the copies did their job. One that was in the backups before the transfer stays there.
        fs::FsNativeSd sd;
        for (const auto i : restored) {
            if (items[i].save.was_here) {
                continue;
            }
            sd.DeleteFile(items[i].save.path);
            // the folders of the day and of the game, when nothing else is in them
            for (auto dir = items[i].save.path.toString(); ;) {
                dir.resize(dir.rfind('/'));
                if (dir.size() <= std::strlen(DEFAULT_BACKUP_ROOT) || R_FAILED(sd.DeleteDirectory(fs::FsPath{dir}))) {
                    break;
                }
            }
        }
        BackupLibraryChanged();

        auto text = summary + (summary.empty() || result.empty() ? "" : "\n") + result;
        if (!left.empty()) {
            constexpr size_t MAX_LINES = 6;
            text += (text.empty() ? "" : "\n") + "In the backups, not restored:"_i18n + "\n";
            for (size_t i = 0; i < std::min(left.size(), MAX_LINES); i++) {
                text += "• " + left[i] + "\n";
            }
            if (left.size() > MAX_LINES) {
                text += "… +" + std::to_string(left.size() - MAX_LINES) + "\n";
            }
        }
        App::Push<OptionBox>(text, "OK"_i18n, [then = then](auto) {
            if (then) {
                then();
            }
        });
    }
};

void Menu::RestoreReceived(std::vector<ReceivedSave> saves, std::string summary, std::function<void()> then) {
    // ponytail: B in the "auto backup is running" box ends here without the summary; the saves are in the backups.
    OpenWhenAutoBackupEnds([saves = std::move(saves), summary = std::move(summary), then = std::move(then)] {
        auto job = std::make_shared<ReceivedJob>();
        job->summary = summary;
        job->then = then;
        job->Start(saves);
    });
}

} // namespace sphaira::ui::menu::save
