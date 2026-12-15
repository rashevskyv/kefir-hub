#pragma once

// The OpenPak account used on this console: sign in with e-mail and password (openpak.org/api/v1), keep a token.
// Rules: openpak_account_api.hpp. The password is never saved or logged; only the token is kept in /config/kefir.

#include "openpak_account_api.hpp"

#include <string>
#include <vector>

namespace sphaira::openpak {

auto AccountSignedIn() -> bool;
auto AccountInfoSaved() -> AccountInfo;

// Blocking (a few small requests). Token = signed in; any other kind: nothing is saved.
auto AccountSignIn(const std::string& email, const std::string& password) -> SignInKind;
// Asks openpak.org to drop the token, then forgets it here.
void AccountSignOut();
// Fetches /me again. A refused token signs out; returns false then.
auto AccountRefresh() -> bool;

// A profile was linked while this account was signed in.
void AccountRememberProfile(const std::string& uid_hex, const std::string& name);
auto AccountProfiles() -> std::vector<ProfileLink>;

} // namespace sphaira::openpak
