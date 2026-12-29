#include "forwarder_auto_install.hpp"
#include "forwarder_auto_plan.hpp"
#include "app.hpp"
#include "evman.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "image.hpp"
#include "log.hpp"
#include "nacp_util.hpp"
#include "nro.hpp"
#include "owo.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/install_share.hpp"
#include "ui/first_start.hpp"
#include <switch.h>
#include <vector>
#include <string>
#include <cstring>
#include <atomic>
#include <memory>

namespace sphaira::forwarder_auto {
namespace {

std::atomic_bool g_stop_requested{false};
// A notice that came while the first-start language list was open: the key is a string literal, so it is
// translated when it is shown, in the language that was chosen.
std::atomic<const char*> g_deferred_notice{nullptr};
std::atomic_bool g_thread_active{false};
std::atomic_bool g_thread_created{false};
Thread g_check_thread{};

auto GetOwnProgramId() -> u64 {
    u64 tid{};
    if (R_FAILED(svcGetInfo(&tid, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0))) {
        return 0;
    }
    return tid;
}

auto TitleName(u64 tid) -> std::string {
    auto control_data = std::make_unique<NsApplicationControlData>();
    u64 actual_size = 0;
    if (R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage, tid, control_data.get(), sizeof(NsApplicationControlData), &actual_size))) {
        return {};
    }
    if (!nacp_util::EnsurePlainTitles(control_data->nacp)) {
        return {};
    }
    return nacp_util::GetName(control_data->nacp);
}

// the display version of an installed title's nacp (the Hub's own icon carries the Hub version that made it)
auto TitleVersion(u64 tid) -> std::string {
    auto control_data = std::make_unique<NsApplicationControlData>();
    u64 actual_size = 0;
    if (R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage, tid, control_data.get(), sizeof(NsApplicationControlData), &actual_size))) {
        return {};
    }
    return nacp_util::GetDisplayVersion(control_data->nacp);
}

auto IsInstalled(u64 tid) -> bool {
    if (!tid || !hosversionAtLeast(2, 0, 0)) {
        return false;
    }
    bool installed = false;
    return R_SUCCEEDED(nsIsAnyApplicationEntityInstalled(tid, &installed)) && installed;
}

template<typename Fn>
void ForEachOldForwarder(u64 kefirhub_tid, u64 skip_tid, Fn&& fn) {
    const u64 known_bad_tids[] = {
        0x03DB1280BD84000ULL,
        0x03DB12780BD84000ULL,
        0x050000000000100DULL,
    };

    for (const u64 bad_tid : known_bad_tids) {
        if (g_stop_requested) {
            return;
        }
        if (bad_tid == kefirhub_tid || bad_tid == skip_tid) {
            continue;
        }
        if (IsInstalled(bad_tid) && IsOldHomebrewTitle(TitleName(bad_tid), bad_tid, kefirhub_tid)) {
            fn(bad_tid);
        }
    }

    constexpr s32 CHUNK_SIZE = 32;
    std::vector<NsApplicationRecord> records(CHUNK_SIZE);
    s32 offset = 0;

    while (!g_stop_requested) {
        s32 record_count = 0;
        if (R_FAILED(nsListApplicationRecord(records.data(), records.size(), offset, &record_count)) || record_count <= 0) {
            break;
        }

        for (s32 i = 0; i < record_count; i++) {
            if (g_stop_requested) {
                return;
            }
            const u64 app_id = records[i].application_id;
            if (app_id == kefirhub_tid || app_id == skip_tid) {
                continue;
            }
            if (!NeedsTitleLookup(app_id)) {
                continue;
            }
            if (IsOldHomebrewTitle(TitleName(app_id), app_id, kefirhub_tid)) {
                fn(app_id);
            }
        }

        offset += record_count;
    }
}

auto HasOldForwarder(u64 kefirhub_tid, u64 skip_tid) -> bool {
    bool found = false;
    ForEachOldForwarder(kefirhub_tid, skip_tid, [&](u64) {
        found = true;
    });
    return found;
}

