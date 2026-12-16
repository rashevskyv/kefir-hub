// OpenPak account box. The account itself is entered on the console's own screen, never in Kefir Hub.

#include "ui/openpak_link_box.hpp"

#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/menus/settings_menu.hpp"

#include "account/account_link.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "openpak_accounts.hpp"
#include "openpak_account.hpp"
#include "openpak_apply.hpp"
#include "option.hpp"
#include "ui/menus/users_menu.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "web.hpp"

#include <switch.h>

#include <cstddef>
#include <cstring>
#include <initializer_list>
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
        "Kefir Hub switches on OpenPak on the emuMMC and restarts the console. After the restart, select Link a profile again."_i18n,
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

auto IsLinked(const AccountUid& uid) -> bool {
    for (const auto& u : account_link::ListUsers()) {
        if (u.uid_hex == account_link::UidHex(uid)) {
            return u.linked_known && u.horizon_linked;
        }
    }
    return false;
}

static_assert(sizeof(PselUiSettings) == 0xA0);
static_assert(offsetof(PselUiSettings, settings.invalid_uid_list) == 8);

// GUESS: size of the work memory for the floating request. Must be page-aligned. If step 210 fails,
// try 0x80000 and 0x200000 before you drop this path.
constexpr size_t kWorkSize = 0x100000;

constexpr u64 kAsyncTimeoutNs = 90'000'000'000ULL; // network registration; calibrate on a console
constexpr u64 kCancelTimeoutNs = 15'000'000'000ULL;

// Waits for an IAsyncContext and returns its result. The context is closed here.
Result FinishAsync(Service* ctx) {
    Handle h = INVALID_HANDLE;
    Result rc = serviceDispatch(ctx, 0, // GetSystemEvent
        .out_handle_attrs = { SfOutHandleAttr_HipcCopy },
        .out_handles = &h);
    log_write("[acclink] async GetSystemEvent: 0x%X\n", rc);
    if (R_SUCCEEDED(rc)) {
        Event ev{};
        eventLoadRemote(&ev, h, false); // manual clear, as the SDK attaches it
        rc = waitSingle(waiterForEvent(&ev), kAsyncTimeoutNs);
        log_write("[acclink] async wait: 0x%X\n", rc);
        if (rc == KERNELRESULT(TimedOut)) {
            const Result crc = serviceDispatch(ctx, 1); // Cancel
            const Result wrc = waitSingle(waiterForEvent(&ev), kCancelTimeoutNs);
            log_write("[acclink] async Cancel: 0x%X, wait after cancel: 0x%X\n", crc, wrc);
        }
        eventClose(&ev);
    }

    u8 done = 0;
    Result drc = serviceDispatchOut(ctx, 2, done); // HasDone
    if (R_FAILED(rc) && rc != KERNELRESULT(TimedOut)) {
        // The event did not work (bad handle?). The registration still runs: poll, do not cancel.
        log_write("[acclink] async: event path failed, polling HasDone\n");
        for (u64 waited = 0; R_SUCCEEDED(drc) && !done && waited < kAsyncTimeoutNs; waited += 100'000'000ULL) {
            svcSleepThread(100'000'000ULL);
            drc = serviceDispatchOut(ctx, 2, done);
        }
        if (done) {
            rc = 0;
        }
    }
    const Result res = serviceDispatch(ctx, 3);          // GetResult
    log_write("[acclink] async HasDone: 0x%X done=%u, GetResult: 0x%X\n", drc, done, res);
    serviceClose(ctx);
    return R_FAILED(rc) ? rc : res;
}

// The server unmaps the work memory after the request closes. Free it only when it is ours again.
void ReleaseWorkMemory(TransferMemory* t) {
    tmemCloseHandle(t); // no-op when already closed
    for (int i = 0; i < 300; i++) { // 3 s
        MemoryInfo mi{};
        u32 pi = 0;
        if (R_SUCCEEDED(svcQueryMemory(&mi, &pi, (u64)t->src_addr)) && (mi.perm & Perm_Rw) == Perm_Rw) {
            tmemClose(t); // frees src_addr
            return;
        }
        svcSleepThread(10'000'000);
    }
    // ponytail: leak 1 MiB instead of freeing memory the account process still maps (that would crash the heap).
    log_write("[acclink] work memory still locked: leaked %zu bytes\n", t->size);
}

