#pragma once

// Pure logic of the firmware guard (no libnx, host-tested by tests/test_kefir_fw_guard.cpp).
// Kefir writes line 2 of kefir-updater/version = newest firmware it supports. A console that
// runs another CFW has no such line: the Hub does not judge it and lets the update go on.

#include "version_compare.hpp"

#include <cctype>
#include <string>
#include <utility>
#include <vector>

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

// nx-links.json "supported_firmware": {"933": "23.5.0", "943": "23.6.0"} = from this Kefir release on, up to that
// firmware. The owner edits it on the server, so it also covers Kefir releases with no line 2 in their version file.
using SupportList = std::vector<std::pair<std::string, std::string>>;

// the entry with the highest release that is not above `release`; "" when the list says nothing about it
inline auto SupportedByList(const SupportList& list, const std::string& release) -> std::string {
    if (!IsVersion(release)) {
        return {};
    }
    std::string from, supported;
    for (const auto& [first, firmware] : list) {
        if (!IsVersion(first) || !IsVersion(firmware) || version::IsLower(release, first)) {
            continue;
        }
        if (from.empty() || !version::IsLower(first, from)) {
            from = first;
            supported = firmware;
        }
    }
    return supported;
}

// What the INSTALLED Kefir supports. An entry for exactly this release wins, so the owner can also lower a value.
// An inherited entry never lowers line 2 of the pack's own file: a stale list must not block a newer Kefir.
inline auto InstalledSupported(const SupportList& list, const std::string& release, const std::string& line2) -> std::string {
    std::string exact;
    for (const auto& [first, firmware] : list) {
        if (first == release && IsVersion(firmware)) {
            exact = firmware;
        }
    }
    if (!exact.empty()) {
        return exact;
    }
    const auto listed = SupportedByList(list, release);
    if (listed.empty() || (IsVersion(line2) && version::IsLower(listed, line2))) {
        return line2;
    }
    return listed;
}

} // namespace sphaira::ui::menu::kefir::fwguard
