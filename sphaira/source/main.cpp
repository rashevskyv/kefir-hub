#include <switch.h>
#include <memory>
#include <cstdint>
#include <cstddef>
#include "app.hpp"
#include "launch32.hpp"
#include "battery_charge.hpp"
#include "log.hpp"
#include "net.hpp"
#include "nxlink.h"
#include "web.hpp"

int main(int argc, char** argv) {
    // hbloader always passes our path; an emulator (Eden) starts the .nro with no argv.
    static char default_path[] = "sdmc:/switch/kefir-hub.nro";
    auto app = std::make_unique<sphaira::App>(argc && argv ? argv[0] : default_path);
#ifndef __SWITCH2__
    sphaira::launch32::Cleanup();
#endif
    app->Loop();
    return 0;
}

extern "C" {

extern char* fake_heap_start;
extern char* fake_heap_end;

extern size_t __nx_heap_size;

void __libnx_initheap(void) {
    if (envHasHeapOverride()) {
        void* override_addr_ptr = envGetHeapOverrideAddr();
        size_t override_size = envGetHeapOverrideSize();
        uintptr_t override_addr = (uintptr_t)override_addr_ptr;

        if (override_size == 0 || override_addr == 0 || (override_addr + override_size) <= override_addr) {
            diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_HeapAllocFailed));
        }

        uintptr_t override_end = override_addr + override_size;
        uintptr_t cur_addr = override_addr;

        uintptr_t best_start = 0;
        size_t best_size = 0;
        uintptr_t current_usable_start = 0;
        size_t current_usable_size = 0;

        while (cur_addr < override_end) {
            MemoryInfo info{};
            u32 pageinfo = 0;
            Result rc = svcQueryMemory(&info, &pageinfo, cur_addr);
            if (R_FAILED(rc)) {
                diagAbortWithResult(rc);
            }

            if (info.size == 0 || (info.addr + info.size) <= info.addr || cur_addr < info.addr || cur_addr >= (info.addr + info.size)) {
                diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_HeapAllocFailed));
            }

            uintptr_t mem_end = (uintptr_t)(info.addr + info.size);
            uintptr_t block_start = ((uintptr_t)info.addr < override_addr) ? override_addr : (uintptr_t)info.addr;
            uintptr_t block_end = (mem_end > override_end) ? override_end : mem_end;
            size_t block_size = block_end - block_start;

            bool is_usable = ((info.type & MemState_Type) == MemType_Heap) &&
                             (info.perm == Perm_Rw) &&
                             (info.attr == 0);

            if (is_usable && (block_start % 0x1000 == 0) && (block_size % 0x1000 == 0)) {
                if (current_usable_size > 0 && (current_usable_start + current_usable_size) == block_start) {
                    current_usable_size += block_size;
                } else {
                    if (current_usable_size > best_size) {
                        best_size = current_usable_size;
                        best_start = current_usable_start;
                    }
                    current_usable_start = block_start;
                    current_usable_size = block_size;
                }
            } else {
                if (current_usable_size > best_size) {
                    best_size = current_usable_size;
                    best_start = current_usable_start;
                }
                current_usable_start = 0;
                current_usable_size = 0;
            }

            if (mem_end <= cur_addr) {
                diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_HeapAllocFailed));
            }
            cur_addr = mem_end;
        }

        if (current_usable_size > best_size) {
            best_size = current_usable_size;
            best_start = current_usable_start;
        }

        if (best_size == 0) {
            diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_HeapAllocFailed));
        }

        fake_heap_start = (char*)best_start;
        fake_heap_end = (char*)(best_start + best_size);
    } else {
        size_t size = __nx_heap_size;

        if (size == 0) {
            u64 total_mem = 0, used_mem = 0;
            svcGetInfo(&total_mem, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
            svcGetInfo(&used_mem, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);

            size = 0x20000000;
            if (used_mem + 0x200000 < total_mem) {
                size = (total_mem - used_mem - 0x200000) & ~0x1FFFFFULL;
                if (size == 0) {
                    size = 0x20000000;
                }
            }
        }

        void* addr = nullptr;
        Result rc = svcSetHeapSize(&addr, size);
        if (R_FAILED(rc)) {
            diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_HeapAllocFailed));
        }

        fake_heap_start = (char*)addr;
        fake_heap_end = (char*)((uintptr_t)addr + size);
    }
}

extern u32 __nx_applet_exit_mode;

// Freeze hunt on Switch 2: the second start of the Hub can stop on a black screen before the "[START]" line.
// Each line names the step that begins now, so the last line in errors.txt is the step that did not return.
// This runs before the global constructors: only constants and C code are safe here.
static void InitMark([[maybe_unused]] const char* step) {
#ifdef __SWITCH2__
    log_write_error("[INIT] %s", step);
#endif
}

