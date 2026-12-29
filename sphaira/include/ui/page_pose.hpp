#pragma once

// Where the glass of a page and the page under it stand in space while the glass flies in or away.
// Pure logic, host test in tests/test_page_pose.cpp.

#include <algorithm>
#include <cmath>

namespace sphaira::ui::pages {

constexpr float MID_X = 640.f, MID_Y = 360.f;
constexpr float FOCAL = 1000.f; // a page at this depth has its own size

constexpr float SIDE = 30.f;  // the left side of the glass at rest: the titles start at 40, the buttons at the bottom at 31
constexpr float SHIFT = 76.f; // the page under it goes this far to the left: its first column looks out at the side

// a flat sheet: moved by x, y, at depth z, turned by yaw around its own vertical line at pivot
struct Pose {
    float x{}, y{}, z{FOCAL}, yaw{}, pivot{MID_X};
};

struct Point {
    float x, y;
};

// e: 0 = the glass is away, 1 = it lies over the page
constexpr auto Ease(float t) -> float {
    return t * t * (3.f - 2.f * t);
}

// the page under the glass gives way to the left and to the back
constexpr auto Under(float e) -> Pose {
    const float swing = 4.f * e * (1.f - e);
    return {-SHIFT * e - 100.f * swing, 0.f, FOCAL + 90.f * swing, -0.14f * swing, MID_X};
}

// the glass comes from the right, past the camera, like a blade that closes over the page
constexpr auto Glass(float e) -> Pose {
    const float rest = 1.f - e;
    return {520.f * rest, -70.f * rest, FOCAL - 180.f * rest, 0.7f * rest, 1180.f};
}

inline auto Depth(const Pose& p, float x) -> float {
    return std::max(120.f, p.z + (x - p.pivot) * std::sin(p.yaw));
}

// the point x, y of the sheet on the screen
inline auto Project(const Pose& p, float x, float y) -> Point {
    const float k = FOCAL / Depth(p, x);
    return {
        MID_X + k * (p.pivot - MID_X + p.x + (x - p.pivot) * std::cos(p.yaw)),
        MID_Y + k * (p.y + y - MID_Y),
    };
}

} // namespace sphaira::ui::pages
