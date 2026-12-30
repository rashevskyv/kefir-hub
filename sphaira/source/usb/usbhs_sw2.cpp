// usb:hs for Switch 2. This file takes the place of libounce's usbhs.c: that one sends a bare process handle
// as command 0. Switch 2 refuses it, and then the next game hangs the whole console (tested on 2026-12-25).
// Every public usbHs* function is defined here, so the linker never takes usbhs.o from libounce;
// a function that is missing here gives a "multiple definition" error, not the old message.
//
// Nintendo does not document the service. What we know about it comes from drivers that work on consoles:
// USB Tool for Switch 2 (github.com/ignotusbucius/usbtool-ns2, no licence) and usbms of the nx2 fork of kaiHEN
// (GPL-2.0-only), from which we take only facts, and Fire 1.1.7 (GPL-3.0, sphaira/switch2/usbhsfs/usb_hs2.c):
// the large transfer, the control transfer, the device reset and the offers of further drives.
// The service is picky (Fire): an endpoint is bound only once and nothing is bound after that has failed, no other
// request or layout than these is sent, and there is only one session, which is never cloned.
// The endpoints are in usbhs_sw2_pipe.cpp, cmake/patch_libusbhsfs.cmake has the libusbhsfs half of this work.
#include "usb/usbhs_sw2_wire.hpp"
#include "usbhs_sw2_pipe.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <switch.h>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>

