// Host test for sphaira/include/frame_pacing.hpp

#include "frame_pacing.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::frame_pacing;

int main() {
    constexpr uint64_t MS = 1000ULL * 1000ULL;
    constexpr uint64_t T0 = 10'000ULL * MS;

    // within 500 ms of the last activity every frame is drawn
    State s{T0, false};
    for (uint64_t t = 0; t < 500; t += 16) {
        assert(ShouldDraw(s, T0 + t * MS, false));
    }

    // idle: alternate draw / skip, never two skips in a row
    int drawn = 0, skipped = 0;
    bool prev_draw = true;
    for (uint64_t t = 600; t < 600 + 16 * 100; t += 16) {
        const bool d = ShouldDraw(s, T0 + t * MS, false);
        assert(d || prev_draw);
        prev_draw = d;
        (d ? drawn : skipped)++;
    }
    assert(drawn == 50 && skipped == 50);

    // activity returns to every frame at once, also right after a skip
    const uint64_t now = T0 + 5000 * MS;
    s.skipped_last = true;
    assert(ShouldDraw(s, now, true));
    assert(ShouldDraw(s, now + 16 * MS, false));
    assert(ShouldDraw(s, now + 480 * MS, false));
    // 500 ms after the last activity it idles again
    ShouldDraw(s, now + 600 * MS, false);
    assert(!ShouldDraw(s, now + 616 * MS, false) || !ShouldDraw(s, now + 632 * MS, false));

    // MarkActive is consumed once
    assert(!TakeRequest());
    MarkActive();
    assert(TakeRequest());
    assert(!TakeRequest());

    // frame counted animations keep the speed they have at 60 frames a second
    const auto steps = [](double frame_ms, int frames) {
        double waited = 0.0;
        int n = 0;
        for (int i = 0; i < frames; i++) n += Step60(waited, frame_ms);
        return n;
    };
    assert(steps(1000.0 / 60.0, 600) == 600);      // every frame at 60
    assert(steps(1000.0 / 120.0, 600) == 300);     // every second frame at 120
    assert(steps(1000.0 / 30.0, 600) == 600);      // a slow frame is one step, as before
    assert(steps(1000.0 / 90.0, 900) == 600);      // and a rate between them (VRR)

    std::puts("frame_pacing: ok");
    return 0;
}
