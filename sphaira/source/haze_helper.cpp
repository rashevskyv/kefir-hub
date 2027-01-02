#include "haze/haze_internal.hpp"

#include "app.hpp"
#include "content_changes.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "evman.hpp"
#include "forwarder_auto_install.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/sd_inbox.hpp"
#include <usbhsfs.h>

#include <functional>
#include <memory>
#include <string>
#include <haze.h>
#if ENABLE_NETWORK_INSTALL
#include "ui/menus/dbi_menu.hpp"
#include "ui/menus/install_stream_menu_base.hpp"
#endif

namespace sphaira::haze {

#if ENABLE_NETWORK_INSTALL
// ive given up with good names.
void on_thing() {
    log_write("[MTP] doing on_thing\n");
    SCOPED_MUTEX(&g_shared_data.mutex);
    log_write("[MTP] locked on_thing\n");

    if (!g_shared_data.in_progress) {
        if (!g_shared_data.current_file.empty()) {
            log_write("[MTP] pushing new file data\n");
            if (!g_shared_data.on_start || !g_shared_data.on_start(g_shared_data.current_file.c_str())) {
                g_shared_data.current_file.clear();
            } else {
                log_write("[MTP] success on new file push\n");
                g_shared_data.in_progress = true;
            }
        }
    }
}

bool HasActiveTransfer() {
    SCOPED_MUTEX(&g_shared_data.mutex);
    return !g_shared_data.current_file.empty() || g_shared_data.in_progress;
}
#else
bool HasActiveTransfer() {
    return false;
}
#endif

namespace {

// bytes of the file in flight (the last progress report); guarded by g_mtp_ui_mutex
s64 g_mtp_file_bytes = 0;

void StartMtpProgressBox() {
    evman::push(evman::FunctionalEventData {
        []() {
            log_write("[MTP-UI] UI event triggered, creating ProgressBox\n");
            std::string init_filename;
            {
                SCOPED_MUTEX(&g_mtp_ui_mutex);
                if (!OnUiLaunch(g_mtp_state, g_should_exit)) {
                    return;
                }
                init_filename = g_mtp_current_filename;
            }

#if ENABLE_NETWORK_INSTALL
            if (auto session = App::GetActiveInstallSession()) {
                if (session->GetOrigin() == ui::menu::dbi::TransportOrigin::Mtp
                    && !ui::menu::stream::BackgroundInstaller::IsInstalling()
                    && (session->AllPackagesTerminal() || session->GetState() == ui::menu::dbi::State::Summary
                        || session->GetState() == ui::menu::dbi::State::Cancelled || session->GetState() == ui::menu::dbi::State::Failed)) {
                    session->RequestExit();
                }
            }
#endif

            // The ProgressBox worker starts in its constructor, before PushTransfer
            // decides whether the app can own it.
            auto push_state = std::make_shared<std::atomic<int>>(0);
            auto pbox_ptr = std::make_unique<ui::ProgressBox>(0, "Copying via MTP"_i18n, MtpParentDir(init_filename), [push_state](auto pbox) -> Result {
                while (push_state->load() == 0 && !pbox->ShouldExit()) {
                    svcSleepThread(1000000ULL);
                }
                if (push_state->load() != 1) {
                    R_SUCCEED();
                }
                std::string current_filename;
                u64 last_seq = 0;
                bool is_active = false;
                {
                    SCOPED_MUTEX(&g_mtp_ui_mutex);
                    g_mtp_pbox = pbox;
                    pbox->SetOverallOpen(static_cast<s64>(g_mtp_state.files_done), g_mtp_state.bytes_done);
                    current_filename = g_mtp_current_filename;
                    last_seq = g_mtp_state.seq;
                    is_active = g_mtp_state.active;
                }
                if (!current_filename.empty()) {
                    pbox->SetTitle(MtpParentDir(current_filename));
                    pbox->NewTransferForce(GetLastComponent(current_filename.c_str()));
                }

                u64 idle_start = is_active ? 0 : armTicksToNs(armGetSystemTick());
                constexpr u64 IDLE_TIMEOUT_NS = 1500000000ULL; // 1.5s

                while (!pbox->ShouldExit() && !g_should_exit) {
                    waitSingle(waiterForUEvent(&g_mtp_done_event), 50000000ULL); // 50ms
                    if (pbox->ShouldExit() || g_should_exit) {
                        break;
                    }

                    bool update_label = false;
                    std::string filename;
                    bool is_aborted = false;

                    {
                        SCOPED_MUTEX(&g_mtp_ui_mutex);
                        if (g_mtp_state.seq != last_seq) {
                            last_seq = g_mtp_state.seq;
                            filename = g_mtp_current_filename;
                            update_label = true;
                        }
                        is_active = g_mtp_state.active;
                        is_aborted = g_mtp_state.aborted;
                    }

                    if (is_aborted) {
                        break;
                    }

                    if (update_label && !filename.empty()) {
                        pbox->SetTitle(MtpParentDir(filename));
                        pbox->NewTransferForce(GetLastComponent(filename.c_str()));
                    }

                    const u64 now = armTicksToNs(armGetSystemTick());
                    if (update_label) {
                        idle_start = is_active ? 0 : now;
                    } else if (is_active) {
                        idle_start = 0;
                    } else {
                        if (idle_start == 0) {
                            idle_start = now;
                        } else if (now - idle_start >= IDLE_TIMEOUT_NS) {
                            SCOPED_MUTEX(&g_mtp_ui_mutex);
                            if (IsIdle(g_mtp_state, last_seq)) {
                                break;
                            }
                        }
                    }
                }

                const bool user_cancelled = pbox->ShouldExit() && !g_should_exit;
                bool should_cancel_worker = false;
                if (user_cancelled) {
                    {
                        SCOPED_MUTEX(&g_mtp_ui_mutex);
                        should_cancel_worker = OnWorkerCancel(g_mtp_state, last_seq);
                    }
                    if (should_cancel_worker) {
                        ::haze::CancelTransfer();
                    }
                    ueventSignal(&g_mtp_done_event);
                }

                {
                    SCOPED_MUTEX(&g_mtp_ui_mutex);
                    MarkHandled(g_mtp_state, last_seq);
                    g_mtp_pbox = nullptr;
                }

                if (user_cancelled) {
                    R_THROW(Result_TransferCancelled);
                }

                R_SUCCEED();
            }, [push_state](Result rc) {
                bool relaunch = false;
                {
                    SCOPED_MUTEX(&g_mtp_ui_mutex);
                    g_mtp_pbox = nullptr;
                    relaunch = OnUiClosed(g_mtp_state, push_state->load() == 1 && !g_should_exit);
                }

                if (relaunch) {
                    StartMtpProgressBox();
                } else {
                    // the batch is over: the bundles and archives it brought
                    evman::push(evman::FunctionalEventData{[]() { sd_inbox::OfferMtpDrops(); }}, false);
                }
            });

            pbox_ptr->SetCancelCallback([]() {
                bool should_cancel = false;
                {
                    SCOPED_MUTEX(&g_mtp_ui_mutex);
                    should_cancel = OnUserCancel(g_mtp_state);
                }
                if (should_cancel) {
                    ::haze::CancelTransfer();
                }
                ueventSignal(&g_mtp_done_event);
            });

            if (!App::PushTransfer(std::move(pbox_ptr))) {
                push_state->store(-1);
                SCOPED_MUTEX(&g_mtp_ui_mutex);
                OnUiClosed(g_mtp_state, false);
            } else {
                push_state->store(1);
            }
        }
    }, false);
}

} // namespace

void haze_callback(const ::haze::CallbackData *data) {
    if (g_should_exit) {
        return;
    }

    auto& e = *data;

    switch (e.type) {
        case ::haze::CallbackType_OpenSession:
            log_write("[LIBHAZE] Opening Session\n");
            App::Notify("MTP connected"_i18n);
            if (App::IsApplet()) {
                // the HOME icon query uses ns: on the UI thread. Without an icon the offer comes on the first drop.
                evman::push(evman::FunctionalEventData{[]() {
                    App::Notify(forwarder_auto::IsHubForwarderInstalled()
                        ? "Applet Mode has too little memory to install games over MTP. Open Kefir Hub from its HOME Menu icon."_i18n
                        : "Applet Mode has too little memory to install games over MTP."_i18n);
                }}, false);
            }
            break;
        case ::haze::CallbackType_CloseSession:
            log_write("[LIBHAZE] Closing Session\n");
            App::Notify("MTP disconnected"_i18n);
            {
                SCOPED_MUTEX(&g_mtp_ui_mutex);
                OnSessionEnd(g_mtp_state);
                if (g_mtp_pbox) {
                    g_mtp_pbox->RequestExit();
                }
            }
            ueventSignal(&g_mtp_done_event);
#if ENABLE_NETWORK_INSTALL
            if (auto session = App::GetActiveInstallSession()) {
                if (session->GetOrigin() == ui::menu::dbi::TransportOrigin::Mtp
                    && session->GetState() == ui::menu::dbi::State::Installing
                    && session->AllPackagesTerminal()) {
                    session->TransitionToSummary();
                }
            }
#endif
            break;

        case ::haze::CallbackType_CreateFile: {
            log_write("[LIBHAZE] Creating File: %s\n", e.file.filename);
            // a PC install app that found the console in MTP mode writes this file
            // (any storage) to ask for the USB install link; a user can drop it from Explorer too.
            const char* base = std::strrchr(e.file.filename, '/');
            base = base ? base + 1 : e.file.filename;
            if (!std::strcmp(base, App::PC_INSTALL_MARKER)) {
                evman::push(evman::FunctionalEventData{[]() { App::OfferPcInstallSwitch(); }});
            }
            break;
        }
        case ::haze::CallbackType_DeleteFile: log_write("[LIBHAZE] Deleting File: %s\n", e.file.filename); break;

        case ::haze::CallbackType_RenameFile: log_write("[LIBHAZE] Rename File: %s -> %s\n", e.rename.filename, e.rename.newname); break;
        case ::haze::CallbackType_RenameFolder: log_write("[LIBHAZE] Rename Folder: %s -> %s\n", e.rename.filename, e.rename.newname); break;

        case ::haze::CallbackType_CreateFolder: log_write("[LIBHAZE] Creating Folder: %s\n", e.file.filename); break;
        case ::haze::CallbackType_DeleteFolder: log_write("[LIBHAZE] Deleting Folder: %s\n", e.file.filename); break;

        case ::haze::CallbackType_ReadBegin:
        case ::haze::CallbackType_WriteBegin: {
            log_write("[LIBHAZE] Transfer Begin: %s \n", e.file.filename);
#if ENABLE_NETWORK_INSTALL
            {
                SCOPED_MUTEX(&g_shared_data.mutex);
                if (g_shared_data.in_progress && !g_shared_data.current_file.empty()) {
                    // the file name only: a Games install folder queues its English path,
                    // while Explorer writes into the folder's localized name.
                    if (std::strstr(e.file.filename, GetLastComponent(g_shared_data.current_file.c_str())) != nullptr) {
                        break;
                    }
                }
            }

            if (auto session = App::GetActiveInstallSession()) {
                if (session->GetOrigin() == ui::menu::dbi::TransportOrigin::Mtp
                    && !ui::menu::stream::BackgroundInstaller::IsInstalling()
                    && (session->AllPackagesTerminal() || session->GetState() == ui::menu::dbi::State::Summary
                        || session->GetState() == ui::menu::dbi::State::Cancelled || session->GetState() == ui::menu::dbi::State::Failed)) {
                    session->RequestExit();
                }
            }
#endif
            bool trigger_ui = false;
            {
                SCOPED_MUTEX(&g_mtp_ui_mutex);
                g_mtp_current_filename = e.file.filename;
                g_mtp_file_bytes = 0;
                trigger_ui = OnFileStart(g_mtp_state);
            }
            ueventSignal(&g_mtp_done_event);

            if (trigger_ui) {
                StartMtpProgressBox();
            }
            break;
        }

        case ::haze::CallbackType_ReadProgress:
        case ::haze::CallbackType_WriteProgress: {
            SCOPED_MUTEX(&g_mtp_ui_mutex);
            g_mtp_file_bytes = TransferredBytes(e.progress.offset, e.progress.size);
            if (g_mtp_pbox) {
                const s64 transferred = g_mtp_file_bytes;
                const s64 total = e.progress.total > 0 ? e.progress.total : 0;
                g_mtp_pbox->UpdateTransferForce(transferred, total);
                g_mtp_pbox->SetOverallOpen(static_cast<s64>(g_mtp_state.files_done), g_mtp_state.bytes_done + transferred);
            }
            break;
        }

        case ::haze::CallbackType_ReadEnd:
        case ::haze::CallbackType_WriteEnd: {
            {
                SCOPED_MUTEX(&g_mtp_ui_mutex);
                // the bytes and the abort tell a whole file from one the PC (or the cable) cut short
                log_write("[LIBHAZE] Transfer Finished%s: %s (%lld bytes)\n", e.file.aborted ? " (aborted)" : "", e.file.filename, static_cast<long long>(g_mtp_file_bytes));
                OnFileDone(g_mtp_state, e.file.aborted, g_mtp_file_bytes);
                if (g_mtp_pbox) {
                    g_mtp_pbox->SetOverallOpen(static_cast<s64>(g_mtp_state.files_done), g_mtp_state.bytes_done);
                }
            }
            ueventSignal(&g_mtp_done_event);
            // a file pushed from the PC into a homebrew folder: refresh the Homebrew list when it is done
            // (the fs proxy signals too, but only for the paths it opens itself).
            if (e.type == ::haze::CallbackType_WriteEnd && !e.file.aborted) {
                std::string_view written = e.file.filename;
                while (written.starts_with("//")) {
                    written.remove_prefix(1);
                }
                ui::menu::homebrew::NotifyFileCreated(written);
                sd_inbox::NoteMtpWrite(e.file.filename);
            }
            break;
        }
    }

    // the PC changed the card, on any of the MTP drives
    if (e.type == ::haze::CallbackType_DeleteFile || e.type == ::haze::CallbackType_RenameFile || e.type == ::haze::CallbackType_RenameFolder
        || e.type == ::haze::CallbackType_CreateFolder || e.type == ::haze::CallbackType_DeleteFolder || e.type == ::haze::CallbackType_WriteEnd) {
        NoteContentChange();
    }

    NoteFileActivity();
    App::NotifyFlashLed();
}

bool Init() {
    SCOPED_MUTEX(&g_mutex);
    if (g_is_running) {
        log_write("[MTP] already enabled, cannot open\n");
        return false;
    }

    {
        SCOPED_MUTEX(&g_mtp_ui_mutex);
        g_mtp_state.aborted = false;
    }

    struct MtpStorageDef {
        bool enabled;
        std::string custom_name;
        const char* default_name;
        std::function<std::shared_ptr<::haze::FileSystemProxyImpl>(const char* display_name)> factory;
    };

    std::vector<MtpStorageDef> storage_defs;
    storage_defs.push_back({
        App::GetMtpShowSd(),
        App::GetMtpNameSd(),
        "microSD card",
        [](const char* display_name) {
            return MakeFsProxy(std::make_unique<fs::FsNativeSd>(), "", display_name);
        }
    });

#if ENABLE_NETWORK_INSTALL && !defined(__SWITCH2__) // Switch 2: no game install
    // the install drive, unless the install folders sit in the Games drive
    storage_defs.push_back({
        App::GetMtpShowInstall() && !App::GetMtpInstallInGames(),
        App::GetMtpNameInstall(),
        "Install (NSP, XCI, NSZ, XCZ)",
        [](const char* display_name) {
            return MakeFsInstallProxy("install", display_name);
        }
    });
#endif

    storage_defs.push_back({
        App::GetMtpShowSaves(),
        "", // no custom-name option for the Saves drive.
        "Saves",
        [](const char* display_name) {
            return MakeFsSaveProxy("saves", display_name);
        }
    });

    storage_defs.push_back({
        App::GetMtpShowRawSaves(),
        "",
        "NAND Saves (USER:/save)",
        [](const char* display_name) {
            return MakeFsProxy(std::make_unique<fs::FsNativeBis>(FsBisPartitionId_User), "user_save", display_name, "/save");
        }
    });

    storage_defs.push_back({
        App::GetMtpShowRawSystemSaves(),
        "",
        "NAND System Saves (SYSTEM:/save)",
        [](const char* display_name) {
            return MakeFsProxy(std::make_unique<fs::FsNativeBis>(FsBisPartitionId_System), "system_save", display_name, "/save");
        }
    });

    storage_defs.push_back({
        App::GetMtpShowGames(),
        "", // no custom-name option for the Games drive.
        "Games",
        [](const char* display_name) {
            return MakeFsGameProxy("games", display_name);
        }
    });

    storage_defs.push_back({
        GetShowNand(),
        "",
        "NAND backup",
        [](const char* display_name) {
            return MakeFsNandProxy("nand", display_name);
        }
    });

    // read/write, like the NAND saves drives: the PC sees the raw .nca folders.
    constexpr struct { FsContentStorageId id; const char* internal; const char* name; } CONTENTS[]{
        { FsContentStorageId_SdCard, "contents_sd", "Contents (microSD card)" },
        { FsContentStorageId_User, "contents_user", "Contents (NAND user)" },
        { FsContentStorageId_System, "contents_system", "Contents (NAND system)" },
    };
    for (const auto& c : CONTENTS) {
        storage_defs.push_back({
            GetShowContents(),
            "",
            c.name,
            [c](const char* display_name) {
                return MakeFsProxy(std::make_unique<fs::FsNativeContentStorage>(c.id), c.internal, display_name);
            }
        });
    }

    // user-configured extra folders (Settings -> PC access -> MTP), each exposed
    // as its own storage rooted at that folder. names must be unique so libhaze
    // can address them; display defaults to the folder's leaf name.
    {
        int idx = 0;
        for (const auto& folder : App::GetMtpFolders()) {
            const char* leaf = std::strrchr(folder.c_str(), '/');
            std::string display = (leaf && leaf[1]) ? std::string(leaf + 1) : folder;
            std::string internal = "mntf" + std::to_string(idx++);
            storage_defs.push_back({
                true,
                std::move(display),
                "Folder",
                [folder, internal](const char* display_name) {
                    return MakeFsProxy(std::make_unique<fs::FsNativeSd>(), internal.c_str(), display_name, folder.c_str());
                }
            });
        }
    }

    // pinned mounts (folders or virtual mounts) requested from the file manager.
    // each needs its own internal id, or two storages would fight over one
    // devoptab name.
    for (const auto& pin : g_pinned) {
        storage_defs.push_back({
            true,
            pin.display_name,
            "Mounted",
            [pin](const char* display_name) {
                return MakeFsProxy(pin.fs_factory(), pin.internal.c_str(), display_name, pin.base_path.c_str());
            }
        });
    }

    for (const auto& def : storage_defs) {
        if (def.enabled) {
            const char* name = def.custom_name.empty() ? def.default_name : def.custom_name.c_str();
            g_fs_entries.emplace_back(def.factory(name));
        }
    }

    if (g_fs_entries.empty()) {
        log_write("[MTP] No MTP storages enabled\n");
        App::Notify("No MTP storages enabled"_i18n);
        return false;
    }

    ueventCreate(&g_mtp_done_event, true);
    {
        SCOPED_MUTEX(&g_mtp_ui_mutex);
        OnInit(g_mtp_state);
        g_mtp_pbox = nullptr;
        g_mtp_current_filename.clear();
    }

    g_should_exit = false;
    // MTP and USB storage may both be on: the drive stack is up while MTP does not serve a PC.
    if (usbHsFsGetStatusChangeUserEvent()) {
        usbHsFsExit();
    }

    if (!::haze::Initialize(haze_callback, THREAD_PRIO, THREAD_CORE, g_fs_entries)) {
        g_fs_entries.clear();
        location::InitUsbDrives();
        return false;
    }

    log_write("[MTP] started in %s mode\n", App::IsApplet() ? "applet" : "title");
    return g_is_running = true;
}

void Exit(bool reinit_usb_host) {
    SCOPED_MUTEX(&g_mutex);
    if (!g_is_running) {
        return;
    }

    g_is_running = false;
    g_should_exit = true;
    ueventSignal(&g_mtp_done_event);
    {
        SCOPED_MUTEX(&g_mtp_ui_mutex);
        OnSessionEnd(g_mtp_state);
        if (g_mtp_pbox) {
            g_mtp_pbox->RequestExit();
        }
    }
    ::haze::CancelTransfer();
    ::haze::Exit();
    g_fs_entries.clear();

    log_write("[MTP] exitied\n");

    if (reinit_usb_host) {
        // hand the port back to host so a flash drive is visible again (if "USB storage" is on).
        location::InitUsbDrives();
    }
}

bool IsRunning() {
    SCOPED_MUTEX(&g_mutex);
    return g_is_running;
}

bool IsRecovering() {
    SCOPED_MUTEX(&g_mutex);
    return g_is_running && ::haze::IsRecovering();
}

void ClearRecovering() {
    SCOPED_MUTEX(&g_mutex);
    if (g_is_running) {
        ::haze::ClearRecovering();
    }
}

bool MountFs(std::vector<PinnedMount> mounts) {
    // stop any running session, install the pinned storages, then (re)start so
    // the PC re-enumerates with the new storages present.
    Exit();
    g_pinned = std::move(mounts);
    for (size_t i = 0; i < g_pinned.size(); i++) {
        g_pinned[i].internal = "mnt" + std::to_string(i);
    }
    return Init();
}

void UnmountPinned() {
    g_pinned.clear();
    Exit();
}

bool HasPinned() {
    return !g_pinned.empty();
}

std::string GetPinnedName() {
    std::string out;
    for (const auto& pin : g_pinned) {
        if (!out.empty()) out += ", ";
        out += pin.display_name;
    }
    return out;
}

namespace {
auto ShowContentsOption() -> option::OptionBool& {
    static option::OptionBool opt{"config", "mtp_show_contents", false};
    return opt;
}
} // namespace

bool GetShowContents() {
    return ShowContentsOption().Get();
}

void SetShowContents(bool enable) {
    if (GetShowContents() != enable) {
        ShowContentsOption().Set(enable);
        if (App::GetMtpEnable()) {
            App::SetMtpEnable(false);
            App::SetMtpEnable(true);
        }
    }
}

} // namespace sphaira::haze
