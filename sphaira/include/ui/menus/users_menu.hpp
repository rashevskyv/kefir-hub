#pragma once

#include "ui/menus/grid_menu_base.hpp"
#include "ui/list.hpp"
#include "account/account_link.hpp"
#include "openpak_account.hpp"
#include "openpak_accounts.hpp"
#include "option.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::account_user {
struct Pack;
}

namespace sphaira::ui {
struct Sidebar;
}

namespace sphaira::ui::menu::save {
struct Entry;
}

namespace sphaira::ui::menu::users {

using LayoutType = grid::LayoutType;

struct Menu final : grid::Menu {
    // openpak: show the OpenPak column even before OpenPak is on (opened from Kefir Settings or the reminder)
    explicit Menu(bool openpak = false);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Users"; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

private:
    static constexpr inline const char* INI_SECTION = "users";

    struct Item : account_link::User {
        int image{};
        bool selected{};
        bool avatar_tried{};
        openpak::AccountMark mark{openpak::AccountMark::Unknown};
        std::string account; // handle of the OpenPak account recorded for this profile
    };

    void SetIndex(s64 index);
    // OpenPak view (users/users_openpak.cpp): the profile rows, then the accounts with no profile; a bar below
    auto RowCount() const -> s64 { return static_cast<s64>(m_items.size() + (m_openpak ? m_free_accounts.size() : 0)); }
    auto OnProfileRow() const -> bool { return m_index < static_cast<s64>(m_items.size()); }
    auto FreeAccount() const -> const openpak::AccountSummary&;
    auto FindAccount(const std::string& handle) const -> const openpak::AccountSummary*;
    void LoadOpenPak();
    void SelectBar(int bar);
    auto UpdateBar(Controller* controller, TouchInfo* touch) -> bool;
    void RunBar();
    void DrawOpenPak(NVGcontext* vg, Theme* theme);
    void DrawPairRow(NVGcontext* vg, Theme* theme, const Vec4& v, s64 i);
    void AddOpenPakOptions(class sphaira::ui::Sidebar& options);
    void Refresh();
    void FreeImages();
    void OnLayoutChange();
    void ShowContextMenu();
    void ToggleCurrentSelection();
    void InvertSelection();
    void ClearSelection();
    auto SelectedUsers() const -> std::vector<account_link::User>;
    auto SelectedUids(bool all = false) const -> std::vector<AccountUid>;

    void ConfirmLinkNintendoAccount();
    void ConfirmUnlinkNintendoAccount();
    void ConfirmCreate();
    void ConfirmRename();
    void ConfirmChangeAvatar();
    void ConfirmBackup();
    void ConfirmNandBackup();
    void ConfirmNandRestore();
    void ConfirmNandManage();
    void ReceiveNandFromAnotherConsole();
    void RestoreNandFromAnotherConsole();
    void ConfirmRestoreBackup();
    void OpenManageBackups();
    void ConfirmPickedRestorePacks(std::vector<account_user::Pack> picked);
    void RunPrepareRestoreSnapshot(std::vector<account_user::Pack> packs);
    void ConfirmDelete();
    void ConfirmDeleteHold(size_t count, bool backed_up, std::vector<save::Entry> save_backup);
    static void AskProfileBackup(const std::string& about, std::function<void(bool)> next);
    void RunLinkNintendoAccount();
    // revoke: OpenPak accounts whose Switch link is also removed on openpak.org
    void RunUnlinkNintendoAccount(std::vector<AccountUid> uids, std::vector<std::string> revoke);
    void RunRename(const std::string& nickname);
    void RunSetAvatar(std::vector<u8> jpeg);
    void RunBackup(std::vector<AccountUid> uids, bool overwrite_existing = false);
    void RunNandBackup();
    void RunNandRestore(const std::string& dir, bool restore_play_hours = true);
    void RunRestoreBackup(std::vector<account_user::Pack> picked_packs);
    void RunDelete(std::vector<save::Entry> save_backup);

    auto StatusLabel(const account_link::User& u) const -> std::string;
    auto TryLoadAvatar(Item& u) -> bool;

    std::vector<Item> m_items;
    s64 m_index{};
    s64 m_selected_count{};
    bool m_openpak{}; // the OpenPak column is shown
    bool m_openpak_asked{};
    std::vector<openpak::AccountSummary> m_accounts;
    std::vector<size_t> m_free_accounts; // indices into m_accounts
    int m_bar{-1};                       // Sign in | Create account, -1 = the list has the cursor
    auto IsMarkRow() -> bool override { return m_selected_count > 0; }
    std::unique_ptr<List> m_list;
    ScrollingText m_name_scroll{};
    ScrollingText m_status_scroll{};
    ScrollingText m_uid_scroll{};
    option::OptionLong m_layout{INI_SECTION, "layout", LayoutType::LayoutType_GridDetail};
};

auto OfferPendingRestore() -> bool;
void StartRestoreBackup(std::vector<account_user::Pack> picked_packs);

} // namespace sphaira::ui::menu::users
