// The flight of the glass that a sub-page lies on, and of the page under it.
#include "ui/page_pose.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::ui::pages;

static bool Near(float a, float b) {
    return std::abs(a - b) < 0.01f;
}

int main() {
    assert(Ease(0.f) == 0.f && Ease(1.f) == 1.f);

    for (float x = 0.f; x <= 1280.f; x += 80.f) {
        for (float y = 0.f; y <= 720.f; y += 80.f) {
            // at rest nothing of the upper page is moved: a touch lands on what is drawn, and the picture turns into
            // the live page without a jump
            const auto glass = Project(Glass(1.f), x, y);
            assert(Near(glass.x, x) && Near(glass.y, y));
            // the lower page starts from its own place and ends next to the glass, as large as it was
            const auto start = Project(Under(0.f), x, y), end = Project(Under(1.f), x, y);
            assert(Near(start.x, x) && Near(start.y, y));
            assert(Near(end.x, x - SHIFT) && Near(end.y, y));
        }
    }

    // the glass starts off the screen, on the right, and its side goes to the left
    float side = Project(Glass(0.f), SIDE, 0.f).x;
    assert(side > 1280.f);
    for (int i = 1; i <= 100; i++) {
        const auto pose = Glass(Ease(i / 100.f));
        const float next = Project(pose, SIDE, 0.f).x;
        assert(next <= side || side < SIDE); // it goes a little past its place and settles
        assert(next > 12.f * FOCAL / Depth(pose, SIDE)); // and its thickness stays on the screen
        side = next;
        // the sheet is never seen from behind: the points on the screen keep their order from left to right
        float last = Project(pose, 0.f, 0.f).x;
        for (float x = 20.f; x <= 1280.f; x += 20.f) {
            const float now = Project(pose, x, 0.f).x;
            assert(now > last || now > 1280.f);
            last = now;
        }
        // no gap at the right of the screen once the side is in sight
        assert(side > 1280.f || Project(pose, 1340.f, 0.f).x > 1280.f);
    }

    std::puts("page_pose: ok");
}
