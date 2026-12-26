#pragma once

// The flight of the homebrew sort: where an icon and a card are at a time. No libnx, so
// tests/test_homebrew_flight.cpp runs on the host. Times are in seconds, sizes in screen pixels.

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace sphaira::hb_flight {

struct Look {
    float fly;  // one icon
    float step; // between two starts
    float arc;  // the highest lift above the straight line
    float zoom; // how much an icon grows when it takes off
    float tilt; // degrees in the middle of the way
    float bump; // how much the folder card grows when an icon lands
};
inline constexpr Look SHOW{1.f, 0.12f, 150.f, 0.28f, 12.f, 0.16f}; // the first tidy
inline constexpr Look QUICK{0.42f, 0.03f, 40.f, 0.f, 0.f, 0.15f};  // every other move

inline constexpr float LEAD = 0.15f;       // the popup that asked for the move goes away first
inline constexpr float BUMP = 0.2f;        // the folder card after a landing
inline constexpr float SMALL = 0.3f;       // the size of an icon inside a folder, of its full size
inline constexpr float SLIDE_LEAD = 0.06f; // the cards start to move
inline constexpr float APPEAR = 0.22f;     // a new app on the top level

struct Rect {
    float x{}, y{}, w{}, h{};
};

inline auto Ease(float t) -> float {
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// when icon `i` of `count` starts: many icons start closer together
inline auto Delay(const Look& look, size_t i, size_t count) -> float {
    const float step = count < 2 ? 0.f
        : std::min(look.step, std::clamp(look.step * 9.f, 0.55f, 1.3f) / static_cast<float>(count - 1));
    return LEAD + step * static_cast<float>(i);
}

// the time that the cards which stay need to get to their new places
inline auto SlideSeconds(const Look& look) -> float {
    return std::min(0.52f, look.fly * 0.7f + 0.1f);
}

// how far they are, `elapsed` seconds after the start of the flight: 0 to 1
inline auto Slide(const Look& look, float elapsed) -> float {
    return Ease((elapsed - SLIDE_LEAD) / SlideSeconds(look));
}

// from the start to the end of the last bump, or of the slide when no icon flies
inline auto TotalSeconds(const Look& look, size_t icons) -> float {
    const float slide = SLIDE_LEAD + SlideSeconds(look);
    return icons ? std::max(slide, Delay(look, icons - 1, icons) + look.fly + BUMP) : slide;
}

// the panel of the first tidy: not shorter than the flight
inline auto PanelSeconds(size_t apps, float flight) -> float {
    return std::max(std::clamp(0.45f + 0.04f * static_cast<float>(apps), 1.5f, 3.f), flight);
}

struct Pose {
    Rect icon{};
    float tilt{}; // degrees, around the centre of the icon
};

// the icon at `t` (0 to 1) of its way. grow: out of a folder, small to full; else full to small.
inline auto At(const Look& look, const Rect& from, const Rect& to, float t, bool grow) -> Pose {
    constexpr float PI = 3.14159265f;
    const float u = std::clamp(t, 0.f, 1.f), e = Ease(t);
    const float s0 = grow ? SMALL : 1.f, s1 = grow ? 1.f : SMALL;
    const float zoom = 1.f + look.zoom * 1.6f * std::sin(PI * u) * (grow ? e : 1.f - e);
    const float scale = (s0 + (s1 - s0) * e) * zoom;
    const Rect& full = grow ? to : from;
    const float w = full.w * scale, h = full.h * scale;
    const float x0 = from.x + from.w / 2.f, y0 = from.y + from.h / 2.f;
    const float dx = to.x + to.w / 2.f - x0, dy = to.y + to.h / 2.f - y0;
    const float lift = look.arc * std::min(1.f, std::sqrt(dx * dx + dy * dy) / 300.f) * 4.f * e * (1.f - e);
    return {{x0 + dx * e - w / 2.f, y0 + dy * e - lift - h / 2.f, w, h},
        look.tilt * std::sin(PI * e) * (dx < 0.f ? -1.f : 1.f)};
}

// also true when the two only touch: the rule of the list for the rows it draws
inline auto InView(const Rect& r, const Rect& view) -> bool {
    return r.x + r.w >= view.x && r.x <= view.x + view.w && r.y + r.h >= view.y && r.y <= view.y + view.h;
}

// a place that is not in view, moved to just outside that edge of the view
inline auto Edge(Rect r, const Rect& view) -> Rect {
    r.x = std::clamp(r.x, view.x - r.w, view.x + view.w);
    r.y = std::clamp(r.y, view.y - r.h, view.y + view.h);
    return r;
}

// the size of a folder card, `since` seconds after a landing
inline auto Bump(const Look& look, float since) -> float {
    return since > 0.f && since < BUMP ? 1.f + look.bump * std::sin(3.14159265f * since / BUMP) : 1.f;
}

// a wide list row changes its size by the same few pixels as a card
inline auto CardScale(float scale, float w) -> float {
    return 1.f + (scale - 1.f) * std::min(1.f, 370.f / std::max(w, 1.f));
}

} // namespace sphaira::hb_flight
