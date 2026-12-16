// The OpenPak sign-in. The accounts are listed on the Users page; an account's page: settings_openpak_account.cpp.
// Requests and saving: openpak_account.cpp. A password is typed on a phone or the console and goes only to openpak.org.

#include "ui/menus/settings_menu.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "openpak_account.hpp"
#include "openpak_apply.hpp"
#include "swkbd.hpp"
#include "ui/option_box.hpp"
#include "ui/remote_input.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

namespace {

namespace op = ::sphaira::openpak;

void Finish(const std::string& email, std::string password, const std::function<void(const std::string&)>& done) {
    std::string handle;
    const auto kind = op::AccountSignIn(email, password, handle);
    password.assign(password.size(), '\0');
    switch (kind) {
        case op::SignInKind::Token:
            done(handle);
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
}

void SignInOnConsole(const std::function<void(const std::string&)>& done) {
    std::string email;
    std::string password;
    if (R_SUCCEEDED(swkbd::ShowText(email, "OpenPak e-mail"_i18n.c_str(), nullptr, 3, 128)) &&
        R_SUCCEEDED(swkbd::ShowPassword(password, "Password"_i18n.c_str(), 8, 128))) {
        Finish(email, std::move(password), done);
    }
}

void SignInFromPhone(const std::function<void(const std::string&)>& done) {
    remote_input::Options opts;
    opts.title = "OpenPak sign-in"_i18n;
    opts.guide = opts.title;
    opts.placeholder = "E-mail"_i18n;
    opts.password_label = "Password"_i18n;
    opts.max_length = 300;
    remote_input::RequestRemoteText(opts, [done](const std::string& text) {
        std::string email;
        std::string password;
        if (op::SplitCredentials(text, email, password)) {
            Finish(email, std::move(password), done);
        }
    });
}

} // namespace

void OpenPakSignIn(std::function<void(const std::string& handle)> done) {
    App::Push<OptionBox>("OpenPak sign-in"_i18n + "\n\n" + "Select input method:"_i18n,
        "Back"_i18n, "Manual (Keyboard)"_i18n, "From Phone / PC"_i18n, 2,
        [done](auto choice) {
            if (choice && *choice == 1) {
                SignInOnConsole(done);
            } else if (choice && *choice == 2) {
                SignInFromPhone(done);
            }
        });
}

} // namespace sphaira::ui::menu::settings
