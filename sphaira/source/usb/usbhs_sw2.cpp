// usb:hs for Switch 2. This file takes the place of libounce's usbhs.c: that one sends a bare process handle
// as command 0. Switch 2 refuses it, and then the next game hangs the whole console (tested on 2026-12-25).
// Every public usbHs* function is defined here, so the linker never takes usbhs.o from libounce;
// a function that is missing here gives a "multiple definition" error, not the old message.
//
// Nintendo does not document the service. What we know about it comes from two drivers that work on consoles:
// USB Tool for Switch 2 (github.com/ignotusbucius/usbtool-ns2, no licence) and usbms of the nx2 fork of kaiHEN
// (GPL-2.0-only). Take only facts from them, never code: neither licence fits the Hub.
// Control transfers are not known there: they return an error and libusbhsfs does without them
// (cmake/patch_libusbhsfs.cmake has the other half of this work).
//
// ponytail: one drive at a time, and a drive that gave one bad answer (a STALL too) must be plugged in again.
#include "usb/usbhs_sw2_wire.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <switch.h>
#include <cstdlib>
#include <cstring>

namespace {

namespace wire = sphaira::usbhs_sw2;

constexpr Result NotAvailable = MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
constexpr Result TransferFailed = MAKERESULT(Module_Libnx, LibnxError_IoError);
constexpr u64 TransferTimeout = 30'000'000'000; // long: a drive can write its whole cache before it answers
constexpr u64 CancelTimeout = 2'000'000'000;
constexpr u32 DataSize = 0x5000; // the size that is known to work

// Commands, by the object that takes them. All objects live in the domain of our one session.
enum ServiceCommand : u32 { OpenClient = 0 };
enum ClientCommand : u32 { GetStateEvent = 0, QueryOffer = 1, Acquire = 2 };
enum InterfaceCommand : u32 { OpenPipe = 4 };
enum EndpointCommand : u32 { Bind = 0, GetDoneEvent = 1, StartBatch = 2, Cancel = 3 };

struct Endpoint {
    Service s;
    u8* data;
    u8* reports; // one page, shared with the service
    TransferMemory tmem;
    bool tmem_made;
    Handle done;
    u32 transfer; // id of the last batch
    u32 running;  // its transfers without a report
};

// everything below is guarded by g_mutex
Mutex g_mutex;
u32 g_users;
bool g_open_failed; // never tried again
bool g_bind_failed; // no drive is taken after that
Service g_root, g_client, g_interface;
Handle g_state_event;
u32 g_looks;       // queries since the service was opened
u32 g_released_id; // the interface that we gave back: the same plug-in, not a new drive
UsbHsInterface g_drive;
Endpoint g_in, g_out;
bool g_attached, g_dead;
bool g_no_batches; // the service refused four transfers at once: the next drive gets them one by one

Event g_no_event; // libusbhsfs wants pointers to events; its patched thread never waits on them

// The next IPC call overwrites the reply.
Handle ReplyHandle() {
    const auto reply = hipcParseResponse(armGetTls());
    return reply.num_copy_handles ? reply.copy_handles[0] : reply.num_move_handles ? reply.move_handles[0] : INVALID_HANDLE;
}

// rc of a call that must return an object of our domain.
Result CheckObject(const char* what, Result rc, Service& s) {
    if (R_SUCCEEDED(rc) && !(serviceIsDomainSubservice(&s) && s.session == g_root.session)) {
        rc = NotAvailable;
    }
    log_write("[USBHS2] %s: 0x%X, object %u\n", what, rc, s.object_id);
    if (R_FAILED(rc)) {
        serviceClose(&s);
        s = {};
    }
    return rc;
}

void CloseHandle(Handle& handle) {
    if (handle != INVALID_HANDLE) {
        svcCloseHandle(handle);
        handle = INVALID_HANDLE;
    }
}

// The service can hold the pages for a moment after the close (see __wrap_tmemClose in main.cpp).
void FreePages(u8*& pages, size_t size) {
    const auto address = reinterpret_cast<u64>(pages);
    for (int i = 0; pages && i < 1000; i++) { // up to 1 s
        MemoryInfo info{};
        u32 page_info{};
        if (R_SUCCEEDED(svcQueryMemory(&info, &page_info, address)) && !info.attr && info.perm == Perm_Rw &&
            info.addr + info.size >= address + size) {
            std::free(pages);
            pages = nullptr;
        } else {
            svcSleepThread(1'000'000);
        }
    }
    if (pages) {
        log_write_error("[USBHS2] pages %p still in use: not freed", pages);
        pages = nullptr;
    }
}

void Detach() {
    if (!g_attached) {
        return;
    }
    for (auto* e : {&g_out, &g_in}) {
        if (e->running) {
            const auto rc = serviceDispatchIn(&e->s, Cancel, e->transfer);
            while (R_SUCCEEDED(rc) && e->running && R_SUCCEEDED(svcWaitSynchronizationSingle(e->done, CancelTimeout))) {
                svcResetSignal(e->done);
                wire::Reports reports{};
                wire::TakeReports(e->reports, reports);
                e->running -= std::min(e->running, reports.count);
            }
            log_write("[USBHS2] cancel: 0x%X, %u still running\n", rc, e->running);
        }
    }
    serviceClose(&g_out.s);
    serviceClose(&g_in.s);
    for (auto* e : {&g_out, &g_in}) {
        if (e->tmem_made) {
            tmemClose(&e->tmem);
        }
        CloseHandle(e->done);
        if (!e->running) { // else: leak them, the service can still use them
            FreePages(e->data, DataSize);
            FreePages(e->reports, wire::WIRE_PAGE);
        }
        *e = {};
    }
    serviceClose(&g_interface);
    g_interface = {};
    g_released_id = g_drive.inf.ID;
    g_attached = false;
    log_write("[USBHS2] drive %u released\n", g_released_id);
}

void Close() {
    Detach();
    CloseHandle(g_state_event);
    serviceClose(&g_client);
    serviceClose(&g_root);
    g_client = g_root = {};
    log_write("[USBHS2] closed\n");
}

Result Open() {
    g_looks = 0;
    g_released_id = 0;

    auto rc = smGetService(&g_root, "usb:hs");
    log_write("[USBHS2] get usb:hs: 0x%X\n", rc);
    if (R_SUCCEEDED(rc)) {
        rc = serviceConvertToDomain(&g_root);
        if (R_SUCCEEDED(rc) && !g_root.object_id) {
            rc = NotAvailable;
        }
        log_write("[USBHS2] domain: 0x%X, object %u\n", rc, g_root.object_id);
    }
    if (R_SUCCEEDED(rc)) {
        rc = serviceDispatchIn(&g_root, OpenClient, wire::ONLY_USB_DRIVES,
            .in_num_handles = 1,
            .in_handles = { CUR_PROCESS_HANDLE },
            .out_num_objects = 1,
            .out_objects = &g_client,
        );
        rc = CheckObject("open client", rc, g_client);
    }
    if (R_FAILED(rc)) {
        g_open_failed = true;
        Close();
        return rc;
    }

    const auto event_rc = serviceDispatch(&g_client, GetStateEvent);
    if (R_SUCCEEDED(event_rc)) {
        g_state_event = ReplyHandle();
    }
    log_write("[USBHS2] state event: 0x%X, handle 0x%X\n", event_rc, g_state_event);
    R_SUCCEED();
}

Result OpenEndpoint(Endpoint& e, const usb_endpoint_descriptor& desc) {
    const struct { u8 address; u8 pad[3]; u32 max_urbs; } in{desc.bEndpointAddress, {}, wire::MAX_URBS};
    const auto rc = serviceDispatchIn(&g_interface, OpenPipe, in,
        .out_num_objects = 1,
        .out_objects = &e.s,
    );
    return CheckObject("open endpoint", rc, e.s);
}

Result BindEndpoint(Endpoint& e) {
    e.data = static_cast<u8*>(aligned_alloc(wire::WIRE_PAGE, DataSize));
    e.reports = static_cast<u8*>(aligned_alloc(wire::WIRE_PAGE, wire::WIRE_PAGE));
    R_UNLESS(e.data && e.reports, MAKERESULT(Module_Libnx, LibnxError_OutOfMemory));
    std::memset(e.data, 0, DataSize);
    std::memset(e.reports, 0, wire::WIRE_PAGE);
    R_TRY(tmemCreateFromMemory(&e.tmem, e.reports, wire::WIRE_PAGE, Perm_Rw));
    e.tmem_made = true;

    // Must run at most once for an endpoint object, whatever it returns.
    const struct { u32 data_size, reports_size; u64 data; } in{DataSize, wire::WIRE_PAGE, reinterpret_cast<u64>(e.data)};
    auto rc = serviceDispatchIn(&e.s, Bind, in,
        .in_num_handles = 1,
        .in_handles = { e.tmem.handle },
    );
    log_write("[USBHS2] bind: 0x%X\n", rc);
    if (R_FAILED(rc)) {
        g_bind_failed = true;
        return rc;
    }

    rc = serviceDispatch(&e.s, GetDoneEvent);
    if (R_SUCCEEDED(rc)) {
        e.done = ReplyHandle();
    }
    log_write("[USBHS2] completion event: 0x%X, handle 0x%X\n", rc, e.done);
    R_TRY(rc);
    R_UNLESS(e.done != INVALID_HANDLE, NotAvailable);
    R_SUCCEED();
}

Result Attach() {
    const u32 id = g_drive.inf.ID;
    auto rc = serviceDispatchIn(&g_client, Acquire, id,
        .out_num_objects = 1,
        .out_objects = &g_interface,
    );
    R_TRY(CheckObject("acquire", rc, g_interface));

    g_attached = true;
    g_dead = false;
    rc = OpenEndpoint(g_out, g_drive.inf.output_endpoint_descs[0]);
    if (R_SUCCEEDED(rc)) rc = OpenEndpoint(g_in, g_drive.inf.input_endpoint_descs[0]);
    if (R_SUCCEEDED(rc)) rc = BindEndpoint(g_out);
    if (R_SUCCEEDED(rc)) rc = BindEndpoint(g_in);
    if (R_FAILED(rc)) {
        log_write("[USBHS2] the endpoints did not open: 0x%X\n", rc);
        Detach();
    }
    return rc;
}

// Asks which drive is on offer, but only when there can be a new one: the event fires when a drive comes
// or goes back. Around the start it can fire before we listen, so the first looks do not wait for it.
bool FindDrive() {
    const bool fired = g_state_event != INVALID_HANDLE && R_SUCCEEDED(svcWaitSynchronizationSingle(g_state_event, 0));
    if (fired) {
        svcResetSignal(g_state_event);
    }
    if (g_looks < 3) {
        g_looks++;
    } else if (!fired && g_state_event != INVALID_HANDLE) {
        return false;
    }

    wire::ProfileBytes raw{};
    const auto rc = serviceDispatch(&g_client, QueryOffer,
        .buffer_attrs = { SfBufferAttr_Out | SfBufferAttr_HipcPointer | SfBufferAttr_FixedSize },
        .buffers = { { raw.data(), raw.size() } },
    );
    log_write("[USBHS2] query: 0x%X, event %d\n", rc, fired); // 0x725: no drive
    if (R_FAILED(rc)) {
        return false;
    }

    wire::Profile profile;
    const bool usable = wire::ParseProfile(raw, profile);
    g_drive = {};
    g_drive.inf.ID = profile.id;
    static_assert(sizeof(g_drive.device_desc) == sizeof(profile.device));
    static_assert(sizeof(g_drive.inf.interface_desc) == sizeof(profile.interface));
    static_assert(sizeof(usb_endpoint_descriptor) == sizeof(profile.in));
    std::memcpy(&g_drive.device_desc, profile.device.data(), profile.device.size());
    std::memcpy(&g_drive.inf.interface_desc, profile.interface.data(), profile.interface.size());
    std::memcpy(&g_drive.inf.input_endpoint_descs[0], profile.in.data(), profile.in.size());
    std::memcpy(&g_drive.inf.output_endpoint_descs[0], profile.out.data(), profile.out.size());

    const bool again = profile.id == g_released_id;
    log_write("[USBHS2] interface %u, device %04x:%04x, in 0x%02x, out 0x%02x%s%s\n", profile.id,
        g_drive.device_desc.idVendor, g_drive.device_desc.idProduct, profile.in[2], profile.out[2],
        usable ? "" : ": not a drive we can use", again ? ": already released, ignored" : "");
    return usable && !again;
}

// One batch from the start of the bound buffer. After any doubt the drive stays dead: nothing more is sent to it.
Result Transfer(Endpoint& e, u32 size, u32& moved) {
    R_UNLESS(!g_dead, TransferFailed);
    g_dead = true;

    wire::Reports reports{};
    wire::TakeReports(e.reports, reports);
    if (reports.count) {
        log_write("[USBHS2] a report nobody waits for\n");
        return TransferFailed;
    }

    const u32 urbs = size > wire::WIRE_PAGE ? wire::MAX_URBS : 1;
    u32 sizes[wire::MAX_URBS];
    std::fill_n(sizes, urbs, size / urbs);
    armDCacheFlush(e.data, size);
    svcResetSignal(e.done);

    const struct { u32 offset, reserved; } in{};
    auto rc = serviceDispatchInOut(&e.s, StartBatch, in, e.transfer,
        .buffer_attrs = { SfBufferAttr_In | SfBufferAttr_HipcPointer },
        .buffers = { { sizes, urbs * sizeof(u32) } },
    );
    if (R_FAILED(rc)) {
        log_write("[USBHS2] batch of 0x%X: 0x%X\n", size, rc);
        g_no_batches = g_no_batches || urbs > 1;
        return rc;
    }

    e.running = urbs;
    while (reports.count < urbs) {
        // After a short transfer the drive has nothing for the rest: do not wait long for it.
        const bool failed = reports.error || reports.moved < u64(reports.count) * sizes[0];
        rc = svcWaitSynchronizationSingle(e.done, failed ? CancelTimeout : TransferTimeout);
        if (R_FAILED(rc)) {
            log_write("[USBHS2] batch of 0x%X: %u of %u reports, 0x%X\n", size, reports.count, urbs, rc);
            return rc; // Detach cancels the rest
        }
        svcResetSignal(e.done);
        wire::TakeReports(e.reports, reports);
        e.running = urbs - std::min(urbs, reports.count);
    }
    armDCacheFlush(e.data, size);

    // A batch that ends early is an error: the transfers after the short one have taken the bytes that follow.
    if (reports.count != urbs || reports.error || reports.moved > size || (urbs > 1 && reports.moved != size)) {
        log_write("[USBHS2] batch of 0x%X: %u reports, result 0x%X, moved 0x%lX\n", size, reports.count, reports.error, reports.moved);
        return reports.error ? reports.error : TransferFailed;
    }
    moved = reports.moved;
    g_dead = false;
    R_SUCCEED();
}

} // namespace

