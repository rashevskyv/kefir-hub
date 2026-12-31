#pragma once

// Idle frame pacing: after IDLE_AFTER_NS without input or activity the loop draws every second
// frame (60 -> 30 fps). Drawing never stops, Update() still runs every iteration, so a missed
// activity source costs smoothness, not a frozen screen. Pure logic, no libnx: host test in
// tests/test_frame_pacing.cpp.

#include <algorithm>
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

// Animations that count frames were made for 60 frames a second. At 120 a counter moves on every
// second frame only. A slow frame is still one step, as before. waited_ms: the caller's sum between calls.
inline bool Step60(double& waited_ms, double frame_ms) {
    constexpr double STEP_MS = 1000.0 / 60.0;
    waited_ms += frame_ms;
    if (waited_ms < STEP_MS * 0.75) {
        return false;
    }
    waited_ms = std::clamp(waited_ms - STEP_MS, -4.0, 4.0);
    return true;
}

// length of the frame being handled, in 1/60 s (0.5 at 120 frames a second).
// Written by the frame loop, main thread only.
inline float g_ticks{1.f};

} // namespace sphaira::frame_pacing
