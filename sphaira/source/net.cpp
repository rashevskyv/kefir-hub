#include "net.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "direct_link.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/types.hpp"

#include <algorithm>
#include <atomic>
#include <mutex>

namespace sphaira::net {
namespace {

// how long the gate waits for an ip after asking nifm to connect. long enough
// for a wi-fi association plus dhcp, short enough that a console with no known
// network in reach does not look hung.
constexpr u64 CONNECT_TIMEOUT_MS = 10'000;
constexpr u64 POLL_INTERVAL_NS = 250'000'000;

// nifm request kept open for as long as sphaira runs: it is what tells the os
// that we want the network up. created lazily, on the first gate that finds the
// console offline.
NifmRequest g_request{};
bool g_request_open{}; // guarded by g_mutex
std::mutex g_mutex{};

// IsConnectedCached() is called once per entry per frame while drawing a menu,
// so the ipc behind it is rate limited. TryConnect() workers clear g_cache_valid
// while the main thread reads the cache, so the flags are atomic.
TimeStamp g_cache_ts{}; // main thread only (IsConnectedCached)
std::atomic<bool> g_cache_value{};
std::atomic<bool> g_cache_valid{};

// see NotifyResume() in the header.
std::atomic<u32> g_resume_generation{};

// an address from a lan adapter beats the switch: only a console with none counts.
auto ReadWifiOff(u32 ip) -> bool {
    bool on{true};
    return !ip && R_SUCCEEDED(nifmIsWirelessCommunicationEnabled(&on)) && !on;
}

// status poller, see LinkStatus in the header.
constexpr u64 STATUS_INTERVAL_NS = 1'000'000'000;
constexpr u64 SSID_INTERVAL_S = 5; // the profile fetch is a heavier ipc than the rest
Thread g_status_thread{};
UEvent g_status_wake{};
std::atomic<bool> g_status_stop{};
std::atomic<bool> g_status_running{}; // written by Start/Stop on the main thread
std::mutex g_status_mutex{};
LinkStatus g_status{}; // guarded by g_status_mutex

void StatusThreadFunc(void*) {
    std::string ssid{};
    TimeStamp ssid_ts{};
    bool first = true;
    u32 last_ip{};
    nifmGetCurrentIpAddress(&last_ip);

    while (!g_status_stop) {
        LinkStatus s{};
        nifmGetInternetConnectionStatus(&s.type, &s.strength, &s.status);
        nifmGetCurrentIpAddress(&s.ip);

        if (!s.ip || s.type != NifmInternetConnectionType_WiFi) {
            ssid.clear();
        } else if (first || ssid_ts.GetSeconds() >= SSID_INTERVAL_S) {
            ssid.clear();
            NifmNetworkProfileData profile{};
            if (R_SUCCEEDED(nifmGetCurrentNetworkProfile(&profile))) {
                auto& wireless = profile.wireless_setting_data;
                const auto len = std::min<size_t>(wireless.ssid_len, sizeof(wireless.ssid) - 1);
                ssid.assign(wireless.ssid, len);
            }
            ssid_ts.Update();
            first = false;
        }
        s.ssid = ssid;
        s.wifi_off = ReadWifiOff(s.ip);

        // before the new state is visible: a server that sees the address must see that its socket is dead.
        if (s.ip && s.ip != last_ip) {
            NotifyResume();
        }
        last_ip = s.ip;

        {
            std::scoped_lock lock{g_status_mutex};
            g_status = std::move(s);
        }

        direct_link::Tick();
        waitSingle(waiterForUEvent(&g_status_wake), STATUS_INTERVAL_NS);
    }
}

// airplane mode can only be cleared from nifm:a / nifm:s. sphaira asks for
// nifm:a on boot and falls back to nifm:u (see main.cpp), so on the fallback
// path this simply fails and the gate moves on to the request below.
void TryEnableWireless() {
    bool enabled{};
    if (R_FAILED(nifmIsWirelessCommunicationEnabled(&enabled))) {
        return;
    }

    if (enabled) {
        return;
    }

    const auto rc = nifmSetWirelessCommunicationEnabled(true);
    log_write("[NET] airplane mode was on, enabling wireless: 0x%X\n", R_VALUE(rc));
    if (R_SUCCEEDED(rc)) {
        App::Notify("Wi-Fi was off. The Hub turned it on."_i18n);
    }
}

} // namespace

auto IsConnected() -> bool {
    u32 ip{};
    if (R_FAILED(nifmGetCurrentIpAddress(&ip))) {
        return false;
    }

    return ip != 0;
}

auto IsConnectedCached() -> bool {
    if (g_status_running) {
        return GetLinkStatus().ip != 0;
    }

    if (!g_cache_valid || g_cache_ts.GetMs() >= 1000) {
        g_cache_value = IsConnected();
        g_cache_valid = true;
        g_cache_ts.Update();
    }

    return g_cache_value;
}

auto CurrentIpCached() -> u32 {
    if (g_status_running) {
        return GetLinkStatus().ip;
    }
    u32 ip{};
    nifmGetCurrentIpAddress(&ip);
    return ip;
}

auto TryConnect(u64 timeout_ms, const std::function<bool()>& cancelled) -> bool {
    if (IsConnected()) {
        return true;
    }

    std::scoped_lock lock{g_mutex};

    // another thread may have connected while we waited on the lock.
    if (IsConnected()) {
        return true;
    }

    TryEnableWireless();

    if (!g_request_open) {
        if (const auto rc = nifmCreateRequest(&g_request, true); R_FAILED(rc)) {
            log_write("[NET] nifmCreateRequest failed: 0x%X\n", R_VALUE(rc));
        } else {
            g_request_open = true;
        }
    }

    if (g_request_open) {
        // submit rather than submit-and-wait: the wait has no timeout and would
        // pin the worker thread for as long as the os keeps retrying.
        if (const auto rc = nifmRequestSubmit(&g_request); R_FAILED(rc)) {
            log_write("[NET] nifmRequestSubmit failed: 0x%X\n", R_VALUE(rc));
        }
    }

    TimeStamp ts{};
    while (ts.GetMs() < timeout_ms) {
        if (cancelled && cancelled()) {
            break;
        }

        if (IsConnected()) {
            g_cache_valid = false;
            return true;
        }

        svcSleepThread(POLL_INTERVAL_NS);
    }

    g_cache_valid = false;
    return IsConnected();
}

auto IsWifiOff() -> bool {
    if (g_status_running) {
        return GetLinkStatus().wifi_off;
    }
    u32 ip{};
    nifmGetCurrentIpAddress(&ip);
    return ReadWifiOff(ip);
}

auto OfflineLine(std::string other) -> std::string {
    return IsWifiOff() ? "Wi-Fi is turned off."_i18n : std::move(other);
}

void NotifyIfWifiOff() {
    // a screen asks for many files at a time: one message in 10 seconds.
    static std::atomic<u64> last_ns{};
    if (!IsWifiOff()) {
        return;
    }

    const auto now = armTicksToNs(armGetSystemTick());
    auto last = last_ns.load();
    if ((last && now - last < 10'000'000'000ULL) || !last_ns.compare_exchange_strong(last, now)) {
        return;
    }

    App::Notify("Wi-Fi is turned off."_i18n);
}

auto NoConnectionMessage() -> std::string {
    if (IsWifiOff()) {
        return "Wi-Fi is turned off on the console.\n\n"
            "Turn it on (or plug in a LAN adapter), then try again."_i18n;
    }

    return "There is no internet connection.\n\n"
        "Turn on Wi-Fi (or plug in a LAN adapter) in the console's System Settings, then try again."_i18n;
}

auto IsOfflineError(Result rc) -> bool {
    if (R_SUCCEEDED(rc)) {
        return false;
    }

    if (rc == Result_NetNoConnection || R_MODULE(rc) == Module_Nifm) {
        return true;
    }

    // these all mean "a transfer did not happen". being offline explains them
    // completely, but only while we actually are offline -- the same codes come
    // up for a dead server or a bad url on a perfectly connected console.
    switch (rc) {
        case Result_CurlFailedEasyInit:
        case Result_CurlResolveHost:
        case Result_CurlTimeout:
        case Result_AppFailedMusicDownload:
        case Result_AppstoreFailedZipDownload:
        case Result_GhdlFailedToDownloadAsset:
        case Result_GhdlFailedToDownloadAssetJson:
        case Result_ThemezerFailedToDownloadTheme:
        case Result_ThemezerFailedToDownloadThemeMeta:
        case Result_MainFailedToDownloadUpdate:
        case Result_GameUpdatesListDownload:
        case Result_DumpFailedNetworkUpload:
            return !IsConnected();
    }

    return false;
}

void ShowNoConnectionPopup(std::function<void()> on_retry) {
    if (!on_retry) {
        App::Push<ui::OptionBox>(NoConnectionMessage(), "OK"_i18n);
        return;
    }

    App::Push<ui::OptionBox>(
        NoConnectionMessage(), "Back"_i18n, "Try again"_i18n, 1,
        [on_retry = std::move(on_retry)](auto op_index) {
            if (op_index && *op_index) {
                on_retry();
            }
        }
    );
}

void RequireConnection(std::function<void()> on_connected) {
    if (!on_connected) {
        return;
    }

    if (IsConnected()) {
        on_connected();
        return;
    }

    App::Push<ui::ProgressBox>(
        0,
        "Network"_i18n,
        "Connecting..."_i18n,
        [](ui::ProgressBox* pbox) -> Result {
            pbox->NewTransferForce("Waiting for the console to connect..."_i18n);
            if (TryConnect(CONNECT_TIMEOUT_MS, [pbox](){ return pbox->ShouldExit(); })) {
                R_SUCCEED();
            }

            // a cancel is the user's answer, not a failure to explain.
            R_TRY(pbox->ShouldExitResult());
            R_THROW(Result_NetNoConnection);
        },
        [on_connected = std::move(on_connected)](Result rc) {
            if (R_SUCCEEDED(rc)) {
                on_connected();
            } else if (rc != Result_TransferCancelled) {
                ShowNoConnectionPopup([on_connected](){
                    RequireConnection(on_connected);
                });
            }
        }
    );
}

void NotifyResume() {
    g_resume_generation++;
}

auto ResumeGeneration() -> u32 {
    return g_resume_generation;
}

void StartStatusPoller() {
    if (g_status_running) {
        return;
    }

    g_status_stop = false;
    ueventCreate(&g_status_wake, true);
    if (R_FAILED(threadCreate(&g_status_thread, StatusThreadFunc, nullptr, nullptr, 1024 * 32, PRIO_PREEMPTIVE, -2))) {
        log_write("[NET] failed to create status thread\n");
        return;
    }
    if (R_FAILED(threadStart(&g_status_thread))) {
        threadClose(&g_status_thread);
        log_write("[NET] failed to start status thread\n");
        return;
    }
    g_status_running = true;
}

void StopStatusPoller() {
    if (!g_status_running) {
        return;
    }

    // waits for an ipc in flight: a stuck nifm delays the exit, but the thread must be gone before nifmExit.
    g_status_stop = true;
    ueventSignal(&g_status_wake);
    threadWaitForExit(&g_status_thread);
    threadClose(&g_status_thread);
    g_status_running = false;
}

auto GetLinkStatus() -> LinkStatus {
    std::scoped_lock lock{g_status_mutex};
    return g_status;
}

void Exit() {
    direct_link::Exit();
    std::scoped_lock lock{g_mutex};

    if (g_request_open) {
        nifmRequestClose(&g_request);
        g_request_open = false;
    }
}

} // namespace sphaira::net