namespace sphaira::usbhs_sw2 {

void CloseForExit() {
    SCOPED_MUTEX(&g_mutex);
    if (g_users) {
        log_write_error("[USBHS2] %u users left at the exit", g_users);
        g_users = 0;
        Close();
    }
}

} // namespace sphaira::usbhs_sw2

extern "C" {

Result usbHsInitialize(void) {
    SCOPED_MUTEX(&g_mutex);
    R_UNLESS(!g_open_failed, NotAvailable);
    if (!g_users) {
        R_TRY(Open());
    }
    g_users++;
    R_SUCCEED();
}

void usbHsExit(void) {
    SCOPED_MUTEX(&g_mutex);
    if (g_users && !--g_users) {
        Close();
    }
}

Service* usbHsGetServiceSession(void) {
    return &g_root;
}

Event* usbHsGetInterfaceStateChangeEvent(void) {
    return &g_no_event;
}

Result usbHsCreateInterfaceAvailableEvent(Event* out_event, bool, u8, const UsbHsInterfaceFilter* filter) {
    *out_event = {};
    return filter->bInterfaceClass == USB_CLASS_MASS_STORAGE ? 0 : NotAvailable;
}

Result usbHsDestroyInterfaceAvailableEvent(Event*, u8) {
    R_SUCCEED();
}

// No IPC while a drive is attached: the event keeps the news until it is gone.
Result usbHsQueryAvailableInterfaces(const UsbHsInterfaceFilter* filter, UsbHsInterface* interfaces, size_t size, s32* total) {
    SCOPED_MUTEX(&g_mutex);
    *total = 0;
    R_UNLESS(g_users, NotAvailable);
    if (filter->bInterfaceClass == USB_CLASS_MASS_STORAGE && size >= sizeof(*interfaces) && !g_attached && !g_bind_failed && FindDrive()) {
        *interfaces = g_drive;
        *total = 1;
    }
    R_SUCCEED();
}

Result usbHsQueryAcquiredInterfaces(UsbHsInterface* interfaces, size_t size, s32* total) {
    SCOPED_MUTEX(&g_mutex);
    *total = 0;
    R_UNLESS(g_users, NotAvailable);
    if (g_attached && !g_dead && size >= sizeof(*interfaces)) {
        *interfaces = g_drive;
        *total = 1;
    }
    R_SUCCEED();
}

Result usbHsQueryAllInterfaces(const UsbHsInterfaceFilter*, UsbHsInterface*, size_t, s32* total) {
    *total = 0;
    return NotAvailable;
}

Result usbHsAcquireUsbIf(UsbHsClientIfSession* s, UsbHsInterface* interface) {
    SCOPED_MUTEX(&g_mutex);
    R_UNLESS(g_users && !g_attached && !g_bind_failed && interface->inf.ID == g_drive.inf.ID, NotAvailable);
    R_TRY(Attach());
    *s = {};
    s->s = g_interface;
    s->ID = g_drive.inf.ID;
    s->inf = g_drive;
    R_SUCCEED();
}

// The endpoints open and close together with the interface.
void usbHsIfClose(UsbHsClientIfSession* s) {
    SCOPED_MUTEX(&g_mutex);
    if (g_attached && s->s.object_id == g_interface.object_id) {
        Detach();
    }
    *s = {};
}

Result usbHsIfOpenUsbEp(UsbHsClientIfSession* s, UsbHsClientEpSession* ep, u16, u32, struct usb_endpoint_descriptor* desc) {
    SCOPED_MUTEX(&g_mutex);
    R_UNLESS(g_attached && s->s.object_id == g_interface.object_id, NotAvailable);
    *ep = {};
    ep->s = (desc->bEndpointAddress & USB_ENDPOINT_IN) ? g_in.s : g_out.s;
    ep->desc = *desc;
    R_SUCCEED();
}

void usbHsEpClose(UsbHsClientEpSession* s) {
    *s = {};
}

Result usbHsEpPostBuffer(UsbHsClientEpSession* s, void* buffer, u32 size, u32* moved) {
    SCOPED_MUTEX(&g_mutex);
    *moved = 0;
    const bool in = s->desc.bEndpointAddress & USB_ENDPOINT_IN;
    auto& e = in ? g_in : g_out;
    R_UNLESS(g_attached && s->s.object_id == e.s.object_id, NotAvailable);

    while (*moved < size) {
        auto* user = static_cast<u8*>(buffer) + *moved;
        const u32 chunk = g_no_batches ? std::min(size - *moved, wire::WIRE_PAGE) : wire::ChunkSize(size - *moved);
        if (!in) {
            std::memcpy(e.data, user, chunk);
        }
        u32 got = 0;
        R_TRY(Transfer(e, chunk, got));
        if (in) {
            std::memcpy(user, e.data, got);
        }
        *moved += got;
        if (got < chunk) {
            break; // the drive has no more
        }
    }
    R_SUCCEED();
}

// Not known on Switch 2, or not needed: nothing is sent.
Result usbHsIfSetInterface(UsbHsClientIfSession*, UsbHsInterfaceInfo*, u8) { return NotAvailable; }
Result usbHsIfGetInterface(UsbHsClientIfSession*, UsbHsInterfaceInfo*) { return NotAvailable; }
Result usbHsIfGetAlternateInterface(UsbHsClientIfSession*, UsbHsInterfaceInfo*, u8) { return NotAvailable; }
Result usbHsIfGetCurrentFrame(UsbHsClientIfSession*, u32*) { return NotAvailable; }
Result usbHsIfCtrlXfer(UsbHsClientIfSession*, u8, u8, u16, u16, u16, void*, u32*) { return NotAvailable; }
Result usbHsIfResetDevice(UsbHsClientIfSession*) { return NotAvailable; }
Result usbHsEpPostBufferAsync(UsbHsClientEpSession*, void*, u32, u64, u32*) { return NotAvailable; }
Result usbHsEpGetXferReport(UsbHsClientEpSession*, UsbHsXferReport*, u32, u32*) { return NotAvailable; }
Result usbHsEpBatchBufferAsync(UsbHsClientEpSession*, void*, u32*, u32, u64, u32, u32, u32*) { return NotAvailable; }
Result usbHsEpCreateSmmuSpace(UsbHsClientEpSession*, void*, u32) { return NotAvailable; }
Result usbHsEpShareReportRing(UsbHsClientEpSession*, void*, size_t) { return NotAvailable; }

} // extern "C"