void CleanOldInstalledForwarders(u64 kefirhub_tid, u64 skip_tid) {
    ForEachOldForwarder(kefirhub_tid, skip_tid, [](u64 tid) {
        log_write("[ForwarderAuto] Deleting old forwarder title ID: %016lx\n", tid);
        nsDeleteApplicationCompletely(tid);
    });
}

auto HasOwnKefirHubIcon(u64 kefirhub_tid, u64 skip_tid) -> bool {
    if (IsInstalled(kefirhub_tid)) {
        return true;
    }

    constexpr s32 CHUNK_SIZE = 32;
    std::vector<NsApplicationRecord> records(CHUNK_SIZE);
    s32 offset = 0;

    while (!g_stop_requested) {
        s32 record_count = 0;
        if (R_FAILED(nsListApplicationRecord(records.data(), records.size(), offset, &record_count)) || record_count <= 0) {
            break;
        }

        for (s32 i = 0; i < record_count; i++) {
            if (g_stop_requested) {
                return false;
            }
            const u64 app_id = records[i].application_id;
            if (app_id == skip_tid) {
                continue;
            }
            if ((app_id & 0xFF00000000000000ULL) != 0x0500000000000000ULL) {
                continue;
            }
            if (IsKefirHubName(TitleName(app_id))) {
                return true;
            }
        }

        offset += record_count;
    }
    return false;
}

void CleanStaleOwnForwarders(u64 kefirhub_tid, u64 skip_tid) {
    constexpr s32 CHUNK_SIZE = 32;
    std::vector<NsApplicationRecord> records(CHUNK_SIZE);
    s32 offset = 0;

    while (!g_stop_requested) {
        s32 record_count = 0;
        if (R_FAILED(nsListApplicationRecord(records.data(), records.size(), offset, &record_count)) || record_count <= 0) {
            break;
        }

        for (s32 i = 0; i < record_count; i++) {
            if (g_stop_requested) {
                return;
            }
            const u64 app_id = records[i].application_id;
            if (app_id == kefirhub_tid || app_id == skip_tid) {
                continue;
            }
            if ((app_id & 0xFF00000000000000ULL) != 0x0500000000000000ULL) {
                continue;
            }
            if (IsStaleOwnForwarder(TitleName(app_id), app_id, kefirhub_tid)) {
                log_write("[ForwarderAuto] Deleting stale Kefir Hub forwarder: %016lx\n", app_id);
                nsDeleteApplicationCompletely(app_id);
            }
        }

        offset += record_count;
    }
}

