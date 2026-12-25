// usb:hs of Switch 2: the bytes on the wire, without libnx, so the host test can run them.
// The IPC itself, and where the protocol is known from, is in source/usb/usbhs_sw2.cpp.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sphaira::usbhs_sw2 {

inline constexpr std::uint32_t WIRE_PAGE = 0x1000; // the largest single transfer (URB)
inline constexpr std::uint32_t MAX_URBS = 4;       // transfers in one batch

// OpenClient: which interfaces the service offers to us, a list of {in use, value}. Without a rule it would be
// every USB device, so always send all three.
inline constexpr auto ONLY_USB_DRIVES = [] {
    std::array<std::uint8_t, 0x28> filter{};
    filter[0x16] = 1, filter[0x17] = 0x08; // class: mass storage
    filter[0x18] = 1, filter[0x19] = 0x06; // subclass: SCSI
    filter[0x1A] = 1, filter[0x1B] = 0x50; // protocol: bulk only
    return filter;
}();

// QueryOffer: the interface on offer.
using ProfileBytes = std::array<std::uint8_t, 0x128>;

struct Profile {
    std::uint32_t id;
    std::array<std::uint8_t, 18> device;   // device descriptor
    std::array<std::uint8_t, 9> interface; // interface descriptor
    std::array<std::uint8_t, 7> in, out;   // the bulk endpoint descriptors
};

// False: not one bulk-only drive with an IN and an OUT endpoint.
inline bool ParseProfile(const ProfileBytes& raw, Profile& out) {
    out = {};
    std::memcpy(&out.id, raw.data(), sizeof(out.id));
    std::memcpy(out.device.data(), raw.data() + 0x18, out.device.size());
    std::memcpy(out.interface.data(), raw.data() + 0x2A, out.interface.size());

    bool have_in = false, have_out = false;
    for (std::size_t i = 0; i < 30; i++) {
        const auto* entry = raw.data() + 0x36 + i * 8; // u8 present, then the descriptor
        const auto type = entry[2], address = entry[3], attributes = entry[4];
        if (!entry[0] || type != 5 || (attributes & 3) != 2) {
            continue; // not a bulk endpoint
        }
        auto& have = (address & 0x80) ? have_in : have_out;
        if (!have) {
            std::memcpy(((address & 0x80) ? out.in : out.out).data(), entry + 1, out.in.size());
            have = true;
        }
    }

    const auto& itf = out.interface;
    return out.id && itf[5] == 0x08 && itf[6] == 0x06 && itf[7] == 0x50 && have_in && have_out;
}

// How much of `remaining` the next batch moves: four full pages, or one transfer of up to a page.
constexpr std::uint32_t ChunkSize(std::uint32_t remaining) {
    return remaining >= WIRE_PAGE * MAX_URBS ? WIRE_PAGE * MAX_URBS : std::min(remaining, WIRE_PAGE);
}

struct Reports {
    std::uint32_t count, error; // error: the last Result that is not 0
    std::uint64_t moved;
};

// Takes every finished transfer off the report page. The service writes the id (+0) last;
// a zero there gives the slot back to it.
inline void TakeReports(void* page, Reports& out) {
    struct Slot { std::uint32_t id, result; std::uint64_t address, moved; };
    static_assert(sizeof(Slot) == 0x18);

    auto* slots = static_cast<volatile Slot*>(page);
    for (std::uint32_t i = 0; i < MAX_URBS; i++) {
        if (!__atomic_load_n(&slots[i].id, __ATOMIC_ACQUIRE)) {
            continue;
        }
        if (const std::uint32_t result = slots[i].result) {
            out.error = result;
        }
        out.moved += slots[i].moved;
        out.count++;
        __atomic_store_n(&slots[i].id, 0, __ATOMIC_RELEASE);
    }
}

// usbhs_sw2.cpp. Closes the service whoever still holds it: the next program runs in this process.
void CloseForExit();

} // namespace sphaira::usbhs_sw2
