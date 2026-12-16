#pragma once

// OpenPak accounts saved on this console: sign in with e-mail and password (openpak.org/api/v1), keep one token per
// account. Rules: openpak_account_api.hpp. A password is never saved or logged; tokens never leave openpak_account.cpp.

#include "openpak_account_api.hpp"

#include <string>
#include <vector>

namespace sphaira::openpak {

struct AccountSummary {
    AccountInfo info;
    bool signed_in{}; // false after the server refused the token: "Sign in again"
};

// In the order they were added.
auto Accounts() -> std::vector<AccountSummary>;

// Blocking (a few small requests). Token = the account is saved (handle_out names it); other kinds save nothing.
auto AccountSignIn(const std::string& email, const std::string& password, std::string& handle_out) -> SignInKind;
// Asks openpak.org to drop the token, then forgets the account here (the profile list keeps its handle).
void AccountSignOut(const std::string& handle);
// Removes the account's Switch link on openpak.org. True = the server holds none now. Blocking.
auto AccountRevokeSwitchLink(const std::string& handle) -> bool;
// Fetches /me again. A refused token marks the account "sign in again"; returns false then.
auto AccountRefresh(const std::string& handle) -> bool;

struct AccountDetails {
    bool ok{};
    AccountInfo me;
    bool email_verified{};
    std::vector<Labelled> friend_codes;
    std::vector<std::string> platforms;
    std::vector<Friend> friends;
    bool storage_known{};
    Storage storage;
};
// Blocking: /me, /me/friends, /me/saves/storage.
auto AccountFetchDetails(const std::string& handle) -> AccountDetails;

// A profile was linked, and the owner said it is for this account.
void AccountRememberProfile(const std::string& uid_hex, const std::string& name, const std::string& handle);
auto AccountProfiles() -> std::vector<ProfileLink>;

} // namespace sphaira::openpak
