#pragma once

// OpenPak title list (openpak.org/api/v1/titles): which games it serves and how far, for the games list badge.
// Pure rules; openpak_refresh.cpp downloads and reads the JSON. Host test tests/test_openpak_titles.cpp.

#include <cstdint>
#include <string_view>

namespace sphaira::openpak {

enum class TitleStatus { None, Alpha, Beta, Live };

// "requestable" (asked for, not served) and any unknown word: no badge.
inline auto ParseTitleStatus(std::string_view s) -> TitleStatus {
    return s == "live" ? TitleStatus::Live : s == "beta" ? TitleStatus::Beta : s == "alpha" ? TitleStatus::Alpha : TitleStatus::None;
}

// 16 hex digits, else 0.
inline auto ParseTitleId(std::string_view s) -> std::uint64_t {
    if (s.size() != 16) {
        return 0;
    }
    std::uint64_t id = 0;
    for (const char c : s) {
        const int d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
        if (d < 0) {
            return 0;
        }
        id = (id << 4) | static_cast<std::uint64_t>(d);
    }
    return id;
}

// The badge text is also its identity: GameBadgeColour compares the address.
inline constexpr char kBadgeLive[] = "OpenPak Live";
inline constexpr char kBadgeBeta[] = "OpenPak Beta";
inline constexpr char kBadgeAlpha[] = "OpenPak Alpha";

inline auto TitleBadgeText(TitleStatus s) -> const char* {
    switch (s) {
        case TitleStatus::Live: return kBadgeLive;
        case TitleStatus::Beta: return kBadgeBeta;
        case TitleStatus::Alpha: return kBadgeAlpha;
        default: return nullptr;
    }
}

} // namespace sphaira::openpak
