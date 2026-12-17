#pragma once

// Path matching for WebDAV listings. Nothing here touches switch.h, so it is tested on the host.
//
// A PROPFIND answer lists the requested folder itself as its first entry. Its href holds the base path
// of the mount url (mounting https://host/base answers /base/ and /base/file, while the Hub asks for
// / and /file), may be a full url, may hold double slashes and ends in a slash for folders.
// NormalizeUrlPath makes both sides comparable.

#include <cctype>
#include <cstdio>
#include <string>
#include <string_view>

namespace sphaira::webdav {

inline auto NormalizeUrlPath(std::string_view str) -> std::string {
    // strip the scheme and host from absolute urls: https://example.com/base/dir/ -> /base/dir/
    if (const auto scheme = str.find("://"); scheme != std::string_view::npos) {
        const auto path = str.find('/', scheme + 3);
        str = path != std::string_view::npos ? str.substr(path) : std::string_view{"/"};
    }

    std::string out;
    out.reserve(str.size());
    for (const auto c : str) {
        if (c == '/' && !out.empty() && out.back() == '/') {
            continue; // duplicate slash
        }
        out += c;
    }

    // the trailing slash does not count, and the root is the empty path
    if (out.size() > 1 && out.back() == '/') {
        out.pop_back();
    }
    if (out == "/") {
        out.clear();
    }
    return out;
}

// "Tue, 15 Nov 1994 08:12:31 GMT" (RFC 1123, what getlastmodified holds) -> unix seconds, 0 when it does not parse.
inline auto ParseHttpDate(std::string_view s) -> long long {
    static constexpr std::string_view months[] = {"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};
    if (const auto comma = s.find(','); comma != std::string_view::npos) {
        s.remove_prefix(comma + 1);
    }

    int day{}, year{}, hour{}, min{}, sec{};
    char mon[8]{};
    // the zone is read as GMT: RFC 4918 says getlastmodified is always GMT.
    if (std::sscanf(std::string{s}.c_str(), " %d %7s %d %d:%d:%d", &day, mon, &year, &hour, &min, &sec) != 6) {
        return 0;
    }

    int m = 0;
    for (; m < 12; m++) {
        if (std::tolower(mon[0]) == months[m][0] && std::tolower(mon[1]) == months[m][1] && std::tolower(mon[2]) == months[m][2]) {
            break;
        }
    }
    if (m == 12 || day < 1 || day > 31 || year < 1970) {
        return 0;
    }

    // days from civil (Howard Hinnant): March-based years keep the leap day last.
    const long long y = year - (m < 2 ? 1 : 0);
    const long long era = y / 400;
    const long long yoe = y - era * 400;
    const long long doy = (153 * (m + (m > 1 ? -2 : 10)) + 2) / 5 + day - 1;
    const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + doe - 719468;
    return days * 86400 + hour * 3600 + min * 60 + sec;
}

// the getlastmodified of the response in body[from, to). `lc` is body in lowercase.
inline auto LastModified(const std::string& body, const std::string& lc, size_t from, size_t to) -> long long {
    const auto p = lc.find("getlastmodified", from);
    if (p == std::string::npos || p >= to) {
        return 0;
    }
    const auto start = body.find('>', p);
    const auto end = start == std::string::npos ? start : body.find('<', start);
    return end == std::string::npos ? 0 : ParseHttpDate(std::string_view{body}.substr(start + 1, end - start - 1));
}

} // namespace sphaira::webdav
