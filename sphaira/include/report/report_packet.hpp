#pragma once

// Error report packet (protocol KHR1, see tools/report-relay/README.md).
// Pure logic: no libnx, no project includes. The libnx side is report.hpp.

#include "report/report_scrub.hpp"

#include <cstddef>
#include <optional>
#include <source_location>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::report {

inline constexpr std::string_view ENDPOINT = "https://report.customfw.xyz/v1/report";
inline constexpr size_t MAX_BODY = 128 * 1024;


struct Meta {
    std::string kind{"error"}; // error | manual
    std::string hub;           // 0.14.733
    std::string hub_hash;
    std::string code;          // 0x2002FFFF (upper case hex)
    std::string code_name;
    std::string module;
    std::string site;          // error_box.cpp:123
    std::string message;
    std::string fw, ams, kefir, model;
    std::string mode;          // app | applet
    std::string emummc;        // 0 | 1
    std::string lang;
    std::string note;          // manual reports only
};

struct Reply {
    std::string id;       // KH-7F3Q2
    std::string status;   // new | known | fixed
    std::string fixed_in; // only with fixed
};

namespace detail {

// cuts to `cap` bytes without splitting a UTF-8 character
inline void CutUtf8(std::string& s, size_t cap) {
    if (s.size() <= cap) {
        return;
    }
    while (cap > 0 && (static_cast<unsigned char>(s[cap]) & 0xC0) == 0x80) {
        cap--;
    }
    s.resize(cap);
}

// a header value is one line: NUL and CR/LF become a space (NUL would cut the body at the curl layer)
inline std::string OneLine(std::string s, size_t cap) {
    for (auto& c : s) {
        if (c == '\0' || c == '\r' || c == '\n') {
            c = ' ';
        }
    }
    if (cap) {
        CutUtf8(s, cap);
    }
    return s;
}

inline bool IsVersion(std::string_view v) {
    int dots = 0;
    bool digit = false;
    if (v.empty() || v.size() > 32) {
        return false;
    }
    for (const char c : v) {
        if (IsDigit(c)) {
            digit = true;
        } else if (c == '.' && digit && dots < 2) {
            dots++;
            digit = false;
        } else {
            return false;
        }
    }
    return dots == 2 && digit;
}

inline bool IsReportId(std::string_view v) {
    constexpr std::string_view ALPHABET = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    if (v.size() != 8 || v.substr(0, 3) != "KH-") {
        return false;
    }
    for (const char c : v.substr(3)) {
        if (ALPHABET.find(c) == std::string_view::npos) {
            return false;
        }
    }
    return true;
}

inline std::string Section(std::string_view name, const std::string& text) {
    if (text.empty()) {
        return {};
    }
    std::string s = "==== ";
    s += name;
    s += " ====\n";
    s += text;
    if (text.back() != '\n') {
        s += '\n';
    }
    return s;
}

} // namespace detail
// the last `max` bytes of `text`, starting at a line start (a log tail has a cut first line)
inline std::string TailLines(const std::string& text, size_t max) {
    if (text.size() <= max) {
        return text;
    }
    auto s = text.substr(text.size() - max);
    if (text[text.size() - max - 1] != '\n') {
        if (const auto nl = s.find('\n'); nl != std::string::npos) {
            s.erase(0, nl + 1);
        } else {
            s.clear();
        }
    }
    return s;
}

// A session that closed well leaves about 12 "[SHUTDOWN]" lines in errors.txt, and they pushed the useful lines
// out of the reports. Only its last line stays, and every step of a second or more. A session that did not reach
// the end (a "[START]" comes first, or the text stops) keeps all its lines.
inline std::string DropCleanShutdowns(const std::string& text) {
    std::vector<std::string_view> lines;
    std::vector<size_t> steps; // the shutdown lines of the current session, as indexes in `lines`
    for (size_t pos = 0; pos < text.size();) {
        const auto nl = text.find('\n', pos);
        const auto end = nl == std::string::npos ? text.size() : nl + 1;
        const auto line = std::string_view{text}.substr(pos, end - pos);
        pos = end;
        lines.push_back(line);
        if (line.find("[START]") != line.npos) {
            steps.clear();
        } else if (line.find("[SHUTDOWN] end userAppExit") != line.npos) {
            for (const auto i : steps) {
                lines[i] = {};
            }
            steps.clear();
        } else if (line.find("[SHUTDOWN] begin ") != line.npos || line.find("[SHUTDOWN] end ") != line.npos) {
            const auto ms = line.rfind(" ms)");
            const auto open = ms == line.npos ? line.npos : line.rfind('(', ms);
            if (open == line.npos || ms - open - 1 < 4) { // under 4 digits: less than 1000 ms
                steps.push_back(lines.size() - 1);
            }
        }
    }
    std::string out;
    for (const auto line : lines) {
        out += line;
    }
    return out;
}

