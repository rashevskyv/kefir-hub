#pragma once

// Redaction of private data for the error report (see report_packet.hpp). Pure logic: no libnx.

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace sphaira::report {

// Hosts the Hub itself talks to (collected from the sources). A host is public when it is one of
// these or a subdomain of one. Any other host in a log line is replaced by ***.
inline constexpr std::array<std::string_view, 19> PUBLIC_HOSTS{{
    "github.com", "githubusercontent.com", "gitlab.com", "customfw.xyz", "openpak.org", "archive.org",
    "steamgriddb.com", "cheatslips.com", "switchbru.com", "switchbrew.org", "tinfoil.io", "tinfoil.media",
    "libretro.com", "fortheusers.org", "themezer.net", "jsdelivr.net", "nlib.cc", "gnu.org", "swuk.com.ua",
}};

namespace detail {

inline bool IsDigit(char c) { return c >= '0' && c <= '9'; }
inline bool IsUpper(char c) { return c >= 'A' && c <= 'Z'; }
inline bool IsAlnum(char c) { return IsDigit(c) || IsUpper(c) || (c >= 'a' && c <= 'z'); }
inline bool IsSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
inline char Lower(char c) { return IsUpper(c) ? static_cast<char>(c - 'A' + 'a') : c; }

inline bool IEquals(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); i++) {
        if (Lower(a[i]) != Lower(b[i])) {
            return false;
        }
    }
    return true;
}

inline bool IsPublicHost(std::string_view host) {
    for (const auto h : PUBLIC_HOSTS) {
        if (host.size() >= h.size() && IEquals(host.substr(host.size() - h.size()), h) &&
            (host.size() == h.size() || host[host.size() - h.size() - 1] == '.')) {
            return true;
        }
    }
    return false;
}

inline bool IsSchemeChar(char c) { return IsAlnum(c) || c == '+' || c == '.' || c == '-'; }
inline bool IsUrlEnd(char c) { return IsSpace(c) || c == '"' || c == '\'' || c == '<' || c == '>'; }

// scheme://user:pass@host:port/path?query
//   public host:  scheme://***@host:port/path?***   (the user info and the query go)
//   other host:   scheme://***                      (everything after the scheme goes)
// The user info ends at the LAST '@' of the whole URL, so a '/', '?' or '#' in a password cannot end it early.
inline std::string ScrubUrls(const std::string& in) {
    std::string out;
    size_t i = 0;
    while (i < in.size()) {
        const auto p = in.find("://", i);
        if (p == std::string::npos) {
            out.append(in, i, std::string::npos);
            break;
        }
        out.append(in, i, p + 3 - i);
        i = p + 3;
        if (p == 0 || !IsSchemeChar(in[p - 1])) {
            continue; // "://" without a scheme in front
        }

        size_t u = i;
        while (u < in.size() && !IsUrlEnd(in[u])) {
            u++;
        }
        std::string_view url{in.data() + i, u - i};
        i = u;

        bool has_user = false;
        if (const auto at = url.rfind('@'); at != std::string_view::npos) {
            has_user = true;
            url.remove_prefix(at + 1);
        }
        const auto host_end = url.find_first_of("/?#");
        std::string_view host = url.substr(0, host_end);
        const std::string_view path = host_end == std::string_view::npos ? std::string_view{} : url.substr(host_end);
        std::string_view port;
        if (!host.empty() && host[0] == '[') {
            if (const auto close = host.find(']'); close != std::string_view::npos) {
                port = host.substr(close + 1);
                host = host.substr(0, close + 1);
            }
        } else if (const auto colon = host.rfind(':'); colon != std::string_view::npos) {
            port = host.substr(colon);
            host = host.substr(0, colon);
        }
        if (host.empty() || !IsPublicHost(host)) {
            out += "***";
            continue;
        }
        if (has_user) {
            out += "***@";
        }
        out.append(host);
        out.append(port);
        // the query and the fragment go; the path stays
        const auto cut = path.find_first_of("?#");
        out.append(path.substr(0, cut));
        if (cut != std::string_view::npos) {
            if (path.find('?') != std::string_view::npos) {
                out += "?***";
            }
            if (path.find('#') != std::string_view::npos) {
                out += "#***";
            }
        }
    }
    return out;
}