namespace {

namespace wire = sphaira::usbhs_sw2;
using wire::Endpoint;

constexpr Result NotAvailable = MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
constexpr Result TransferFailed = MAKERESULT(Module_Libnx, LibnxError_IoError);
constexpr Result CtrlTimedOut = MAKERESULT(Module_Libnx, LibnxError_Timeout);
constexpr Result NotAllowed = 0x1125; // a control transfer that the usb module keeps for itself
constexpr Result NoReportYet = 0x57D25;
constexpr u64 CtrlTimeout = 3'000'000'000;
constexpr u64 CtrlCancelTimeout = 2'000'000'000;
constexpr u64 CtrlPoll = 100'000'000;
constexpr u64 ResetTimeout = 3'000'000'000;
constexpr u64 ResetDelay = 300'000'000;
constexpr u32 MaxDrives = 4;
constexpr u32 StatusSize = 13; // only a status wrapper is read in this size

// Commands, by the object that takes them. All objects live in the domain of our one session.
enum ServiceCommand : u32 { OpenClient = 0 };
enum ClientCommand : u32 { GetStateEvent = 0, QueryOffer = 1, Acquire = 2 };
enum InterfaceCommand : u32 { GetCtrlEvent = 1, StartCtrl = 2, GetCtrlReport = 3, ResetDevice = 5, CancelCtrl = 10 };

struct Drive {
    Mutex mutex; // held for a transfer: a slow drive does not stop the others
    UsbHsInterface info;
    Service interface;
    Handle ctrl_done;
    bool ctrl_left;                  // a control transfer was given up without its report
    Endpoint in, out;
    u32 status_errors;               // failed status reads in a row
    bool attached;                  // written with g_mutex and mutex, read with either
    std::atomic<bool> dead;          // nothing more is sent to it
    std::atomic<u32> in_id, out_id;  // object ids of the endpoints, to find the drive of a transfer
};

// g_mutex guards everything up to the drives, and is taken before the mutex of a drive
Mutex g_mutex;
u32 g_users;
bool g_open_failed; // never tried again
bool g_bind_failed; // no drive is taken after that
Service g_root, g_client;
Handle g_state_event;
UsbHsInterface g_offer;
u64 g_last_look;       // result and id of the last query, so the log only gets the changes
u32 g_used[32];        // ids that were taken: one that is still offered is the same plug-in, not a new drive
u32 g_used_count;
Service g_parked[8];   // interfaces that stay ours without endpoints: the drives behind one are only offered then
u32 g_parked_count;
wire::ResetBudget g_resets;
Drive g_drives[MaxDrives];

std::atomic<wire::Shape> g_shape{wire::Shape::Big};
std::atomic<bool> g_big_works; // a large transfer went through: a later failure is not the service refusing the size
Mutex g_ctrl_mutex;            // one control transfer at a time (Fire); taken last
u8* g_ctrl_page;               // its data, which nobody here reads

Event g_no_event; // libusbhsfs wants pointers to events; its patched thread never waits on them

bool Used(u32 id) {
    const auto end = g_used + std::min<u32>(g_used_count, std::size(g_used));
    return std::find(g_used, end, id) != end;
}

// A control transfer: its result is all that is used, what an IN request returns stays in the page.
// cancel false: a transfer without a result is left running, it is not cancelled.
Result Control(Drive& d, u8 type, u8 request, u16 value, u16 index, u16 length, bool cancel = true) {
    SCOPED_MUTEX(&g_ctrl_mutex);
    if (d.ctrl_done == INVALID_HANDLE) {
        R_TRY(serviceDispatch(&d.interface, GetCtrlEvent));
        d.ctrl_done = wire::ReplyHandle();
        R_UNLESS(d.ctrl_done != INVALID_HANDLE, NotAvailable);
    }
    struct { u32 id, result; u64 address, moved; } report{};
    // A given up transfer can end later, and the service refuses a new one (0x57D25) while that report is unread.
    // No report: the new transfer is tried all the same, one may never come.
    if (d.ctrl_left && R_SUCCEEDED(serviceDispatchOut(&d.interface, GetCtrlReport, report))) {
        d.ctrl_left = false;
    }
    if (!g_ctrl_page) {
        g_ctrl_page = static_cast<u8*>(aligned_alloc(wire::WIRE_PAGE, wire::WIRE_PAGE));
        R_UNLESS(g_ctrl_page, MAKERESULT(Module_Libnx, LibnxError_OutOfMemory));
        std::memset(g_ctrl_page, 0, wire::WIRE_PAGE);
    }

    const struct { u8 type, request; u16 value, index, length; u64 address, unused; } in{
        type, request, value, index, length, reinterpret_cast<u64>(g_ctrl_page), 0};
    static_assert(sizeof(in) == 0x18);
    armDCacheFlush(g_ctrl_page, wire::WIRE_PAGE);
    svcResetSignal(d.ctrl_done);
    R_TRY(serviceDispatchIn(&d.interface, StartCtrl, in));

    const auto wait = [&](u64 timeout) -> Result {
        const auto start = armGetSystemTick();
        for (;;) {
            svcResetSignal(d.ctrl_done); // first, so a report that comes after the query signals it again
            const auto rc = serviceDispatchOut(&d.interface, GetCtrlReport, report);
            if (rc != NoReportYet) {
                return rc;
            }
            R_UNLESS(armTicksToNs(armGetSystemTick() - start) < timeout, CtrlTimedOut);
            svcWaitSynchronizationSingle(d.ctrl_done, CtrlPoll);
        }
    };

    const auto rc = wait(CtrlTimeout);
    if (R_FAILED(rc)) {
        if (cancel) {
            serviceDispatch(&d.interface, CancelCtrl);
        }
        if (!cancel || wait(CtrlCancelTimeout) == CtrlTimedOut) {
            g_ctrl_page = nullptr; // the device can still write to it: it is lost
            d.ctrl_left = true;
        }
        return rc;
    }
    return report.result;
}

// An unplugged drive signals nothing. Fire asks for the number of units, and as not every drive knows that,
// for the languages of its names.
bool IsConnected(Drive& d) {
    const u16 interface = d.info.inf.interface_desc.bInterfaceNumber;
    auto rc = Control(d, 0xA1 /* in, class, interface */, 0xFE /* GET_MAX_LUN */, 0, interface, 1);
    if (R_FAILED(rc) && rc != CtrlTimedOut) {
        rc = Control(d, 0x80 /* in, standard, device */, USB_REQUEST_GET_DESCRIPTOR, USB_DT_STRING << 8, 0, 4);
    }
    return R_SUCCEEDED(rc);
}

// Asks which drive is on offer. 0x725: none.
bool Offer(UsbHsInterface& out) {
    wire::ProfileBytes raw{};
    const auto rc = serviceDispatch(&g_client, QueryOffer,
        .buffer_attrs = { SfBufferAttr_Out | SfBufferAttr_HipcPointer | SfBufferAttr_FixedSize },
        .buffers = { { raw.data(), raw.size() } },
    );

    wire::Profile profile{};
    const bool usable = R_SUCCEEDED(rc) && wire::ParseProfile(raw, profile);
    const u64 look = u64(rc) << 32 | profile.id;
    const bool news = look != g_last_look;
    g_last_look = look;
    if (R_FAILED(rc)) {
        if (news) {
            log_write("[USBHS2] query: 0x%X\n", rc);
        }
        return false;
    }

    out = {};
    out.inf.ID = profile.id;
    static_assert(sizeof(out.device_desc) == sizeof(profile.device));
    static_assert(sizeof(out.inf.interface_desc) == sizeof(profile.interface));
    static_assert(sizeof(usb_endpoint_descriptor) == sizeof(profile.in));
    std::memcpy(&out.device_desc, profile.device.data(), profile.device.size());
    std::memcpy(&out.inf.interface_desc, profile.interface.data(), profile.interface.size());
    std::memcpy(&out.inf.input_endpoint_descs[0], profile.in.data(), profile.in.size());
    std::memcpy(&out.inf.output_endpoint_descs[0], profile.out.data(), profile.out.size());

    const bool again = Used(profile.id);
    if (news) {
        log_write("[USBHS2] interface %u, device %04x:%04x, in 0x%02x, out 0x%02x%s%s\n", profile.id,
            out.device_desc.idVendor, out.device_desc.idProduct, profile.in[2], profile.out[2],
            usable ? "" : ": not a drive we can use", again ? ": already taken, ignored" : "");
    }
    return usable && !again;
}

// The drive is offered again with a new id. The endpoints have to be closed, and the interface stays open until it
// is back (Fire). True: it is back.
bool Reset(Drive& d) {
    if (!g_resets.Take(armTicksToNs(armGetSystemTick()))) {
        log_write("[USBHS2] drive %u: too many resets, it stays unused until it is plugged in again\n", d.info.inf.ID);
        return false;
    }

    const auto rc = serviceDispatch(&d.interface, ResetDevice);
    bool back = false;
    const auto start = armGetSystemTick();
    while (R_SUCCEEDED(rc) && !back && armTicksToNs(armGetSystemTick() - start) < ResetTimeout) {
        svcSleepThread(CtrlPoll);
        UsbHsInterface offer;
        back = Offer(offer) && offer.device_desc.idVendor == d.info.device_desc.idVendor &&
            offer.device_desc.idProduct == d.info.device_desc.idProduct;
    }
    if (back) {
        svcSleepThread(ResetDelay);
    }
    log_write("[USBHS2] drive %u (%04x:%04x): device reset 0x%X, %s\n", d.info.inf.ID, d.info.device_desc.idVendor,
        d.info.device_desc.idProduct, rc, back ? "it is offered again" : "it did not come back");
    return back;
}

// g_mutex is held. closing: the service goes away too, so nothing is reset or kept.
void Detach(Drive& d, bool closing) {
    SCOPED_MUTEX(&d.mutex);
    if (!d.attached) {
        return;
    }
    d.in_id = d.out_id = 0;
    wire::CancelEndpoint(d.out);
    wire::CancelEndpoint(d.in);
    bool stopped = wire::CloseEndpoint(d.out);
    stopped &= wire::CloseEndpoint(d.in);

    // Fire: an unplugged drive is closed. One that is still there is reset if it stopped working, else it stays
    // ours, because the drives behind it are only offered while it is taken.
    bool keep = !closing && IsConnected(d);
    if (keep && d.dead && stopped && Reset(d)) {
        keep = false;
    }
    wire::CloseHandle(d.ctrl_done);
    if (keep) {
        auto& slot = g_parked[g_parked_count++ % std::size(g_parked)];
        serviceClose(&slot); // the oldest one, when all are taken
        slot = d.interface;
    } else {
        serviceClose(&d.interface);
    }
    d.interface = {};
    d.attached = false;
    log_write("[USBHS2] drive %u released, interface %s\n", d.info.inf.ID, keep ? "kept" : "closed");
}

void Close() {
    for (auto& d : g_drives) {
        Detach(d, true);
    }
    for (auto& s : g_parked) {
        serviceClose(&s);
        s = {};
    }
    wire::CloseHandle(g_state_event);
    serviceClose(&g_client);
    serviceClose(&g_root);
    g_client = g_root = {};
    log_write("[USBHS2] closed\n");
}

Result Open() {
    g_used_count = g_parked_count = 0; // the ids are only good while usb:hs is open
    g_last_look = 0;
    g_resets = {};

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
        rc = wire::CheckObject("open client", rc, g_client, g_root);
    }
    if (R_FAILED(rc)) {
        g_open_failed = true;
        Close();
        return rc;
    }

