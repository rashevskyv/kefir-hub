#pragma once

// Which boot of the console this is. The Hub restarts after every app, so "once per boot" needs the
// time the boot began, not the time the Hub started. The comparison is libnx-free.

#include <cstdint>
#ifdef __SWITCH__
#include <ctime>
#include <switch.h>
#endif

namespace sphaira {

inline constexpr std::int64_t BOOT_SAME_S = 120; // two boot times this close are one boot (the clock and the uptime differ a little)

// 0 = unknown: never take that for a restart
inline auto OtherBoot(std::int64_t then, std::int64_t now) -> bool {
    if (!then || !now) {
        return false;
    }
    const auto d = now - then;
    return d > BOOT_SAME_S || d < -BOOT_SAME_S;
}

#ifdef __SWITCH__
// unix time this boot began: now minus the time the console has been up
inline auto BootTime() -> std::int64_t {
    return static_cast<std::int64_t>(std::time(nullptr)) - static_cast<std::int64_t>(armTicksToNs(armGetSystemTick()) / 1'000'000'000ULL);
}
#endif

} // namespace sphaira
