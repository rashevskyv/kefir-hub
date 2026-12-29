// Reload of kaiHEN without a console restart (Switch 2 build only), as ouncebrew/kaihen-updater does it.
// Command numbers and layouts: libkaihen/include/kaihen/protocol.h (ISC) of ouncebrew/kaihen, PR #65.
#include "kaihen_update.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"

#include <switch.h>
#include <memory>

extern "C" u32 __nx_applet_exit_mode;

namespace sphaira::kaihen_update {
namespace {

constexpr u32 RO_GET_HOMEBREW_SESSION = 65004;
constexpr u32 HEN_GET_LAYEREDFS_STATUS = 24;
constexpr u32 HEN_GET_RELOAD_STATUS = 105;
constexpr u32 HEN_CANCEL_RELOAD = 106;
constexpr u32 HEN_RELOAD_FROM_APPLICATION = 107;

enum Phase : u32 { Phase_None, Phase_Waiting, Phase_Running, Phase_Failed, Phase_Plugins, Phase_Finished };
constexpr u32 STAGE_REPLACE_RO = 9; // with Phase_Finished: the old RO still runs

struct ReloadStatus {
    u32 phase;
    u32 stage;
    Result result;
    u32 reload_count;
    u32 plugins_started;
    u32 plugins_failed;
};
static_assert(sizeof(ReloadStatus) == 24);

struct LayeredFsStatus {
    u32 phase; // 10 ready, 13 disabled
    Result result;
    u64 detail; // when disabled: 1 = the user turned it off in kaihen.ini
};
static_assert(sizeof(LayeredFsStatus) == 16);

struct Outcome {
    bool old_gone{}; // the old HEN has exited, and with it the service manager this process had from it
    bool mods_off{}; // the new one runs without LayeredFS
};

constexpr u64 BEGIN_TIMEOUT_NS = 15'000'000'000ULL; // HEN waits for other applications to close
constexpr u64 RELOAD_TIMEOUT_NS = 120'000'000'000ULL;

// hbloader gives every NRO RO's session as the "ldr:ro" override; RO hands out HEN sessions on it.
auto OpenHen(Service* out) -> Result {
    const Handle override = smGetServiceOverride(smEncodeName("ldr:ro"));
    R_UNLESS(override != INVALID_HANDLE, MAKERESULT(Module_Libnx, LibnxError_NotFound));
    Service ro;
    serviceCreate(&ro, override);
    ro.own_handle = 0;

    Handle session = INVALID_HANDLE;
    const u64 pid_placeholder = 0;
    R_TRY(serviceDispatchIn(&ro, RO_GET_HOMEBREW_SESSION, pid_placeholder,
        .in_send_pid = true,
        .out_handle_attrs = { SfOutHandleAttr_HipcCopy },
        .out_handles = &session));
    serviceCreate(out, session);
    R_SUCCEED();
}

auto GetStatus(Service* s, ReloadStatus& out) -> Result {
    return serviceDispatchOut(s, HEN_GET_RELOAD_STATUS, out);
}

auto DoReload(ui::ProgressBox* pbox, Outcome& outcome) -> Result {
    constexpr Result FAILED = MAKERESULT(Module_Libnx, LibnxError_BadInput);

    Service hen;
    R_TRY(OpenHen(&hen));
    ON_SCOPE_EXIT(serviceClose(&hen));

    // HOME stops this process half way, and nobody follows the reload then.
    appletBeginBlockingHomeButtonShortAndLongPressed(0);
    ON_SCOPE_EXIT(appletEndBlockingHomeButtonShortAndLongPressed());

    Handle session = INVALID_HANDLE;
    R_TRY(serviceDispatch(&hen, HEN_RELOAD_FROM_APPLICATION,
        .out_handle_attrs = { SfOutHandleAttr_HipcCopy },
        .out_handles = &session));
    // by hand: serviceCreate() asks the new HEN for its buffer size and waits for it
    Service next{};
    next.session = session;
    next.own_handle = 1;
    ON_SCOPE_EXIT(svcCloseHandle(next.session));

    // the old HEN answers until it exits
    ReloadStatus status{};
    const auto start = armGetSystemTick();
    while (R_SUCCEEDED(GetStatus(&hen, status))) {
        if (status.phase == Phase_None || status.phase == Phase_Failed) {
            log_write("[kaiHEN] reload failed: stage %u result 0x%X\n", status.stage, status.result);
            return R_FAILED(status.result) ? status.result : FAILED;
        }
        // only a reload that has changed nothing yet can be withdrawn
        if (status.phase == Phase_Waiting &&
            (pbox->ShouldExit() || armTicksToNs(armGetSystemTick() - start) > BEGIN_TIMEOUT_NS) &&
            R_SUCCEEDED(serviceDispatch(&hen, HEN_CANCEL_RELOAD))) {
            return FAILED;
        }
        svcSleepThread(50'000'000);
    }
    outcome.old_gone = true;
    // the next program cannot run in this process: from here on every exit goes to the HOME Menu
    __nx_applet_exit_mode = 1;

    // only the new HEN answers from here on; a request waits until it has started
    // ponytail: the timeout is for a new HEN that answers. One that never starts holds the request:
    // the POWER button restarts the console, a watchdog thread if that is ever reported.
    Result rc;
    while (R_SUCCEEDED(rc = GetStatus(&next, status)) && status.phase != Phase_Finished && status.phase != Phase_Failed) {
        R_UNLESS(armTicksToNs(armGetSystemTick() - start) < RELOAD_TIMEOUT_NS, FAILED);
        svcSleepThread(50'000'000);
    }
    R_TRY(rc);
    log_write("[kaiHEN] reloaded: phase %u stage %u result 0x%X, plugins %u/%u failed\n",
        status.phase, status.stage, status.result, status.plugins_started, status.plugins_failed);
    R_UNLESS(status.phase == Phase_Finished && status.stage != STAGE_REPLACE_RO,
        R_FAILED(status.result) ? status.result : FAILED);

    LayeredFsStatus fs_status{};
    outcome.mods_off = R_FAILED(serviceDispatchOut(&next, HEN_GET_LAYEREDFS_STATUS, fs_status)) ||
        (fs_status.phase != 10 && !(fs_status.phase == 13 && fs_status.detail == 1));
    R_SUCCEED();
}

} // namespace

auto HenCanReload() -> bool {
    Service hen;
    if (R_FAILED(OpenHen(&hen))) {
        return false;
    }
    ReloadStatus status{};
    const auto rc = GetStatus(&hen, status); // an older HEN answers "unknown command"
    serviceClose(&hen);
    return R_SUCCEEDED(rc);
}

void Reload() {
    auto outcome = std::make_shared<Outcome>();
    App::Push<ui::ProgressBox>(0, "Reloading kaiHEN"_i18n, "kaiHEN", [outcome](auto pbox) -> Result {
        return DoReload(pbox, *outcome);
    }, [outcome](Result rc) {
        if (!outcome->old_gone) {
            App::PushErrorBox(rc, "kaiHEN did not reload. Restart the console to use the new version."_i18n);
            return;
        }
        std::string text = R_SUCCEEDED(rc)
            ? "kaiHEN is reloaded. The Hub closes now. Open it again from the HOME Menu."_i18n
            : "kaiHEN did not reload. The Hub closes now. Restart the console."_i18n;
        if (R_SUCCEEDED(rc) && outcome->mods_off) {
            text += "\n\n" + "Mods are off until you restart the console."_i18n;
        }
        App::Push<ui::OptionBox>(text, "OK"_i18n, [](auto) { App::Exit(); });
    });
}

} // namespace sphaira::kaihen_update
