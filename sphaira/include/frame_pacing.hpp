#pragma once

// Idle frame pacing: after IDLE_AFTER_NS without input or activity the loop draws every second
// frame (60 -> 30 fps). Drawing never stops, Update() still runs every iteration, so a missed
// activity source costs smoothness, not a frozen screen. Pure logic, no libnx: host test in
// tests/test_frame_pacing.cpp.

#include <atomic>
#include <cstdint>

namespace sphaira::frame_pacing {

constexpr uint64_t IDLE_AFTER_NS = 500ULL * 1000ULL * 1000ULL;

// any thread; consumed by the frame loop. Call from a Draw() that animates per frame
// (scrolling text, progress box, slide, video) so that it keeps 60 fps while it runs.
inline std::atomic<bool> g_requested{false};

inline void MarkActive() {
    g_requested.store(true, std::memory_order_relaxed);
}

inline bool TakeRequest() {
    return g_requested.exchange(false, std::memory_order_relaxed);
}

struct State {
    uint64_t last_active_ns{};
    bool skipped_last{};
};

// called once per loop iteration. true = draw this frame, false = skip it (the caller sleeps one frame).
inline bool ShouldDraw(State& s, uint64_t now_ns, bool active) {
    if (active) {
        s.last_active_ns = now_ns;
    }
    if (now_ns - s.last_active_ns < IDLE_AFTER_NS) {
        s.skipped_last = false;
        return true;
    }
    // idle: draw, skip, draw, skip. A skipped frame is never followed by another skip.
    s.skipped_last = !s.skipped_last;
    return !s.skipped_last;
}

} // namespace sphaira::frame_pacing
