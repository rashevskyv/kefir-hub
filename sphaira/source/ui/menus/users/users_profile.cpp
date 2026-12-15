#include "ui/menus/users_menu.hpp"
#include "ui/menus/users/users_internal.hpp"

#include "account/account_link.hpp"
#include "account/account_user.hpp"
#include "app.hpp"
#include "app_paths.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "image.hpp"
#include "path_util.hpp"
#include "swkbd.hpp"
#include "trash.hpp"
#include "ui/hold_confirm_box.hpp"
#include "ui/image_crop.hpp"
#include "ui/list.hpp"
#include "ui/menus/file_picker.hpp"
#include "ui/menus/menu_base.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/steamgriddb_icon.hpp"
#include "utils/utils.hpp"

#include <switch/applets/psel.h>

#include <ctime>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::ui::menu::users {


void Menu::ConfirmCreate() {
    if (m_items.size() >= ACC_USER_LIST_SIZE) {
        App::Push<OptionBox>("The console already has 8 user profiles."_i18n, "OK"_i18n);
        return;
    }
    const auto rc = pselShowUserCreator();
    App::ResetTouchAfterApplet();
    if (R_FAILED(rc)) {
        if (rc == AccountError_Cancelled || rc == AccountError_CancelledByUser) {
            return;
        }
        App::PushErrorBox(rc, "Could not open user creator."_i18n);
        return;
    }
    Refresh();
}

void Menu::ConfirmRename() {
    if (m_items.empty()) {
        return;
    }
    std::string name;
    if (R_FAILED(swkbd::ShowText(name, "Rename"_i18n.c_str(), m_items[m_index].nickname.c_str(), 1, 31)) || name.empty()) {
        return;
    }
    RunRename(name);
}

void Menu::ConfirmChangeAvatar() {
    if (m_items.empty()) {
        return;
    }
    PickAvatar([this](std::vector<u8> jpeg) {
        if (!jpeg.empty()) {
            RunSetAvatar(std::move(jpeg));
        }
    });
}

void Menu::ConfirmBackup() {
    const auto uids = SelectedUids();
    if (uids.empty()) {
        return;
    }
    App::Push<OptionBox>(
        "This backup will reboot the console."_i18n,
        "Cancel"_i18n, "Backup"_i18n, 1,
        [this, uids](auto op) {
            if (!op || *op != 1) {
                return;
            }
            const auto packs = account_user::ListUserPacks();
            std::string existing_when;
            u32 existing_users = 0;
            for (const auto& uid : uids) {
                const auto hex = account_link::UidHex(uid);
                for (const auto& p : packs) {
                    if (!p.uid_hex.empty() && p.uid_hex == hex) {
                        existing_users++;
                        if (existing_when.empty()) {
                            existing_when = !p.created_label.empty() ? p.created_label : p.folder_name;
                        }
                        break;
                    }
                }
            }
            if (existing_users == 0) {
                RunBackup(uids, false);
                return;
            }
            std::string msg;
            if (uids.size() == 1) {
                msg = "A backup of this user already exists"_i18n + " (" + existing_when + "). " +
                    "Overwrite it, or keep both?"_i18n;
            } else {
                msg = "One or more of these users already have a backup. Overwrite, or keep both?"_i18n;
            }
            App::Push<OptionBox>(msg, "Cancel"_i18n, "Overwrite"_i18n, "Keep both"_i18n, 1,
                [this, uids](auto op2) {
                    if (!op2 || *op2 == 0) {
                        return;
                    }
                    RunBackup(uids, *op2 == 1);
                });
        });
}

void Menu::ConfirmDelete() {
    const auto uids = SelectedUids();
    if (uids.empty()) {
        return;
    }

    const auto live = App::GetAccountList();
    bool covers_all = !live.empty();
    for (const auto& base : live) {
        bool found = false;
        for (const auto& uid : uids) {
            if (base.uid.uid[0] == uid.uid[0] && base.uid.uid[1] == uid.uid[1]) {
                found = true;
                break;
            }
        }
        if (!found) {
            covers_all = false;
            break;
        }
    }
    if (covers_all) {
        App::Push<OptionBox>("Cannot delete every user profile. Keep at least one."_i18n, "OK"_i18n);
        return;
    }

    // the backups are asked first and the hold-A confirm comes last, so the user sees the
    // warning about a missing backup right before the point of no return.
    AskProfileBackup([this, uids](bool profile_backed) {
        auto saves = CollectSaves(uids);
        if (saves.empty()) {
            ConfirmDeleteHold(uids.size(), profile_backed, {});
            return;
        }
        App::Push<OptionBox>(
            "Back up game saves for these users? You can pick which games."_i18n,
            "Skip"_i18n, "Choose saves"_i18n, 1,
            [this, n = uids.size(), profile_backed, saves](auto op) mutable {
                if (!op) {
                    return;
                }
                if (*op == 0) {
                    ConfirmDeleteHold(n, false, {});
                    return;
                }
                PickSavesForBackup(std::move(saves), [this, n, profile_backed](auto picked) {
                    if (!picked) {
                        return;
                    }
                    const bool saves_backed = !picked->empty();
                    ConfirmDeleteHold(n, profile_backed && saves_backed, std::move(*picked));
                });
            });
    });
}