void NotifyUi(const Plan& plan) {
#if DOCS_DEMO
    // Eden: the old forwarder is "removed" on every launch and the notice would open every screenshot.
    return;
#endif
    const char* key = nullptr;
    switch (plan.notice) {
    case Notice::OldWillBeRemoved:
        key = "An old Homebrew Menu forwarder is still on the HOME Menu. It can cause errors, so it is being removed now. You can keep using this Kefir Hub icon.";
        break;
    case Notice::UseNewNextTime:
        key = plan.install_new
            ? "Kefir Hub is installing a HOME Menu icon so you can launch it without this old Homebrew Menu forwarder. Next time, open that new icon. This old one cannot be removed while you are using it; it will be removed automatically afterwards."
            : "Kefir Hub already has a HOME Menu icon. Next time, launch from that icon. This old Homebrew Menu forwarder cannot be removed while you are using it; it will be removed automatically afterwards.";
        break;
    case Notice::PreferHomeIcon:
        if (plan.install_new && plan.delete_old) {
            key = "Kefir Hub is adding its own icon to the HOME Menu.\n\nStarted from Album or the Homebrew Menu, Kefir Hub runs as an applet with little memory, so large installs (NSZ) can fail. Started from its HOME Menu icon, it gets all the memory, like a game.\n\nNext time, press HOME and open Kefir Hub from its new icon. The icon only starts /switch/kefir-hub.nro and takes almost no space.\n\nAn old Homebrew Menu forwarder is being removed now because it can cause errors.";
        } else if (plan.install_new) {
            key = "Kefir Hub is adding its own icon to the HOME Menu.\n\nStarted from Album or the Homebrew Menu, Kefir Hub runs as an applet with little memory, so large installs (NSZ) can fail. Started from its HOME Menu icon, it gets all the memory, like a game.\n\nNext time, press HOME and open Kefir Hub from its new icon. The icon only starts /switch/kefir-hub.nro and takes almost no space.";
        } else {
            key = "An old Homebrew Menu forwarder is being removed from the HOME Menu because it can cause errors. Next time, launch Kefir Hub from its HOME Menu icon, not Album.";
        }
        break;
    case Notice::None:
        return;
    }

    // On the first start the welcome page explains the HOME icon; the notice must neither cut the
    // language list nor be shown before the language is chosen. Other notices wait for the page to close.
    const bool welcome_covers = plan.notice == Notice::PreferHomeIcon && plan.install_new;
    evman::push(evman::FunctionalEventData{[key, welcome_covers]() {
        if (ui::FirstStartActive()) {
            if (!welcome_covers) {
                g_deferred_notice = key;
            }
            return;
        }
        App::Push<ui::OptionBox>(i18n::get(key), "OK"_i18n, [](auto){});
    }}, false);
}

auto InstallKefirHubForwarder(u64 kefirhub_tid, bool recreate = false) -> Result {
    if (g_stop_requested) {
        R_THROW(Result_FsNotActive);
    }
    if (!App::IsEmummc()) {
        log_write("[ForwarderAuto] Refusing to install forwarder: current environment is not confirmed EmuNAND\n");
        R_THROW(Result_FsNotActive);
    }

    log_write("[ForwarderAuto] Generating and installing KefirHub forwarder (%016lx)...\n", kefirhub_tid);

    const auto exe_path = App::GetExePath();
    OwoConfig config{};
    config.nro_path = App::GetReplaceHbmenuEnable() ? "/hbmenu.nro" : exe_path.toString();
    config.title_id = kefirhub_tid;
    nro_get_nacp(exe_path, config.nacp);
    config.icon = nro_get_icon(exe_path);
    if (config.icon.empty()) {
        config.icon = ImageGetDefaultIcon();
    }

    config.name = "Kefir Hub";
    config.author = "rashevskyv";
    std::string nro_name = nacp_util::GetName(config.nacp);
    if (!nro_name.empty()) {
        config.name = nro_name;
    }
    std::string nro_author = nacp_util::GetAuthor(config.nacp);
    if (!nro_author.empty()) {
        config.author = nro_author;
    }

    config.options = HubIconOptions();

    const auto rc = install_forwarder(nullptr, config, NcmStorageId_SdCard, recreate);
    if (R_FAILED(rc)) {
        log_write("[ForwarderAuto] Failed to install KefirHub forwarder: 0x%X\n", rc);
        return rc;
    }
    log_write("[ForwarderAuto] KefirHub forwarder installed successfully (%016lx)\n", kefirhub_tid);
    R_SUCCEED();
}

