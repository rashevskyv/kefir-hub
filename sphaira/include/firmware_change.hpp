#pragma once

namespace sphaira {

// system software went up since the Hub last ran. `before` 0: nothing remembered yet (first run).
// a downgrade is only remembered, so the next update counts again.
constexpr bool FirmwareRaised(long before, long now) {
    return before > 0 && now > before;
}

} // namespace sphaira
