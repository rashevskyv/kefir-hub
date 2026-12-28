#pragma once

#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>

namespace sphaira::forwarder_auto {

inline constexpr std::uint64_t KEFIR_HUB_FORWARDER_TID = 0x05C838DF22834000ULL;

// The HOME icon the Hub installs carries the Hub's own nacp, so its display version says which Hub made it.
// 0.14.232-0.14.240 made it with the 42-bit address space, and such an icon does not start on 23.0.1: an icon
// from one of those versions is made again (the same title id: the broken one is replaced).
inline auto InstalledIconNeedsReinstall(std::string_view display_version) -> bool {
    constexpr std::string_view prefix = "0.14.";
    if (display_version.substr(0, prefix.size()) != prefix) {
        return false;
    }
    int patch = 0;
    for (const char c : display_version.substr(prefix.size())) {
        if (c < '0' || c > '9') {
            break;
        }
        patch = patch * 10 + (c - '0');
    }
    return patch >= 232 && patch <= 240;
}

inline auto IsKefirHubName(std::string_view raw_name) -> bool {
    std::string name{raw_name};
    for (char& c : name) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return name.find("kefir") != std::string::npos || name.find("sphaira") != std::string::npos;
}

// Homebrew Menu / HBL forwarders. Kefir Hub / Sphaira titles are not this —
// they are handled by IsStaleOwnForwarder.
inline auto IsOldHomebrewTitle(std::string_view raw_name, std::uint64_t tid, std::uint64_t kefirhub_tid) -> bool {
    if (tid == kefirhub_tid && kefirhub_tid != 0) {
        return false;
    }
    if (IsKefirHubName(raw_name)) {
        return false;
    }

    if (tid == 0x03DB1280BD84000ULL || tid == 0x03DB12780BD84000ULL ||
        tid == 0x050000000000100DULL) {
        return true;
    }

    std::string name{raw_name};
    for (char& c : name) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }

    if (name == "hbm" || name == "hbl" || name == "hbmenu" || name == "hblauncher" || name == "nx-hbmenu") {
        return true;
    }

    if (name.find("homebrew menu") != std::string::npos ||
        name.find("homebrew launcher") != std::string::npos ||
        name.find("hblauncher") != std::string::npos ||
        name.find("hbmenu") != std::string::npos ||
        name.find("nx-hbmenu") != std::string::npos) {
        return true;
    }

    return false;
}

// owo 0x05 forwarders, plus the known HBL 0x03 titles. Nintendo games are
// 0x01… — never fetch their NACP during a HOME-icon scan.
inline auto NeedsTitleLookup(std::uint64_t tid) -> bool {
    if ((tid & 0xFF00000000000000ULL) == 0x0500000000000000ULL) {
        return true;
    }
    return tid == 0x03DB1280BD84000ULL || tid == 0x03DB12780BD84000ULL;
}

// A previous Kefir Hub / Sphaira HOME icon whose Title ID is not the current
// path-hash. 0x05… is the owo forwarder prefix — never a Nintendo game.
inline auto IsStaleOwnForwarder(std::string_view raw_name, std::uint64_t tid, std::uint64_t kefirhub_tid) -> bool {
    if (!tid || tid == kefirhub_tid) {
        return false;
    }
    if ((tid & 0xFF00000000000000ULL) != 0x0500000000000000ULL) {
        return false;
    }
    return IsKefirHubName(raw_name);
}

enum class LaunchSource {
    NewForwarder,
    OldForwarder,
    StaleOwn,
    Album,
};

enum class Notice {
    None,
    OldWillBeRemoved,
    UseNewNextTime,
    PreferHomeIcon,
};

struct Plan {
    bool install_new{};
    bool delete_old{};
    Notice notice{Notice::None};
};

// Only the installed Hub icon may be recreated while the Hub runs as an applet.
inline auto RecreateAlbumIcon(bool is_applet, bool installed, bool is_emummc) -> bool {
    return is_applet && installed && is_emummc;
}

inline auto RemovePreviousRecord(bool recreated, bool installed, bool legacy) -> bool {
    return !recreated && (installed || legacy);
}

inline auto ClassifyLaunch(bool is_application, std::uint64_t own_tid, std::uint64_t kefirhub_tid, std::string_view name) -> LaunchSource {
    if (!is_application) {
        return LaunchSource::Album;
    }
    if (own_tid && own_tid == kefirhub_tid) {
        return LaunchSource::NewForwarder;
    }
    if (own_tid && IsStaleOwnForwarder(name, own_tid, kefirhub_tid)) {
        return LaunchSource::StaleOwn;
    }
    if (own_tid && IsOldHomebrewTitle(name, own_tid, kefirhub_tid)) {
        return LaunchSource::OldForwarder;
    }
    return LaunchSource::Album;
}

// Old forwarder is never deleted while we launched from it.
inline auto Decide(LaunchSource src, bool new_installed, bool old_installed) -> Plan {
    Plan p{};
    switch (src) {
    case LaunchSource::NewForwarder:
        if (old_installed) {
            p.delete_old = true;
            p.notice = Notice::OldWillBeRemoved;
        }
        break;
    case LaunchSource::OldForwarder:
        if (!new_installed) {
            p.install_new = true;
        }
        p.notice = Notice::UseNewNextTime;
        break;
    case LaunchSource::StaleOwn:
        break;
    case LaunchSource::Album:
        if (!new_installed) {
            p.install_new = true;
        }
        if (old_installed) {
            p.delete_old = true;
        }
        if (!new_installed || old_installed) {
            p.notice = Notice::PreferHomeIcon;
        }
        break;
    }
    return p;
}

// Unconditional EmuNAND safety gate: Kefir Hub forwarders must never be
// automatically installed while booted in SysNAND or on unknown detection.
inline void ApplyEmuNandSafetyGate(Plan& plan, bool is_emummc) {
    if (!is_emummc) {
        plan.install_new = false;
        if (!plan.delete_old) {
            plan.notice = Notice::None;
        }
    }
}

} // namespace sphaira::forwarder_auto