void userAppInit(void) {
#ifdef __SWITCH2__
    const sphaira::TimeStamp ts;
    // A random value that the kernel gives each process: the same one as in the start before means that the loader
    // started this .nro inside the old process. Not svcGetProcessId: a forbidden svc is a crash, and the runtime
    // reads this value at each start anyway. "begin" also covers appletLockExit below.
    u64 process = 0;
    svcGetInfo(&process, InfoType_RandomEntropy, INVALID_HANDLE, 0);
    log_write_error("[INIT] begin, process %08X, console up %llu s", (unsigned)process,
        (unsigned long long)(armTicksToNs(armGetSystemTick()) / 1'000'000'000));
#endif
    sphaira::App::SetBoostMode(true);

    // https://github.com/mtheall/ftpd/blob/e27898f0c3101522311f330e82a324861e0e3f7e/source/switch/init.c#L31
    const SocketInitConfig socket_config_application = {
        .tcp_tx_buf_size = 1024 * 64,
        .tcp_rx_buf_size = 1024 * 64,
        .tcp_tx_buf_max_size = 1024 * 1024 * 4,
        .tcp_rx_buf_max_size = 1024 * 1024 * 4,
        .udp_tx_buf_size = 0x2400, // same as default
        .udp_rx_buf_size = 0xA500, // same as default
        .sb_efficiency = 8,
        .num_bsd_sessions = 3,
        .bsd_service_type = BsdServiceType_Auto,
    };

    const SocketInitConfig socket_config_applet = {
        .tcp_tx_buf_size = 1024 * 32,
        .tcp_rx_buf_size = 1024 * 64,
        .tcp_tx_buf_max_size = 1024 * 256,
        .tcp_rx_buf_max_size = 1024 * 256,
        .udp_tx_buf_size = 0x2400, // same as default
        .udp_rx_buf_size = 0xA500, // same as default
        .sb_efficiency = 4,
        .num_bsd_sessions = 3,
        .bsd_service_type = BsdServiceType_Auto,
    };

    const auto is_application = sphaira::App::IsApplication();

    const auto socket_config = is_application ? socket_config_application : socket_config_applet;

    Result rc;
    // the Switch 2 hbmenu holds the exit lock too (checked in its source), so it is back.
    if (R_FAILED(rc = appletLockExit()))
        diagAbortWithResult(rc);
    // the multi-connection download has 6 sockets waiting in poll() at once, each holding a bsd session while it waits:
    // more sessions let them run side by side. A console that refuses that many gets the usual 3.
    auto wide_socket_config = socket_config;
    wide_socket_config.num_bsd_sessions = 6;
    InitMark("sockets");
    if (R_FAILED(rc = socketInitialize(&wide_socket_config)) && R_FAILED(rc = socketInitialize(&socket_config)))
        diagAbortWithResult(rc);
    InitMark("pl");
    if (R_FAILED(rc = plInitialize(PlServiceType_User)))
        diagAbortWithResult(rc);
    InitMark("psm");
    if (R_FAILED(rc = psmInitialize()))
        diagAbortWithResult(rc);
    InitMark("nifm");
    // nifm:a is what lets sphaira clear airplane mode when something that needs
    // the network is started offline (see net::TryConnect). it is not granted
    // everywhere sphaira runs, so nifm:u stays the fallback -- every other nifm
    // call we make is available on both.
#ifdef __SWITCH2__
    // Switch 2: nifm:u only, as the stock hbmenu. Airplane mode is not cleared there.
    if (true) {
#else
    if (R_FAILED(nifmInitialize(NifmServiceType_Admin))) {
#endif
        if (R_FAILED(rc = nifmInitialize(NifmServiceType_User)))
            diagAbortWithResult(rc);
    }
    InitMark("account");
    // acc:u0 needs a launch property, which an emulator does not give an .nro: fall back to acc:u1.
    if (R_FAILED(rc = accountInitialize(is_application ? AccountServiceType_Application : AccountServiceType_System)) &&
        R_FAILED(rc = accountInitialize(AccountServiceType_System)))
        diagAbortWithResult(rc);
    InitMark("set");
    if (R_FAILED(rc = setInitialize()))
        diagAbortWithResult(rc);
    InitMark("hidsys");
    if (R_FAILED(rc = hidsysInitialize()))
        diagAbortWithResult(rc);
    InitMark("ncm");
    if (R_FAILED(rc = ncmInitialize()))
        diagAbortWithResult(rc);

    // it doesn't matter if this fails.
    appletSetScreenShotPermission(AppletScreenShotPermission_Enable);
#ifdef __SWITCH2__
    log_write_error("[INIT] services ready (%zu ms)", ts.GetMs());
#endif
}

// Linked with -Wl,--wrap=tmemClose (sphaira/CMakeLists.txt). libnx's tmemClose frees the backing
// block right after closing our handle, but the server (bsdsocket for the socket buffers) can still
// hold the pages for a moment; free() then writes into a locked page. Crash 2026-12-04: Data Abort
// in _free_r <- tmemClose <- _bsdCleanup <- socketExit, after sotn.nro had left its bsd client open
// in the shared hbloader process; bsdsocket went fatal right after. Wait for the pages instead,
// and leave the block alone on timeout. The next NRO can reuse unlocked heap pages,
// while the loader must exclude pages that the kernel still marks as borrowed.
void __libnx_free(void* p);
Result __real_tmemClose(TransferMemory* t);
Result __wrap_tmemClose(TransferMemory* t) {
    if (!t->src_addr) {
        return __real_tmemClose(t);
    }
    if (t->map_addr) {
        R_TRY(tmemUnmap(t));
    }

    const Result rc = tmemCloseHandle(t);
    const auto address = reinterpret_cast<u64>(t->src_addr);
    MemoryInfo info{};
    u32 page_info = 0;
    for (int i = 0; i < 1000; i++) { // up to 1 s
        if (R_FAILED(svcQueryMemory(&info, &page_info, address))) {
            break;
        }
        // A transfer created with Perm_Rw can be writable while still borrowed.
        if ((info.perm & Perm_Rw) == Perm_Rw && !(info.attr & MemAttr_IsBorrowed) &&
            info.addr <= address && info.size >= t->size && address - info.addr <= info.size - t->size) {
            __libnx_free(t->src_addr);
            t->src_addr = nullptr;
            return rc;
        }
        svcSleepThread(1'000'000);
    }

    log_write_error("[SHUTDOWN] tmem %p (0x%zX) still held by the server: not freed", t->src_addr, t->size);
    t->src_addr = nullptr;
    return rc;
}

#ifdef __SWITCH2__
// Linked with -Wl,--wrap=usbHsInitialize (sphaira/CMakeLists.txt): the Hub never opens usb:hs on Switch 2.
// The open fails there (every log has a closed session, 0xE401: no USB drive, no phone), and after a try
// the next game hangs the whole console: a test build with the menu and this call alone did it (2026-12-25).
Result __wrap_usbHsInitialize(void) {
    return MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
}
#endif

void userAppExit(void) {
    log_write_error("[SHUTDOWN] begin userAppExit");
    sphaira::TimeStamp ts;

    sphaira::WebShareStop();
    sphaira::net::Exit();

    // the nxlink thread polls sockets: it must be gone before socketExit, whatever the setting says now
    // (crash report 2026-10-17: Data Abort in poll() -> _socketGetFd while userAppExit ran). Safe to repeat.
    nxlinkExit();

#ifndef __SWITCH2__
    nvExit(); // closes a reference that something left open: libnx does not do that before the next .nro
#endif
    // Switch 2: not ours to close. When eglTerminate cannot retire the GPU, OunceVK needs its nv session
    // for its own exit hook (__nx_gpu_exit), which runs after this function.
    socketExit();
    nifmExit();
    ncmExit();
    hidsysExit();
    setExit();
    accountExit();
#ifndef __SWITCH2__ // Switch 2: the Hub never touches the charger (bq24193 over i2c)
    sphaira::battery::charge::RestoreIfLeftOff(); // charging must never stay off after the Hub
    if (sphaira::battery::charge::HizActive()) {
        sphaira::battery::charge::HizRelease();
    }
    sphaira::battery::charge::StopWatchdog();
#endif
    psmExit();
    plExit();

    // a holder still active at exit (the 60 s after an FTP or MTP transfer) never released these;
    // on Switch 2 the next program runs in this process and libounce does not reset them.
    // They run before the "end userAppExit" line, so a hang in them leaves an unfinished shutdown in errors.txt.
    appletSetAutoSleepDisabled(false);
    appletSetMediaPlaybackState(false);

    // mode 0: back to the loader, in the same process. Mode 1: the process ends (applet.c of the runtime).
    log_write_error("[SHUTDOWN] end userAppExit (%zu ms), exit mode %u", ts.GetMs(), __nx_applet_exit_mode);

    // NOTE (DMC): prevents exfat / fat32 corruption on all SD cards.
    fsdevCommitDevice("sdmc");

    sphaira::App::SetBoostMode(false);
    svcSleepThread(50'000'000);
#ifndef __SWITCH2__
    sphaira::launch32::Finish(); // returns only for a normal exit or a failed restart
#endif
    appletUnlockExit();
}

} // extern "C"
