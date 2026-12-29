// Game Details → Saves → Restore: one backup of the game (any user's) into the chosen users. The restore itself
// is the saves menu's own: it creates missing slots, asks once and keeps the safety copies (save_restore_route.cpp).
#include "ui/menus/save_menu.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/save/save_locations.hpp"
#include "ui/menus/save/save_menu_detail.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "save_menu_internal.hpp"

#include <algorithm>
#include <cstring>
#include <memory>

namespace sphaira::ui::menu::save {

void Menu::RestorePickedBackup(u64 app_id, u8 type, std::vector<AccountUid> dests) {
    PickGameBackup(app_id, [type](u8 t) { return t == type; }, [this, dests](const Entry& backup) {
        RestoreBackupGroups({backup}, false, MakeSdCardDumpLocation(), DEFAULT_BACKUP_ROOT, false, std::nullopt, dests);
    });
}

void Menu::PickGameBackup(u64 app_id, std::function<bool(u8 type)> wanted, std::function<void(const Entry& backup)> picked) {
    if (BlockedByRunningBackup()) {
        return;
    }
    auto found = std::make_shared<std::vector<Entry>>();
    App::Push<ProgressBox>(0, "Checking backups..."_i18n, "", [this, found, app_id, wanted](auto pbox) -> Result {
        std::vector<Entry> all;
        ReadBackupEntries(all, [pbox](size_t done, size_t total, const fs::FsPath&) {
            pbox->UpdateTransfer(done, total);
            return !pbox->ShouldExit();
        });
        R_TRY(pbox->ShouldExitResult());
        for (auto& group : all) {
            if (group.application_id == app_id && wanted(group.save_data_type)) {
                detail::LoadControlEntry(group); // the confirmation names the game
                found->push_back(std::move(group));
            }
        }
        R_SUCCEED();
    }, [found, picked](Result rc) {
        if (R_FAILED(rc)) {
            return; // cancelled
        }

        // one row per archive, newest first: date, whose save it is, which program made it.
        const auto accounts = App::GetAccountList();
        auto choices = std::make_shared<std::vector<Entry>>();
        for (const auto& group : *found) {
            for (const auto& member : group.backup_members) {
                auto one = group;
                one.backup_members = {member};
                one.backup_count = 1;
                one.backup_path = member.path;
                one.backup_timestamp = member.ts;
                one.backup_is_directory = member.is_directory;
                choices->push_back(std::move(one));
            }
        }
        if (choices->empty()) {
            App::Push<OptionBox>("No backups found for selected saves."_i18n, "OK"_i18n);
            return;
        }
        std::ranges::stable_sort(*choices, [](const Entry& a, const Entry& b) { return a.backup_timestamp > b.backup_timestamp; });

        PopupList::Items items;
        for (const auto& c : *choices) {
            const auto slash = std::strrchr(c.backup_path.s, '/');
            const std::string when = c.backup_timestamp ? FormatBackupTimestamp(c.backup_timestamp, false)
                : std::string{slash ? slash + 1 : c.backup_path.s};
            const auto who = FormatBackupAccount(c, accounts);
            items.emplace_back(when + (who.empty() ? std::string{} : " \xC2\xB7 " + who) + " \xC2\xB7 " + GetBackupSourceLabel(c.backup_source));
        }
        App::Push<PopupList>("Select backup"_i18n, items, [choices, picked](auto index) {
            if (!index || *index >= static_cast<s64>(choices->size())) {
                return;
            }
            picked((*choices)[*index]);
        });
    });
}

} // namespace sphaira::ui::menu::save
