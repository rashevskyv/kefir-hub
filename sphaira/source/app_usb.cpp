#include "app.hpp"
#include "app_idle_saver.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "haze_helper.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "log.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/install_stream_menu_base.hpp"
#include "ui/menus/dbi_menu.hpp"
#include "ui/first_start.hpp"
#include "ui/option_box.hpp"
#include "usb_install_probe.hpp"
#include "utils/devoptab_mtp.hpp"
#ifdef __SWITCH2__
#include "gamecard_watch.hpp"
#include "sw2_dump.hpp"
#endif

#include <usbhsfs.h>
#include <switch.h>

#include <algorithm>
#include <atomic>
#include <iterator>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace sphaira {

extern App* g_app;

namespace {
// One PC Install question per cable, whatever the answer. MTP comes back after "No" and after
// leaving PC Install (USB); the backend then drops its marker again. Until the cable is unplugged
// that marker is removed without a question and the plug-in probe is not run again.
std::atomic<bool> g_pc_install_asked{false};

// The PC Install question never opens while the user is working on the console: it waits until
// no button, stick or touch was used for this long.
constexpr double PC_POPUP_IDLE_SECONDS = 7.0;
std::atomic<bool> g_pc_offer_pending{false}; // a marker came while the user was busy: ask later

bool UserIdleForPopup() {
    return idle_saver::SecondsSinceInput() >= PC_POPUP_IDLE_SECONDS;
}

// a plain 5 V charger and a PC both report a LowPower charger, so auto MTP starts for both. Only a PC
// configures the USB device; until then say nothing, and stop MTP when nobody answered.
// 20 s covers a first-time Windows MTP driver install; a host that gave the console an address (Address) and is
// still installing its driver keeps it waiting. A charger can hold the port in Default (seen on .141), so not that.
constexpr u64 PC_ANSWER_SECONDS = 20;
// never wait longer than this, whatever the state.
constexpr u64 PC_ANSWER_MAX_SECONDS = 60;
std::atomic<bool> g_mtp_waiting_for_pc{false};
TimeStamp g_mtp_wait_ts{};
// usb:ds reads Detached right after MTP enables it, until the PC resets the bus (Switch 2: up to
// ~0.5 s). Only a Detached after the link was up means the PC went away.
std::atomic<bool> g_mtp_link_seen{false};

void DeletePcInstallMarker() {
    fs::FsPath marker;
    std::snprintf(marker, sizeof(marker), "/%s", App::PC_INSTALL_MARKER);
    fs::FsNativeSd{}.DeleteFile(marker);
}

// Plug-in diagnostics: one log line when the state of the port changes. usb:pm has no libnx
// wrapper, so its answers are logged raw: data role (IPmService 3: 0 unknown, 1 DFP/host,
// 2 UFP/device) and the power state (IPmService 1, an output buffer: role 0 unknown, 1 sink,
// 2 source; charger 0 unknown, 1 PD, 2 Type-C 1.5 A, 3 Type-C 3.0 A, 4 DCP, 5 CDP, 6 SDP,
// 7-9 Apple; then mV, mA, pdo, rdo). A cable that changes nothing here is not seen by the
// console at all. Role, charger, PDO and RDO are compared; voltage and current are not, they may change all the time.
void LogUsbPortChange(PsmChargerType charger, bool usbds_up, UsbState ds_state) {
    struct PowerState { u32 role; u32 charger; u32 voltage; u32 current; u32 pdo; u32 rdo; };
    struct Snapshot {
        u32 charger, ds_state, data_role, power_role, power_charger, power_pdo, power_rdo;
        Result pm_rc, role_rc, power_rc;
        bool usbds_up, haze, handheld;
        bool operator==(const Snapshot&) const = default;
    };
    static Snapshot s_last{.charger = ~0u};

    Snapshot now{};
    now.charger = charger;
    now.usbds_up = usbds_up;
    now.ds_state = usbds_up ? ds_state : 0;
    now.haze = haze::IsRunning();
    now.handheld = appletGetOperationMode() != AppletOperationMode_Console;

    PowerState power{};
#ifndef __SWITCH2__
    // Switch 2: the service may not exist and smGetService would block the UI thread.
    Service pm{};
    now.pm_rc = smGetService(&pm, "usb:pm");
    if (R_SUCCEEDED(now.pm_rc)) {
        now.role_rc = serviceDispatchOut(&pm, 3, now.data_role);
        now.power_rc = serviceDispatch(&pm, 1,
            .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_Out },
            .buffers = { { &power, sizeof(power) } },
        );
        now.power_role = power.role;
        now.power_charger = power.charger;
        now.power_pdo = power.pdo;
        now.power_rdo = power.rdo;
        serviceClose(&pm);
    }
#endif

