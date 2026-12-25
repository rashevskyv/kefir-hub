#pragma once

// What the console may redirect to OpenPak. openpak.org serves a signed "ceiling" (the domain families, Ed25519)
// and a network profile (what to redirect now, and the server address). Every profile name outside the signed
// families is left out. Pure rules; openpak_refresh.cpp does the requests and the JSON. Host test
// tests/test_openpak_rules.cpp. Ported from OpenPak Switch Patcher source/ceiling.c (AGPL-3.0-only).

#include "openpak_hosts.hpp"

#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sphaira::openpak {

// docs.openpak.org/contributors/signed-ceiling: the pinned public key. The private half is OpenPak's.
inline constexpr std::string_view kCeilingKeyId = "36e8bcdd93c2c1a1d7e5d87bbba05a7a4f97882131cf6878f1c053a25a377fe4";
inline constexpr std::uint8_t kCeilingKey[32] = {
    0x0f, 0xd2, 0xa2, 0x66, 0x08, 0x68, 0xe5, 0x3d, 0x20, 0xfc, 0x81, 0x1e, 0x3f, 0x15, 0x71, 0x0c,
    0xb1, 0xad, 0x15, 0x7b, 0xa7, 0xda, 0x80, 0x19, 0xf7, 0xa5, 0x9e, 0x8a, 0xd6, 0x04, 0xd8, 0x7c};

// The oldest system firmware OpenPak Switch Patcher accepts (MAKEHOSVERSION layout). The ssl patches go further
// back, but the OpenPak server does not answer the older sign-in: linking ends in 2124-4798.
inline constexpr std::uint32_t kMinFirmware = (22u << 16) | (5u << 8);
inline constexpr std::string_view kMinFirmwareText = "22.5.0";

inline auto FirmwareTooOld(std::uint32_t hos_version) -> bool {
    return hos_version < kMinFirmware;
}

// Standard alphabet, padding required.
inline auto Base64Decode(std::string_view s) -> std::optional<std::vector<std::uint8_t>> {
    if (s.empty() || s.size() % 4) {
        return std::nullopt;
    }
    std::vector<std::uint8_t> out;
    std::uint32_t bits = 0;
    int count = 0;
    const auto padding = s.back() != '=' ? 0u : s[s.size() - 2] == '=' ? 2u : 1u;
    for (std::size_t i = 0; i < s.size() - padding; i++) {
        const char c = s[i];
        const int v = (c >= 'A' && c <= 'Z') ? c - 'A' : (c >= 'a' && c <= 'z') ? c - 'a' + 26
                    : (c >= '0' && c <= '9') ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
        if (v < 0) {
            return std::nullopt;
        }
        bits = (bits << 6) | static_cast<std::uint32_t>(v);
        count += 6;
        if (count >= 8) {
            count -= 8;
            out.push_back(static_cast<std::uint8_t>(bits >> count));
        }
    }
    return out;
}

// A hostname fit for a hosts line. A space or a newline could smuggle a second rule into the file.
inline auto IsHostname(std::string_view h) -> bool {
    if (h.empty() || h.size() > 157 || h.front() == '.' || h.back() == '.' || h.find("..") != std::string_view::npos) {
        return false;
    }
    return h.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-.") == std::string_view::npos;
}

// ".ea.com": leading dot, at least two labels.
inline auto IsFamily(std::string_view f) -> bool {
    return f.size() >= 4 && f.front() == '.' && IsHostname(f.substr(1)) && f.substr(1).find('.') != std::string_view::npos;
}

// A name ("x.ea.com", "ea.com") inside one of the signed families.
inline auto Covers(const std::vector<std::string>& families, std::string_view name) -> bool {
    for (const auto& f : families) {
        if (name == std::string_view{f}.substr(1) || name.ends_with(f)) {
            return true;
        }
    }
    return false;
}

// The server must be a public address: the hosts file must never point into the user's own network.
inline auto IsPublicIpv4(std::string_view s) -> bool {
    int a{}, b{}, c{}, d{};
    char tail{};
    const std::string text{s};
    if (text.find_first_not_of("0123456789.") != std::string::npos ||
        std::sscanf(text.c_str(), "%d.%d.%d.%d%c", &a, &b, &c, &d, &tail) != 4 || a > 255 || b > 255 || c > 255 || d > 255) {
        return false;
    }
    if (a == 0 || a == 10 || a == 127 || a >= 224) {
        return false;
    }
    return !((a == 172 && b >= 16 && b <= 31) || (a == 192 && b == 168) || (a == 169 && b == 254) || (a == 100 && b >= 64 && b <= 127));
}

// "v0.3.40" is newer than "v0.3.39". False when either is not three numbers.
inline auto IsNewerTag(const std::string& latest, const std::string& have) -> bool {
    int a[3]{}, b[3]{};
    const auto parse = [](const std::string& tag, int (&v)[3]) {
        const char* s = tag.c_str();
        return std::sscanf(*s == 'v' ? s + 1 : s, "%d.%d.%d", &v[0], &v[1], &v[2]) == 3;
    };
    if (!parse(latest, a) || !parse(have, b)) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        if (a[i] != b[i]) {
            return a[i] > b[i];
        }
    }
    return false;
}

// Both profile versions use the same domain redirect fields.
inline constexpr auto SupportsNetworkProfile(std::int64_t version, std::string_view platform) -> bool {
    return (version == 1 || version == 2) && platform == "switch";
}

struct Profile {
    std::vector<std::string> suffixes, exact;
    std::vector<std::pair<std::string, std::string>> overrides; // name, address
};

inline constexpr std::size_t kRulesMax = 512;

// The rules the profile asks for that the signed families allow. A family is "*.family" plus the apex.
inline auto ProfileRules(const Profile& p, const std::vector<std::string>& families) -> Rules {
    Rules out;
    for (const auto& f : p.suffixes) {
        if (IsFamily(f) && Covers(families, std::string_view{f}.substr(1))) {
            out.push_back({"*" + f, ""});
            out.push_back({f.substr(1), ""});
        }
    }
    for (const auto& h : p.exact) {
        if (IsHostname(h) && Covers(families, h)) {
            out.push_back({h, ""});
        }
    }
    for (const auto& [name, address] : p.overrides) {
        if (IsHostname(name) && IsPublicIpv4(address) && Covers(families, name)) {
            out.push_back({name, address});
        }
    }
    if (out.size() > kRulesMax) {
        out.clear(); // a profile this big is not one
    }
    return out;
}

} // namespace sphaira::openpak