void ThreadFunc(void*) {
    ON_SCOPE_EXIT(g_thread_active = false);

    if (App::GetExePath().empty()) {
        return;
    }

    const u64 kefirhub_tid = KEFIR_HUB_FORWARDER_TID;
    const u64 own_tid = GetOwnProgramId();

    if (R_FAILED(nsInitialize())) {
        return;
    }
    ON_SCOPE_EXIT(nsExit());

    const auto own_name = own_tid ? TitleName(own_tid) : std::string{};
    const auto src = ClassifyLaunch(App::IsApplication(), own_tid, kefirhub_tid, own_name);
    const bool new_installed = (src == LaunchSource::NewForwarder) || IsInstalled(kefirhub_tid);
    const bool old_installed = HasOldForwarder(kefirhub_tid, own_tid);
    auto plan = Decide(src, new_installed, old_installed);

    // A game or title-mode launch may use another Hub icon. Do not replace it
    // while that application is running; applet launches can recreate the icon.
    if (src == LaunchSource::Album && App::IsApplication() && plan.install_new && HasOwnKefirHubIcon(kefirhub_tid, own_tid)) {
        log_write("[ForwarderAuto] skip install: a Kefir Hub HOME icon already exists\n");
        plan.install_new = false;
        if (!plan.delete_old) {
            plan.notice = Notice::None;
        }
    }

    // the icon is there, but a Hub of 0.14.232-0.14.240 made it with the 42-bit address space and it does not
    // start: make it again under the same title id (not while we run from it: then the next launch does it)
    if (!plan.install_new && new_installed && src != LaunchSource::NewForwarder) {
        if (const auto ver = TitleVersion(kefirhub_tid); InstalledIconNeedsReinstall(ver)) {
            log_write("[ForwarderAuto] the HOME icon was made by %s (42-bit): making it again\n", ver.c_str());
            plan.install_new = true;
        }
    }

    // Do not automatically install forwarders if booted in SysNAND or unknown environment,
    // protecting clean SysNAND from ban risk.
    if (!App::IsEmummc()) {
        log_write("[ForwarderAuto] skip install: current environment is not confirmed EmuNAND\n");
    }
    ApplyEmuNandSafetyGate(plan, App::IsEmummc());

    log_write("[ForwarderAuto] launch=%d own=%016lx new=%u old=%u install=%u delete=%u\n",
        (int)src, own_tid, new_installed, old_installed, plan.install_new, plan.delete_old);

    if (g_stop_requested) {
        return;
    }

    const bool recreate = RecreateAlbumIcon(App::IsApplet(), new_installed, App::IsEmummc());
    if (recreate) {
        plan.install_new = true;
    }
    bool have_new = !recreate && ((src == LaunchSource::NewForwarder) || IsInstalled(kefirhub_tid));
    if (plan.install_new) {
        if (R_SUCCEEDED(InstallKefirHubForwarder(kefirhub_tid, recreate))) {
            have_new = true;
        } else if (recreate) {
            evman::push(evman::FunctionalEventData{[](){
                App::Notify("Failed to install forwarder"_i18n);
            }}, false);
        }
    }
    if (plan.delete_old && have_new) {
        CleanOldInstalledForwarders(kefirhub_tid, own_tid);
    }
    // Our previous HOME icon (different path-hash TID) is not an HBL forwarder,
    // so the old-forwarder pass skips it. Remove it once the current one exists,
    // except the title we launched from — that one goes on the next launch.
    if (have_new) {
        CleanStaleOwnForwarders(kefirhub_tid, own_tid);
    }
    NotifyUi(plan);
}

#ifndef __SWITCH2__ // Switch 2: no forwarder install (see StartCheck)
void InstallHubHomeIcon() {
    OwoConfig config{};
    if (!ui::menu::MakeHubForwarderConfig(config)) {
        return; // the error box says why
    }
    config.options = HubIconOptions();
    App::Push<ui::ProgressBox>(0, "Installing Forwarder"_i18n, config.name, [config](auto pbox) mutable -> Result {
        return App::Install(pbox, config);
    }, [](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Failed to install forwarder"_i18n);
            return;
        }
        App::PlaySoundEffect(SoundEffect_Install);
        App::Push<ui::OptionBox>("The Kefir Hub icon is on the HOME Menu now.\n\nPress HOME, open Kefir Hub from that icon and try again."_i18n, "OK"_i18n, [](auto){});
    });
}
#endif

} // namespace