    // Measured (v0.14.728): a phone plugged into an AWAKE console makes the console the PD source
    // and the phone then shows no USB device (4 of 4 plug-ins). After sleep and wake with the cable
    // in, the phone is the source and is listed (3 of 3). 5 polls is about 5 s: the partner had
    // time to enumerate. UI thread only, so the statics are not atomic. Switch 2: power_role stays 0.
    static u8 polls = 0;
    static bool warned = false;
    // While the Hub's MTP server runs, the port is in device mode and PollPhoneArrived() does not
    // refresh the host-bus state: it is stale and the advice would be wrong.
    if (!(now.power_role == 2 && now.power_rdo != 0 && !now.haze && !devoptab::mtp::GetHostBusState().device)) {
        polls = 0;
        warned = false;
    } else if (!warned && ++polls >= 5) {
        warned = true;
        log_write("[USB] the console is the power source of a USB device that shows no data: message shown\n");
        App::Notify("The console gives power to a USB device, and the device shows no data. If it is a phone: put the console to sleep and wake it, with the cable left in."_i18n);
    }

    if (now == s_last) {
        return;
    }
    s_last = now;
    log_write("[USB] port: charger %u, usb:ds %s state %u, mtp %d, handheld %d, usb:pm rc 0x%X, data role %u (rc 0x%X), power role %u type %u %u mV %u mA pdo 0x%08X rdo 0x%08X (rc 0x%X)\n",
        now.charger, now.usbds_up ? "up" : "off", now.ds_state, now.haze ? 1 : 0, now.handheld ? 1 : 0,
        now.pm_rc, now.data_role, now.role_rc, power.role, power.charger, power.voltage, power.current,
        power.pdo, power.rdo, now.power_rc);
}

// A phone in "File transfer" mode was plugged in: offer it at once, like a flash drive.
// DBI users expect this; before, the phone showed only in the browser's source list.
void OfferOpenPhone() {
    const auto phones = location::GetMtpHostDevices(false);
    if (phones.empty()) {
        log_write("[USB] phone on the bus, but no storage could be opened\n");
        return;
    }

    const auto phone = phones.front();
    log_write("[USB] phone connected: %s via %s\n", phone.name.c_str(), phone.mount.c_str());
    const std::string message = "Phone connected"_i18n + ":\n" + phone.name;

    if (!g_app->m_widgets.empty() && g_app->m_widgets.back()->IsModal()) {
        App::Notify(message);
        return;
    }

    App::Push<ui::OptionBox>(message, "No"_i18n, "Open in file browser"_i18n, 1, [phone](auto op_index) {
        if (!op_index || !*op_index) {
            return;
        }
        const ui::menu::filebrowser::FsEntry entry{
            phone.name, phone.mount, ui::menu::filebrowser::FsType::Stdio, phone.flags};
        App::Push<ui::menu::filebrowser::Menu>(ui::menu::MenuFlag_None, entry, phone.mount);
    });
}
} // namespace

auto App::IsMtpWaitingForPc() -> bool {
    // from the moment USB power is seen: the settle delay and the install-host probe come before MTP starts
    const auto probe = usb_probe::GetState();
    return (g_mtp_waiting_for_pc && haze::IsRunning()) || probe == usb_probe::State::Running
        || (g_app && g_app->m_usb_pending_mtp);
}