// The system link flow for an existing profile (mode 8 + the registration request).
// Path under test: floating registration request + psel mode 8 + cmd 103.
Result LinkExistingProfile(AccountUid uid) {
    Service accsu{};
    Result rc = smGetService(&accsu, "acc:su");
    log_write("[acclink] open acc:su: 0x%X\n", rc);
    if (R_FAILED(rc)) {
        return rc;
    }

    TransferMemory tmem{};
    rc = tmemCreate(&tmem, kWorkSize, Perm_None); // CONFIRMED permission 0; GUESS size
    log_write("[acclink] tmemCreate(0x%zX): 0x%X\n", kWorkSize, rc);
    if (R_FAILED(rc)) {
        serviceClose(&accsu);
        return rc;
    }

    Service req{};
    const u32 size = (u32)kWorkSize;
    rc = serviceDispatchIn(&accsu, 210, size, // CreateFloatingRegistrationRequest
        .in_num_handles = 1,
        .in_handles = { tmem.handle }, // libnx sends in-handles as copy handles
        .out_num_objects = 1,
        .out_objects = &req);
    log_write("[acclink] cmd 210 CreateFloatingRegistrationRequest: 0x%X\n", rc);
    tmemCloseHandle(&tmem); // CONFIRMED: the SDK closes its handle here, success or not
    const bool have_req = R_SUCCEEDED(rc);

    if (have_req) {
        u8 session_id[0x10]{};
        rc = serviceDispatchOut(&req, 0, session_id); // GetSessionId
        log_write("[acclink] GetSessionId: 0x%X\n", rc);

        if (R_SUCCEEDED(rc)) {
            PselUiSettings ui{};
            rc = pselUiCreate(&ui, PselUiMode_IntroduceExternalNetworkServiceAccountForRegistration); // mode 8
            if (R_SUCCEEDED(rc)) {
                // CONFIRMED: session id at offset 8, the rest zero
                std::memcpy(&ui.settings.invalid_uid_list[0], session_id, sizeof(session_id));
                rc = pselUiShow(&ui, nullptr);
            }
            log_write("[acclink] psel mode 8: 0x%X\n", rc); // "Later"/cancel arrives here as a failure: nothing is registered
        }

        if (R_SUCCEEDED(rc)) {
            u64 nsa_id = 0; // diagnostic: shows whether the applet filled the request
            const Result irc = serviceDispatchOut(&req, 12, nsa_id); // GetAccountId
            log_write("[acclink] GetAccountId: 0x%X id=%016llX\n", irc, (unsigned long long)nsa_id);

            Service ctx{};
            rc = serviceDispatchIn(&req, 103, uid, // RegisterNetworkServiceAccountWithUidAsync. GUESS for an existing profile
                .out_num_objects = 1,
                .out_objects = &ctx);
            log_write("[acclink] cmd 103 RegisterNetworkServiceAccountWithUidAsync: 0x%X\n", rc);
            if (R_SUCCEEDED(rc)) {
                rc = FinishAsync(&ctx);
                log_write("[acclink] register result: 0x%X\n", rc);
            }
        }
        serviceClose(&req); // before the work memory
    }

    ReleaseWorkMemory(&tmem);
    serviceClose(&accsu);
    return rc;
}


void ConsoleLink(const AccountUid& uid, const std::string& name, const std::string& handle) {
    const auto rc = LinkExistingProfile(uid);
    App::ResetTouchAfterApplet();
    log_write("[openpak] link screen: 0x%X, linked %d\n", rc, IsLinked(uid));
    if (R_FAILED(rc)) {
        if (!IsCancel(rc)) {
            PushManualSteps(rc);
        }
        return;
    }
    // remembered so that the account list can mark the profile as OpenPak
    if (IsLinked(uid)) {
        g_signed_in.Set(op::FormatRecord(op::Remember(op::ParseRecord(g_signed_in.Get()), account_link::UidHex(uid))));
        op::AccountRememberProfile(account_link::UidHex(uid), name, handle);
    }
}

// the %s places of a translated text, filled in order
auto Fill(std::string text, std::initializer_list<std::string> values) -> std::string {
    size_t pos{};
    for (const auto& v : values) {
        pos = text.find("%s", pos);
        if (pos == std::string::npos) {
            break;
        }
        text.replace(pos, 2, v);
        pos += v.size();
    }
    return text;
}

