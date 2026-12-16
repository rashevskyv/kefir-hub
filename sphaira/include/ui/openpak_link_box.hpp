#pragma once

#include "account/account_link.hpp"
#include "openpak_accounts.hpp"

#include <functional>
#include <initializer_list>
#include <string>

// OpenPak account: a QR code to the sign-up page and Sign in. Sign in switches OpenPak on if needed
// (emuMMC, one restart); linking opens the console's own account link screen.
namespace sphaira::ui::openpak_link {

void PushGuide();
// The Users page with the OpenPak accounts beside the profiles.
void PushAccounts();
// The sign-up page of openpak.org in the console's browser.
void CreateAccount();
// Why OpenPak::FirmwareOk() is false: the firmware is too old, or this Hub has no patch for it yet.
auto FirmwareNote() -> std::string;
// The box for that case; on an outdated firmware it opens the Updater on its Firmware tab.
void PushFirmwareBox();
// Links the profile on the console's own screen; handle is the account the owner chose for it.
void LinkTo(const account_link::User& u, const std::string& handle, const std::function<void()>& done);
// What the owner reads before that screen.
auto LinkNote(const std::string& handle) -> std::string;
auto MarkOf(const account_link::User& u) -> openpak::AccountMark;
auto Fill(std::string text, std::initializer_list<std::string> values) -> std::string;
// At Hub start: OpenPak is on and no profile was signed in yet. True when the box was shown.
auto RemindAccount() -> bool;

} // namespace sphaira::ui::openpak_link