// "file.cpp:123" for a call site; "" when the location is empty (a default-constructed source_location).
inline std::string SiteOf(const std::source_location& loc) {
    const std::string_view file = loc.file_name() ? loc.file_name() : "";
    const auto base = file.substr(file.find_last_of("/\\") == std::string_view::npos ? 0 : file.find_last_of("/\\") + 1);
    if (base.empty() || loc.line() == 0) {
        return {};
    }
    return std::string{base} + ":" + std::to_string(loc.line());
}

// what "the same error" means for the once-per-session rule: code and site file, not the line.
inline std::string Fingerprint(const std::string& code, const std::string& site) {
    return code + "|" + site.substr(0, site.rfind(':'));
}

// The request body. Values and logs are scrubbed here, so no caller can forget it.
inline std::string BuildPacket(const Meta& m, const std::string& errors_tail, const std::string& log) {
    using detail::OneLine;
    std::string head = "KHR1\n";
    const auto add = [&head](const char* key, const std::string& value, size_t cap, bool scrub = false) {
        if (value.empty()) {
            return;
        }
        const auto v = OneLine(scrub ? Scrub(value) : value, cap);
        head += key;
        head += ": ";
        head += v;
        head += '\n';
    };
    std::string code_name;
    for (const char c : m.code_name) {
        if (detail::IsAlnum(c) || c == '_') {
            code_name += c;
        }
    }
    add("kind", m.kind, 0);
    add("hub", m.hub, 32);
    add("hub_hash", m.hub_hash, 64);
    add("code", m.code, 10);
    add("code_name", code_name, 64);
    add("module", m.module, 64);
    add("site", m.site, 96);
    add("message", m.message, 600, true);
    add("fw", m.fw, 32);
    add("ams", m.ams, 32);
    add("kefir", m.kefir, 32);
    add("model", m.model, 48);
    add("mode", m.mode, 0);
    add("emummc", m.emummc, 0);
    add("lang", m.lang, 16);
    add("note", m.note, 600, true);
    head += '\n';

    const auto clean = [](std::string s) {
        s = Scrub(s);
        std::erase(s, '\0');
        return s;
    };
    auto errors = clean(errors_tail);
    auto logs = clean(log);

    // the oldest part of the log goes first when the body is too large
    const auto cut_front = [](std::string& s, size_t over) {
        if (over >= s.size()) {
            s.clear();
            return;
        }
        s.erase(0, over);
        if (const auto nl = s.find('\n'); nl != std::string::npos) {
            s.erase(0, nl + 1);
        } else {
            s.clear();
        }
    };
    const auto size_of = [&] { return head.size() + detail::Section("errors.txt", errors).size() + detail::Section("log.txt", logs).size(); };
    if (const auto total = size_of(); total > MAX_BODY) {
        cut_front(logs, total - MAX_BODY);
    }
    if (const auto total = size_of(); total > MAX_BODY) {
        cut_front(errors, total - MAX_BODY);
    }
    return head + detail::Section("errors.txt", errors) + detail::Section("log.txt", logs);
}

// The relay answer. The text comes from the network: anything unexpected gives nullopt.
inline std::optional<Reply> ParseReply(std::string_view text) {
    if (text.empty() || text.size() > 1024) {
        return std::nullopt;
    }
    Reply r;
    bool has_id = false, has_status = false, has_fixed = false;
    size_t pos = 0;
    while (pos < text.size()) {
        const auto nl = text.find('\n', pos);
        auto line = text.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos);
        pos = nl == std::string_view::npos ? text.size() : nl + 1;
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (line.empty()) {
            continue;
        }
        const auto colon = line.find(": ");
        if (colon == std::string_view::npos) {
            return std::nullopt;
        }
        const auto key = line.substr(0, colon);
        const auto value = line.substr(colon + 2);
        if (key == "id" && !has_id && detail::IsReportId(value)) {
            r.id = value;
            has_id = true;
        } else if (key == "status" && !has_status && (value == "new" || value == "known" || value == "fixed")) {
            r.status = value;
            has_status = true;
        } else if (key == "fixed_in" && !has_fixed && detail::IsVersion(value)) {
            r.fixed_in = value;
            has_fixed = true;
        } else if (key == "id" || key == "status" || key == "fixed_in") {
            return std::nullopt; // a known key that repeats or has a bad value
        } // any other key: a later relay may add one
    }
    if (!has_id || !has_status || (r.status == "fixed") != has_fixed) {
        return std::nullopt;
    }
    return r;
}

} // namespace sphaira::report