void App::PollUsbStorage() {
    // the first set-up (language, HOME icon advice) comes before any PC Install window
    // or MTP offer: a PC with a USB install app plugged in must not take the screen.
    if (ui::FirstStartActive()) {
        return;
    }
#ifdef __SWITCH2__
    // a game card put in while MTP runs: hash it, so the Games drive can list its .nup
    static GameCardWatch card_watch;
    if (card_watch.Changed() && haze::IsRunning()) {
        sw2dump::StartNupHasher();
    }
#endif
    if (g_pc_offer_pending && UserIdleForPopup()) {
        g_pc_offer_pending = false;
        OfferPcInstallSwitch();
    }
    bool host_changed = false;
    if (auto* ev = usbHsFsGetStatusChangeUserEvent(); ev) {
        host_changed = R_SUCCEEDED(waitSingle(waiterForUEvent(ev), 0));
    }
    // a finished install probe is picked up on the next frame, not on the next one-second tick.
    const auto probe = usb_probe::GetState();
    const bool probe_done = probe == usb_probe::State::Found || probe == usb_probe::State::NotFound;
    const bool timed = !m_usb_poll_primed || m_usb_poll_ts.GetSeconds() >= 1;
    if (!timed && !host_changed && !probe_done) {
        return;
    }
    if (timed) {
        m_usb_poll_ts.Update();
    }

    // a PC was plugged in and the install probe is asking it whether a USB
    // install app is waiting. Nothing else touches the port until it answers.
    switch (usb_probe::GetState()) {
        case usb_probe::State::Running:
            return;
        case usb_probe::State::Found:
            // the answer waits (the probe stays Found, next frame asks again) until the user stops pressing
            if (!UserIdleForPopup()) {
                return;
            }
            [[fallthrough]];
        case usb_probe::State::NotFound: {
            std::unique_ptr<yati::source::Usb> source;
            std::vector<std::string> names;
            usb_probe::Finish(source, names);
#if ENABLE_NETWORK_INSTALL && !defined(__SWITCH2__) // Switch 2: no game install, the port goes to MTP
            if (source) {
                // the PC answered: ask before taking the screen. "No" frees the port and starts MTP.
                log_write("[USB] install host answered; asking before PC Install (USB)\n");
                auto found = std::make_shared<std::pair<std::unique_ptr<yati::source::Usb>, std::vector<std::string>>>(
                    std::move(source), std::move(names));
                g_pc_install_asked = true;
                App::Push<ui::OptionBox>("A PC install app is waiting.\nOpen PC Install (USB)?"_i18n,
                    "No"_i18n, "PC Install (USB)"_i18n, 1, [found](auto op_index) {
                        if (op_index && *op_index) {
                            App::ConfirmInstall([found]() {
                                App::Push<ui::menu::dbi::Menu>(ui::menu::MenuFlag_None, std::move(found->first), std::move(found->second));
                            });
                            return;
                        }
                        found->first.reset();
                        g_app->TryStartAutoMtp();
                    });
                return;
            }
#endif
            PsmChargerType still{PsmChargerType_Unconnected};
            psmGetChargerType(&still);
            if (still != PsmChargerType_Unconnected) {
                TryStartAutoMtp();
            }
            return;
        }
        case usb_probe::State::Idle:
            break;
    }

    PsmChargerType charger{PsmChargerType_Unconnected};
    psmGetChargerType(&charger);

    UsbState usb_state{};
    const bool usbds_up = R_SUCCEEDED(usbDsGetState(&usb_state));
    const bool pc_enumerated = usbds_up && usb_state == UsbState_Configured;
    LogUsbPortChange(charger, usbds_up, usb_state);
    if (pc_enumerated && haze::IsRecovering()) {
        haze::ClearRecovering();
        if (!haze::IsRecovering()) {
            log_write("[USB] MTP re-enumerated in device mode after a local abort\n");
        }
    }
    if (g_mtp_waiting_for_pc && !haze::IsRunning()) {
        g_mtp_waiting_for_pc = false;
    } else if (g_mtp_waiting_for_pc && pc_enumerated) {
        g_mtp_waiting_for_pc = false;
        log_write("[USB] PC answered over MTP\n");
        App::Notify("Computer connected — MTP started"_i18n);
    } else if (g_mtp_waiting_for_pc && g_mtp_wait_ts.GetSeconds() >= PC_ANSWER_SECONDS
               && (usb_state != UsbState_Address
                   || g_mtp_wait_ts.GetSeconds() >= PC_ANSWER_MAX_SECONDS)) {
        g_mtp_waiting_for_pc = false;
        log_write("[USB] no PC answered in %lus (state %u): a charger only; stopping MTP\n",
            g_mtp_wait_ts.GetSeconds(), static_cast<unsigned>(usb_state));
        if (m_usb_auto_mtp) {
            RestoreUsbAfterAutoMtp();
        } else {
            haze::Exit();
        }
        App::Notify("No computer answered over USB. The cable may only charge: use a data cable and a USB port of the PC."_i18n);
    }

    // USB install owns usb:ds without haze while a PC is sending files.
    if (usbds_up && !haze::IsRunning() && pc_enumerated) {
        return;
    }

    // PC unplugged: usb:ds drops off Configured even if VBUS lags. Free the
    // port immediately so a flash drive can enumerate as a host device.
    // Controlled MTP recovery tears down usb:ds briefly to force Windows
    // to discard dead transfer data; do not treat this intentional Detached
    // as a physical disconnect unless the cable is genuinely unplugged.
    const bool is_recovering = haze::IsRecovering();
    const bool genuinely_unplugged = (charger == PsmChargerType_Unconnected);
    const bool link_down = !usbds_up || usb_state == UsbState_Detached;
    if (!haze::IsRunning()) {
        g_mtp_link_seen = false;
    } else if (!link_down) {
        g_mtp_link_seen = true;
    }
    if (haze::IsRunning() && (!is_recovering || genuinely_unplugged) && link_down
        && (g_mtp_link_seen || genuinely_unplugged)) {
        log_write("[USB] MTP session gone (state=%u recovering=%d unplugged=%d); releasing port to host\n",
            static_cast<unsigned>(usb_state), is_recovering ? 1 : 0, genuinely_unplugged ? 1 : 0);
        haze::Exit();
        g_mtp_link_seen = false;
    }

    const bool host_up = usbHsFsGetStatusChangeUserEvent();
    const bool handheld = appletGetOperationMode() != AppletOperationMode_Console;

    std::vector<location::StdioEntry> devices;
    if (host_up && !haze::IsRunning()) {
        devices = location::GetStdio(false);
    }
    std::vector<std::string> mounts;
    mounts.reserve(devices.size());
    for (const auto& d : devices) {
        mounts.push_back(d.mount);
    }

    // the port is in host mode only while Hub's own MTP server is off.
    if (!haze::IsRunning()) {
        if (devoptab::mtp::PollPhoneArrived()) {
            m_usb_pending_mtp = false;
            OfferOpenPhone();
        } else if (devoptab::mtp::TakePhoneStoppedSharing()) {
            log_write("[USB] the phone left File transfer mode with the cable in: message shown\n");
            App::Notify("The phone no longer shows its files. Unlock the phone and choose \"File transfer\" in its USB notification."_i18n);
        }
    }

    if (!m_usb_poll_primed) {
        m_usb_mounts = std::move(mounts);
        m_usb_charger = charger;
        m_usb_poll_primed = true;
        if (charger == PsmChargerType_LowPower
            && m_usb_mounts.empty()
            && !haze::IsRunning() && handheld) {
            m_usb_pending_mtp = true;
            m_usb_pending_mtp_ts.Update();
        }
        return;
    }

    for (const auto& d : devices) {
        if (std::ranges::find(m_usb_mounts, d.mount) == m_usb_mounts.end()) {
            log_write("[USB] mass-storage %s vid/pid via %s\n", d.name.c_str(), d.mount.c_str());
            m_usb_pending_mtp = false;
            OfferOpenUsbDrive(d.name, d.mount, d.flags);
        }
    }
    for (const auto& old : m_usb_mounts) {
        if (std::ranges::find(mounts, old) == mounts.end()) {
            log_write("[USB] mass-storage removed %s\n", old.c_str());
            App::Notify("USB drive removed"_i18n);
            CloseFileBrowsersOnUsbMount(old);
        }
    }
    m_usb_mounts = std::move(mounts);

    if (charger != m_usb_charger) {
        log_write("[USB] charger %u -> %u (mounted=%zu haze=%d configured=%d)\n",
            static_cast<unsigned>(m_usb_charger), static_cast<unsigned>(charger),
            m_usb_mounts.size(), haze::IsRunning() ? 1 : 0, pc_enumerated ? 1 : 0);
        if (charger == PsmChargerType_Unconnected) {
            m_usb_pending_mtp = false;
            g_pc_install_asked = false;
            if (m_usb_auto_mtp) {
                RestoreUsbAfterAutoMtp();
            } else if (haze::IsRunning() && !pc_enumerated) {
                log_write("[USB] MTP idle with no PC; releasing port to host\n");
                haze::Exit();
            }
        } else if (charger == PsmChargerType_LowPower
            && m_usb_mounts.empty()
            && !haze::IsRunning() && handheld) {
            m_usb_pending_mtp = true;
            m_usb_pending_mtp_ts.Update();
        } else {
            m_usb_pending_mtp = false;
        }
        m_usb_charger = charger;
    }

    if (m_usb_pending_mtp) {
        if (!m_usb_mounts.empty() || haze::IsRunning()) {
            m_usb_pending_mtp = false;
        } else if (m_usb_pending_mtp_ts.GetSeconds() >= 2) {
            m_usb_pending_mtp = false;
            if (const auto bus = devoptab::mtp::GetHostBusState(); bus.device) {
                // The console is the USB host of this cable (a phone that also gives power), so its
                // own MTP server cannot work and no PC is there to probe. The check waits the same
                // 2 s as the PC path: a phone has time to enumerate, and a flash drive behind a
                // powered hub has time to mount (then the first branch ends the wait silently).
                log_write("[USB] the power comes from a USB device on the console's host bus: not a PC, MTP server not started\n");
                if (!bus.mtp) {
                    App::Notify("A USB device gives power to the console but shows no files. If it is a phone, unlock it and choose \"File transfer\" in its USB notification."_i18n);
                }
            } else {
                // ask for a USB install app first; MTP only when nobody answers
                // (or in a build without network install, where Start() is a no-op).
                if (App::GetUsbInstallOnConnect() && !g_pc_install_asked) {
                    usb_probe::Start();
                }
                if (usb_probe::GetState() == usb_probe::State::Idle) {
                    TryStartAutoMtp();
                }
            }
        }
    }
}