void Menu::ConfirmDeleteHold(size_t count, bool backed_up, std::vector<save::Entry> save_backup) {
    auto msg = (count > 1)
        ? "Delete the selected users? This cannot be undone. Their game saves will also be deleted. Hold A to confirm."_i18n
        : "Delete this user? This cannot be undone. Their game saves will also be deleted. Hold A to confirm."_i18n;
    if (!backed_up) {
        msg = "Warning: there is no backup. A profile deleted without a backup and its saves cannot be restored."_i18n + "\n\n" + msg;
    }
    App::Push<HoldConfirmBox>(msg, [this, save_backup = std::move(save_backup)](bool ok) mutable {
        if (ok) {
            RunDelete(std::move(save_backup));
        }
    });
}

// one question before any change to the profiles: a pack of every profile (name, avatar,
// Nintendo link) restores what a delete or an unlink removes. next(true) after a good backup.
void Menu::AskProfileBackup(std::function<void(bool)> next) {
    App::Push<OptionBox>(
        "Back up all user profiles on this console now (name, avatar, Nintendo link)?"_i18n,
        "Skip"_i18n, "Backup all accounts"_i18n, 1,
        [next](auto op) {
            if (!op) {
                return;
            }
            std::vector<AccountUid> all_uids;
            for (const auto& base : App::GetAccountList()) {
                all_uids.push_back(base.uid);
            }
            if (*op != 1 || all_uids.empty()) {
                next(false);
                return;
            }

            auto dirs = std::make_shared<std::vector<std::string>>();
            App::Push<ProgressBox>(0, "Backup user"_i18n, "Backup user"_i18n,
                [all_uids = std::move(all_uids), dirs](auto pbox) -> Result {
                    pbox->NewTransfer("Writing account backup"_i18n);
                    R_TRY(account_user::ExportUserPacks(all_uids, *dirs, false, false));
                    R_SUCCEED();
                }, [next, dirs](Result rc) {
                    if (R_FAILED(rc) || dirs->empty()) {
                        App::Push<OptionBox>("Could not write the account backup."_i18n, "OK"_i18n);
                        return;
                    }
                    next(true);
                }, 1, PRIO_PREEMPTIVE, 1024 * 256, false);
        });
}

void Menu::ConfirmLinkNintendoAccount() {
    std::string gate_reason;
    if (account_link::IsLinkGated(gate_reason)) {
        App::Push<OptionBox>(gate_reason, "OK"_i18n);
        return;
    }

    bool any_needed = false;
    bool any_unknown = false;
    for (const auto& u : m_items) {
        any_needed |= u.linked_known && !u.horizon_linked;
        any_unknown |= !u.linked_known;
    }
    if (!any_needed) {
        App::Push<OptionBox>(any_unknown
            ? "The link status of a profile could not be read, so it is not linked again. Unlink it first: Tools → Users → Unlink Nintendo Account."_i18n
            : "All user profiles are already linked."_i18n, "OK"_i18n);
        return;
    }

    const auto confirm = [this]() {
        App::Push<OptionBox>(
            "Link all currently unlinked profiles using built-in Nintendo Account donors? Each unlinked profile receives a different donor. Already linked profiles will not be changed. The console will reboot immediately."_i18n,
            "Cancel"_i18n, "Link and reboot"_i18n, 1,
            [this](auto op) {
                if (op && *op == 1) {
                    RunLinkNintendoAccount();
                }
            });
    };
    if (App::IsEmummc()) {
        confirm();
        return;
    }
    // sysMMC: a donor account on the original system is a ban as soon as the console goes online.
    App::Push<OptionBox>(
        "This console is running sysMMC, its original system. A donor Nintendo Account linked here gets the console banned as soon as sysMMC goes online. Link accounts only in emuMMC.\n\nLink here anyway?"_i18n,
        "Back"_i18n, "Link anyway"_i18n, 0,
        [confirm](auto op) {
            if (op && *op == 1) {
                confirm();
            }
        });
}

