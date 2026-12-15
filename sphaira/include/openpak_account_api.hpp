#pragma once

// OpenPak account sign-in (openpak.org/api/v1: POST /token, GET /me) and the list "profile -> account".
// Pure rules; openpak_account.cpp does the requests and the saving. Host test tests/test_openpak_account_api.cpp.
// ponytail: JsonString reads the first string value of a key; the answers we need are flat, and a nested field with
// the same name would have to come after the top-level one (checked against openapi.yaml, 2026-12).

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::openpak {

inline auto JsonEscape(std::string_view s) -> std::string {
    std::string out;
    for (const unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

inline auto TokenBody(std::string_view email, std::string_view password) -> std::string {
    return "{\"email\":\"" + JsonEscape(email) + "\",\"password\":\"" + JsonEscape(password) + "\"}";
}

// The string value of "key": "...", or "" (missing, not a string, null). Handles \" \\ \/ \n \t \uXXXX (BMP).
inline auto JsonString(std::string_view json, std::string_view key) -> std::string {
    const auto needle = "\"" + std::string{key} + "\"";
    for (size_t pos = json.find(needle); pos != std::string_view::npos; pos = json.find(needle, pos + 1)) {
        auto i = pos + needle.size();
        while (i < json.size() && (json[i] == ' ' || json[i] == '\n' || json[i] == '\t' || json[i] == '\r')) {
            i++;
        }
        if (i >= json.size() || json[i] != ':') {
            continue; // the word was a value, not a key
        }
        i++;
        while (i < json.size() && (json[i] == ' ' || json[i] == '\n' || json[i] == '\t' || json[i] == '\r')) {
            i++;
        }
        if (i >= json.size() || json[i] != '"') {
            return {};
        }
        std::string out;
        for (i++; i < json.size() && json[i] != '"'; i++) {
            if (json[i] != '\\' || i + 1 >= json.size()) {
                out += json[i];
                continue;
            }
            const char e = json[++i];
            if (e == 'n') { out += '\n'; }
            else if (e == 't') { out += '\t'; }
            else if (e == 'u' && i + 4 < json.size()) {
                unsigned cp = 0;
                for (int k = 1; k <= 4; k++) {
                    const char h = json[i + k];
                    cp = cp * 16 + (h >= '0' && h <= '9' ? h - '0' : h >= 'a' && h <= 'f' ? h - 'a' + 10 : h >= 'A' && h <= 'F' ? h - 'A' + 10 : 0);
                }
                i += 4;
                if (cp < 0x80) { out += static_cast<char>(cp); }
                else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
                else { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
            } else {
                out += e; // \" \\ \/
            }
        }
        return out;
    }
    return {};
}

// What the phone page posts: "e-mail\npassword". The e-mail is trimmed, the password is taken as typed.
inline auto SplitCredentials(std::string_view in, std::string& email, std::string& password) -> bool {
    const auto nl = in.find('\n');
    if (nl == std::string_view::npos) {
        return false;
    }
    const auto head = in.substr(0, nl);
    const auto first = head.find_first_not_of(" \t\r");
    const auto last = head.find_last_not_of(" \t\r");
    email = first == std::string_view::npos ? std::string{} : std::string{head.substr(first, last - first + 1)};
    password = std::string{in.substr(nl + 1)};
    return !email.empty() && !password.empty();
}

enum class SignInKind { Token, TwoFactor, Rejected, Suspended, Failed };

struct SignInAnswer {
    SignInKind kind{SignInKind::Failed};
    std::string token;
};

// POST /token: 201 token, 202 a second factor is owed, 401 wrong e-mail or password, 403 suspended.
inline auto ParseSignIn(long code, std::string_view body) -> SignInAnswer {
    if (code == 201) {
        auto token = JsonString(body, "token");
        return token.empty() ? SignInAnswer{} : SignInAnswer{SignInKind::Token, std::move(token)};
    }
    return {code == 202 ? SignInKind::TwoFactor : code == 401 ? SignInKind::Rejected : code == 403 ? SignInKind::Suspended : SignInKind::Failed, {}};
}

struct AccountInfo {
    std::string handle;
    std::string email;
    std::string friend_code;
    std::string name; // display_name
};

// GET /me. An answer without a handle is not an account.
inline auto ParseMe(std::string_view body) -> AccountInfo {
    AccountInfo a{JsonString(body, "handle"), JsonString(body, "email"), JsonString(body, "friend_code"), JsonString(body, "display_name")};
    return a;
}

// The number after "key": (0 when missing). Used for storage usage.
inline auto JsonNumber(std::string_view json, std::string_view key) -> long long {
    const auto needle = "\"" + std::string{key} + "\"";
    for (size_t pos = json.find(needle); pos != std::string_view::npos; pos = json.find(needle, pos + 1)) {
        auto i = json.find_first_not_of(" \n\t\r", pos + needle.size());
        if (i == std::string_view::npos || json[i] != ':') {
            continue;
        }
        i = json.find_first_not_of(" \n\t\r", i + 1);
        long long v = 0;
        bool any = false;
        for (; i != std::string_view::npos && i < json.size() && json[i] >= '0' && json[i] <= '9'; i++) {
            v = v * 10 + (json[i] - '0');
            any = true;
        }
        return any ? v : 0;
    }
    return 0;
}

// true when "key": true
inline auto JsonTrue(std::string_view json, std::string_view key) -> bool {
    const auto needle = "\"" + std::string{key} + "\"";
    const auto pos = json.find(needle);
    if (pos == std::string_view::npos) {
        return false;
    }
    const auto i = json.find_first_not_of(" \n\t\r:", pos + needle.size());
    return i != std::string_view::npos && json.substr(i, 4) == "true";
}

// The objects of an array value: "key": [ {...}, {...} ]. Braces inside strings do not count.
inline auto JsonObjects(std::string_view json, std::string_view key) -> std::vector<std::string> {
    std::vector<std::string> out;
    const auto needle = "\"" + std::string{key} + "\"";
    for (size_t pos = json.find(needle); pos != std::string_view::npos; pos = json.find(needle, pos + 1)) {
        auto i = json.find_first_not_of(" \n\t\r", pos + needle.size());
        if (i == std::string_view::npos || json[i] != ':') {
            continue;
        }
        i = json.find_first_not_of(" \n\t\r", i + 1);
        if (i == std::string_view::npos || json[i] != '[') {
            return out;
        }
        int depth = 0;
        size_t start = 0;
        bool in_str = false;
        for (i++; i < json.size(); i++) {
            const char c = json[i];
            if (in_str) {
                in_str = !(c == '"');
                if (c == '\\') {
                    i++;
                }
            } else if (c == '"') {
                in_str = true;
            } else if (c == '{') {
                if (!depth++) {
                    start = i;
                }
            } else if (c == '}') {
                if (--depth == 0) {
                    out.emplace_back(json.substr(start, i - start + 1));
                }
            } else if (c == ']' && !depth) {
                break;
            }
        }
        return out;
    }
    return out;
}

struct Labelled {
    std::string label;
    std::string value;
};

// GET /me: friend_codes[] {label, code}, linked_platforms[] {namespace}.
inline auto ParseFriendCodes(std::string_view me) -> std::vector<Labelled> {
    std::vector<Labelled> out;
    for (const auto& o : JsonObjects(me, "friend_codes")) {
        if (auto code = JsonString(o, "code"); !code.empty()) {
            out.push_back({JsonString(o, "label"), std::move(code)});
        }
    }
    return out;
}

inline auto ParsePlatforms(std::string_view me) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (const auto& o : JsonObjects(me, "linked_platforms")) {
        if (auto ns = JsonString(o, "namespace"); !ns.empty()) {
            out.push_back(std::move(ns));
        }
    }
    return out;
}

struct Friend {
    std::string name;
    bool online{};
    std::string title; // what the friend plays, if known
};

// GET /me/friends: friends[] {display_name, online, title_name}.
inline auto ParseFriends(std::string_view body) -> std::vector<Friend> {
    std::vector<Friend> out;
    for (const auto& o : JsonObjects(body, "friends")) {
        if (auto name = JsonString(o, "display_name"); !name.empty()) {
            out.push_back({std::move(name), JsonTrue(o, "online"), JsonString(o, "title_name")});
        }
    }
    return out;
}

struct Storage {
    bool connected{};
    std::string kind;
    long long used{};
    long long allowance{};
};

// GET /me/saves/storage: connected, kind, usage {allowance_used, allowance}.
inline auto ParseStorage(std::string_view body) -> Storage {
    return {JsonTrue(body, "connected"), JsonString(body, "kind"), JsonNumber(body, "allowance_used"), JsonNumber(body, "allowance")};
}

// Which profile of this console was linked while which account was signed in: "uid|name|handle;uid|name|handle".
struct ProfileLink {
    std::string uid_hex;
    std::string name;
    std::string handle;
};

inline auto ParseProfileLinks(std::string_view s) -> std::vector<ProfileLink> {
    std::vector<ProfileLink> out;
    for (size_t start = 0; start < s.size();) {
        auto end = s.find(';', start);
        if (end == std::string_view::npos) {
            end = s.size();
        }
        const auto item = s.substr(start, end - start);
        start = end + 1;
        const auto a = item.find('|');
        const auto b = a == std::string_view::npos ? a : item.find('|', a + 1);
        if (b != std::string_view::npos && a > 0 && b + 1 < item.size()) {
            out.push_back({std::string{item.substr(0, a)}, std::string{item.substr(a + 1, b - a - 1)}, std::string{item.substr(b + 1)}});
        }
    }
    return out;
}

inline auto FormatProfileLinks(const std::vector<ProfileLink>& v) -> std::string {
    std::string out;
    for (const auto& p : v) {
        out += (out.empty() ? "" : ";") + p.uid_hex + "|" + p.name + "|" + p.handle;
    }
    return out;
}

// One entry per profile: a new link replaces the old one. Separators in the name become spaces.
inline auto RememberProfileLink(std::vector<ProfileLink> v, ProfileLink link) -> std::vector<ProfileLink> {
    for (auto& c : link.name) {
        if (c == ';' || c == '|') {
            c = ' ';
        }
    }
    std::erase_if(v, [&](const ProfileLink& p) { return p.uid_hex == link.uid_hex; });
    v.push_back(std::move(link));
    return v;
}

} // namespace sphaira::openpak