void App::OfferOpenUsbDrive(std::string name, std::string mount, u32 flags) {
    if (!m_widgets.empty()) {
        m_widgets.back()->OnFocusGained();
    }

    const std::string message = name.empty()
        ? "USB drive connected"_i18n
        : "USB drive connected"_i18n + ":\n" + name;

    if (!m_widgets.empty() && m_widgets.back()->IsModal()) {
        App::Notify(message);
        return;
    }

    App::Push<ui::OptionBox>(message, "No"_i18n, "Open in file browser"_i18n, 1,
        [mount, name, flags](auto op_index) {
            if (!op_index || !*op_index || mount.empty()) {
                return;
            }
            const ui::menu::filebrowser::FsEntry entry{
                name, mount, ui::menu::filebrowser::FsType::Stdio, flags};
            App::Push<ui::menu::filebrowser::Menu>(ui::menu::MenuFlag_None, entry, mount);
        });
}

void App::OfferPcInstallSwitch() {
#ifdef __SWITCH2__
    DeletePcInstallMarker(); // no game install on Switch 2: do not offer PC Install
    return;
#endif
    log_write("[USB] PC install marker received\n");
    if (ui::FirstStartActive()) {
        log_write("[USB] PC install marker ignored: first start screen\n");
        return;
    }
    if (!haze::IsRunning() || usb_probe::GetState() != usb_probe::State::Idle) {
        log_write("[USB] PC install marker ignored: MTP running=%d, probe state %u\n",
            haze::IsRunning() ? 1 : 0, static_cast<unsigned>(usb_probe::GetState()));
        return;
    }
    if (g_pc_install_asked) {
        log_write("[USB] PC install marker ignored: already asked for this cable\n");
        DeletePcInstallMarker();
        return;
    }
    if ((!g_app->m_widgets.empty() && g_app->m_widgets.back()->IsModal()) || !UserIdleForPopup()) {
        log_write("[USB] PC install marker waits: the user is busy\n");
        g_pc_offer_pending = true; // PollUsbStorage asks again once the console is untouched
        return;
    }

    g_pc_install_asked = true;
    App::Push<ui::OptionBox>("A PC install app is waiting.\nStop MTP and open PC Install (USB)?"_i18n,
        "No"_i18n, "PC Install (USB)"_i18n, 1, [](auto op_index) {
            // the marker is a real file when it was dropped on the memory card.
            DeletePcInstallMarker();
            if (!op_index || !*op_index) {
                return;
            }
            if (!haze::IsRunning()) {
                return;
            }
            // the PC asked for this switch, so its install app is waiting: open PC Install (USB) at once.
            // That screen waits for the PC itself and fills the queue when the list arrives; a probe
            // first only added its own wait plus up to a second of the USB poll.
            App::ConfirmInstall([]() {
                log_write("[USB] PC install marker: stopping MTP, opening PC Install (USB)\n");
                haze::Exit();
                App::Push<ui::menu::dbi::Menu>(ui::menu::MenuFlag_None);
            });
        });
}

