// usb:hs of Switch 2: the filter, the profile, the split of a transfer and the reports.
#include "usb/usbhs_sw2_wire.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::usbhs_sw2;

static void TestFilter() {
    static_assert(sizeof(ONLY_USB_DRIVES) == 0x28);
    for (std::size_t i = 0; i < sizeof(ONLY_USB_DRIVES); i++) {
        const std::uint8_t want[] = {1, 0x08, 1, 0x06, 1, 0x50};
        assert(ONLY_USB_DRIVES[i] == (i >= 0x16 && i < 0x1C ? want[i - 0x16] : 0));
    }
}

static ProfileBytes Drive() {
    ProfileBytes raw{};
    raw[0] = 7;
    const std::uint8_t device[] = {18, 1, 0, 2, 0, 0, 0, 64, 0x81, 0x07, 0x67, 0x55};
    const std::uint8_t itf[] = {9, 4, 0, 0, 2, 0x08, 0x06, 0x50, 0};
    const std::uint8_t in[] = {1, 7, 5, 0x81, 2, 0x00, 0x02, 0};
    const std::uint8_t out[] = {1, 7, 5, 0x02, 2, 0x00, 0x02, 0};
    std::memcpy(&raw[0x18], device, sizeof(device));
    std::memcpy(&raw[0x2A], itf, sizeof(itf));
    std::memcpy(&raw[0x36], out, sizeof(out));
    std::memcpy(&raw[0x36 + 29 * 8], in, sizeof(in)); // the last entry counts too
    return raw;
}

static void TestProfile() {
    Profile p;
    assert(ParseProfile(Drive(), p));
    assert(p.id == 7 && p.device[8] == 0x81 && p.device[10] == 0x67);
    assert(p.interface[7] == 0x50 && p.in[2] == 0x81 && p.out[2] == 0x02 && p.in[5] == 0x02);

    auto raw = Drive();
    raw[0x2A + 7] = 0x62; // UASP
    assert(!ParseProfile(raw, p));

    raw = Drive();
    raw[0x36 + 29 * 8] = 0; // no IN endpoint
    assert(!ParseProfile(raw, p));

    raw = Drive();
    raw[0x36 + 4] = 3; // OUT is an interrupt endpoint
    assert(!ParseProfile(raw, p));

    raw = Drive();
    raw[0] = 0; // no interface
    assert(!ParseProfile(raw, p));
}

static void TestChunks() {
    const auto is = [](std::uint32_t remaining, Shape shape, std::uint32_t size, std::uint32_t urbs) {
        const auto c = NextChunk(remaining, shape);
        return c.size == size && c.urbs == urbs;
    };
    // one large transfer
    assert(is(31, Shape::Big, 31, 1) && is(0x1001, Shape::Big, 0x1001, 1));
    assert(is(0x40000, Shape::Big, 0x40000, 1) && is(0x800000, Shape::Big, 0x40000, 1));
    // the older shapes
    assert(is(0x3FFF, Shape::Batch, 0x1000, 1) && is(0x4000, Shape::Batch, 0x4000, 4));
    assert(is(0x800000, Shape::Batch, 0x4000, 4));
    assert(is(31, Shape::Page, 31, 1) && is(0x800000, Shape::Page, 0x1000, 1));

    // a refused batch: only a shape that sends something else
    assert(StepDown(Shape::Big, 0x40000, false) == Shape::Batch);
    assert(StepDown(Shape::Big, 0x2000, false) == Shape::Batch);
    assert(StepDown(Shape::Big, 31, false) == Shape::Big);
    assert(StepDown(Shape::Big, 0x40000, true) == Shape::Big);
    assert(StepDown(Shape::Batch, 0x4000, true) == Shape::Page);
    assert(StepDown(Shape::Batch, 0x2000, false) == Shape::Batch);
    assert(StepDown(Shape::Page, 0x40000, false) == Shape::Page);
}

static void TestBulkOnly() {
    std::uint8_t cbw[31]{'U', 'S', 'B', 'C'};
    assert(IsCommandWrapper(cbw, sizeof(cbw)));
    assert(!IsCommandWrapper(cbw, 30));
    cbw[0] = 0;
    assert(!IsCommandWrapper(cbw, sizeof(cbw)));

    std::uint8_t csw[13]{'U', 'S', 'B', 'S'};
    assert(!IsBrokenStatus(csw, sizeof(csw)));
    csw[12] = 1; // the drive refused the command: that is a good status
    assert(!IsBrokenStatus(csw, sizeof(csw)));
    csw[12] = 2; // phase error
    assert(IsBrokenStatus(csw, sizeof(csw)));
    std::uint8_t swapped[13]{'S', 'B', 'S', 'U'};
    assert(!IsBrokenStatus(swapped, sizeof(swapped)));
    std::uint8_t data[13]{};
    assert(IsBrokenStatus(data, sizeof(data)));
    assert(!IsBrokenStatus(data, 0)); // the empty packet after the data

    assert(IsEndpointStatusRequest(0x82, 0));
    assert(!IsEndpointStatusRequest(0x80, 0) && !IsEndpointStatusRequest(0x02, 1));
}

static void TestResetBudget() {
    ResetBudget b;
    assert(b.Take(1) && b.Take(2) && b.Take(3));
    assert(!b.Take(4));
    assert(!b.Take(ResetBudget::WINDOW_NS)); // a minute after the last one, not the first
    assert(b.Take(3 + ResetBudget::WINDOW_NS));
}

static void TestReports() {
    alignas(8) std::uint8_t page[WIRE_PAGE]{};
    const auto put = [&](int slot, std::uint32_t id, std::uint32_t result, std::uint64_t moved) {
        std::memcpy(page + slot * 0x18, &id, 4);
        std::memcpy(page + slot * 0x18 + 4, &result, 4);
        std::memcpy(page + slot * 0x18 + 0x10, &moved, 8);
    };

    Reports r{};
    TakeReports(page, r);
    assert(!r.count && !r.error && !r.moved);

    // a batch can finish in two parts, in any slot
    put(3, 11, 0, 0x1000);
    put(0, 12, 0, 0x1000);
    TakeReports(page, r);
    assert(r.count == 2 && !r.error && r.moved == 0x2000);
    put(1, 13, 0x525, 0);
    TakeReports(page, r);
    assert(r.count == 3 && r.error == 0x525 && r.moved == 0x2000);

    TakeReports(page, r); // every slot went back to the service
    assert(r.count == 3);
}

int main() {
    TestFilter();
    TestProfile();
    TestChunks();
    TestBulkOnly();
    TestResetBudget();
    TestReports();
    std::puts("usbhs_sw2: ok");
}