    const auto event_rc = serviceDispatch(&g_client, GetStateEvent);
    if (R_SUCCEEDED(event_rc)) {
        g_state_event = wire::ReplyHandle();
    }
    log_write("[USBHS2] state event: 0x%X, handle 0x%X\n", event_rc, g_state_event);
    R_SUCCEED();
}

Result Attach(Drive& d) {
    g_used[g_used_count++ % std::size(g_used)] = g_offer.inf.ID;
    const u32 id = g_offer.inf.ID;
    auto rc = serviceDispatchIn(&g_client, Acquire, id,
        .out_num_objects = 1,
        .out_objects = &d.interface,
    );
    R_TRY(wire::CheckObject("acquire", rc, d.interface, g_root));

    {
        SCOPED_MUTEX(&d.mutex);
        d.info = g_offer;
        d.status_errors = 0;
        d.ctrl_done = INVALID_HANDLE;
        d.ctrl_left = false;
        d.in = d.out = {};
        d.in.done = d.out.done = INVALID_HANDLE;
        d.dead = false;
        d.attached = true;
        rc = wire::OpenEndpoint(d.interface, d.out, d.info.inf.output_endpoint_descs[0]);
        if (R_SUCCEEDED(rc)) rc = wire::OpenEndpoint(d.interface, d.in, d.info.inf.input_endpoint_descs[0]);
        if (R_SUCCEEDED(rc)) rc = wire::BindEndpoint(d.out, g_bind_failed);
        if (R_SUCCEEDED(rc)) rc = wire::BindEndpoint(d.in, g_bind_failed);
        d.in_id = d.in.s.object_id;
        d.out_id = d.out.s.object_id;
        // After a cancelled control transfer (ours, or of another program) the bulk transfers can stand still until
        // a control transfer completes, also after a new acquire (console, 2026-12-30). GET_STATUS changes nothing.
        // Not cancelled: a cancel would make that state on a drive that only does not answer this.
        if (R_SUCCEEDED(rc)) {
            const auto status = Control(d, 0x80 /* in, standard, device */, USB_REQUEST_GET_STATUS, 0, 0, 2, false);
            if (R_FAILED(status)) {
                log_write("[USBHS2] drive %u: GET_STATUS 0x%X\n", id, status);
            }
        }
    }
    if (R_FAILED(rc)) {
        log_write("[USBHS2] drive %u: the endpoints did not open: 0x%X\n", id, rc);
        Detach(d, false);
    }
    return rc;
}

