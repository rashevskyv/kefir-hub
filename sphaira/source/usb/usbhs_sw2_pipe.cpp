// Where the protocol is known from: see usbhs_sw2.cpp.
#include "usbhs_sw2_pipe.hpp"
#include "defines.hpp"
#include "log.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace sphaira::usbhs_sw2 {
namespace {

constexpr Result NotAvailable = MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
constexpr Result TransferFailed = MAKERESULT(Module_Libnx, LibnxError_IoError);
constexpr u64 TransferTimeout = 30'000'000'000; // long: a drive can write its whole cache before it answers
constexpr u64 CancelTimeout = 2'000'000'000;
constexpr u64 GoneTimeout = 500'000'000; // the cancel was refused: the device is gone, the transfer ends by itself

enum EndpointCommand : u32 { Bind = 0, GetDoneEvent = 1, StartBatch = 2, Cancel = 3 };
constexpr u32 OpenPipe = 4; // of the interface object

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

// The service maps the memory by its address: it must be plain heap that nothing else holds.
bool IsPlainHeap(const void* ptr, size_t size) {
    auto address = reinterpret_cast<u64>(ptr);
    const auto end = address + size;
    while (address < end) {
        MemoryInfo info{};
        u32 page_info{};
        if (R_FAILED(svcQueryMemory(&info, &page_info, address)) || info.type != MemType_Heap ||
            info.perm != Perm_Rw || info.attr) {
            return false;
        }
        address = info.addr + info.size;
    }
    return true;
}

} // namespace

Handle ReplyHandle() {
    const auto reply = hipcParseResponse(armGetTls());
    return reply.num_copy_handles ? reply.copy_handles[0] : reply.num_move_handles ? reply.move_handles[0] : INVALID_HANDLE;
}

Result CheckObject(const char* what, Result rc, Service& s, const Service& parent) {
    if (R_SUCCEEDED(rc) && !(serviceIsDomainSubservice(&s) && s.session == parent.session)) {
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

Result OpenEndpoint(Service& interface, Endpoint& e, const usb_endpoint_descriptor& desc) {
    const struct { u8 address; u8 pad[3]; u32 max_urbs; } in{desc.bEndpointAddress, {}, MAX_URBS};
    e.address = desc.bEndpointAddress;
    const auto rc = serviceDispatchIn(&interface, OpenPipe, in,
        .out_num_objects = 1,
        .out_objects = &e.s,
    );
    return CheckObject("open endpoint", rc, e.s, interface);
}

Result BindEndpoint(Endpoint& e, bool& bind_refused) {
    e.data = static_cast<u8*>(aligned_alloc(DATA_ALIGN, BIG_URB));
    e.reports = static_cast<u8*>(aligned_alloc(WIRE_PAGE, WIRE_PAGE));
    R_UNLESS(e.data && e.reports, MAKERESULT(Module_Libnx, LibnxError_OutOfMemory));
    std::memset(e.data, 0, BIG_URB);
    std::memset(e.reports, 0, WIRE_PAGE);
    R_UNLESS(IsPlainHeap(e.data, BIG_URB) && IsPlainHeap(e.reports, WIRE_PAGE), MAKERESULT(Module_Libnx, LibnxError_BadInput));
    R_TRY(tmemCreateFromMemory(&e.tmem, e.reports, WIRE_PAGE, Perm_Rw));
    e.tmem_made = true;

    // Must run at most once for an endpoint object, whatever it returns.
    const struct { u32 data_size, reports_size; u64 data; } in{BIG_URB, WIRE_PAGE, reinterpret_cast<u64>(e.data)};
    auto rc = serviceDispatchIn(&e.s, Bind, in,
        .in_num_handles = 1,
        .in_handles = { e.tmem.handle },
    );
    log_write("[USBHS2] bind of 0x%X: 0x%X\n", BIG_URB, rc);
    if (R_FAILED(rc)) {
        bind_refused = true;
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

// One batch from the start of the bound buffer.
Outcome RunBatch(Endpoint& e, const Chunk& chunk, u32& moved, Result& rc) {
    moved = 0;
    Reports reports{};
    TakeReports(e.reports, reports);
    if (reports.count) {
        log_write("[USBHS2] endpoint 0x%02x: %u reports nobody waits for, result 0x%X: dropped\n", e.address, reports.count, reports.error);
        reports = {};
    }

    u32 sizes[MAX_URBS];
    std::fill_n(sizes, chunk.urbs, chunk.size / chunk.urbs);
    armDCacheFlush(e.data, chunk.size);
    svcResetSignal(e.done);

    const struct { u32 offset, reserved; } in{};
    rc = serviceDispatchInOut(&e.s, StartBatch, in, e.transfer,
        .buffer_attrs = { SfBufferAttr_In | SfBufferAttr_HipcPointer },
        .buffers = { { sizes, chunk.urbs * sizeof(u32) } },
    );
    if (R_FAILED(rc)) {
        return Outcome::Refused;
    }

    e.running = chunk.urbs;
    while (reports.count < chunk.urbs) {
        // After a short transfer the drive has nothing for the rest: do not wait long for it.
        const bool failed = reports.error || reports.moved < u64(reports.count) * sizes[0];
        rc = svcWaitSynchronizationSingle(e.done, failed ? CancelTimeout : TransferTimeout);
        if (R_FAILED(rc)) {
            return Outcome::Broken;
        }
        svcResetSignal(e.done);
        TakeReports(e.reports, reports);
        e.running = chunk.urbs - std::min(chunk.urbs, reports.count);
    }
    armDCacheFlush(e.data, chunk.size);

    if (reports.count != chunk.urbs || reports.moved > chunk.size) {
        rc = TransferFailed;
        return Outcome::Broken;
    }
    moved = reports.moved;
    if (reports.error) {
        rc = reports.error;
        return Outcome::Stalled;
    }
    // A batch that ends early is an error: the transfers after the short one have taken the bytes that follow.
    if (chunk.urbs > 1 && moved != chunk.size) {
        rc = TransferFailed;
        return Outcome::Broken;
    }
    rc = 0;
    return Outcome::Done;
}

void CancelEndpoint(Endpoint& e) {
    if (!e.running) {
        return;
    }
    const auto rc = serviceDispatchIn(&e.s, Cancel, e.transfer);
    while (e.running && R_SUCCEEDED(svcWaitSynchronizationSingle(e.done, R_SUCCEEDED(rc) ? CancelTimeout : GoneTimeout))) {
        svcResetSignal(e.done);
        Reports reports{};
        TakeReports(e.reports, reports);
        e.running -= std::min(e.running, reports.count);
    }
    log_write("[USBHS2] endpoint 0x%02x: cancel 0x%X, %u transfers still running\n", e.address, rc, e.running);
}

bool CloseEndpoint(Endpoint& e) {
    const bool stopped = !e.running;
    serviceClose(&e.s);
    if (e.tmem_made) {
        tmemClose(&e.tmem);
    }
    CloseHandle(e.done);
    if (stopped) { // else: leak them, the service can still use them
        FreePages(e.data, BIG_URB);
        FreePages(e.reports, WIRE_PAGE);
    }
    e = {};
    return stopped;
}

} // namespace sphaira::usbhs_sw2