// password: x, token=x, "secret":"x", Authorization: Bearer x  ->  the value becomes ***
// A keyword starts at a word boundary or after _ or - (master_key, api_key), not inside a word (bypass, hotkey).
// A quoted value runs to its closing quote (\" inside is kept) or to the end of the line. An unquoted value
// runs to the next whitespace.
inline std::string ScrubSecrets(const std::string& in) {
    static constexpr std::array<std::string_view, 9> KEYWORDS{{"password", "passwd", "pass", "token", "secret", "apikey", "key", "authorization", "serial"}};
    std::string out;
    size_t i = 0;
    while (i < in.size()) {
        size_t hit = 0;
        if (i == 0 || !IsAlnum(in[i - 1])) {
            for (const auto k : KEYWORDS) {
                if (i + k.size() <= in.size() && IEquals(std::string_view{in}.substr(i, k.size()), k)) {
                    hit = k.size();
                    break;
                }
            }
        }
        if (hit == 0) {
            out += in[i++];
            continue;
        }
        // these take the rest of the line (a phrase, a scheme + token); the others take one word
        const auto word = std::string_view{in}.substr(i, hit);
        const bool whole_line = IEquals(word, "authorization") || IEquals(word, "password") || IEquals(word, "passwd") ||
            IEquals(word, "pass") || IEquals(word, "secret");
        size_t j = i + hit;
        if (j < in.size() && (in[j] == '"' || in[j] == '\'')) {
            j++;
        }
        while (j < in.size() && (in[j] == ' ' || in[j] == '\t')) {
            j++;
        }
        if (j >= in.size() || (in[j] != '=' && in[j] != ':') || (in[j] == ':' && in.compare(j, 3, "://") == 0)) {
            out.append(in, i, hit);
            i += hit;
            continue;
        }
        j++;
        while (j < in.size() && (in[j] == ' ' || in[j] == '\t')) {
            j++;
        }
        size_t end = j;
        if (j < in.size() && (in[j] == '"' || in[j] == '\'')) {
            const char quote = in[j];
            end = j + 1;
            while (end < in.size() && in[end] != '\n' && in[end] != quote) {
                if (in[end] == '\\' && end + 1 < in.size() && in[end + 1] != '\n') {
                    end++;
                }
                end++;
            }
            if (end < in.size() && in[end] == quote) {
                end++;
            }
        } else if (whole_line) {
            while (end < in.size() && in[end] != '\n' && in[end] != '\r') {
                end++;
            }
        } else {
            while (end < in.size() && !IsSpace(in[end])) {
                end++;
            }
        }
        out.append(in, i, j - i);
        if (end > j) {
            out += "***";
        }
        i = end;
    }
    return out;
}

// the rest of the line after each `marker` becomes ***
inline std::string MaskLineAfter(const std::string& in, std::string_view marker) {
    std::string out;
    size_t i = 0;
    for (;;) {
        const auto p = in.find(marker, i);
        if (p == std::string::npos) {
            out.append(in, i, std::string::npos);
            return out;
        }
        const auto from = p + marker.size();
        out.append(in, i, from - i);
        auto e = in.find('\n', from);
        if (e == std::string::npos) {
            e = in.size();
        }
        if (e > from) {
            out += "***";
        }
        i = e;
    }
}

inline bool IsHexRun(std::string_view s) {
    for (const char c : s) {
        if (!IsDigit(c) && !((c | 0x20) >= 'a' && (c | 0x20) <= 'f')) {
            return false;
        }
    }
    return !s.empty();
}