void LeadToHomeIcon([[maybe_unused]] const std::string& headline, [[maybe_unused]] std::function<void()> with_icon, std::function<void()> without_icon) {
#ifndef __SWITCH2__
    if (IsHubForwarderInstalled()) {
        with_icon();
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
            headline + "\n\n" + (emummc
                ? "Add the Kefir Hub icon to the HOME Menu? Started from that icon, Kefir Hub has all the memory."_i18n
                : "Do you use this system (sysMMC) as your main one? If yes, Kefir Hub adds its icon to the HOME Menu. Started from that icon, it has all the memory.\n\nAnswer No if you keep sysMMC clean for online play."_i18n),
            emummc ? "Back"_i18n : "No"_i18n,
            emummc ? "Install"_i18n : "Yes"_i18n,
            0, [without_icon](auto op_index) {
                s_offer = Answered;
                if (op_index && *op_index) {
                    InstallHubHomeIcon();
                } else {
                    without_icon();
                }
            });
        return;
    }
#endif
    without_icon();
}

void ShowDeferredNotice() {
    if (const auto* key = g_deferred_notice.exchange(nullptr)) {
        App::Push<ui::OptionBox>(i18n::get(key), "OK"_i18n, [](auto){});
    }
}

auto HubIconOptions() -> ForwarderOptions {
    ForwarderOptions options{};
    options.address_space = ForwarderAddressSpaceDefault(); // 39-bit (42-bit did not start on 23.0.1)
    options.core_mode = CpuCoreMode::Three;
    options.screenshot = true;
    options.video_capture = true;
    options.profile_selection = false;
    options.svc_debug_mode = ForwarderSvcDebugMode::Disabled;
    return options;
}

auto IsHubForwarderInstalled() -> bool {
    // ns may be closed here: without it IsInstalled says "not installed".
    if (R_FAILED(nsInitialize())) {
        return false;
    }
    ON_SCOPE_EXIT(nsExit());
    return IsInstalled(KEFIR_HUB_FORWARDER_TID);
}

auto PointHubForwarderAtHbmenu() -> Result {
    // runs on a ProgressBox thread: let the start-up check finish its own install of the same title first.
    while (g_thread_active) {
        svcSleepThread(50'000'000);
    }
    // ns may be closed here: without it IsInstalled says "not installed" and the copy would go with the icon pointing at it.
    if (const auto rc = nsInitialize(); R_FAILED(rc)) {
        return rc;
    }
    ON_SCOPE_EXIT(nsExit());
    if (!IsInstalled(KEFIR_HUB_FORWARDER_TID)) {
        R_SUCCEED();
    }
    // started from that very icon as /hbmenu.nro: it already points there and cannot be reinstalled while it runs.
    if (App::IsHbmenu() && GetOwnProgramId() == KEFIR_HUB_FORWARDER_TID) {
        R_SUCCEED();
    }
    if (!App::GetReplaceHbmenuEnable() && !App::IsHbmenu()) {
        R_THROW(Result_FsInvalidType); // the target would be this executable, not /hbmenu.nro
    }
    return InstallKefirHubForwarder(KEFIR_HUB_FORWARDER_TID);
}

void StartCheck() {
#ifdef __SWITCH2__
    return; // the HOME menu forwarder is an installed title: no install on Switch 2
#endif
    if (g_thread_created.exchange(true)) {
        return;
    }

    g_stop_requested = false;
    g_thread_active = true;
    if (R_FAILED(threadCreate(&g_check_thread, ThreadFunc, nullptr, nullptr, 1024 * 64, PRIO_PREEMPTIVE, -2))) {
        log_write("[ForwarderAuto] failed to create forwarder check thread\n");
        g_thread_active = false;
        g_thread_created = false;
        return;
    }

    if (R_FAILED(threadStart(&g_check_thread))) {
        threadClose(&g_check_thread);
        log_write("[ForwarderAuto] failed to start forwarder check thread\n");
        g_thread_active = false;
        g_thread_created = false;
        return;
    }
}

void StopCheck() {
    if (g_thread_created.exchange(false)) {
        g_stop_requested = true;
        threadWaitForExit(&g_check_thread);
        threadClose(&g_check_thread);
        g_thread_active = false;
    }
}

} // namespace sphaira::forwarder_auto
