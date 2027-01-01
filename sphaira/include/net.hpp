#pragma once

#include <functional>
#include <string>
#include <switch.h>

namespace sphaira::net {

// Network gate.
//
// Everything that needs the network (downloads, the web server, WebDAV) used to
// fail with whatever raw result nifm or curl returned, which showed up as an
// error code the user cannot act on. Nothing in a "0x2586E" tells you that the
// console simply has wi-fi turned off.
//
// So: ask nifm to bring the connection up first, and only if that fails say --
// in plain words -- that the internet is off. Entries that cannot work offline
// are drawn greyed out, and pressing one runs the same gate.

// true when the console currently has an ip. this is what the status header in
// MenuBase calls connected; nifmGetInternetConnectionStatus is stricter and
// never reports Connected on a console kept off nintendo's servers.
auto IsConnected() -> bool;

// same test, without ipc while the status poller runs. safe to call from Draw().
auto IsConnectedCached() -> bool;
// the ip from the same copy (0 when offline): for per-second checks on the main thread.
auto CurrentIpCached() -> u32;

// What the status header shows. A background thread asks nifm once a second and the ui only
// reads the copy: on 2026-12-04 nifm answered once in 3-60 minutes after a wake, and the
// per-second ipc from Draw() froze the Hub screen for 8 hours (all zero until the first answer).
struct LinkStatus {
    u32 ip{};
    NifmInternetConnectionType type{};
    u32 strength{};
    NifmInternetConnectionStatus status{};
    std::string ssid{}; // empty for ethernet / no connection
    bool wifi_off{}; // no address, and wireless comms are off (flight mode, or Wi-Fi switched off)
};
void StartStatusPoller();
void StopStatusPoller(); // before nifmExit
auto GetLinkStatus() -> LinkStatus;

// best effort connect: turns wireless comms back on when airplane mode is the
// only thing in the way (needs nifm:a, see main.cpp) and asks nifm to bring the
// configured network up, then waits for an ip. blocks for up to timeout_ms, so
// call it from a worker thread. cancelled() is polled while waiting.
// (nullptr, not {}: same empty std::function, but the graph's parser stops at a braced default.)
auto TryConnect(u64 timeout_ms, const std::function<bool()>& cancelled = nullptr) -> bool;

// the gate itself. runs on_connected right away when there already is a
// connection; otherwise tries to connect behind a progress box and either runs
// the callback or explains that the internet is off, with a retry.
void RequireConnection(std::function<void()> on_connected);

// the plain-words popup on its own, for callers that already know they failed.
// on_retry, when set, is offered as the second button.
void ShowNoConnectionPopup(std::function<void()> on_retry = {});

// the text used by that popup. also used to rewrite network errors that would
// otherwise reach the user as a result code.
auto NoConnectionMessage() -> std::string;

// the console is offline because Wi-Fi is off. no ipc while the status poller runs.
auto IsWifiOff() -> bool;
// for a line that says "offline": "Wi-Fi is turned off." when that is why, else `other`.
auto OfflineLine(std::string other) -> std::string;
// call it after a transfer or a connection failed: tells the user that Wi-Fi is off.
void NotifyIfWifiOff();

// true when rc is a failure that "the console is offline" fully explains.
auto IsOfflineError(Result rc) -> bool;

// A sleep takes the network interface down with it, and a socket bound before
// the sleep survives the wake as a valid fd that no longer receives anything:
// the server looks healthy from here and is unreachable from the network. This
// counter is bumped from the applet hooks whenever that may have happened (wake
// from sleep, switch back from another applet), and by the status poller when the
// network comes back or changes. Servers keep their own copy of it and re-listen
// when it moves.
void NotifyResume();
auto ResumeGeneration() -> u32;

// closes the nifm request held open for the connection, if any.
void Exit();

} // namespace sphaira::net
