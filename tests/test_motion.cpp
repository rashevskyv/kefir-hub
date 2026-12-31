// The springs and easing of the Hub's animations: the same result at 30 and 60 fps, and they come to rest.
#include "ui/motion.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::ui::motion;

int main() {
    // time, not frames: 0.2 s at 60 fps and at 30 fps lands on the same place
    float a = 0.f, b = 0.f;
    for (int i = 0; i < 12; i++) a = Approach(a, 100.f, 1.f / 60.f, 14.f);
    for (int i = 0; i < 6; i++) b = Approach(b, 100.f, 1.f / 30.f, 14.f);
    assert(std::fabs(a - b) < 0.01f);
    for (int i = 0; i < 200; i++) a = Approach(a, 100.f, 1.f / 60.f, 14.f);
    assert(a == 100.f);
    assert(Approach(5.f, 9.f, 0.f, 14.f) == 5.f);

    // a list item is solid inside its view and gone outside of it
    assert(EdgeFade(100.f, 60.f, 90.f, 600.f) == 1.f);
    assert(EdgeFade(570.f, 60.f, 90.f, 600.f) == 0.25f);
    assert(EdgeFade(20.f, 60.f, 90.f, 600.f) == 0.f && EdgeFade(700.f, 60.f, 90.f, 600.f) == 0.f);

    // the scrollbar goes away when the list rests and comes back when it moves
    ScrollFade bar;
    for (int i = 0; i < 30; i++) bar.Step(0.f, 1.f / 60.f);
    assert(bar.alpha == 1.f && !bar.Fading());
    for (int i = 0; i < 180; i++) bar.Step(0.f, 1.f / 60.f);
    assert(bar.alpha == 0.f && !bar.Fading());
    bar.Step(72.f, 1.f / 60.f);
    assert(bar.alpha > 0.f && bar.Fading());

    Focus focus;
    assert(focus.Settled());
    focus.Moved();
    focus.Pressed();
    assert(!focus.Settled());
    float low = 1.f;
    for (int i = 0; i < 120; i++) {
        focus.Step(1.f / 60.f);
        low = std::min(low, focus.press.x);
    }
    assert(low < 0.97f && low > 0.85f);
    assert(focus.Settled());

    // The focus frame starts in place, travels between items, and settles.
    Cursor cursor;
    cursor.Step(20.f, 100.f, 240.f, 64.f, 1.f / 60.f);
    assert(cursor.Settled(20.f, 100.f, 240.f, 64.f));
    cursor.Step(20.f, 180.f, 240.f, 64.f, 1.f / 60.f);
    assert(cursor.y.x > 100.f && cursor.y.x < 180.f);
    assert(!cursor.Settled(20.f, 180.f, 240.f, 64.f));
    for (int i = 0; i < 180; i++) cursor.Step(20.f, 180.f, 240.f, 64.f, 1.f / 60.f);
    assert(cursor.Settled(20.f, 180.f, 240.f, 64.f));
    // Re-target during motion, as when the controller is held down.
    cursor.Step(120.f, 180.f, 120.f, 120.f, 1.f / 60.f);
    cursor.Step(220.f, 180.f, 120.f, 120.f, 1.f / 60.f);
    for (int i = 0; i < 180; i++) cursor.Step(220.f, 180.f, 120.f, 120.f, 1.f / 60.f);
    assert(cursor.Settled(220.f, 180.f, 120.f, 120.f));
    cursor.Reset();
    cursor.Step(0.f, 0.f, 50.f, 50.f, 0.f);
    assert(cursor.Settled(0.f, 0.f, 50.f, 50.f));

    // At 60 Hz a ring that jumps far between two frames is seen twice: no frame may take a fifth of the way.
    float from = 0.f, longest = 0.f;
    for (int i = 0; i < 60; i++) {
        cursor.Step(270.f, 0.f, 50.f, 50.f, 1.f / 60.f);
        longest = std::max(longest, cursor.x.x - from);
        from = cursor.x.x;
    }
    assert(longest < 270.f / 5.f && std::fabs(cursor.x.x - 270.f) < 1.f); // and it is there within a second

    // a longest allowed stall must not blow a spring up
    focus.Moved();
    for (int i = 0; i < 40; i++) focus.Step(MAX_DT);
    assert(focus.Settled());

    assert(DeltaSeconds(0, 5) == 0.f);
    assert(DeltaSeconds(10, 5) == 0.f);
    assert(DeltaSeconds(1, 5'000'000'001ULL) == MAX_DT);

    assert(PressScale(0.94f, 174.f, 174.f) == 0.94f);
    assert(PressScale(0.94f, 1130.f, 70.f) > 0.98f);

    // the wheel runs clockwise from the top left corner, without a jump on the way
    assert(WheelPos(-1.f, -1.f) == 0.f && WheelPos(0.f, -1.f) == 0.125f && WheelPos(1.f, 0.f) == 0.375f);
    assert(WheelPos(0.f, 1.f) == 0.625f && WheelPos(-1.f, 0.f) == 0.875f && WheelPos(0.f, 0.f) == 0.f);
    for (int i = 0; i < 360; i++) {
        const auto at = [](int deg) { return WheelPos(std::cos(deg * 0.0174532925f), std::sin(deg * 0.0174532925f)); };
        const float step = at(i + 1) - at(i);
        assert((step > 0.f && step < 0.01f) || step < -0.99f);
    }

    assert(HueShift(0x6b9bff, 0.f) == 0x6b9bff);
    assert(HueShift(0xff0000, 120.f) == 0x00ff00);
    assert(HueShift(0xff0000, -120.f) == 0x0000ff);
    assert(HueShift(0x808080, 77.f) == 0x808080);
    assert(HueShift(0x400000, 0.f, 2.f) == 0x800000);

    unsigned accent = 0;
    assert(ParseAccent("accent=6b9BFf\n", accent) && accent == 0x6b9bff);
    assert(!ParseAccent("accent=6b9", accent));
    assert(!ParseAccent("accent=zzzzzz", accent));
    assert(!ParseAccent("ground=112233", accent));

    std::printf("motion: ok\n");
    return 0;
}