// account UIDs: 0x + 32 hex digits, the dashed 8-4-4-4-12 form (account_link::UidHex, also in front of an
// extension: <uid>.dat), the token after "uid " / "uid=" / "uid:", and the network id after the word "nas".
// A bare 32-hex value (rights id, NCA id, md5) stays: it is debug data.
inline std::string ScrubAccountIds(const std::string& in) {
    const auto hex_run = [&](size_t from, size_t count) {
        if (from + count > in.size()) {
            return false;
        }
        return IsHexRun(std::string_view{in}.substr(from, count));
    };
    std::string out;
    size_t i = 0;
    while (i < in.size()) {
        if (!IsAlnum(in[i]) && in[i] != '-') {
            out += in[i++];
            continue;
        }
        size_t e = i;
        while (e < in.size() && (IsAlnum(in[e]) || in[e] == '-')) {
            e++;
        }
        const std::string_view run{in.data() + i, e - i};
        std::string_view digits = run;
        const bool has_0x = digits.size() > 2 && digits[0] == '0' && (digits[1] | 0x20) == 'x';
        if (has_0x) {
            digits.remove_prefix(2);
        }
        const bool dashed = run.size() == 36 && run[8] == '-' && run[13] == '-' && run[18] == '-' && run[23] == '-' &&
            hex_run(i, 8) && hex_run(i + 9, 4) && hex_run(i + 14, 4) && hex_run(i + 19, 4) && hex_run(i + 24, 12);
        const bool after_nas = i >= 4 && in.compare(i - 4, 4, "nas ") == 0 && (i == 4 || !IsAlnum(in[i - 5]));
        // the token after the word uid: "uid 0123abcd...", "uid: 0x...", "uid=..." (hex-like only: "uid for pack" stays)
        bool after_uid = false;
        if (digits.size() >= 8 && digits.find_first_not_of("0123456789abcdefABCDEF-") == std::string_view::npos) {
            size_t k = i;
            while (k > 0 && (in[k - 1] == ' ' || in[k - 1] == ':' || in[k - 1] == '=')) {
                k--;
            }
            after_uid = k < i && k >= 3 && IEquals(std::string_view{in}.substr(k - 3, 3), "uid") && (k == 3 || !IsAlnum(in[k - 4]));
        }
        if (dashed || (has_0x && digits.size() == 32 && IsHexRun(digits)) || after_uid || (after_nas && digits.size() >= 8 && IsHexRun(digits))) {
            out += "***";
        } else {
            out.append(run);
        }
        i = e;
    }
    return out;
}

// The nickname is in the name of a backup file: <stamp>_<nickname>_<status>.kefir-user.zip. The name before
// ".kefir-user" becomes *** (the folder and the extension stay). The name starts after the last / or \ of the
// line, or, with no folder, after the last space.
inline std::string ScrubUserFileNames(const std::string& in) {
    static constexpr std::string_view EXT = ".kefir-user";
    std::string out;
    size_t i = 0;
    for (;;) {
        const auto p = in.find(EXT, i);
        if (p == std::string::npos) {
            out.append(in, i, std::string::npos);
            return out;
        }
        // scan back inside [i, p) only: no walk over the whole text for every occurrence
        size_t line = p;
        while (line > i && in[line - 1] != '\n') {
            line--;
        }
        size_t start = p;
        while (start > line && in[start - 1] != '/' && in[start - 1] != '\\') {
            start--;
        }
        if (start == line) { // no folder: the name starts after the last space
            start = p;
            while (start > line && in[start - 1] != ' ') {
                start--;
            }
        }
        start = std::max(start, i);
        out.append(in, i, start - i);
        if (p > start) {
            out += "***";
        }
        out.append(in, p, EXT.size());
        i = p + EXT.size();
    }
}

// FTP passive mode address: (192,168,50,97,19,137)
inline std::string ScrubPasv(const std::string& in) {
    std::string out;
    size_t i = 0;
    while (i < in.size()) {
        if (in[i] == '(') {
            size_t p = i + 1;
            bool ok = true;
            for (int n = 0; n < 6 && ok; n++) {
                if (n > 0) {
                    if (p < in.size() && in[p] == ',') {
                        p++;
                    } else {
                        ok = false;
                        break;
                    }
                }
                int digits = 0;
                int value = 0;
                while (p < in.size() && IsDigit(in[p]) && digits < 4) {
                    value = value * 10 + (in[p] - '0');
                    digits++;
                    p++;
                }
                ok = digits > 0 && digits <= 3 && value <= 255;
            }
            if (ok && p < in.size() && in[p] == ')') {
                out += "***";
                i = p + 1;
                continue;
            }
        }
        out += in[i++];
    }
    return out;
}

