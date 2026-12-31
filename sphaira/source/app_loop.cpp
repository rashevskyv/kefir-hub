#include "app_frame_buffer.hpp"
#include "orphan_content.hpp"
#include "pack_extras.hpp"
#include "keys_dump.hpp"
#include "battery_page.hpp"
#include "auto_update.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include "ui/install_queue.hpp"
#include "defines.hpp"
#include "evman.hpp"
#include "fs_diag.hpp"
#include "haze_helper.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "launch32.hpp"
#include "location.hpp"
#include "ui/option_box.hpp"
#include "nxlink.h"
#include "web.hpp"
#include "ui/nvg_util.hpp"
#include "ui/menus/install_stream_menu_base.hpp"
#include "utils/devoptab_curl_thread.hpp"

#include <minIni.h>
#include <usbhsfs.h>
#include <switch.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>
#include <type_traits>
#include <variant>

extern "C" {
    extern u32 __nx_applet_exit_mode;
}

namespace sphaira {

extern App* g_app;

// Hang hunt (Switch 2 first, Switch 1 since a 37k-file unzip froze a console, 2026-12-04): where is the
// main thread when the screen stops? A watcher logs the stage while the main thread stands still, to
// errors.txt: log.txt is truncated on the next start, and a frozen console is restarted by holding power.
std::atomic<int> g_loop_stage{0};
static std::atomic<u64> g_loop_beat{0};
static std::atomic<bool> g_watch_stop{false};

static void LoopWatch() {
    // App::Draw sets 6-8, so a stall in draw names the GPU wait apart from the widgets (2026-12-05).
    static const char* const names[] = { "appletMainLoop", "poll", "update", "draw", "swap", "web tick",
        "draw: acquire image", "draw: end frame", "draw: present", "picture of a page" /* ui/offscreen.cpp */ };
    u64 last = ~0ULL;
    int still = 0;
    while (!g_watch_stop.load()) {
        svcSleepThread(500'000'000);
        const auto beat = g_loop_beat.load();
        still = (beat == last) ? still + 1 : 0;
        last = beat;
        if (still >= 2 && still <= 60) {
            log_write("[watch] main thread stands still %d.%d s in %s\n", still / 2, (still % 2) * 5, names[g_loop_stage.load()]);
        }
        // without a job the keyboard and system applets block the loop legitimately, so only 5 s and
        // 30 s are written then (1 s too during a job). These lines name the stage after a freeze,
        // because log.txt is rotated away; errors.txt is capped at 256 KiB.
        const bool job = App::GetProgressActive();
        if ((still == 2 && job) || still == 10 || still == 60) {
            log_write_error("[watch] main thread stands still %d s in %s%s", still / 2, names[g_loop_stage.load()], job ? " during a job" : "");
        }
    }
}

void App::Loop() {
    g_watch_stop = false;
    std::thread watch(LoopWatch);
    ON_SCOPE_EXIT(g_watch_stop = true; watch.join());
    // adjust these if FPSlocker ever supports different min/max fps.
    constexpr double min_delta    = 1000.0 / 120.0; // 120 fps
    constexpr double max_delta    = 1000.0 / 15.0;  // 15  fps
    constexpr double target_delta = 1000.0 / 60.0;  // 60  fps

    u64 start = armTicksToNs(armGetSystemTick());
    m_delta_time = 1.0;

    bool mtp_initialized = false;
    frame_pacing::State pacing{start, false};

    while (!m_quit && ([] {
        g_loop_stage = 0;
        return appletMainLoop();
    }())) {
        g_loop_beat++;
        g_loop_stage = 1;
        if (!mtp_initialized) {
            mtp_initialized = true;
            // MTP on in settings means "talk to a PC when one is there", not
            // "grab the port as a gadget now". Holding usb:ds with nothing
            // configured is what crashed when a flash drive was plugged in.
            PsmChargerType charger{PsmChargerType_Unconnected};
            psmGetChargerType(&charger);
            // with "PC Install on connect" the port stays free at start-up: the
            // first USB poll asks the PC for an install app (the cable may have
            // been in before Kefir Hub was started) and starts MTP only when no
            // app answers.
            if (App::GetMtpEnable() && charger == PsmChargerType_LowPower && !App::GetUsbInstallOnConnect()) {
                haze::Init();
                ui::menu::stream::BackgroundInstaller::RegisterMtpCallbacks();
            }
            // hdd_enabled=0 keeps the USB host stack down (the setting the start-up already honours)
            if (App::GetHddEnable() && !haze::IsRunning() && !usbHsFsGetStatusChangeUserEvent()) {
                location::InitUsbDrives();
                log_write("[USB] host stack up for flash detection\n");
            }
        }
        if (m_widgets.empty()) {
            m_quit = true;
            break;
        }

        ui::gfx::updateHighlightAnimation();
        g_loop_stage = 5;
        WebShareBackgroundTick();
        g_loop_stage = 1;
        TickFileActivityAwake();

        // fire all events in in a 3ms timeslice
        TimeStamp ts_event;
        const u64 event_timeout = 3;
        bool had_events = false;
        bool fb_resized = false;

        // limit events to a max per frame in order to not block for too long.
        while (true) {
            if (ts_event.GetMs() >= event_timeout) {
                log_write("event loop timed-out\n");
                break;
            }

            auto event = evman::pop();
            if (!event.has_value()) {
                break;
            }
            had_events = true;

            std::visit([this](auto&& arg){
                using T = std::decay_t<decltype(arg)>;
                if constexpr(std::is_same_v<T, evman::LaunchNroEventData>) {
                    if (m_quit) return;
                    // nxlink queues launches from its worker. Only this thread can prepare one.
                    const auto nro_path = nro_normalise_path(arg.path);
                    bool arm32{};
                    auto rc = nro_is_32bit(nro_path, arm32);
                    if (R_SUCCEEDED(rc)) {
                        if (arm32) {
#ifndef __SWITCH2__
                            if (App::IsApplet()) {
                                App::ShowTitleModeHelp("32-bit homebrew"_i18n);
                                return;
                            }
                            rc = launch32::Prepare(arg.path, arg.argv);
#else
                            App::Push<ui::OptionBox>("Switch 2 cannot run 32-bit homebrew."_i18n, "OK"_i18n, [](auto){});
                            return;
#endif
                        } else if (arg.path.size() >= FS_MAX_PATH || arg.argv.size() >= 2048) {
                            // hbl keeps both in fixed buffers of these sizes, and libnx copies with no check. nxlink sends any length.
                            rc = Result_OwoBadArgs;
                        } else {
                            rc = envSetNextLoad(arg.path.c_str(), arg.argv.c_str());
                        }
                    }
                    if (R_FAILED(rc)) {
                        log_write_error("[LAUNCH] failed 0x%X, asked by %s: %s", rc, arg.from.c_str(), nro_path.c_str());
                        auto message = "Failed to launch"_i18n + "\n" + nro_path;
                        if (rc == FsError_PathNotFound || rc == FsError_FileNotFound) {
                            fs_diag::LogMissing(nro_path);
                            message += "\n\n" + "The app file is missing. Restore it at this path or install the app again."_i18n;
                        } else if (rc == Result_NroBadMagic || rc == Result_NroBadSize) {
                            // the size tells an empty or cut file from another kind of file (issue 19)
                            fs::FsNativeSd sd;
                            fs_diag::LogFailure("launch", "NRO header check", &sd, nro_path, rc);
                        }
                        App::PushErrorBox(rc, message);
                        return;
                    }
                    u64 timestamp{};
                    timeGetCurrentTime(TimeType_LocalSystemClock, &timestamp);
                    ini_putl(nro_path.c_str(), "timestamp", timestamp, App::PLAYLOG_PATH);
                    log_write("set launch with path: %s argv: %s\n", arg.path.c_str(), arg.argv.c_str());
                    log_write_error("[LAUNCH] %s", arg.path.c_str()); // no argv: errors.txt goes into error reports

                    // force disable pop-back to main menu.
                    __nx_applet_exit_mode = 0;
                    m_quit = true;
                } else if constexpr(std::is_same_v<T, evman::ExitEventData>) {
                    log_write("[ExitEventData] got event\n");
                    m_quit = true;
                } else if constexpr(std::is_same_v<T, NxlinkCallbackData>) {
                    switch (arg.type) {
                        case NxlinkCallbackType_Connected:
                            log_write("[NxlinkCallbackType_Connected]\n");
                            App::Notify("Nxlink Connected"_i18n);
                            break;
                        case NxlinkCallbackType_WriteBegin:
                            log_write("[NxlinkCallbackType_WriteBegin] %s\n", arg.file.filename);
                            App::Notify("Nxlink Upload"_i18n);
                            break;
                        case NxlinkCallbackType_WriteProgress:
                            // log_write("[NxlinkCallbackType_WriteProgress]\n");
                            break;
                        case NxlinkCallbackType_WriteEnd:
                            log_write("[NxlinkCallbackType_WriteEnd] %s\n", arg.file.filename);
                            App::Notify("Nxlink Finished"_i18n);
                            break;
                    }
                } else if constexpr(std::is_same_v<T, curl::DownloadEventData>) {
                    log_write("[DownloadEventData] got event\n");
                    if (arg.callback && !arg.stoken.stop_requested()) {
                        arg.callback(arg.result);
                    }
                } else if constexpr(std::is_same_v<T, evman::FunctionalEventData>) {
                    log_write("[FunctionalEventData] got event\n");
                    if (arg.callback && !arg.stoken.stop_requested()) {
                        arg.callback();
                    }
                } else {
                    static_assert(false, "non-exhaustive visitor!");
                }
            }, event.value());
        }

        const auto fb = GetFrameBufferSize();
        if (fb.size.x != s_width || fb.size.y != s_height) {
            s_width = fb.size.x;
            s_height = fb.size.y;
            fb_resized = true;
            m_scale = fb.scale;
            this->destroyFramebufferResources();
            this->createFramebufferResources();
#ifndef __SWITCH2__
            renderer->UpdateViewSize(s_width, s_height);
#endif
        }

        this->Poll();
        orphan_content::Poll();
        pack_extras::Poll();
#ifndef __SWITCH2__ // Switch 2: no payload to dump the keys, no battery calibration
        keys_dump::Poll();
        battery::PollInterruptedDrain();
        battery::PollHop();
        battery::PollCalibration();
        battery::PollCal0Pending();
#endif
        auto_update::Poll();
        g_loop_stage = 2;
        this->Update();
        // idle: 30 fps after 500 ms without input or activity (always on). A skipped frame sleeps one frame.
        // Active: input, events, a resize, a job, a transfer, or a Draw() that asked (frame_pacing::MarkActive).
        bool active = frame_pacing::TakeRequest() || had_events || fb_resized
            || m_controller.m_kdown || m_controller.m_kheld || m_controller.m_kup
            || m_touch_info.touch_count || m_touch_info.is_touching || m_touch_info.is_clicked || m_touch_info.is_end
            || App::GetProgressActive() || m_active_transfer_pbox || ui::InstallQueue::Get().IsBusy();
        if (!active) {
            SCOPED_MUTEX(&m_install_session_mutex);
            active = (bool)m_active_install_session;
        }
        if (frame_pacing::ShouldDraw(pacing, armTicksToNs(armGetSystemTick()), active)) {
            g_loop_stage = 3;
            this->Draw();
        } else {
            svcSleepThread(16'000'000);
        }

        // check how long this frame took.
        const u64 now = armTicksToNs(armGetSystemTick());
        // convert to ns.
        const double delta = (double)(now - start) / 1e+6;
        // clamp and normalise to 1.0 as the target, higher values if we took too long.
        m_delta_time = std::clamp(delta, min_delta, max_delta) / target_delta;
        frame_pacing::g_ticks = static_cast<float>(m_delta_time);
        // save timestamp for next frame.
        start = now;

        LogFrame(delta);
    }
}

// Frame accounting, for "it starts to lag and then recovers".
//
// A once a second summary (only when that second was abnormal, else every 30 s)
// is enough to see a sustained drop, but a stall is a
// single long frame and an average buries it - so a frame that misses badly is
// reported on its own, immediately. Whatever caused it logs from the same
// frame, so the culprit sits right next to the hitch line.
//
// Both go through log_write, which only appends to a buffer; a background
// thread batches it to the sd every 100ms. Nothing here touches the card.
void App::LogFrame(double delta_ms) {
    if (!log_is_init()) {
        return;
    }

    // a frame this long is a visible stutter, not jitter.
    constexpr double HITCH_MS = 100.0;
    constexpr double REPORT_INTERVAL_MS = 1000.0;
    // nothing we do takes seconds; a frame that long is the console having been
    // asleep or the applet suspended. Saying so beats logging a "hitch" of four
    // minutes, and leaving it out of the accumulators keeps that second's
    // averages readable.
    constexpr double SUSPEND_MS = 2000.0;

    if (delta_ms >= SUSPEND_MS) {
        log_write("[frame] resumed, suspended for %.0f s\n", delta_ms / 1000.0);
        // Draw() has already charged the whole suspend to the vsync wait, and
        // the partial second we fell asleep in is meaningless, so start over.
        m_frame_count = 0;
        m_frame_accum_ms = 0.0;
        m_frame_worst_ms = 0.0;
        m_frame_wait_accum_ms = 0.0;
        return;
    }

    m_frame_count++;
    m_frame_accum_ms += delta_ms;
    m_frame_worst_ms = std::max(m_frame_worst_ms, delta_ms);

    // a run of slow frames is one line: the once-a-second summary below tells how long it lasts
    static bool s_prev_hitch = false;
    const bool hitch = delta_ms >= HITCH_MS;
    if (hitch && !s_prev_hitch) {
        log_write("[frame] hitch %.0f ms\n", delta_ms);
    }
    s_prev_hitch = hitch;

    if (m_frame_accum_ms < REPORT_INTERVAL_MS) {
        return;
    }

    // "wait" is the vsync block; subtract it and what is left is the work we
    // actually control. High wait means headroom, near zero means cpu bound.
    const double fps = 1000.0 * m_frame_count / m_frame_accum_ms;
    // a normal second writes nothing: every log flush is an SD write + commit, so an idle Hub
    // would touch the card once a second. A 30 s heartbeat still shows the session is alive.
    const bool normal = fps >= 55.0 && m_frame_worst_ms < 50.0;
    static int s_quiet_seconds = 0; // main thread only
    if (!normal || ++s_quiet_seconds >= 30) {
        s_quiet_seconds = 0;
        log_write("[frame] %.1f fps  avg %.1f ms  work %.1f ms  wait %.1f ms  worst %.0f ms\n",
            fps,
            m_frame_accum_ms / m_frame_count,
            (m_frame_accum_ms - m_frame_wait_accum_ms) / m_frame_count,
            m_frame_wait_accum_ms / m_frame_count,
            m_frame_worst_ms);
    }

    m_frame_count = 0;
    m_frame_accum_ms = 0.0;
    m_frame_worst_ms = 0.0;
    m_frame_wait_accum_ms = 0.0;
}

} // namespace sphaira