// g_mutex is held.
Drive* FindInterface(const UsbHsClientIfSession* s) {
    for (auto& d : g_drives) {
        if (d.attached && s->s.object_id == d.interface.object_id) {
            return &d;
        }
    }
    return nullptr;
}

// The mutex of the drive is held. After a STALL the endpoint is cleared and libusbhsfs goes on (it reads the status,
// or sends the status request again); after anything worse the drive is dead, and releasing it resets the device.
void Recover(Drive& d, Endpoint& e, wire::Outcome outcome, const wire::Chunk& chunk, bool command, bool status, Result rc) {
    // a size that never worked may be what the service refuses
    if (chunk.size > wire::WIRE_PAGE * wire::MAX_URBS && !g_big_works && g_shape.exchange(wire::Shape::Batch) == wire::Shape::Big) {
        log_write("[USBHS2] transfer of 0x%X failed, 0x%X: from now on four pages at a time\n", chunk.size, rc);
    }

    const char* why = nullptr;
    if (outcome != wire::Outcome::Stalled) {
        why = "no usable answer";
    } else if (command) {
        why = "the drive refused a command wrapper";
    } else if (status && ++d.status_errors > 1) { // once is allowed (Fire)
        why = "the status failed twice";
    } else {
        const auto clear = Control(d, 0x02 /* out, standard, endpoint */, USB_REQUEST_CLEAR_FEATURE, 0 /* halt */, e.address, 0);
        if (R_SUCCEEDED(clear) || clear == NotAllowed) { // not allowed: the next transfer tells
            log_write("[USBHS2] drive %u endpoint 0x%02x: transfer of 0x%X failed, 0x%X; clear halt 0x%X, going on\n",
                d.info.inf.ID, e.address, chunk.size, rc, clear);
            return;
        }
        log_write("[USBHS2] drive %u endpoint 0x%02x: clear halt 0x%X\n", d.info.inf.ID, e.address, clear);
        why = "the halt was not cleared";
    }

    d.dead = true;
    log_write("[USBHS2] drive %u (%04x:%04x) endpoint 0x%02x: transfer of 0x%X, 0x%X: %s, the drive is given up\n", d.info.inf.ID,
        d.info.device_desc.idVendor, d.info.device_desc.idProduct, e.address, chunk.size, rc, why);
    wire::CancelEndpoint(e);
}

