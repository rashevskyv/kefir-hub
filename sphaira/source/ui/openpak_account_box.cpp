// OpenPak account details: sign in with e-mail and password, see the account and the profiles linked while it was signed in.
// The password goes only to openpak.org (openpak_account.cpp); Kefir Hub keeps the token, never the password.

#include "ui/openpak_link_box.hpp"

#include "ui/option_box.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "openpak_account.hpp"
#include "swkbd.hpp"

#include <string>

namespace sphaira::ui::openpak_link {
namespace {

namespace op = ::sphaira::openpak;

auto Fill3(std::string fmt, const std::string& a, const std::string& b, const std::string& c) -> std::string {
    for (const auto* arg : {&a, &b, &c}) {
        if (const auto pos = fmt.find("%s"); pos != std::string::npos) {
            fmt.replace(pos, 2, arg->empty() ? "-" : *arg);
        }
    }
    return fmt;
}

void Details() {
    const auto a = op::AccountInfoSaved();
    auto text = Fill3("Account: %s\nE-mail: %s\nFriend code: %s"_i18n, a.handle, a.email, a.friend_code) + "\n\n";
    const auto profiles = op::AccountProfiles();
    if (profiles.empty()) {
        text += "No profile linked while signed in."_i18n;
    } else {
        text += "Linked profiles:"_i18n;
        for (const auto& p : profiles) {
            text += "\n" + p.name + " - " + p.handle;
        }
    }
    App::Push<OptionBox>(text, "Close"_i18n, "Sign out"_i18n, 0, [](auto choice) {
        if (choice && *choice == 1) {
            op::AccountSignOut();
        }
    });
}

void SignIn() {
    std::string email;
    std::string password;
    if (R_FAILED(swkbd::ShowText(email, "OpenPak e-mail"_i18n.c_str(), nullptr, 3, 128)) ||
        R_FAILED(swkbd::ShowPassword(password, "Password"_i18n.c_str(), 8, 128))) {
        return;
    }
    switch (op::AccountSignIn(email, password)) {
        case op::SignInKind::Token:
            Details();
            break;
        case op::SignInKind::Rejected:
            App::Push<OptionBox>("Wrong e-mail or password."_i18n, "OK"_i18n);
            break;
        case op::SignInKind::TwoFactor:
            App::Push<OptionBox>("This account uses two-factor sign-in. Kefir Hub cannot sign in to it yet."_i18n, "OK"_i18n);
            break;
        case op::SignInKind::Suspended:
            App::Push<OptionBox>("This account is suspended."_i18n, "OK"_i18n);
            break;
        default:
            App::Push<OptionBox>("Could not sign in. Check the internet connection and try again."_i18n, "OK"_i18n);
    }
    password.assign(password.size(), '\0');
}

} // namespace

void ShowAccountDetails() {
    // a refused token signs out here; a missing connection keeps the saved data
    op::AccountRefresh();
    if (op::AccountSignedIn()) {
        Details();
        return;
    }
    App::Push<OptionBox>(
        "Sign in to your OpenPak account to see it here. The password goes only to openpak.org; Kefir Hub keeps no password."_i18n,
        "Cancel"_i18n, "Sign in"_i18n, 1, [](auto choice) {
            if (choice && *choice == 1) {
                SignIn();
            }
        });
}

} // namespace sphaira::ui::openpak_link