void App::CloseFileBrowsersOnUsbMount(const std::string& mount) {
    for (auto& w : m_widgets) {
        w->OnUsbMountRemoved(mount);
    }

    const auto first_pop = std::ranges::find_if(m_widgets, [](const auto& w) {
        return w && w->ShouldPop();
    });
    if (first_pop != m_widgets.end()) {
        const auto count = static_cast<size_t>(std::distance(first_pop, m_widgets.end()));
        for (auto it = first_pop; it != m_widgets.end(); ++it) {
            if (*it) {
                (*it)->SetPop();
            }
        }
        log_write("[USB] closing %zu widget(s) for removed mount %s\n", count, mount.c_str());
    }
}

void App::TryStartAutoMtp() {
    if (haze::IsRunning()) {
        return;
    }
    if (appletGetOperationMode() == AppletOperationMode_Console) {
        return;
    }

    UsbState usb_state{};
    if (R_SUCCEEDED(usbDsGetState(&usb_state))) {
        log_write("[USB] skip auto MTP; usbDs already active (state %u)\n",
            static_cast<unsigned>(usb_state));
        return;
    }

    log_write("[USB] USB power detected; starting MTP and waiting for a PC\n");
    if (App::GetMtpEnable()) {
        // setting already on; just take the port. haze::Init drops usbhsfs.
        if (haze::Init()) {
            ui::menu::stream::BackgroundInstaller::RegisterMtpCallbacks();
            g_mtp_waiting_for_pc = true;
            g_mtp_wait_ts.Update();
        }
        return;
    }

    const bool restore_hdd = App::GetHddEnable();
    ApplyMtpEnable(true, false);
    if (App::GetMtpEnable()) {
        m_usb_auto_mtp = true;
        m_usb_auto_mtp_restore_hdd = restore_hdd;
        g_mtp_waiting_for_pc = true;
        g_mtp_wait_ts.Update();
    }
}

void App::RestoreUsbAfterAutoMtp() {
    m_usb_auto_mtp = false;
    const bool restore_hdd = m_usb_auto_mtp_restore_hdd;
    m_usb_auto_mtp_restore_hdd = false;
    log_write("[USB] PC unplugged; stopping auto MTP (restore hdd=%d)\n", restore_hdd);
    if (App::GetMtpEnable()) {
        ApplyMtpEnable(false, false);
    }
    if (restore_hdd && !App::GetHddEnable()) {
        App::SetHddEnable(true);
    }
}

} // namespace sphaira
