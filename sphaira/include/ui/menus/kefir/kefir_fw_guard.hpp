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

} // namespace sphaira::ui::menu::kefir::fwguard