void Menu::RunRename(const std::string& nickname) {
    if (m_items.empty()) {
        return;
    }
    const auto uid = m_items[m_index].uid;
    App::Push<ProgressBox>(0, "Rename"_i18n, nickname, [uid, nickname](auto pbox) -> Result {
        pbox->NewTransfer("Renaming user"_i18n);
        R_TRY(account_user::Rename(uid, nickname));
        R_SUCCEED();
    }, [this](Result rc) {
        if (R_FAILED(rc)) {
            App::Push<OptionBox>("Could not rename the user."_i18n, "OK"_i18n);
            return;
        }
        Refresh();
    }, 1, PRIO_PREEMPTIVE, 1024 * 64, false);
}

void Menu::RunSetAvatar(std::vector<u8> jpeg) {
    if (m_items.empty()) {
        return;
    }
    const auto uid = m_items[m_index].uid;
    App::Push<ProgressBox>(0, "Change avatar"_i18n, "Change avatar"_i18n, [uid, jpeg = std::move(jpeg)](auto pbox) -> Result {
        pbox->NewTransfer("Writing avatar"_i18n);
        R_TRY(account_user::SetImageJpeg(uid, jpeg));
        R_SUCCEED();
    }, [this](Result rc) {
        if (R_FAILED(rc)) {
            App::Push<OptionBox>("Could not change the avatar."_i18n, "OK"_i18n);
            return;
        }
        Refresh();
        App::Push<OptionBox>(
            "Avatar changed.\n\nThe change will not take effect until the console is rebooted.\n\nReboot now?"_i18n,
            "Later"_i18n, "Reboot"_i18n, 1,
            [](auto op_index) {
                if (op_index && *op_index == 1) {
                    utils::requestForcedReboot();
                }
            });
    }, 1, PRIO_PREEMPTIVE, 1024 * 64, false);
}

void Menu::RunBackup(std::vector<AccountUid> uids, bool overwrite_existing) {
    if (uids.empty()) {
        return;
    }
    auto dirs = std::make_shared<std::vector<std::string>>();
    App::Push<ProgressBox>(0, "Backup user"_i18n, "Backup user"_i18n,
        [uids = std::move(uids), dirs, overwrite_existing](auto pbox) -> Result {
        pbox->NewTransfer("Writing account backup"_i18n);
        R_TRY(account_user::ExportUserPacks(uids, *dirs, overwrite_existing));
        R_SUCCEED();
    }, [dirs](Result rc) {
        const bool terminated = account_link::ConsumeAccountDaemonsTerminated();
        if (R_FAILED(rc) || dirs->empty()) {
            if (terminated) {
                utils::requestForcedReboot();
                return;
            }
            App::Push<OptionBox>("Could not write the account backup."_i18n, "OK"_i18n);
            return;
        }
        utils::requestForcedReboot();
    }, 1, PRIO_PREEMPTIVE, 1024 * 256, false);
}

void Menu::RunDelete(std::vector<save::Entry> save_backup) {
    const auto uids = SelectedUids();
    if (uids.empty()) {
        return;
    }

    const auto live = App::GetAccountList();
    bool covers_all = !live.empty();
    for (const auto& base : live) {
        bool found = false;
        for (const auto& uid : uids) {
            if (base.uid.uid[0] == uid.uid[0] && base.uid.uid[1] == uid.uid[1]) {
                found = true;
                break;
            }
        }
        if (!found) {
            covers_all = false;
            break;
        }
    }
    if (covers_all) {
        App::Push<OptionBox>("Cannot delete every user profile. Keep at least one."_i18n, "OK"_i18n);
        return;
    }

    std::string title = "Delete user"_i18n;
    if (uids.size() == 1) {
        auto nick = LiveNameForUid(uids.front());
        if (!nick.empty()) {
            title = std::move(nick);
        }
    }

    auto all_saves = CollectSaves(uids);
    auto helper = std::make_shared<save::Menu>(MenuFlag_None);
    App::Push<ProgressBox>(0, "Deleting"_i18n, title,
        [uids, title, save_backup = std::move(save_backup), all_saves = std::move(all_saves), helper](auto pbox) mutable -> Result {
            if (!save_backup.empty()) {
                pbox->NewTransfer("Backing up saves"_i18n);
                R_TRY(helper->BackupSavesOn(pbox, save_backup));
            }
            // the trash keeps the profile and every save of it for a while, asked or not:
            // no copy, no delete. Kefir Settings → Trash puts them back.
            const auto now = std::time(nullptr);
            const auto bin = trash::NewItem(trash::SD, "user", title, now);
            R_UNLESS(!bin.empty(), Result_FsInvalidType);
            pbox->NewTransfer("Writing account backup"_i18n);
            std::vector<std::string> pack_dirs;
            R_TRY(account_user::ExportUserPacks(uids, pack_dirs, false, false));
            for (const auto& dir : pack_dirs) {
                R_UNLESS(trash::Move(trash::SD, bin, dir), Result_FsInvalidType);
            }
            if (!all_saves.empty()) {
                pbox->NewTransfer("Deleting saves"_i18n);
                R_TRY(helper->DeleteSavesOn(pbox, all_saves, bin));
            }
            trash::Journal(trash::SD, "delete user profile", title, bin, now);
            for (const auto& uid : uids) {
                auto nick = LiveNameForUid(uid);
                if (nick.empty()) {
                    nick = account_link::UidHex(uid);
                }
                pbox->NewTransfer(nick);
                R_TRY(account_user::Delete(uid));
            }
            R_SUCCEED();
        }, [this](Result rc) {
            if (R_FAILED(rc)) {
                log_write("[USER] RunDelete failed 0x%X\n", rc);
                App::Push<OptionBox>("Could not delete the user."_i18n, "OK"_i18n);
                Refresh();
                return;
            }
            App::Push<OptionBox>("User deleted."_i18n, "OK"_i18n);
            Refresh();
        }, 1, PRIO_PREEMPTIVE, 1024 * 256, false);
}

