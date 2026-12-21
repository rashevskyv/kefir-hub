#pragma once

// Pure logic of the firmware guard (no libnx, host-tested by tests/test_kefir_fw_guard.cpp).
// Kefir writes line 2 of kefir-updater/version = newest firmware it supports. A console that
// runs another CFW has no such line: the Hub does not judge it and lets the update go on.

#include "version_compare.hpp"

#include <cctype>
#include <string>

namespace sphaira::ui::menu::kefir::fwguard {

enum class Verdict { Allow, Blocked };

inline auto IsVersion(const std::string& v) -> bool {
    for (const unsigned char c : v) {
        if (std::isdigit(c)) {
            return true;
        }
    }
    return false;
}

// target = the firmware read from the validated package, supported = line 2 of the version file
inline auto Check(const std::string& supported, const std::string& target) -> Verdict {
    if (!IsVersion(supported) || !IsVersion(target)) {
        return Verdict::Allow;
    }
    return version::IsLower(supported, target) ? Verdict::Blocked : Verdict::Allow;
}

// /config/kefir/pending_firmware.txt: the firmware the user wanted before Kefir was updated
inline auto FormatPending(const std::string& target) -> std::string {
    return target + "\n";
}

inline auto ParsePending(const std::string& text) -> std::string {
    std::string line = text.substr(0, text.find_first_of("\r\n"));
    while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) {
        line.pop_back();
    }
    return IsVersion(line) ? line : std::string{};
}

enum class Resume { None, Offer, StillBlocked };

// after the Kefir update and the reboot: may the user go on with the firmware now?
inline auto ResumeAfterKefirUpdate(const std::string& pending, const std::string& supported_now) -> Resume {
    if (pending.empty()) {
        return Resume::None;
    }
    // the version file lost its line 2 (a broken update): never say "supported"
    if (!IsVersion(supported_now)) {
        return Resume::StillBlocked;
    }
    return Check(supported_now, pending) == Verdict::Allow ? Resume::Offer : Resume::StillBlocked;
}

// ---- the watcher: a new official firmware, or a new Kefir that supports it ----

enum class Notice { None, Hold, UpdateKefir };

// current_fw = what the console runs, newest_official = newest firmware in the store, installed_supported = line 2 of
// the installed version file, latest_kefir_supported = line 2 of the newest Kefir ("" when not known)
inline auto Watch(const std::string& current_fw, const std::string& newest_official,
                  const std::string& installed_supported, const std::string& latest_kefir_supported) -> Notice {
    if (!IsVersion(installed_supported) || !IsVersion(newest_official)) {
        return Notice::None; // not Kefir, or nothing to compare
    }
    if (!version::IsLower(installed_supported, newest_official)) {
        return Notice::None; // the installed Kefir supports it
    }
    if (IsVersion(current_fw) && !version::IsLower(current_fw, newest_official)) {
        return Notice::None; // the console already runs it
    }
    if (IsVersion(latest_kefir_supported) && !version::IsLower(latest_kefir_supported, newest_official)) {
        return Notice::UpdateKefir;
    }
    return Notice::Hold;
}

// a notice is shown once per (kind, firmware); this is the line kept in /config/kefir/fw_watch.txt
inline auto SeenKey(Notice notice, const std::string& newest_official) -> std::string {
    return std::string{notice == Notice::UpdateKefir ? "kefir " : "hold "} + newest_official;
}

// the supported firmware of the NEWEST Kefir, from its version file on the server (line 1 = release, line 2 = firmware).
// A server file older than the installed Kefir, or with no firmware line, says nothing.
inline auto LatestKefirSupported(const std::string& installed_release, const std::string& remote_text) -> std::string {
    const auto line = [&](size_t n) {
        size_t pos = 0;
        for (size_t i = 0; i < n; i++) {
            pos = remote_text.find('\n', pos);
            if (pos == std::string::npos) {
                return std::string{};
            }
            pos++;
        }
        auto end = remote_text.find_first_of("\r\n", pos);
        auto s = remote_text.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
            s.pop_back();
        }
        return s;
    };
    const auto release = line(0);
    const auto supported = line(1);
    if (!IsVersion(release) || !IsVersion(supported)) {
        return {};
    }
    if (version::IsLower(release, installed_release)) {
        return {};
    }
    return supported;
}

} // namespace sphaira::ui::menu::kefir::fwguard
