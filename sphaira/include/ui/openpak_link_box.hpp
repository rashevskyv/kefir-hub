#pragma once

#include "account/account_link.hpp"

#include <functional>

// OpenPak account: a QR code to the sign-up page and Sign in. Sign in switches OpenPak on if needed
// (emuMMC, one restart), then opens the Users page; a profile there opens the console's own account link screen.
namespace sphaira::ui::openpak_link {

void PushGuide();
// Kefir Settings > OpenPak > Accounts.
void PushAccounts();
// The sign-up page of openpak.org in the console's browser.
void CreateAccount();
// The Users page: the sidebar entry of a profile, and its mark.
void LinkProfile(const account_link::User& u, const std::function<void()>& done);
auto IsSignedIn(const account_link::User& u) -> bool;
// At Hub start: OpenPak is on and no profile was signed in yet. True when the box was shown.
auto RemindAccount() -> bool;

} // namespace sphaira::ui::openpak_link
