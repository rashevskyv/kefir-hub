#include "ui/menus/install_stream_menu_base.hpp"

#if ENABLE_NETWORK_INSTALL
#include "app.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "i18n.hpp"
#include "haze_helper.hpp"
#include "ftpsrv_helper.hpp"
#include "ui/menus/dbi_menu.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/dbi/install_queue_state.hpp"
#include "ui/menus/install_share.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "sd_bundle_rules.hpp"
#include "forwarder_auto_install.hpp"
#include "owo.hpp"
#include "evman.hpp"
#include <cstdio>
#include <cstring>
#include <vector>

namespace sphaira::ui::menu::stream {

std::atomic<int> INSTALL_STATE{InstallState_None};

std::shared_ptr<Stream> BackgroundInstaller::s_source{nullptr};
std::stop_source BackgroundInstaller::s_stop_source{};
std::atomic<bool> BackgroundInstaller::s_installing{false};
Mutex BackgroundInstaller::s_mutex{};

static Thread s_install_thread{};
static std::atomic<bool> s_install_thread_created{false}; // set by the transport thread that starts a worker, read on teardown

static void NotifyStartThroughGame() {
    App::Notify("Cannot install: Applet Mode has too little memory. Start any game while holding R and open Kefir Hub from there."_i18n);
}

#ifndef __SWITCH2__ // Switch 2: no forwarder install (see forwarder_auto::StartCheck)
static void InstallHubHomeIcon() {
    OwoConfig config{};
    if (!MakeHubForwarderConfig(config)) {
        return; // the error box says why
    }
    config.options = forwarder_auto::HubIconOptions();
    App::Push<ui::ProgressBox>(0, "Installing Forwarder"_i18n, config.name, [config](auto pbox) mutable -> Result {
        return App::Install(pbox, config);
    }, [](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Failed to install forwarder"_i18n);
            return;
        }
        App::PlaySoundEffect(SoundEffect_Install);
        App::Push<ui::OptionBox>("The Kefir Hub icon is on the HOME Menu now.\n\nPress HOME, open Kefir Hub from that icon and send the file again."_i18n, "OK"_i18n, [](auto){});
    });
}
#endif

// Applet Mode refused an install (UI thread). The way to all the memory is the Hub's HOME icon;
// a start through a game is the last resort.
static void TellAppletRefusal() {
#ifndef __SWITCH2__
    if (forwarder_auto::IsHubForwarderInstalled()) {
        App::Notify("Cannot install: Applet Mode has too little memory. Open Kefir Hub from its HOME Menu icon and send the file again."_i18n);
        return;
    }
    // asked once per run: an FTP client retries, and boxes must not pile up.
    static enum { NotAsked, Asking, Answered } s_offer;
    if (s_offer == Asking) {
        return;
    }
    if (s_offer == NotAsked) {
        s_offer = Asking;
        // the Hub installs no title into sysMMC by itself (ban risk), and only the user knows
        // whether sysMMC is their main system: ask.
        const bool emummc = App::IsEmummc();
        App::Push<ui::OptionBox>(
            emummc
                ? "Cannot install: Applet Mode has too little memory.\n\nAdd the Kefir Hub icon to the HOME Menu? Started from that icon, Kefir Hub has all the memory."_i18n
                : "Cannot install: Applet Mode has too little memory.\n\nDo you use this system (sysMMC) as your main one? If yes, Kefir Hub adds its icon to the HOME Menu. Started from that icon, it has all the memory.\n\nAnswer No if you keep sysMMC clean for online play."_i18n,
            emummc ? "Back"_i18n : "No"_i18n,
            emummc ? "Install"_i18n : "Yes"_i18n,
            0, [](auto op_index) {
                s_offer = Answered;
                if (op_index && *op_index) {
                    InstallHubHomeIcon();
                } else {
                    NotifyStartThroughGame();
                }
            });
        return;
    }
#endif
    NotifyStartThroughGame();
}

