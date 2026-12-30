#include "ui/menus/game/game_save_actions.hpp"

#include "ui/menus/save_menu.hpp"
#include "ui/menus/save/save_slot_backend.hpp"
#include "ui/option_box.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"

#include <algorithm>
#include <cstring>

namespace sphaira::ui::menu::game {

void AddMissingUserRows(u64 app_id, std::vector<GameSaveRow>& rows) {
    const auto accounts = App::GetAccountList();
    const auto is_user_save = [](const GameSaveRow& r) { return r.info.save_data_type == FsSaveDataType_Account; };
    // a game without per-user saves gets no such rows.
    bool per_user = std::ranges::any_of(rows, is_user_save);
    if (!per_user && !accounts.empty()) {
        save::SaveCreationRequest request{};
        auto status = save::SaveBackendStatus::Success;
        per_user = R_SUCCEEDED(save::PlanAccountSaveCreation(app_id, accounts.front().uid, nullptr, request, &status,
                FsSaveDataType_Account, 0, FsSaveDataSpaceId_User, true))
            && status == save::SaveBackendStatus::Success;
    }
    if (!per_user) {
        return;
    }
    for (const auto& account : accounts) {
        const bool has_save = std::ranges::any_of(rows, [&](const GameSaveRow& r) {
            return is_user_save(r) && !std::memcmp(&r.info.uid, &account.uid, sizeof(account.uid));
        });
        if (has_save) {
            continue;
        }
        GameSaveRow row{};
        row.info.application_id = app_id;
        row.info.uid = account.uid;
        row.info.save_data_type = FsSaveDataType_Account;
        row.info.save_data_space_id = FsSaveDataSpaceId_User;
        row.account = account.nickname;
        row.missing = true;
        rows.push_back(std::move(row));
    }
}

void ShowSaveActions(std::shared_ptr<save::Menu>& helper, u64 app_id, const std::string& game_name,
    const std::vector<GameSaveRow>& targets, const std::vector<GameSaveRow>& all, std::function<void()> on_refresh,
    const std::function<void(Sidebar*)>& add_last) {
    if (targets.empty()) {
        return;
    }
    if (!helper) {
        helper = std::make_shared<save::Menu>(MenuFlag_None);
    }
    auto* saves = helper.get();

    std::vector<save::Entry> live;      // the chosen saves that exist
    std::vector<AccountUid> users;      // whose rows are chosen
    std::string names;
    for (const auto& r : targets) {
        if (r.info.save_data_type == FsSaveDataType_Account) {
            users.push_back(r.info.uid);
        }
        if (!r.missing) {
            static_cast<FsSaveDataInfo&>(live.emplace_back()) = r.info;
            names += (names.empty() ? "" : ", ") + r.account;
        }
    }
    const bool one = targets.size() == 1;
    const bool only_users = users.size() == targets.size();
    const auto counted = [](const std::string& label, size_t n) {
        return n > 1 ? label + " (" + std::to_string(n) + ")" : label;
    };

    auto options = std::make_unique<Sidebar>(one ? targets.front().account
        : std::to_string(targets.size()) + " " + "selected"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    if (!live.empty()) {
        options->Add<SidebarEntryCallback>(counted("Create backup"_i18n, live.size()), [saves, live]() {
            save::OpenWhenAutoBackupEnds([saves, live]() { saves->BackupSaves(live); });
        }, true, "Backup selected saves."_i18n)->SetIcon(ActionIcon::Save);
    }
    // several users, or the one save that has no user (device, cache).
    if (only_users || one) {
        const u8 type = targets.front().info.save_data_type;
        const auto dests = only_users ? users : std::vector<AccountUid>{};
        options->Add<SidebarEntryCallback>(counted("Restore"_i18n, targets.size()), [saves, app_id, type, dests]() {
            save::OpenWhenAutoBackupEnds([saves, app_id, type, dests]() { saves->RestorePickedBackup(app_id, type, dests); });
        }, true, "Choose one backup of this game. It is restored to every selected user."_i18n)->SetIcon(ActionIcon::Undo);
    }
    if (one && targets.front().missing) {
        options->Add<SidebarEntryCallback>("Create save slot"_i18n, [app_id, game_name, all, on_refresh, uid = targets.front().info.uid]() {
            PromptCreateSaveSlot(app_id, game_name, all, on_refresh, uid);
        }, true, "Create a new save data slot for a local user."_i18n)->SetIcon(ActionIcon::Save);
    }
    if (one && !targets.front().missing) {
        options->Add<SidebarEntryCallback>("Increase save size"_i18n, [game_name, row = targets.front(), on_refresh]() {
            PromptIncreaseSaveSize(game_name, row, on_refresh);
        }, true, "Increase the allocated data size for this save slot."_i18n)->SetIcon(ActionIcon::Insert);
        options->Add<SidebarEntryCallback>("Save information"_i18n, [row = targets.front()]() {
            App::Push<OptionBox>(FormatSaveInfoMessage(row), "OK"_i18n);
        }, true, "Show the raw save data metadata."_i18n)->SetIcon(ThemeEntryID_ICON_FILE);
    }
    options->Add<SidebarEntryCallback>("Backup and restore"_i18n, [app_id]() {
        save::OpenWhenAutoBackupEnds([app_id]() { App::Push<save::Menu>(MenuFlag_None, app_id); });
    }, true, "Open the saves menu showing only this game."_i18n)->SetIcon(ActionIcon::Folder);
    if (!live.empty()) {
        options->Add<SidebarEntryCallback>(counted("Delete"_i18n, live.size()), [saves, live, names, game_name]() {
            App::Push<OptionBox>("Delete these saves? A backup of each is made first."_i18n + "\n" + game_name + "\n" + names,
                "Back"_i18n, "Delete"_i18n, 0, [saves, live](auto op_index) {
                    if (op_index && *op_index) {
                        save::OpenWhenAutoBackupEnds([saves, live]() { saves->DeleteSaves(live); });
                    }
                });
        }, true, "Permanently delete save data for selected games."_i18n)->SetIcon(ActionIcon::Delete);
    }
    if (add_last) {
        add_last(options.get());
    }
}

} // namespace sphaira::ui::menu::game
