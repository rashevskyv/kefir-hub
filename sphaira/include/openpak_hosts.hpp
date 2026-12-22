#pragma once

// OpenPak block in an Atmosphere dns_mitm hosts file, as pure text functions. The block is added to the user's own
// file and taken out again; other redirects for the same names are commented out while it is there.
// Ported from OpenPak Switch Patcher source/hosts.c (AGPL-3.0-only), the same markers so both tools recognise
// each other's block. Host test tests/test_openpak_hosts.cpp.

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::openpak {

inline constexpr std::string_view kBegin = "# >>> openpak >>>";
inline constexpr std::string_view kEnd = "# <<< openpak <<<";
inline constexpr std::string_view kDisabled = "#openpak-off# "; // stamped on someone else's redirect
// ams_mitm aborts at boot on a hosts file of this size or more
inline constexpr std::size_t kHostsFileMax = 0x8000;

struct Rule {
    std::string host;    // "*.ea.com" or "ea.com"
    std::string address; // empty = the server address
};
using Rules = std::vector<Rule>;

// dns_mitm's own matcher: '*' matches any run of characters.
inline auto Glob(std::string_view pattern, std::string_view s) -> bool {
    std::size_t p = 0, i = 0, star = std::string_view::npos, mark = 0;
    while (i < s.size()) {
        if (p < pattern.size() && pattern[p] == '*') {
            star = p++;
            mark = i;
        } else if (p < pattern.size() && pattern[p] == s[i]) {
            p++;
            i++;
        } else if (star != std::string_view::npos) {
            p = star + 1;
            i = ++mark;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*') {
        p++;
    }
    return p == pattern.size();
}

// Pia asks for the NAT-check names with an unexpanded "%"; before Kefirosphere core 0045 an answer from a hosts line
// breaks the check, so there no line may match them. That rules out "*.nintendo.net": the family is written as the services under it.
inline auto CatchesNatCheck(std::string_view pattern) -> bool {
    for (const auto* name : {"nncs1-%.n.n.srv.nintendo.net", "nncs2-%.n.n.srv.nintendo.net",
                             "nncs1-lp1.n.n.srv.nintendo.net", "nncs2-lp1.n.n.srv.nintendo.net"}) {
        if (Glob(pattern, name)) {
            return true;
        }
    }
    return false;
}

inline constexpr const char* kNintendoNetSplit[] = {
    "*.s.n.srv", "*.p.srv", "*.ndas.srv", "*.frs.srv", "*.znc.srv", "*.acbaa.srv", "*.ctest.srv",
    "*.penne.srv", "*.vermillion.srv", "*.savanna.srv", "*.dg.srv", "*.er.srv", "*.scsi.srv",
    "*.npln.srv", "*.pctl.srv", "*.npns.srv", "*.five", "*.d4c", "*.cdn", "*.eshop", "*.op2",
    "*.dragons", "*.nso", "*.sun",
};

// The lines as they are written. dns_mitm takes the last matching line, so names with their own address go after
// the family wildcards. `nat_names`: this dns_mitm answers the NAT-check names correctly (Kefirosphere core 0045), so
// the rules go in as openpak.org gave them.
inline auto EffectiveRules(const Rules& rules, bool nat_names) -> Rules {
    Rules out;
    for (const bool overrides : {false, true}) {
        for (const auto& r : rules) {
            if (r.address.empty() == overrides) {
                continue;
            }
            if (nat_names) {
                out.push_back(r);
            } else if (r.host == "*.nintendo.net") {
                for (const auto* s : kNintendoNetSplit) {
                    out.push_back({std::string{s} + ".nintendo.net", ""});
                }
            } else if (!CatchesNatCheck(r.host)) {
                out.push_back(r);
            }
        }
    }
    return out;
}

// True when a hosts line redirects a name that `rules` cover.
inline auto TargetsOurs(std::string_view line, const Rules& rules) -> bool {
    constexpr std::string_view kSpace = " \t\r\n";
    const auto start = line.find_first_not_of(kSpace);
    if (start == std::string_view::npos || line[start] == '#') {
        return false;
    }
    line.remove_prefix(start);
    const auto gap = line.find_first_of(kSpace);
    if (gap == std::string_view::npos) {
        return false;
    }
    line.remove_prefix(gap);
    line.remove_prefix(std::min(line.find_first_not_of(kSpace), line.size()));
    const auto host = line.substr(0, line.find_first_of(kSpace));
    for (const auto& r : rules) {
        const std::string_view pat = r.host;
        if (pat.starts_with("*") ? host.ends_with(pat.substr(1)) : host == pat) {
            return !host.empty();
        }
    }
    return false;
}

// Calls fn with every line, its newline included.
template <typename F>
inline void ForEachLine(std::string_view text, F&& fn) {
    for (std::size_t pos = 0; pos < text.size();) {
        const auto end = text.find('\n', pos);
        const auto line = text.substr(pos, end == std::string_view::npos ? end : end - pos + 1);
        pos += line.size();
        fn(line);
    }
}

inline auto HasBlock(std::string_view text) -> bool {
    return text.find(kBegin) != std::string_view::npos;
}

inline auto StripBlock(std::string_view text) -> std::string {
    const auto begin = text.find(kBegin);
    if (begin == std::string_view::npos) {
        return std::string{text};
    }
    const auto end = text.find(kEnd, begin);
    auto resume = end == std::string_view::npos ? text.size() : end + kEnd.size();
    while (resume < text.size() && (text[resume] == '\r' || text[resume] == '\n')) {
        resume++;
    }
    return std::string{text.substr(0, begin)} + std::string{text.substr(resume)};
}

// The file without OpenPak: our block gone, the lines we commented out back as they were.
inline auto Revert(std::string_view text) -> std::string {
    std::string out;
    const auto stripped = StripBlock(text);
    ForEachLine(stripped, [&](std::string_view line) {
        out.append(line.starts_with(kDisabled) ? line.substr(kDisabled.size()) : line);
    });
    return out;
}

// The file with OpenPak. Empty when it would be too big for Atmosphere, or there is nothing to redirect.
inline auto Apply(std::string_view current, const Rules& rules, const std::string& server, bool nat_names) -> std::string {
    if (rules.empty() || server.empty()) {
        return {};
    }
    std::string out;
    const auto stripped = StripBlock(current);
    ForEachLine(stripped, [&](std::string_view line) {
        if (TargetsOurs(line, rules)) {
            out.append(kDisabled);
        }
        out.append(line);
    });
    if (!out.empty() && out.back() != '\n') {
        out += '\n';
    }
    out.append(kBegin);
    out += '\n';
    for (const auto& r : EffectiveRules(rules, nat_names)) {
        out += (r.address.empty() ? server : r.address) + " " + r.host + "\n";
    }
    out.append(kEnd);
    out += '\n';
    return out.size() < kHostsFileMax ? out : std::string{};
}

inline auto IsBlank(std::string_view text) -> bool {
    return text.find_first_not_of(" \t\r\n") == std::string_view::npos;
}

} // namespace sphaira::openpak
