// The two pages of an opening or closing sub-page, and the glass sheet it lies on.
#include "ui/page_pose.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>

using namespace sphaira::ui::pages;

static bool Same(const Pose& a, const Pose& b) {
    return std::abs(a.scale - b.scale) < 1e-5f && std::abs(a.x - b.x) < 1e-3f && std::abs(a.y - b.y) < 1e-3f && std::abs(a.alpha - b.alpha) < 1e-5f;
}

int main() {
    // at rest nothing is moved: a touch lands on what is drawn
    assert(Same(Upper(1.f), Pose{}));
    assert(Same(Lower(0.f), Pose{}));
    assert(Same(OutOf(200.f, 150.f, 1.f), Pose{}));

    // the page that goes is not seen at the end
    assert(Upper(0.f).alpha == 0.f && Lower(1.f).alpha == 0.f && OutOf(200.f, 150.f, 0.f).alpha == 0.f);

    for (int i = 0; i < 100; i++) {
        const float a = i / 100.f, b = (i + 1) / 100.f;
        // one way only, no jump
        assert(Upper(b).alpha >= Upper(a).alpha && Upper(b).scale < Upper(a).scale && Upper(b).y < Upper(a).y);
        assert(Lower(b).alpha <= Lower(a).alpha && Lower(b).scale < Lower(a).scale);
        assert(std::abs(Upper(b).alpha - Upper(a).alpha) < 0.05f && std::abs(Lower(b).alpha - Lower(a).alpha) < 0.05f);
        // the texts of both pages are never strong at once
        assert(std::min(Upper(a).alpha, Lower(a).alpha) < 0.4f);
    }

    // a folder starts at the middle of its tile
    const auto tile = OutOf(200.f, 150.f, 0.f);
    assert(640.f + tile.x == 200.f && 360.f + tile.y == 150.f);

    // the lower level sticks out at the sides and at the top, the deeper sheet sticks out of the upper one, no bottom edge
    const auto page = SheetAt(0), under = SheetAt(1);
    assert(page.x > under.x && under.x > 0.f && page.y > under.y && under.y > 0.f);
    assert(page.x + page.w < under.x + under.w && under.x + under.w < 1280.f);
    assert(page.y + page.h - SHEET_RADIUS >= 720.f);

    std::puts("page_pose: ok");
}
