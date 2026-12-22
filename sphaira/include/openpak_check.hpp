#pragma once

// "Check OpenPak": what the troubleshooting page of OpenPak asks the user to look at, done by the Hub. RunCheck()
// repairs the card first (Reconcile), then looks at the running system. UI: settings_openpak_check.cpp.
// The rules here are pure (host test tests/test_openpak_check.cpp); openpak_check.cpp does the I/O.
// Probes ported from OpenPak Switch Patcher source/diagnostics.c (AGPL-3.0-only).

#include "openpak_plan.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace sphaira::openpak {

enum class Check { Unknown, Ok, Bad };

// Addresses are IPv4 in network order, 0 = no answer. `server` and `second` come from the signed profile.
inline auto JudgeNames(std::uint32_t service, std::uint32_t nat1, std::uint32_t nat2, std::uint32_t server,
                       std::uint32_t second, bool kefir_ready) -> Check {
    if (!server) {
        return Check::Unknown;
    }
    if (service != server) {
        return Check::Bad;
    }
    // an older Kefir leaves the NAT names alone; the Kefir row says what to do
    if (!kefir_ready || !second) {
        return Check::Ok;
    }
    return nat1 == server && nat2 == second ? Check::Ok : Check::Bad;
}

// Answers of the NAT-check servers: {type 1, external port, external address, ...}. All four probes leave from one
// socket, so a router that keeps the port gives the same pair four times.
struct NatProbe {
    unsigned replies = 0; // bit per destination
    bool changed = false;
    std::uint32_t port = 0, address = 0;

    // `size` and `words` as received (network order); type is the request word that was sent.
    void Reply(unsigned dst, const std::uint32_t* words, std::size_t size, std::uint32_t type) {
        if (size != 16 || words[0] != type || !words[1] || !words[2] || (replies & (1u << dst))) {
            return;
        }
        if (!replies) {
            port = words[1];
            address = words[2];
        } else if (port != words[1] || address != words[2]) {
            changed = true;
        }
        replies |= 1u << dst;
    }
};

struct CheckReport {
    bool online = false;      // openpak.org answered
    bool files_ok = false;    // the card matches the settings
    bool repaired = false;    // ... after this check wrote something
    bool restart = false;     // the rows below wait for a restart
    bool kefir_ready = false;
    bool patcher_left = false; // the boot entry of OpenPak Switch Patcher is still in use
    CertState cert_file = CertState::Absent;
    Check cert = Check::Unknown;  // ssl has the OpenPak CA now
    Check names = Check::Unknown; // Nintendo names lead to OpenPak
    bool probed = false;
    NatProbe nat;
};

} // namespace sphaira::openpak
