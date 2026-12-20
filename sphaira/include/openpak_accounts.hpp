#pragma once

// Which user profiles are linked to OpenPak: the Hub remembers the profiles it signed in (the console does not
// say which service an account link belongs to), and the account screen marks them. Pure rules.

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::openpak {

enum class AccountMark {
    NotLinked,     // no link at all: Sign in is possible
    OpenPak,      // linked, and the Hub signed it in to OpenPak
    OtherLink,     // linked, but not through the Hub's OpenPak sign-in (donor, Linkalho, Nintendo): unlink first
    OpenPakUnread, // the Hub signed it in, the link status cannot be read now (OpenPak off)
    Unknown,       // link status cannot be read and the Hub has no record
};

// recorded = the profile id is in the list kept by the Hub
inline auto MarkFor(bool linked_known, bool linked, bool recorded) -> AccountMark {
    if (!linked_known) {
        return recorded ? AccountMark::OpenPakUnread : AccountMark::Unknown;
    }
    if (!linked) {
        return AccountMark::NotLinked;
    }
    return recorded ? AccountMark::OpenPak : AccountMark::OtherLink;
}

// Sign in is offered only for a profile with no link; an unreadable status is let through (the console screen decides).
inline auto CanSignIn(AccountMark m) -> bool {
    return m == AccountMark::NotLinked || m == AccountMark::Unknown;
}

// A profile id in one form: 32 upper case hex digits. The Hub shows ids with dashes (account_link::UidHex);
// empty when the text is not a profile id.
inline auto NormId(std::string_view s) -> std::string {
    std::string out;
    for (char c : s) {
        if (c >= 'a' && c <= 'f') {
            c = static_cast<char>(c - 32);
        }
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')) {
            out.push_back(c);
        } else if (c != '-') {
            return {};
        }
    }
    return out.size() == 32 ? out : std::string{};
}

// The record is a comma separated list of profile ids.
inline auto ParseRecord(std::string_view s) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (size_t start = 0; start < s.size();) {
        auto end = s.find(',', start);
        if (end == std::string_view::npos) {
            end = s.size();
        }
        const auto id = NormId(s.substr(start, end - start));
        start = end + 1;
        if (!id.empty() && std::find(out.begin(), out.end(), id) == out.end()) {
            out.push_back(id);
        }
    }
    return out;
}

inline auto FormatRecord(const std::vector<std::string>& ids) -> std::string {
    std::string out;
    for (const auto& id : ids) {
        out += out.empty() ? id : "," + id;
    }
    return out;
}

// A link that waits for the restart: the Hub unlinked the Nintendo Account of a profile first, and offers the OpenPak link
// after the restart. "uid|handle|name"; the name comes last, so it may hold anything.
struct PendingLink {
    std::string uid;
    std::string handle;
    std::string name;
};

inline auto FormatPending(std::string_view uid, std::string_view handle, std::string_view name) -> std::string {
    const auto id = NormId(uid);
    if (id.empty()) {
        return {};
    }
    std::string h{handle};
    std::replace(h.begin(), h.end(), '|', ' ');
    return id + "|" + h + "|" + std::string{name};
}

inline auto ParsePending(std::string_view s) -> PendingLink {
    const auto a = s.find('|');
    const auto b = a == std::string_view::npos ? a : s.find('|', a + 1);
    if (b == std::string_view::npos) {
        return {};
    }
    PendingLink p{NormId(s.substr(0, a)), std::string{s.substr(a + 1, b - a - 1)}, std::string{s.substr(b + 1)}};
    return p.uid.empty() ? PendingLink{} : p;
}

inline auto IsRecorded(const std::vector<std::string>& ids, std::string_view id) -> bool {
    return std::find(ids.begin(), ids.end(), NormId(id)) != ids.end();
}

// A profile that is readable and not linked any more (unlinked in System Settings or in the Hub) leaves the record.
inline auto Forget(std::vector<std::string> ids, std::string_view id) -> std::vector<std::string> {
    ids.erase(std::remove(ids.begin(), ids.end(), NormId(id)), ids.end());
    return ids;
}

inline auto Remember(std::vector<std::string> ids, std::string_view id) -> std::vector<std::string> {
    if (!NormId(id).empty() && !IsRecorded(ids, id)) {
        ids.push_back(NormId(id));
    }
    return ids;
}

// Order of the profile rows on the Users page: linked pairs, profiles that can be linked, linked elsewhere.
inline auto RowRank(AccountMark m) -> int {
    return m == AccountMark::OpenPak || m == AccountMark::OpenPakUnread ? 0 : CanSignIn(m) ? 1 : 2;
}

} // namespace sphaira::openpak
