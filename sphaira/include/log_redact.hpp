#pragma once

#include <cstring>
#include <initializer_list>

namespace sphaira {

// Hides logins in a line of the log, in place: the "user:pass" of an address, and the value of a
// secret in its query. The line never gets longer.
inline void RedactLogins(char* line) {
    const auto cut = [](char* from, const char* to) {
        const size_t keep = to - from < 3 ? to - from : 3;
        std::memcpy(from, "***", keep);
        std::memmove(from + keep, to, std::strlen(to) + 1);
        return from + keep;
    };

    // the login ends at the last '@' before the path: a password can have its own '@'.
    for (char* p = line; (p = std::strstr(p, "://"));) {
        p += 3;
        const char* at{};
        for (const char* c = p; *c && !std::strchr("/?# \"'\n", *c); c++) {
            if (*c == '@') {
                at = c;
            }
        }
        if (at) {
            p = cut(p, at);
        }
    }

    for (const char* key : {"api_key=", "apikey=", "token=", "password="}) {
        for (char* p = line; (p = std::strstr(p, key));) {
            p += std::strlen(key);
            p = cut(p, p + std::strcspn(p, "&# \"'\n"));
        }
    }
}

} // namespace sphaira
