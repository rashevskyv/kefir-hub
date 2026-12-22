#pragma once

// OpenPak certificate in the system certificate store (ssl_TrustedCerts.bdf of the system archive 0100000000000800).
// NPLN games (Splatoon 3 and other new ones) trust only this store. The Hub copies the store of the console to the
// card and puts the OpenPak CA in the place of the expired DST Root CA X3; everything else stays byte for byte.
// Pure functions, no I/O; host test tests/test_openpak_certs.cpp.
// Ported from OpenPak Switch Patcher source/system.c (AGPL-3.0-only).

#include "openpak_rules.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace sphaira::openpak {

using Bytes = std::vector<std::uint8_t>;

inline constexpr std::uint32_t kStoreMagic = 0x546C7373; // "sslT"
inline constexpr std::uint32_t kCaSlot = 1033;           // SslCaCertificateId_DSTRootCAX3
inline constexpr std::uint32_t kCaTrusted = 1;           // SslTrustedCertStatus_EnabledTrusted
inline constexpr std::size_t kStoreMax = 2 * 1024 * 1024;

// The certificate of a PEM file as DER.
inline auto PemToDer(std::string_view pem) -> std::optional<Bytes> {
    constexpr std::string_view begin = "-----BEGIN CERTIFICATE-----", end = "-----END CERTIFICATE-----";
    const auto from = pem.find(begin);
    const auto to = from == pem.npos ? pem.npos : pem.find(end, from);
    if (to == pem.npos) {
        return std::nullopt;
    }
    std::string text{pem.substr(from + begin.size(), to - from - begin.size())};
    std::erase_if(text, [](char c) { return c == '\r' || c == '\n' || c == ' '; });
    return Base64Decode(text);
}

namespace store {

inline auto Get32(const Bytes& b, std::size_t at) -> std::uint32_t {
    return b[at] | b[at + 1] << 8 | b[at + 2] << 16 | static_cast<std::uint32_t>(b[at + 3]) << 24;
}

inline void Put32(Bytes& b, std::size_t at, std::uint32_t v) {
    for (int i = 0; i < 4; i++) {
        b[at + i] = static_cast<std::uint8_t>(v >> (8 * i));
    }
}

// Header: magic, count. Then `count` entries of {id, status, size, offset}; offsets count from byte 8.
// Returns the position of the CA slot, 0 when the file is not a store we understand.
inline auto FindSlot(const Bytes& s) -> std::size_t {
    if (s.size() < 8 || s.size() > kStoreMax || Get32(s, 0) != kStoreMagic) {
        return 0;
    }
    const std::size_t count = Get32(s, 4), room = s.size() - 8;
    if (count > room / 16) {
        return 0;
    }
    std::size_t slot = 0;
    for (std::size_t i = 0; i < count; i++) {
        const auto pos = 8 + i * 16;
        const std::size_t size = Get32(s, pos + 8), offset = Get32(s, pos + 12);
        if (offset < count * 16 || offset > room || size > room - offset) {
            return 0;
        }
        if (Get32(s, pos) == kCaSlot) {
            if (slot) {
                return 0; // twice: not a store of Nintendo
            }
            slot = pos;
        }
    }
    return slot;
}

} // namespace store

// The store already has this CA in the slot.
inline auto StoreHasCa(const Bytes& s, const Bytes& ca) -> bool {
    const auto slot = store::FindSlot(s);
    if (!slot || ca.empty() || store::Get32(s, slot + 8) != ca.size()) {
        return false;
    }
    return std::equal(ca.begin(), ca.end(), s.begin() + 8 + store::Get32(s, slot + 12));
}

// The store of the console with the CA in the slot. Empty when the source is not an untouched store.
inline auto BuildStore(const Bytes& source, const Bytes& ca) -> Bytes {
    const auto slot = store::FindSlot(source);
    if (!slot || ca.empty() || ca.size() > 0x10000 || store::Get32(source, slot + 4) != kCaTrusted || StoreHasCa(source, ca)) {
        return {};
    }
    Bytes out = source;
    out.resize((out.size() + 3) & ~std::size_t{3});
    store::Put32(out, slot + 8, static_cast<std::uint32_t>(ca.size()));
    store::Put32(out, slot + 12, static_cast<std::uint32_t>(out.size() - 8));
    out.insert(out.end(), ca.begin(), ca.end());
    return out;
}

// The first Kefir whose package3 has the two OpenPak patches (Kefirosphere core 0044 and 0045): ssl reads the store
// from the card, and dns_mitm answers the NAT check names. An older one ignores the store, and hosts lines for the NAT
// names break its NAT check.
inline constexpr int kMinKefir = 946;

// `version` as hats::getKefirVersion() gives it ("Kefir 946"). Empty or unreadable: false, the old rules stay.
inline auto KefirReady(std::string_view version) -> bool {
    const auto from = version.find_first_of("0123456789");
    int n = 0;
    for (auto i = from; i < version.size() && version[i] >= '0' && version[i] <= '9' && n < 1000000; i++) {
        n = n * 10 + (version[i] - '0');
    }
    return n >= kMinKefir;
}

} // namespace sphaira::openpak