void Menu::RunLinkNintendoAccount() {
    App::Push<ProgressBox>(0, "Link Nintendo Account"_i18n, "Linking account..."_i18n,
        [](auto pbox) -> Result {
            pbox->NewTransfer("Applying Nintendo Account link"_i18n);
            u32 count = 0;
            R_TRY(account_link::LinkAllFromRomfsDonor(count));
            R_SUCCEED();
        },
        [this](Result rc) {
            if (R_FAILED(rc)) {
                if (account_link::ConsumeAccountDaemonsTerminated()) {
                    utils::requestForcedReboot();
                    return;
                }
                App::Push<OptionBox>("Failed to link Nintendo Account."_i18n, "OK"_i18n);
            } else {
                utils::requestForcedReboot();
            }
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

void Menu::ConfirmUnlinkNintendoAccount() {
    std::string gate_reason;
    if (account_link::IsLinkGated(gate_reason)) {
        App::Push<OptionBox>(gate_reason, "OK"_i18n);
        return;
    }

    std::vector<AccountUid> targets;
    if (m_selected_count > 0) {
        for (const auto& u : m_items) {
            if (u.selected && (u.horizon_linked || !u.linked_known)) {
                targets.push_back(u.uid);
            }
        }
    } else if (!OnCreateTile() && !m_items.empty()) {
        // only the profile under the cursor. A profile whose link status cannot be read is unlinked too: its link
        // data is the likely reason the read fails (seen after a replacement server was switched off). The unlink
        // keeps a rollback copy.
        const auto& u = m_items[m_index];
        if (u.horizon_linked || !u.linked_known) {
            targets.push_back(u.uid);
        }
    }

    if (targets.empty()) {
        App::Push<OptionBox>("No linked profiles to unlink."_i18n, "OK"_i18n);
        return;
    }

    const auto msg = (m_selected_count > 0)
        ? "Unlink Nintendo Account from the selected linked profiles? Link data is removed from the system save. The console will reboot immediately."_i18n
        : "Unlink Nintendo Account from the current profile? Link data is removed from the system save. The console will reboot immediately."_i18n;

    // the profile pack holds the Nintendo link, so a backup first lets the user undo the unlink.
    AskProfileBackup([this, msg, targets = std::move(targets)](bool) mutable {
        App::Push<OptionBox>(
            msg,
            "Cancel"_i18n, "Unlink and reboot"_i18n, 1,
            [this, targets = std::move(targets)](auto op) mutable {
                if (op && *op == 1) {
                    RunUnlinkNintendoAccount(std::move(targets));
                }
            });
    });
}

void Menu::RunUnlinkNintendoAccount(std::vector<AccountUid> uids) {
    App::Push<ProgressBox>(0, "Unlink Nintendo Account"_i18n, "Unlinking account..."_i18n,
        [uids = std::move(uids)](auto pbox) -> Result {
            pbox->NewTransfer("Removing Nintendo Account link"_i18n);
            u32 count = 0;
            R_TRY(account_link::UnlinkLinkedProfiles(uids, count));
            R_SUCCEED();
        },
        [](Result rc) {
            if (R_FAILED(rc)) {
                App::Push<OptionBox>("Failed to unlink Nintendo Account."_i18n, "OK"_i18n);
            } else {
                utils::requestForcedReboot();
            }
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

} // namespace sphaira::ui::menu::users
