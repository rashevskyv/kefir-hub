#pragma once

// kaiHEN (Switch 2 homebrew enabler, github.com/ouncebrew/kaihen) on the microSD card: at the Hub's start the
// newest release is compared with sdmc:/kaihen/system.json and, when newer, the Hub offers to put its sdcard/
// folder on the card. kaiHEN does not say how it was started, so the user decides: an exploit tool that copies
// kaiHEN to the card by itself needs its own update instead.

#include <cctype>
#include <optional>
#include <string>
#include <string_view>

namespace sphaira::kaihen_update {

inline constexpr const char* REPO = "ouncebrew/kaihen";
inline constexpr const char* HEN_PATH = "/kaihen/bin/hen/main";   // kaiHEN is on the card
inline constexpr const char* SYSTEM_JSON = "/kaihen/system.json"; // its "version" is the release tag
inline constexpr const char* SKIP_PATH = "/config/kefir/kaihen_skip.txt";

// Where a release zip entry goes on the card: only sdcard/<path> entries, at /<path>. When the Hub itself is
// /hbmenu.nro, kaiHEN's hbmenu goes to /switch/hbmenu.nro, where the Hub keeps the hbmenu it replaced.
inline auto MapEntry(std::string_view entry, bool hub_is_hbmenu) -> std::optional<std::string> {
    constexpr std::string_view PREFIX{"sdcard/"};
    if (!entry.starts_with(PREFIX) || entry.ends_with('/') || entry.find('\\') != std::string_view::npos) {
        return std::nullopt;
    }
    const auto rel = entry.substr(PREFIX.size());
    if (rel.empty() || rel == ".." || rel.starts_with("../") || rel.find("/../") != std::string_view::npos ||
        rel.ends_with("/..")) {
        return std::nullopt;
    }
    if (hub_is_hbmenu && rel == "hbmenu.nro") {
        return std::string{"/switch/hbmenu.nro"};
    }
    return "/" + std::string{rel};
}

// The zip's SHA-256 from the release text ("SHA-256: <64 hex>"), lower case; empty when it is not there.
inline auto Sha256FromBody(std::string_view body) -> std::string {
    constexpr std::string_view KEY{"SHA-256:"};
    const auto pos = body.rfind(KEY);
    if (pos == std::string_view::npos) {
        return {};
    }
    auto p = pos + KEY.size();
    while (p < body.size() && (body[p] == ' ' || body[p] == '`')) {
        ++p;
    }
    std::string out;
    while (p < body.size() && std::isxdigit(static_cast<unsigned char>(body[p]))) {
        out += static_cast<char>(std::tolower(static_cast<unsigned char>(body[p++])));
    }
    return out.size() == 64 ? out : std::string{};
}

#ifdef __SWITCH__
// Looks for a newer kaiHEN in the background and offers it; nothing when kaiHEN is not on the card.
void Check();
#endif

} // namespace sphaira::kaihen_update