static void JoinInstallThread() {
    if (s_install_thread_created) {
        threadWaitForExit(&s_install_thread);
        threadClose(&s_install_thread);
        s_install_thread_created = false;
    }
}

void BackgroundInstaller::TeardownWorker() {
    // On exit a worker stuck in a system IPC must not hold the Hub open (the system then kills it).
    if (s_install_thread_created) {
        if (R_FAILED(waitSingle(waiterForThread(&s_install_thread), 5'000'000'000ULL))) {
            log_write("[BackgroundInstaller] worker did not exit in 5 s, leaving it\n");
            return;
        }
        JoinInstallThread();
    }
}

void BackgroundInstaller::RegisterMtpCallbacks() {
    static bool initialized = false;
    if (!initialized) {
        mutexInit(&s_mutex);
        initialized = true;
    }

    haze::InitInstallMode(
        [](const char* path) { return OnInstallStart(path, ui::menu::dbi::TransportOrigin::Mtp); },
        [](const void* buf, size_t size) { return OnInstallWrite(buf, size); },
        []() { OnInstallClose(); }
    );

    // FTP shares the same background installer, so dropping a file into the FTP
    // "install" folder works whether or not the FTP Install menu is open.
    ftpsrv::InitInstallMode(
        [](const char* path) { return OnInstallStart(path, ui::menu::dbi::TransportOrigin::Ftp); },
        [](const void* buf, size_t size) { return OnInstallWrite(buf, size); },
        []() { OnInstallClose(); }
    );
}

bool BackgroundInstaller::OnInstallStart(const char* path) {
    return OnInstallStart(path, ui::menu::dbi::TransportOrigin::Mtp);
}

bool BackgroundInstaller::OnInstallStart(const char* path, ui::menu::dbi::TransportOrigin origin) {
    log_write("[BackgroundInstaller::OnInstallStart] inside for path: %s\n", path);

    const char* ext = std::strrchr(path, '.');
    if (!ext) return false;
    bool valid_ext = false;
    // .nro isn't a title: RunInstall() copies it to /switch instead.
    static const char* SUPPORTED_EXT[] = { ".nsp", ".xci", ".nsz", ".xcz", ".nro" };
    for (const auto& supported : SUPPORTED_EXT) {
        if (strcasecmp(ext, supported) == 0) {
            valid_ext = true;
            break;
        }
    }
    // an archive (a microSD bundle too) goes through the same installer.
    if (sd_bundle::IsDropArchive(path)) valid_ext = true;
    if (!valid_ext) return false;

    for (;;) {
        auto existing_session = App::GetActiveInstallSession();
        if (existing_session && existing_session->GetOrigin() == origin) {
            while (s_installing.load()) {
                if (App::IsExiting()) {
                    return false;
                }
                auto session = App::GetActiveInstallSession();
                if (!session || session->GetOrigin() != origin || session->IsCancelRequested() || session->ShouldExit() || session->GetState() == ui::menu::dbi::State::Cancelled) {
                    return false;
                }
                svcSleepThread(1e+6);
            }
        }

        auto session = App::GetActiveInstallSession();
        const bool can_reuse_session = (session
                                        && session->GetOrigin() == origin
                                        && !session->IsCancelRequested()
                                        && !session->ShouldExit()
                                        && session->GetState() != ui::menu::dbi::State::Cancelled);

        if (!can_reuse_session && ui::menu::save::StopAutoBackup()) {
            // the auto backup of saves gives way: it stops after the save it copies now (up to 30 s)
            for (int i = 0; i < 300 && App::HasActiveTransfer() && !App::IsExiting(); i++) {
                svcSleepThread(100'000'000);
            }
        }

        if (!can_reuse_session && (App::GetProgressActive() || App::HasActiveTransfer() || s_installing.load())) {
            log_write("[BackgroundInstaller] Already installing, rejecting start\n");
            // the transport may retry the same file while it waits for the installer
            // (see on_thing() in ftpsrv_helper.cpp), so don't toast every refusal.
            static std::atomic<u64> last_notify_ns{0};
            const auto now = armTicksToNs(armGetSystemTick());
            auto last = last_notify_ns.load(std::memory_order_relaxed);
            if (!last || now - last >= 5000ULL*1000ULL*1000ULL) {
                if (last_notify_ns.compare_exchange_strong(last, now, std::memory_order_relaxed)) {
                    evman::push(evman::FunctionalEventData {
                        []() {
                            App::Notify("Install failed: another installation is in progress."_i18n);
                        }
                    }, false);
                }
            }
            return false;
        }

        bool expected = false;
        if (s_installing.compare_exchange_strong(expected, true)) {
            if (can_reuse_session) {
                auto active_after_claim = App::GetActiveInstallSession();
                if (!active_after_claim
                    || active_after_claim->GetOrigin() != origin
                    || active_after_claim->IsCancelRequested()
                    || active_after_claim->ShouldExit()
                    || active_after_claim->GetState() == ui::menu::dbi::State::Cancelled) {
                    s_installing = false;
                    return false;
                }
            } else {
                if (App::GetProgressActive() || App::HasActiveTransfer()) {
                    s_installing = false;
                    return false;
                }
            }
            break;
        }
    }
    // Applet Mode has too little memory for the stream buffer: say so, do not abort.
    if (!Stream::HasRoom()) {
        // FTP asks again for the same file until its queue wait ends: one log line and notice per 10 s.
        static u64 last_notify_ns; // only the holder of s_installing is here
        const auto now = armTicksToNs(armGetSystemTick());
        if (!last_notify_ns || now - last_notify_ns >= 10'000'000'000ULL) {
            last_notify_ns = now;
            log_write_error("[BackgroundInstaller] not enough memory to install, refused: %s", path);
            evman::push(evman::FunctionalEventData {
                []() {
                    App::PlaySoundEffect(SoundEffect_Error);
                    if (App::IsApplet()) {
                        TellAppletRefusal();
                    } else {
                        App::Notify("Cannot install: not enough free memory. Restart Kefir Hub and try again."_i18n);
                    }
                }
            }, false);
        }
        // a Finished left by the last install would make OnInstallWrite swallow the file as a success.
        INSTALL_STATE = InstallState_None;
        s_installing = false;
        return false;
    }

    s_stop_source = std::stop_source();
    {
        mutexLock(&s_mutex);
        s_source = std::make_shared<Stream>(path, s_stop_source.get_token());
        mutexUnlock(&s_mutex);
    }
    INSTALL_STATE = InstallState_None;

    evman::push(evman::FunctionalEventData {
        [path_str = std::string(path), origin]() {
            log_write("[BackgroundInstaller] UI event triggered, creating InstallSession\n");

            std::shared_ptr<ui::menu::dbi::InstallSession> session = App::GetActiveInstallSession();
            if (session && session->GetOrigin() != origin) {
                log_write("[BackgroundInstaller] transfer slot taken by different transport, aborting install\n");
                std::shared_ptr<Stream> src;
                {
                    mutexLock(&s_mutex);
                    src = s_source;
                    s_source.reset();
                    mutexUnlock(&s_mutex);
                }
                if (src) {
                    src->Disable();
                }
                s_installing = false;
                App::Notify("Install failed: another installation is in progress."_i18n);
                return;
            }

            if (!session) {
                const std::string title = (origin == ui::menu::dbi::TransportOrigin::Mtp)
                    ? "MTP Install"_i18n
                    : (origin == ui::menu::dbi::TransportOrigin::Ftp)
                        ? "FTP Install"_i18n
                        : "Web Install"_i18n;
                session = std::make_shared<ui::menu::dbi::InstallSession>(title, 0, origin);
                if (origin == ui::menu::dbi::TransportOrigin::Ftp) {
                    for (const auto& f : ftpsrv::GetQueuedInstallFiles()) {
                        session->EnqueueFile(f);
                    }
                }
                if (!session->HasQueuedFile(path_str)) {
                    session->EnqueueFile(path_str);
                }
                if (!App::PushInstallSession(session)) {
                    log_write("[BackgroundInstaller] PushInstallSession refused, aborting\n");
                    std::shared_ptr<Stream> src;
                    {
                        mutexLock(&s_mutex);
                        src = s_source;
                        s_source.reset();
                        mutexUnlock(&s_mutex);
                    }
                    if (src) src->Disable();
                    s_installing = false;
                    App::Notify("Install failed: another installation is in progress."_i18n);
                    return;
                }
            } else {
                if (!session->HasQueuedFile(path_str)) {
                    session->EnqueueFile(path_str);
                }
            }

            App::SetAutoSleepDisabled(true);

            std::shared_ptr<Stream> src;
            {
                mutexLock(&s_mutex);
                src = s_source;
                mutexUnlock(&s_mutex);
            }
            if (!src) {
                s_installing = false;
                return;
            }

            session->SetStream(src);
            session->SetCurrentPackageByName(path_str);
            session->SetState(ui::menu::dbi::State::Installing);
            session->AddLog("Starting: "_i18n + path_str, ui::menu::dbi::LogKind::Event);

            JoinInstallThread();

            struct WorkerContext {
                std::shared_ptr<ui::menu::dbi::InstallSession> session;
                std::shared_ptr<Stream> src;
                std::string path;
                ui::menu::dbi::TransportOrigin origin;
            };
            auto ctx = std::make_unique<WorkerContext>(WorkerContext{session, src, path_str, origin});

            Result rc_thread = threadCreate(&s_install_thread, [](void* arg) {
                auto* c = static_cast<WorkerContext*>(arg);
                INSTALL_STATE = InstallState_Progress;
                const auto rc = RunInstall(c->session.get(), c->src.get());

                const auto cur_pkg = c->session->GetCurrentPackageIndex();
                c->session->MarkPackageComplete(cur_pkg, rc);

                const bool user_cancelled = c->session->IsCancelRequested();
                const bool source_interrupted = R_FAILED(rc) && !user_cancelled
                    && (!c->src->m_active || rc == Result_TransferInterrupted || rc == Result_TransferCancelled);

                if (R_FAILED(rc)) {
                    INSTALL_STATE = InstallState_None;
                    c->src->Disable();
                    if (source_interrupted) {
                        c->session->AddLog("Source disconnected: "_i18n + c->path, ui::menu::dbi::LogKind::Warning);
                        App::PlaySoundEffect(SoundEffect_Focus);
                        App::Notify("Install cancelled: the source stopped sending data"_i18n);
                    } else if (rc == Result_TransferCancelled) {
                        c->session->AddLog("Cancelled: "_i18n + c->path, ui::menu::dbi::LogKind::Warning);
                        App::PlaySoundEffect(SoundEffect_Focus);
                        App::Notify("Install cancelled"_i18n);
                    } else {
                        // a batch goes on with the next file: a modal box would stop it until A is pressed.
                        char code[16];
                        std::snprintf(code, sizeof(code), " (0x%X)", rc);
                        c->session->AddLog("Failed: "_i18n + c->path + code, ui::menu::dbi::LogKind::Error);
                        App::PlaySoundEffect(SoundEffect_Error);
                        App::Notify("Install failed!"_i18n + " " + c->path);
                    }
                } else {
                    c->session->AddLog("Installed: "_i18n + c->path, ui::menu::dbi::LogKind::Success);
                    INSTALL_STATE = InstallState_Finished;
                    App::PlaySoundEffect(SoundEffect_Install);
                    switch (c->origin) {
                        case ui::menu::dbi::TransportOrigin::Mtp:
                            App::Notify("MTP install success!"_i18n);
                            break;
                        case ui::menu::dbi::TransportOrigin::Ftp:
                            App::Notify("FTP install success!"_i18n);
                            break;
                        case ui::menu::dbi::TransportOrigin::Web:
                            App::Notify("Web install success!"_i18n);
                            break;
                        default:
                            App::Notify("Install success!"_i18n);
                            break;
                    }
                }

                App::SetAutoSleepDisabled(false);

                // No MTP restart here: libhaze returns to its command loop after a host-side
                // cancel and re-enumerates by itself after a local abort (a restart at this
                // point killed the copy Windows started next).

                {
                    mutexLock(&s_mutex);
                    s_source.reset();
                    s_installing = false;
                    mutexUnlock(&s_mutex);
                }

                if (c->origin == ui::menu::dbi::TransportOrigin::Ftp) {
                    const size_t queued = ftpsrv::HasActiveOrQueuedFiles() ? 1 : 0;
                    if (ui::menu::dbi::CanTransitionToSummary(c->origin, false, false, queued)) {
                        c->session->TransitionToSummary();
                    }
                }

                delete c;
            }, ctx.get(), nullptr, 1024 * 128, PRIO_PREEMPTIVE, 1);

            if (R_SUCCEEDED(rc_thread)) {
                rc_thread = threadStart(&s_install_thread);
                if (R_SUCCEEDED(rc_thread)) {
                    s_install_thread_created = true;
                    ctx.release();
                } else {
                    threadClose(&s_install_thread);
                }
            }

            if (!s_install_thread_created) {
                log_write("[BackgroundInstaller] Failed to create or start worker thread: 0x%x\n", rc_thread);
                src->Disable();
                {
                    mutexLock(&s_mutex);
                    s_source.reset();
                    mutexUnlock(&s_mutex);
                }
                s_installing = false;
                App::SetAutoSleepDisabled(false);
                App::Notify("Install failed: unable to start worker thread."_i18n);
                return;
            }
        }
    }, false);

    return true;
}

bool BackgroundInstaller::OnInstallWrite(const void* buf, size_t size) {
    // the installer only reads the ncas it needs, so it finishes before the mtp
    // host has sent the whole file (skipped ncas / trailing padding still come
    // down the wire). once the install is done, silently accept and drop any
    // trailing bytes -- returning false here makes haze fail the WriteFile,
    // which the host reports as "cannot copy" even though the game installed
    // fine. this must be checked before touching s_source, which the done
    // callback has usually already reset by now.
    if (INSTALL_STATE == InstallState_Finished) {
        return true;
    }

    std::shared_ptr<Stream> src;
    {
        mutexLock(&s_mutex);
        src = s_source;
        mutexUnlock(&s_mutex);
    }
    if (!src) return false;
    return src->Push(buf, size);
}

void BackgroundInstaller::OnInstallClose() {
    log_write("[BackgroundInstaller::OnInstallClose] inside\n");

    std::shared_ptr<Stream> src;
    {
        mutexLock(&s_mutex);
        src = s_source;
        mutexUnlock(&s_mutex);
    }
    if (!src) return;

    // don't block the transport callback waiting for the install to finish;
    // s_installing already guards OnInstallStart against accepting a new file
    // before the current one is done.
    src->Disable();
}

} // namespace sphaira::ui::menu::stream

#else

namespace sphaira::ui::menu::stream {

void BackgroundInstaller::RegisterMtpCallbacks() {}
bool BackgroundInstaller::OnInstallStart(const char* path, ui::menu::dbi::TransportOrigin origin) { return false; }
bool BackgroundInstaller::OnInstallStart(const char* path) { return false; }
bool BackgroundInstaller::OnInstallWrite(const void* buf, size_t size) { return false; }
void BackgroundInstaller::OnInstallClose() {}
void BackgroundInstaller::TeardownWorker() {}

} // namespace sphaira::ui::menu::stream

#endif