// The mutex of the drive is held.
Result Move(Drive& d, bool in, u8* buffer, u32 size, u32& moved) {
    auto& e = in ? d.in : d.out;
    while (moved < size) {
        R_UNLESS(!d.dead, TransferFailed);
        const auto shape = g_shape.load();
        const auto chunk = wire::NextChunk(size - moved, shape);
        if (!in) {
            std::memcpy(e.data, buffer + moved, chunk.size);
        }

        u32 got = 0;
        Result rc = 0;
        const auto outcome = wire::RunBatch(e, chunk, got, rc);
        const auto next = wire::StepDown(shape, size - moved, g_big_works);
        if (outcome == wire::Outcome::Refused && next != shape) {
            g_shape = next; // nothing moved: the same bytes go again, in smaller pieces
            log_write("[USBHS2] batch of 0x%X refused, 0x%X: smaller ones from now on\n", chunk.size, rc);
            continue;
        }

        if (in) {
            std::memcpy(buffer + moved, e.data, got);
        }
        moved += got;

        const bool status = in && chunk.size == StatusSize;
        if (outcome != wire::Outcome::Done) {
            Recover(d, e, outcome, chunk, !in && wire::IsCommandWrapper(e.data, chunk.size), status, rc);
            return rc;
        }
        if (status && got) {
            d.status_errors = 0;
        }
        if (chunk.size > wire::WIRE_PAGE * wire::MAX_URBS) {
            g_big_works = true;
        }
        if (status && wire::IsBrokenStatus(e.data, got)) {
            d.dead = true;
            log_write("[USBHS2] drive %u: the status is a phase error or no status, the drive is given up\n", d.info.inf.ID);
        }
        if (got < chunk.size) {
            break; // the drive has no more
        }
    }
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

// One drive is on offer at a time; the next one comes when this one is taken. libusbhsfs asks once a second, and
// the state event is not relied on: it can be missed around the start and during a reset.
Result usbHsQueryAvailableInterfaces(const UsbHsInterfaceFilter* filter, UsbHsInterface* interfaces, size_t size, s32* total) {
    SCOPED_MUTEX(&g_mutex);
    *total = 0;
    R_UNLESS(g_users, NotAvailable);
    const bool room = std::any_of(std::begin(g_drives), std::end(g_drives), [](const Drive& d) { return !d.attached; });
    if (filter->bInterfaceClass == USB_CLASS_MASS_STORAGE && size >= sizeof(*interfaces) && room && !g_bind_failed && Offer(g_offer)) {
        *interfaces = g_offer;
        *total = 1;
    }
    R_SUCCEED();
}

// libusbhsfs releases every drive that is not in this list.
Result usbHsQueryAcquiredInterfaces(UsbHsInterface* interfaces, size_t size, s32* total) {
    SCOPED_MUTEX(&g_mutex);
    *total = 0;
    R_UNLESS(g_users, NotAvailable);
    for (const auto& d : g_drives) {
        if (d.attached && !d.dead && size >= (*total + 1) * sizeof(*interfaces)) {
            interfaces[(*total)++] = d.info;
        }
    }
    R_SUCCEED();
}

Result usbHsQueryAllInterfaces(const UsbHsInterfaceFilter*, UsbHsInterface*, size_t, s32* total) {
    *total = 0;
    return NotAvailable;
}

Result usbHsAcquireUsbIf(UsbHsClientIfSession* s, UsbHsInterface* interface) {
    SCOPED_MUTEX(&g_mutex);
    R_UNLESS(g_users && !g_bind_failed && interface->inf.ID == g_offer.inf.ID, NotAvailable);
    for (auto& d : g_drives) {
        if (!d.attached) {
            R_TRY(Attach(d));
            *s = {};
            s->s = d.interface;
            s->ID = d.info.inf.ID;
            s->inf = d.info;
            R_SUCCEED();
        }
    }
    return NotAvailable;
}

// The endpoints open and close together with the interface.
void usbHsIfClose(UsbHsClientIfSession* s) {
    SCOPED_MUTEX(&g_mutex);
    if (auto* d = FindInterface(s)) {
        Detach(*d, false);
    }
    *s = {};
}

Result usbHsIfOpenUsbEp(UsbHsClientIfSession* s, UsbHsClientEpSession* ep, u16, u32, struct usb_endpoint_descriptor* desc) {
    SCOPED_MUTEX(&g_mutex);
    const auto* d = FindInterface(s);
    R_UNLESS(d, NotAvailable);
    *ep = {};
    ep->s = (desc->bEndpointAddress & USB_ENDPOINT_IN) ? d->in.s : d->out.s;
    ep->desc = *desc;
    R_SUCCEED();
}

void usbHsEpClose(UsbHsClientEpSession* s) {
    *s = {};
}

Result usbHsEpPostBuffer(UsbHsClientEpSession* s, void* buffer, u32 size, u32* moved) {
    *moved = 0;
    const bool in = s->desc.bEndpointAddress & USB_ENDPOINT_IN;
    const u32 id = s->s.object_id;
    for (auto& d : g_drives) {
        if (id && (in ? d.in_id : d.out_id) == id) {
            SCOPED_MUTEX(&d.mutex);
            R_UNLESS((in ? d.in_id : d.out_id) == id, NotAvailable);
            return Move(d, in, static_cast<u8*>(buffer), size, *moved);
        }
    }
    return NotAvailable;
}

// The only control transfer that is answered: nothing is sent, a halt was cleared when it happened (Recover).
// Everything else libusbhsfs can ask for is refused with a libnx result, and it does without.
Result usbHsIfCtrlXfer(UsbHsClientIfSession* s, u8 bmRequestType, u8 bRequest, u16, u16, u16 wLength, void* buffer, u32* transferred) {
    SCOPED_MUTEX(&g_mutex);
    const auto* d = FindInterface(s);
    R_UNLESS(d && !d->dead && wire::IsEndpointStatusRequest(bmRequestType, bRequest) && buffer && wLength == 2, NotAvailable);
    std::memset(buffer, 0, wLength);
    *transferred = wLength;
    R_SUCCEED();
}

// Not known on Switch 2, or not needed: nothing is sent.
Result usbHsIfSetInterface(UsbHsClientIfSession*, UsbHsInterfaceInfo*, u8) { return NotAvailable; }
Result usbHsIfGetInterface(UsbHsClientIfSession*, UsbHsInterfaceInfo*) { return NotAvailable; }
Result usbHsIfGetAlternateInterface(UsbHsClientIfSession*, UsbHsInterfaceInfo*, u8) { return NotAvailable; }
Result usbHsIfGetCurrentFrame(UsbHsClientIfSession*, u32*) { return NotAvailable; }
Result usbHsIfResetDevice(UsbHsClientIfSession*) { return NotAvailable; }
Result usbHsEpPostBufferAsync(UsbHsClientEpSession*, void*, u32, u64, u32*) { return NotAvailable; }
Result usbHsEpGetXferReport(UsbHsClientEpSession*, UsbHsXferReport*, u32, u32*) { return NotAvailable; }
Result usbHsEpBatchBufferAsync(UsbHsClientEpSession*, void*, u32*, u32, u64, u32, u32, u32*) { return NotAvailable; }
Result usbHsEpCreateSmmuSpace(UsbHsClientEpSession*, void*, u32) { return NotAvailable; }
Result usbHsEpShareReportRing(UsbHsClientEpSession*, void*, size_t) { return NotAvailable; }

} // extern "C"
