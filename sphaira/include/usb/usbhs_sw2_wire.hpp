// usb:hs of Switch 2: the bytes on the wire, without libnx, so the host test can run them.
// The IPC itself, and where the protocol is known from, is in source/usb/usbhs_sw2.cpp.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sphaira::usbhs_sw2 {

inline constexpr std::uint32_t WIRE_PAGE = 0x1000;
inline constexpr std::uint32_t MAX_URBS = 4;           // transfers in one batch, and slots on the report page
inline constexpr std::uint32_t BIG_URB = 0x40000;      // the largest single transfer (URB) that is known to work
inline constexpr std::uint32_t DATA_ALIGN = 0x10000;   // of the memory that an endpoint is bound to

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

// How data is split into transfers. Big is what Fire 1.1.7 does; the others are older and slower, for a service
// that refuses it.
enum class Shape : std::uint32_t {
    Big,   // one transfer of up to BIG_URB
    Batch, // four transfers of a page at once
    Page,  // one transfer of up to a page
};

struct Chunk {
    std::uint32_t size, urbs;
};

// How much of `remaining` the next batch moves, and in how many transfers.
constexpr Chunk NextChunk(std::uint32_t remaining, Shape shape) {
    if (shape == Shape::Big) {
        return { std::min(remaining, BIG_URB), 1 };
    }
    if (shape == Shape::Batch && remaining >= WIRE_PAGE * MAX_URBS) {
        return { WIRE_PAGE * MAX_URBS, MAX_URBS };
    }
    return { std::min(remaining, WIRE_PAGE), 1 };
}

// The shape to go on with after the service refused a batch: the next one that sends other transfers for the
// same bytes. `shape` itself: there is none, or large transfers have worked and are not the reason.
constexpr Shape StepDown(Shape shape, std::uint32_t remaining, bool big_works) {
    if (shape == Shape::Big && big_works) {
        return shape;
    }
    const auto now = NextChunk(remaining, shape);
    for (auto next = static_cast<std::uint32_t>(shape) + 1; next <= static_cast<std::uint32_t>(Shape::Page); next++) {
        const auto chunk = NextChunk(remaining, static_cast<Shape>(next));
        if (chunk.size != now.size || chunk.urbs != now.urbs) {
            return static_cast<Shape>(next);
        }
    }
    return shape;
}

// Bulk-Only Transport. libusbhsfs can't see a STALL and can't reset the device, so the client looks at these.
inline bool IsCommandWrapper(const void* data, std::uint32_t size) {
    return size == 31 && !std::memcmp(data, "USBC", 4);
}

// A status wrapper (13 bytes, the only transfer of that size) that says the drive lost the thread: a phase error,
// or no wrapper at all. Some drives send the signature backwards.
inline bool IsBrokenStatus(const void* data, std::uint32_t size) {
    const auto* b = static_cast<const std::uint8_t*>(data);
    return size == 13 && ((std::memcmp(b, "USBS", 4) && std::memcmp(b, "SBSU", 4)) || b[12] >= 2);
}

// GET_STATUS of an endpoint: libusbhsfs asks it before it sends the status request again.
constexpr bool IsEndpointStatusRequest(std::uint8_t type, std::uint8_t request) {
    return type == 0x82 && request == 0x00;
}

// A drive that keeps failing is not reset over and over: three times in a minute (Fire 1.1.7).
struct ResetBudget {
    static constexpr std::uint64_t WINDOW_NS = 60'000'000'000;
    static constexpr std::uint32_t MAX = 3;

    std::uint64_t since{};
    std::uint32_t count{};

    bool Take(std::uint64_t now_ns) {
        if (count && now_ns - since >= WINDOW_NS) {
            count = 0;
        }
        if (count >= MAX) {
            return false;
        }
        count++;
        since = now_ns;
        return true;
    }
};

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
