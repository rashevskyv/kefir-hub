// OpenPak account box. The account itself is entered on the console's own screen, never in Kefir Hub.

#include "ui/openpak_link_box.hpp"

#include "ui/option_box.hpp"

#include "account/account_link.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "openpak_accounts.hpp"
#include "openpak_apply.hpp"
#include "option.hpp"
#include "ui/menus/users_menu.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "web.hpp"

#include <switch/applets/psel.h>

#include <cstring>
#include <string>

namespace sphaira::ui::openpak_link {
namespace {

namespace op = ::sphaira::openpak;

auto IsCancel(Result rc) -> bool {
    return rc == AccountError_Cancelled || rc == AccountError_CancelledByUser;
}

void PushManualSteps(Result rc) {
    App::PushErrorBox(rc,
        "Kefir Hub could not open the sign-in. Sign in from System Settings → Users → the profile → Link Nintendo Account, and follow openpak.org."_i18n);
}

// OpenPak is not loaded on this boot. On the emuMMC Kefir Hub switches it on and restarts; after the
// restart the startup link reminder leads back to Sign in. Semi-stock keeps its own warning on the OpenPak page.
void SwitchOnFirst() {
    if (!op::FirmwareOk()) {
        App::Push<OptionBox>(
            "This Kefir Hub has no OpenPak patch for this system firmware yet, so OpenPak is off. A newer Kefir Hub adds it when OpenPak supports the firmware."_i18n,
            "OK"_i18n);
        return;
    }
    switch (op::CurrentMode()) {
        case op::Mode::EmuMMC:
            break;
        case op::Mode::SemiStock:
            App::Push<OptionBox>(
                "Switch on OpenPak first: Kefir Settings → OpenPak. Sign in after the console restarts."_i18n,
                "OK"_i18n);
            return;
        default:
            App::Push<OptionBox>("OpenPak works on the emuMMC, or on the sysNAND while Semi-stock is on."_i18n, "OK"_i18n);
            return;
    }

    App::Push<OptionBox>(
        "Kefir Hub switches on OpenPak on the emuMMC and restarts the console. After the restart, select Sign in again."_i18n,
        "Cancel"_i18n, "Switch on"_i18n, 1,
        [](auto op) {
            if (!op || *op != 1) {
                return;
            }
            if (!op::FetchNetwork()) {
                App::Push<OptionBox>("Could not get the server list from openpak.org. Connect to the internet and try again."_i18n, "OK"_i18n);
                return;
            }
            op::SetEmuEnabled(true);
            bool changed{};
            if (const auto rc = op::Reconcile(changed); R_FAILED(rc)) {
                App::PushErrorBox(rc, "Failed to apply Kefir setting"_i18n);
                return;
            }
            // also when nothing changed now: an earlier change still waits for the restart
            menu::settings::detail::RebootAfterSetting();
        });
}

// Profiles the Hub signed in to OpenPak (the console does not say which service a link belongs to).
option::OptionString g_signed_in{"openpak", "signed_in_uids", ""};
option::OptionBool g_no_reminder{"openpak", "no_account_reminder", false};

auto MarkText(op::AccountMark m) -> std::string {
    switch (m) {
        case op::AccountMark::NotLinked: return "Not linked: can sign in"_i18n;
        case op::AccountMark::OpenPak: return "Linked to OpenPak"_i18n;
        case op::AccountMark::OtherLink: return "Linked to another account: unlink it first"_i18n;
        case op::AccountMark::OpenPakUnread: return "OpenPak (link status cannot be read now)"_i18n;
        default: return "Link status cannot be read"_i18n;
    }
}

auto MarkOf(const account_link::User& u) -> op::AccountMark {
    auto record = op::ParseRecord(g_signed_in.Get());
    const auto mark = op::MarkFor(u.linked_known, u.horizon_linked, op::IsRecorded(record, u.uid_hex));
    if (u.linked_known && !u.horizon_linked && op::IsRecorded(record, u.uid_hex)) {
        g_signed_in.Set(op::FormatRecord(op::Forget(std::move(record), u.uid_hex))); // unlinked meanwhile
    }
    return mark;
}

void ConsoleLink(const AccountUid& uid) {
    // ponytail: EnsureNetworkServiceAccountAvailable is what games call for an unlinked profile;
    // not checked on a console yet. If it fails, the box gives the System Settings steps.
    PselUiSettings ui{};
    auto rc = pselUiCreate(&ui, PselUiMode_EnsureNetworkServiceAccountAvailable);
    if (R_SUCCEEDED(rc)) {
        ui.settings.invalid_uid_list[0] = uid;
        AccountUid out{};
        rc = pselUiShow(&ui, &out);
    }
    App::ResetTouchAfterApplet();
    if (R_FAILED(rc)) {
        if (!IsCancel(rc)) {
            PushManualSteps(rc);
        }
        return;
    }
    // remembered so that the account list can mark the profile as OpenPak
    g_signed_in.Set(op::FormatRecord(op::Remember(op::ParseRecord(g_signed_in.Get()), account_link::UidHex(uid))));
}

// The Users page: a profile is made there, and its options carry "Sign in to OpenPak".
void OpenUsers() {
    // without OpenPak loaded on this boot, the link screen would go to Nintendo
    if (!op::Active() || op::RestartNeeded()) {
        SwitchOnFirst();
        return;
    }
    App::Push<menu::users::Menu>();
}

} // namespace

auto IsSignedIn(const account_link::User& u) -> bool {
    return op::kEnabled && MarkOf(u) == op::AccountMark::OpenPak;
}

void SignInProfile(const account_link::User& u, const std::function<void()>& done) {
    if (!op::Active() || op::RestartNeeded()) {
        SwitchOnFirst();
        return;
    }
    if (const auto m = MarkOf(u); !op::CanSignIn(m)) {
        App::Push<OptionBox>(MarkText(m) + ".", "OK"_i18n);
        return;
    }
    ConsoleLink(u.uid);
    done();
}

void PushGuide() {
    App::Push<OptionBox>(
        "Online play on OpenPak needs a free OpenPak account.\n"
        "No account yet: scan the code and sign up on the phone.\n"
        "Then select Sign in: Users opens. Create a new profile if needed, select it and choose Sign in to OpenPak."_i18n,
        "Later"_i18n, "Sign in"_i18n, 1,
        [](auto op) {
            if (op && *op == 1) {
                OpenUsers();
            }
        }, CreateQrImage(op::kSignUpUrl), true);
}

auto RemindAccount() -> bool {
    if (!op::Active() || op::RestartNeeded() || g_no_reminder.Get() || !op::ParseRecord(g_signed_in.Get()).empty()) {
        return false;
    }
    App::Push<OptionBox>(
        "OpenPak is on. Create an OpenPak account (scan the code) and a new user profile for it.\n"
        "Then open Users, select the profile and choose Sign in to OpenPak."_i18n,
        "Later"_i18n, "Open Users"_i18n, 1,
        [](auto op) {
            if (op && *op == 1) {
                App::Push<menu::users::Menu>();
                return;
            }
            App::Push<OptionBox>(
                "You can sign in later: Kefir Settings → OpenPak → OpenPak account."_i18n,
                "Close"_i18n, "Don't remind again"_i18n, 0,
                [](auto op) {
                    if (op && *op == 1) {
                        g_no_reminder.Set(true);
                    }
                });
        }, CreateQrImage(op::kSignUpUrl), true);
    return true;
}

} // namespace sphaira::ui::openpak_link
