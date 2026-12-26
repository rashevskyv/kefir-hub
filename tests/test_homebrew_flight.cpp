// The math of the flight of the homebrew sort (homebrew_flight_math.hpp).
#undef NDEBUG
#include "homebrew_flight_math.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::hb_flight;

namespace {

auto Near(float a, float b) -> bool {
    return std::fabs(a - b) < 0.01f;
}

void TestTimes() {
    // one after the other; many icons get closer: 9 steps, but 0.55 to 1.3 s for all starts
    assert(Near(Delay(QUICK, 0, 1), 0.15f) && Near(Delay(QUICK, 2, 5), 0.21f) && Near(Delay(SHOW, 2, 5), 0.39f));
    assert(Near(Delay(QUICK, 999, 1000), 0.15f + 0.55f) && Near(Delay(SHOW, 999, 1000), 0.15f + 1.08f));

    assert(Near(TotalSeconds(QUICK, 1), 0.77f) && Near(TotalSeconds(SHOW, 1), 1.35f));
    assert(Near(TotalSeconds(QUICK, 0), 0.06f + 0.394f)); // no icon in view: the cards still move
    assert(Near(TotalSeconds(SHOW, 0), 0.06f + 0.52f));

    // the panel lasts until the last icon landed
    assert(PanelSeconds(1, 0.f) == 1.5f && PanelSeconds(1000, 0.f) == 3.f);
    for (size_t n = 1; n < 2000; n++) {
        assert(PanelSeconds(n, TotalSeconds(SHOW, n)) >= Delay(SHOW, n - 1, n) + SHOW.fly + BUMP);
    }
}

void TestSlide() {
    for (const auto& look : {QUICK, SHOW}) {
        assert(Slide(look, 0.f) == 0.f && Slide(look, SLIDE_LEAD) == 0.f);
        assert(Near(Slide(look, SLIDE_LEAD + SlideSeconds(look) / 2.f), 0.5f));
        assert(Slide(look, SLIDE_LEAD + SlideSeconds(look) + 0.001f) == 1.f && Slide(look, 9.f) == 1.f);
        // the folder card is at its place before the first icon lands on it
        assert(SLIDE_LEAD + SlideSeconds(look) < LEAD + look.fly);
    }
}

void TestPath() {
    const Rect app{100, 400, 100, 100}, folder{500, 100, 100, 100};
    for (const auto& look : {QUICK, SHOW}) {
        // into a folder: from the full icon to a small one in the middle of the folder
        auto p = At(look, app, folder, 0.f, false);
        assert(Near(p.icon.x, app.x) && Near(p.icon.y, app.y) && Near(p.icon.w, app.w) && Near(p.tilt, 0.f));
        p = At(look, app, folder, 1.f, false);
        assert(Near(p.icon.w, 30.f) && Near(p.icon.x + p.icon.w / 2, 550.f) && Near(p.icon.y + p.icon.h / 2, 150.f) && Near(p.tilt, 0.f));
        // the arc: above the straight line in the middle, tilted to the side it flies to
        p = At(look, app, folder, 0.5f, false);
        assert(Near(p.icon.x + p.icon.w / 2, 350.f) && Near(p.icon.y + p.icon.h / 2, 300.f - look.arc));
        assert(Near(p.icon.w, 65.f * (1.f + look.zoom * 0.8f)) && Near(p.tilt, look.tilt));
        assert(Near(At(look, folder, app, 0.5f, true).tilt, -look.tilt));
        // out of a folder: small to full
        p = At(look, folder, app, 0.f, true);
        assert(Near(p.icon.w, 30.f) && Near(p.icon.x + p.icon.w / 2, 550.f));
        p = At(look, folder, app, 1.f, true);
        assert(Near(p.icon.x, app.x) && Near(p.icon.y, app.y) && Near(p.icon.h, app.h));
        // a short way has a low arc
        p = At(look, app, {100, 430, 100, 100}, 0.5f, false);
        assert(Near(p.icon.y + p.icon.h / 2, 465.f - look.arc * 0.1f));
    }
    assert(Ease(-1.f) == 0.f && Ease(2.f) == 1.f && Ease(0.5f) == 0.5f && Ease(0.1f) < 0.1f);
}

void TestView() {
    const Rect view{0, 100, 1000, 500};
    assert(InView({10, 60, 40, 40}, view) && !InView({10, 59, 40, 40}, view));
    assert(InView({10, 600, 40, 40}, view) && !InView({10, 601, 40, 40}, view));
    assert(!InView({-50, 200, 40, 40}, view) && !InView({1001, 200, 40, 40}, view));
    // to the edge, in the same column
    assert(Edge({30, -900, 40, 40}, view).y == 60.f && Edge({30, 9000, 40, 40}, view).y == 600.f);
    assert(Edge({30, -900, 40, 40}, view).x == 30.f && Edge({9000, 200, 40, 40}, view).x == 1000.f);
}

void TestScale() {
    assert(Bump(SHOW, -0.1f) == 1.f && Bump(SHOW, 0.f) == 1.f && Bump(SHOW, BUMP) == 1.f);
    assert(Near(Bump(SHOW, BUMP / 2), 1.16f) && Near(Bump(QUICK, BUMP / 2), 1.15f));
    assert(Near(CardScale(1.15f, 370.f), 1.15f) && Near(CardScale(1.15f, 174.f), 1.15f) && Near(CardScale(1.15f, 1110.f), 1.05f));
}

} // namespace

int main() {
    TestTimes();
    TestSlide();
    TestPath();
    TestView();
    TestScale();
    std::puts("ok: homebrew flight");
}
