#pragma once

// What is left of Nextendo on the card (it shut down): how to recognise it in a hosts file and among the files.
// Pure data and functions, used by nextendo_cleanup.cpp; host test tests/test_nextendo_hosts.cpp.

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::nextendo {

// First line of every hosts file Prelude and the Hub wrote. The Kefir dns_mitm patch (0010) looks for it too.
inline constexpr std::string_view kHostsMark = "NEXTENDO NETWORK - Atmosphere DNS-MITM";
inline constexpr std::size_t kMarkWindow = 512; // the mark is searched only at the start, like Prelude does
// the servers of the last release the Hub carried (v5.0.2)
inline constexpr const char* kServerIp = "51.178.29.194";
inline constexpr const char* kServerIpNncs2 = "164.132.111.120";
inline constexpr std::string_view kPatchPrefix = "nextendo_";

// The browser certificates lie at paths other tools use too (OpenPak): a file is Nextendo's by its size.
struct CertFile {
    const char* path; // from the SD root
    unsigned size;
};
inline constexpr CertFile kCertFiles[] = {
    {"atmosphere/contents/0100000000000803/romfs/0/browser/RootCaEtc.pem", 12995},
    {"atmosphere/contents/0100000000000803/romfs/0/browser/RootCaSdkAdditional.pem", 20948},
    {"atmosphere/contents/0100000000000803/romfs/browser/RootCaEtc.pem", 12995},
    {"atmosphere/contents/0100000000000803/romfs/browser/RootCaSdkAdditional.pem", 20948},
};

inline auto HasMark(std::string_view text) -> bool {
    return text.substr(0, kMarkWindow).find(kHostsMark) != std::string_view::npos;
}

// The system browser asks https://<this host>/<firmware version> before it opens. Kefir's nim patch now answers
// that check, so no hosts line is needed. Older Kefir and Hub versions wrote one (the dead Nextendo server, or
// GitHub Pages at kBrowserCheckIp); the Hub removes it.
inline constexpr std::string_view kBrowserCheckHost = "bvc-hac-lp1.cdn.nintendo.net";
inline constexpr std::string_view kBrowserCheckIp = "185.199.108.153";

// A hosts text split by the addresses in `ips`: `rest` has no line that points at one of them.
// `nextendo`: such a line named something else than the browser check, so the card still runs a Nextendo setup.
// The browser check line alone is not one: Kefir shipped it, and the Hub removes it without asking.
struct ServerLines {
    std::string rest;
    bool nextendo = false;
    bool browser_check = false;
};

inline auto SplitServerLines(std::string_view text, const std::vector<std::string>& ips) -> ServerLines {
    constexpr std::string_view kSpace = " \t\r";
    ServerLines out;
    for (std::size_t pos = 0; pos < text.size();) {
        const auto end = text.find('\n', pos);
        const auto line = text.substr(pos, end == std::string_view::npos ? end : end - pos + 1);
        pos += line.size();
        auto body = line.substr(0, line.find('\n'));
        body.remove_prefix(std::min(body.find_first_not_of(kSpace), body.size()));
        const auto ip = body.substr(0, body.find_first_of(kSpace));
        if (std::find(ips.begin(), ips.end(), ip) == ips.end()) {
            out.rest.append(line);
            continue;
        }
        body.remove_prefix(ip.size());
        body.remove_prefix(std::min(body.find_first_not_of(kSpace), body.size()));
        if (body.substr(0, body.find_first_of(kSpace)) == kBrowserCheckHost) {
            out.browser_check = true;
        } else {
            out.nextendo = true;
        }
    }
    return out;
}

// `text` without the "<ip> bvc-hac-lp1.cdn.nintendo.net" lines whose ip is in `ips`. Every other line stays as it is.
inline auto WithoutBrowserCheckLine(std::string_view text, const std::vector<std::string>& ips) -> std::string {
    constexpr std::string_view kSpace = " \t\r";
    std::string out;
    for (std::size_t pos = 0; pos < text.size();) {
        const auto end = text.find('\n', pos);
        const auto line = text.substr(pos, end == std::string_view::npos ? end : end - pos + 1);
        pos += line.size();
        auto body = line.substr(0, line.find('\n'));
        body.remove_prefix(std::min(body.find_first_not_of(kSpace), body.size()));
        const auto ip = body.substr(0, body.find_first_of(kSpace));
        body.remove_prefix(ip.size());
        body.remove_prefix(std::min(body.find_first_not_of(kSpace), body.size()));
        const bool ours = body.substr(0, body.find_first_of(kSpace)) == kBrowserCheckHost &&
                          std::find(ips.begin(), ips.end(), ip) != ips.end();
        if (!ours) {
            out.append(line);
        }
    }
    return out;
}

} // namespace sphaira::nextendo