inline bool IsLocalChar(char c) { return IsAlnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-'; }
inline bool IsDomainChar(char c) { return IsAlnum(c) || c == '.' || c == '-'; }
inline size_t Ipv4At(std::string_view s);

// user@host.tld and user@192.168.0.51
inline std::string ScrubEmails(const std::string& in) {
    std::string out;
    size_t copied = 0;
    for (size_t at = in.find('@'); at != std::string::npos; at = in.find('@', at + 1)) {
        size_t ls = at;
        while (ls > copied && IsLocalChar(in[ls - 1])) {
            ls--;
        }
        size_t de = at + 1;
        while (de < in.size() && IsDomainChar(in[de])) {
            de++;
        }
        while (de > at + 1 && in[de - 1] == '.') {
            de--;
        }
        const std::string_view domain{in.data() + at + 1, de - at - 1};
        const auto dot = domain.rfind('.'); // inside the domain only: no scan back over the whole text
        const bool is_ip = !domain.empty() && Ipv4At(domain) == domain.size();
        const bool is_name = dot != std::string_view::npos && dot > 0 && domain.size() - dot - 1 >= 2;
        if (ls == at || (!is_ip && !is_name)) {
            continue;
        }
        out.append(in, copied, ls - copied);
        out += "***";
        copied = de;
        at = de - 1;
    }
    out.append(in, copied, std::string::npos);
    return out;
}

// returns the length of an IPv4 address at `s`, or 0.
inline size_t Ipv4At(std::string_view s) {
    size_t p = 0;
    for (int octet = 0; octet < 4; octet++) {
        if (octet > 0) {
            if (p >= s.size() || s[p] != '.') {
                return 0;
            }
            p++;
        }
        int digits = 0;
        int value = 0;
        while (p < s.size() && IsDigit(s[p]) && digits < 4) {
            value = value * 10 + (s[p] - '0');
            digits++;
            p++;
        }
        if (digits == 0 || digits > 3 || value > 255) {
            return 0;
        }
    }
    // 1.2.3.4.5 and 1.2.3.45678 are not addresses (a longer version number, a hash)
    if (p < s.size() && (IsDigit(s[p]) || (s[p] == '.' && p + 1 < s.size() && IsDigit(s[p + 1])))) {
        return 0;
    }
    return p;
}

inline std::string ScrubIpv4(const std::string& in) {
    std::string out;
    size_t i = 0;
    while (i < in.size()) {
        if (IsDigit(in[i])) {
            const bool left_ok = i == 0 || (!IsAlnum(in[i - 1]) && !(in[i - 1] == '.' && i >= 2 && IsDigit(in[i - 2])));
            if (const auto n = left_ok ? Ipv4At(std::string_view{in}.substr(i)) : 0; n > 0) {
                out += "***";
                i += n;
                continue;
            }
            // skip the whole number so a later digit is not taken as the start of an address
            while (i < in.size() && IsDigit(in[i])) {
                out += in[i++];
            }
            continue;
        }
        out += in[i++];
    }
    return out;
}

// console serial number: X, two capital letters, 8 to 12 digits (XAW10012345678)
inline std::string ScrubSerials(const std::string& in) {
    std::string out;
    size_t i = 0;
    while (i < in.size()) {
        if (in[i] == 'X' && (i == 0 || !IsAlnum(in[i - 1])) && i + 3 < in.size() && IsUpper(in[i + 1]) && IsUpper(in[i + 2])) {
            size_t e = i + 3;
            while (e < in.size() && IsDigit(in[e])) {
                e++;
            }
            const auto digits = e - (i + 3);
            if (digits >= 8 && digits <= 12 && (e == in.size() || !IsAlnum(in[e]))) {
                out += "***";
                i = e;
                continue;
            }
        }
        out += in[i++];
    }
    return out;
}

} // namespace detail

// Removes private data (the Redaction list of the protocol, and more): URL user info, query and non-public
// hosts (the whole URL), IPv4 addresses, FTP passive addresses, e-mail addresses (user@ip too), console serial
// numbers, account UIDs, nicknames in "[USER] created ...", the rest of a "device_id" line, and the value after
// password / pass / token / secret / key / apikey / authorization / serial followed by = or :.
inline std::string Scrub(const std::string& text) {
    using namespace detail;
    auto s = ScrubSecrets(ScrubUserFileNames(ScrubUrls(text)));
    for (const std::string_view marker : {"device_id", "[USER] created ", "[USER] deleted ", "last remaining profile "}) {
        s = MaskLineAfter(s, marker);
    }
    return ScrubSerials(ScrubIpv4(ScrubEmails(ScrubPasv(ScrubAccountIds(s)))));
}


} // namespace sphaira::report
