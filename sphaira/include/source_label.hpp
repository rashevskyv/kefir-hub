#pragma once

// What a row of the file browser's source list says. Pure logic, no libnx: host test in
// tests/test_source_label.cpp.

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace sphaira::source_label {

// "SanDisk Ultra Fit — 64.00 GB (exFAT)" -> the drive, and what is said about it.
inline auto Split(std::string_view name) -> std::pair<std::string, std::string> {
    constexpr std::string_view dash = " — ";
    const auto at = name.find(dash);
    if (at == name.npos) {
        return {std::string{name}, {}};
    }
    return {std::string{name.substr(0, at)}, std::string{name.substr(at + dash.size())}};
}

// how much of the storage is in use, 0..1.
inline auto UsedPart(std::int64_t free, std::int64_t total) -> float {
    if (total <= 0) {
        return 0.f;
    }
    return 1.f - static_cast<float>(std::clamp<double>(static_cast<double>(free) / static_cast<double>(total), 0.0, 1.0));
}

// "SMB", "WEBDAV", ... from the saved protocol, else from the address.
inline auto Protocol(std::string_view protocol, std::string_view url) -> std::string {
    const auto scheme = url.find("://");
    std::string out{!protocol.empty() ? protocol : scheme == url.npos ? std::string_view{} : url.substr(0, scheme)};
    for (auto& c : out) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    // ftps, https, webdavs: the same protocol to the user. SMB and NFS have no such form.
    if (out.size() > 3 && out.ends_with('S')) {
        out.pop_back();
    }
    return out;
}

} // namespace sphaira::source_label
