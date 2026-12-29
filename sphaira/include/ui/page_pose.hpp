#pragma once

// Where two pages stand while one of them opens over the other or closes. Pure logic, host test in tests/test_page_pose.cpp.

#include <algorithm>

namespace sphaira::ui::pages {

struct Pose {
    float scale{1.f}; // around the middle of the screen
    float x{}, y{};
    float alpha{1.f};
};

// over: 0 = only the lower page is there, 1 = the upper one lies over it. The upper page comes from the front, the lower
// one goes to the back. Their texts are never both strong: the lower one is gone at 0.6, the upper one starts at 0.2.
constexpr auto Upper(float over) -> Pose {
    return {1.f + 0.06f * (1.f - over), 0.f, 44.f * (1.f - over), std::clamp((over - 0.2f) / 0.6f, 0.f, 1.f)};
}

constexpr auto Lower(float over) -> Pose {
    return {1.f - 0.07f * over, 0.f, 0.f, std::clamp(1.f - over / 0.6f, 0.f, 1.f)};
}

// a folder comes out of its tile and goes back into it. x, y: the middle of the tile. shown: 0 = in the tile, 1 = open.
constexpr auto OutOf(float x, float y, float shown) -> Pose {
    const float rest = 1.f - shown;
    return {1.f - 0.75f * rest, (x - 640.f) * rest, (y - 360.f) * rest, std::clamp(shown / 0.5f, 0.f, 1.f)};
}

// the sheet at rest. Its bottom is off the screen, the first badge of the header starts at y 8, the widest line at x 30.
struct Sheet {
    float x, y, w, h;
};
constexpr float SHEET_RADIUS = 26.f;

// step 0: the page itself, 1: the edge of the one under it, half as far out
constexpr auto SheetAt(int step) -> Sheet {
    const float x = 16.f / float(1 << step), y = 6.f / float(1 << step);
    return {x, y, 1280.f - 2.f * x, 720.f + SHEET_RADIUS * 2.f};
}

} // namespace sphaira::ui::pages