// one box, once per start: "Later" | "Don't remind again" | the one thing that is missing
void Remind(const std::string& text, const std::string& action, std::function<void()> go) {
    App::Push<OptionBox>(text, "Later"_i18n, "Don't remind again"_i18n, action, 2, [go = std::move(go)](auto op) {
        if (op && *op == 1) {
            g_no_reminder.Set(true);
        } else if (op && *op == 2) {
            go();
        }
    });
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

void PushAccounts() {
    App::Push<menu::settings::OpenPakAccountsMenu>();
}

auto IsSignedIn(const account_link::User& u) -> bool {
    return op::kEnabled && MarkOf(u) == op::AccountMark::OpenPak;
}

void CreateAccount() {
    App::Push<OptionBox>(
        "Create an OpenPak account: scan the code with a phone, or open the sign-up page in the console's browser."_i18n,
        "Close"_i18n, "Open browser"_i18n, 1,
        [](auto op) {
            if (!op || *op != 1) {
                return;
            }
            if (const auto rc = WebShow(op::kSignUpUrl); R_FAILED(rc) && !App::IsApplet()) { // applet mode has its own box
                App::PushErrorBox(rc, "Could not open the browser. Open openpak.org/register on your phone."_i18n);
            }
            App::ResetTouchAfterApplet();
        }, CreateQrImage(op::kSignUpUrl), true);
}

void LinkProfile(const account_link::User& u, const std::function<void()>& done) {
    if (!op::Active() || op::RestartNeeded()) {
        SwitchOnFirst();
        return;
    }
    if (const auto m = MarkOf(u); !op::CanSignIn(m)) {
        App::Push<OptionBox>(MarkText(m) + ".", "OK"_i18n);
        return;
    }
    const auto accounts = op::Accounts();
    if (accounts.empty()) {
        App::Push<OptionBox>(
            "Add an OpenPak account first: Kefir Settings → OpenPak → Accounts."_i18n,
            "Close"_i18n, "Accounts"_i18n, 1,
            [](auto op) {
                if (op && *op == 1) {
                    PushAccounts();
                }
            });
        return;
    }
    // the system's own screen asks for the account; Hub records the one chosen here for this profile
    const auto start = [uid = u.uid, name = u.nickname, done](const std::string& handle) {
        const auto text = Fill("On the next screen the console asks for the e-mail and password. Enter the account %s. Kefir Hub cannot see which account you enter; it records %s for this profile."_i18n, {handle, handle});
        App::Push<OptionBox>(text, "Cancel"_i18n, "Link to OpenPak"_i18n, 1, [uid, name, handle, done](auto op) {
            if (op && *op == 1) {
                ConsoleLink(uid, name, handle);
                done();
            }
        });
    };
    if (accounts.size() == 1) {
        start(accounts[0].info.handle);
        return;
    }
    std::vector<std::string> labels;
    std::vector<std::string> handles;
    for (const auto& a : accounts) {
        labels.push_back(a.info.handle + (a.info.email.empty() ? "" : " (" + a.info.email + ")"));
        handles.push_back(a.info.handle);
    }
    App::Push<PopupList>("Link to which account?"_i18n, labels, [handles, start](auto index) {
        if (index && *index >= 0 && static_cast<size_t>(*index) < handles.size()) {
            start(handles[*index]);
        }
    });
}

void PushGuide() {
    if (op::Accounts().empty()) {
        PushAccounts();
        return;
    }
    OpenUsers();
}

// Silent when a profile is already linked to OpenPak. Otherwise it names what is missing and does it from the box.
auto RemindAccount() -> bool {
    if (!op::Active() || op::RestartNeeded() || g_no_reminder.Get()) {
        return false;
    }
    std::vector<account_link::User> free; // profiles that can be linked now
    for (const auto& u : account_link::ListUsers()) {
        const auto mark = MarkOf(u);
        if (mark == op::AccountMark::OpenPak || mark == op::AccountMark::OpenPakUnread) {
            return false;
        }
        if (op::CanSignIn(mark)) {
            free.push_back(u);
        }
    }

    const auto accounts = op::Accounts();
    if (accounts.empty()) {
        Remind("OpenPak is on. To play online, add an OpenPak account."_i18n, "Accounts"_i18n, [](){ PushAccounts(); });
    } else if (free.empty()) {
        Remind("OpenPak is on, but every user profile is linked to another account. Unlink one or create a new profile to play online."_i18n,
            "Users"_i18n, [](){ OpenUsers(); });
    } else if (free.size() == 1 && accounts.size() == 1) {
        // nothing to choose: this box is the confirmation, the console's screen comes next
        const auto u = free.front();
        const auto handle = accounts.front().info.handle;
        Remind(Fill("OpenPak is on. Link the profile %s to your OpenPak account %s to play online. The console asks for the e-mail and password on the next screen."_i18n, {u.nickname, handle}),
            "Link to OpenPak"_i18n, [u, handle](){ ConsoleLink(u.uid, u.nickname, handle); });
    } else {
        Remind("OpenPak is on, but no user profile is linked to it. Link one to play online."_i18n, "Link to OpenPak"_i18n, [free](){
            if (free.size() == 1) {
                LinkProfile(free.front(), [](){});
                return;
            }
            std::vector<std::string> names;
            for (const auto& u : free) {
                names.push_back(u.nickname);
            }
            App::Push<PopupList>("Link a profile"_i18n, names, [free](auto index) {
                if (index && *index >= 0 && static_cast<size_t>(*index) < free.size()) {
                    LinkProfile(free[*index], [](){});
                }
            });
        });
    }
    return true;
}

} // namespace sphaira::ui::openpak_link
