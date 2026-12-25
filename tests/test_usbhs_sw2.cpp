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
    assert(ChunkSize(31) == 31 && ChunkSize(0x1000) == 0x1000);
    assert(ChunkSize(0x1001) == 0x1000 && ChunkSize(0x3FFF) == 0x1000);
    assert(ChunkSize(0x4000) == 0x4000 && ChunkSize(0x800000) == 0x4000);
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
    TestReports();
    std::puts("usbhs_sw2: ok");
}
