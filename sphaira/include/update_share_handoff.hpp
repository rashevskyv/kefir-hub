#pragma once

// Pure helpers for handing an HTTP game share (Switch 1 web server /games) over to
// ShareBridge (TCP 55555) when a Switch 2 receiver requests a game update.
// libnx-free and yyjson-free so host tests in tests/test_update_share_handoff.cpp run directly.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::update_share::handoff {

struct HttpGameUpdate {
    std::string id;
    std::string name;
    uint32_t update_version{};
};

inline auto IsValidHexId(std::string_view s) -> bool {
    if (s.size() != 16) {
        return false;
    }
    for (unsigned char c : s) {
        const bool is_hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        if (!is_hex) {
            return false;
        }
    }
    return true;
}

inline auto ExtractHost(std::string_view base_url) -> std::string {
    if (base_url.starts_with("http://")) {
        base_url.remove_prefix(7);
    } else if (base_url.starts_with("https://")) {
        base_url.remove_prefix(8);
    }
    const auto slash = base_url.find('/');
    if (slash != std::string_view::npos) {
        base_url = base_url.substr(0, slash);
    }
    const auto colon = base_url.find(':');
    if (colon != std::string_view::npos) {
        base_url = base_url.substr(0, colon);
    }
    return std::string{base_url};
}

inline auto BuildShareUpdateUrl(std::string_view base_url, std::string_view hex_id) -> std::string {
    while (!base_url.empty() && base_url.back() == '/') {
        base_url.remove_suffix(1);
    }
    std::string url;
    url.reserve(base_url.size() + 24 + hex_id.size());
    url.append(base_url);
    url.append("/games/share-update?id=");
    url.append(hex_id);
    return url;
}

inline auto FilterWithUpdates(const std::vector<HttpGameUpdate>& games) -> std::vector<HttpGameUpdate> {
    std::vector<HttpGameUpdate> out;
    for (const auto& g : games) {
        if (IsValidHexId(g.id) && g.update_version != 0) {
            out.push_back(g);
        }
    }
    return out;
}

inline auto ReplyAccepted(std::string_view body) -> bool {
    return body.find("\"ok\":true") != std::string_view::npos
        || body.find("\"ok\": true") != std::string_view::npos;
}

inline auto CandidateGameUrls(std::string_view ip) -> std::vector<std::string> {
    std::vector<std::string> urls;
    urls.reserve(12);
    urls.push_back("http://" + std::string{ip});
    for (uint16_t port = 8080; port <= 8090; ++port) {
        urls.push_back("http://" + std::string{ip} + ":" + std::to_string(port));
    }
    return urls;
}

} // namespace sphaira::update_share::handoff
