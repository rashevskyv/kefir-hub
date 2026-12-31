#pragma once

// Time-based motion: the same springs and easing as Onyx Shell, so both programs move alike.
// Ported from Onyx Shell (GPLv3): https://github.com/dmhol/onyxshell by Uzu, fork https://github.com/rashevskyv/onyxshell.
// Pure logic, no libnx: host test in tests/test_motion.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string_view>

namespace sphaira::ui::motion {

// a stall (loading, a sleep) must not make an animation jump further than this
constexpr float MAX_DT = 0.1f;

inline auto DeltaSeconds(uint64_t prev_ns, uint64_t now_ns) -> float {
    if (!prev_ns || now_ns <= prev_ns) {
        return 0.f;
    }
    return std::min(MAX_DT, static_cast<float>(static_cast<double>(now_ns - prev_ns) / 1e9));
}

// exponential ease, the same speed at any frame rate. Lands on the target once the rest is under epsilon.
inline auto Approach(float cur, float target, float dt, float speed, float epsilon = 0.001f) -> float {
    const float next = cur + (target - cur) * (1.f - std::exp(-dt * speed));
    return std::fabs(target - next) < epsilon ? target : next;
}

struct Spring {
    float x{1.f};
    float v{};

    auto Settled(float target) const -> bool {
        return x == target && v == 0.f;
    }

    void Step(float target, float dt, float freq, float damping) {
        if (std::fabs(x - target) < 0.0005f && std::fabs(v) < 0.001f) {
            x = target;
            v = 0.f;
            return;
        }
        const float w = 2.f * 3.14159265f * freq;
        const int n = std::max(1, static_cast<int>(std::ceil(dt / 0.004f)));
        const float h = dt / static_cast<float>(n);
        for (int i = 0; i < n; i++) {
            v += (-w * w * (x - target) - 2.f * damping * w * v) * h;
            x += v * h;
        }
    }
};

// Position and size of the outline. Slower than Onyx Shell's: the screen shows 60 frames a second, and a ring
// that crosses its way in four of them is seen twice. No frame moves it more than a sixth of the way.
// The first item appears in place; later targets keep their velocity when input is rapid.
struct Cursor {
    Spring x{}, y{}, w{}, h{};
    bool initialized{};

    void Reset() { initialized = false; }
    void Step(float tx, float ty, float tw, float th, float dt) {
        if (!initialized) {
            x = {tx, 0.f}; y = {ty, 0.f}; w = {tw, 0.f}; h = {th, 0.f};
            initialized = true;
            return;
        }
        const auto advance = [dt](Spring& value, float target) {
            value.Step(target, dt, 3.5f, 0.8f);
            // Screen-space floats have less precision than a unit-scale spring.
            if (std::fabs(value.x - target) < 0.001f && std::fabs(value.v) < 0.01f) value = {target, 0.f};
        };
        advance(x, tx); advance(y, ty); advance(w, tw); advance(h, th);
    }
    auto Settled(float tx, float ty, float tw, float th) const -> bool {
        return initialized && x.Settled(tx) && y.Settled(ty) && w.Settled(tw) && h.Settled(th);
    }
};

// what the item under the cursor does: the ring pops when the cursor lands, the item dips when it is pressed.
// lift: 0 to 1, how far the item rose over its shadow since the cursor landed.
struct Focus {
    Spring ring{};
    Spring press{};
    float lift{1.f};

    void Moved() { ring = {1.07f, 0.f}; lift = 0.f; }
    void Pressed() { press = {1.f, -3.6f}; }
    auto Settled() const -> bool { return ring.Settled(1.f) && press.Settled(1.f) && lift == 1.f; }
    void Step(float dt) {
        ring.Step(1.f, dt, 7.f, 0.42f);
        press.Step(1.f, dt, 6.f, 0.42f);
        lift = Approach(lift, 1.f, dt, 12.f, 0.01f);
    }
};

// how visible an item is that leaves the view of its list at the top or at the bottom: 1 inside, 0 outside.
inline auto EdgeFade(float top, float h, float view_top, float view_bottom) -> float {
    if (h <= 0.f) {
        return 1.f;
    }
    const float t = std::clamp((top + h - view_top) / h, 0.f, 1.f), b = std::clamp((view_bottom - top) / h, 0.f, 1.f);
    return t * t * b * b;
}

// the scrollbar shows while the list moves and for a moment after it
struct ScrollFade {
    static constexpr float HOLD = 1.15f;
    float alpha{};
    float hold{HOLD};
    float last{};

    void Step(float offset, float dt) {
        if (offset != last) {
            last = offset;
            hold = HOLD;
        }
        hold = std::max(0.f, hold - dt);
        alpha = hold > 0.f ? Approach(alpha, 1.f, dt, 24.f, 0.01f) : Approach(alpha, 0.f, dt, 6.f, 0.01f);
    }
    auto Fading() const -> bool { return hold > 0.f ? alpha < 1.f : alpha > 0.f; }
};

// how much a pressed item of this size shrinks: a tile as in Onyx Shell, a full width row only by the same few pixels.
inline auto PressScale(float press, float w, float h) -> float {
    constexpr float FULL_SIZE = 240.f;
    return 1.f - (1.f - press) * std::min(1.f, FULL_SIZE / std::max({1.f, w, h}));
}

// where a point of the focus ring is on its colour wheel: 0 to 1, clockwise from the top left corner. u, v: the point
// relative to the centre of the item, -1 to 1. The item counts as a square, each side is a quarter of the wheel.
inline auto WheelPos(float u, float v) -> float {
    const float au = std::fabs(u), av = std::fabs(v);
    if (av >= au) {
        return av < 1e-6f ? 0.f : v < 0.f ? (u / av + 1.f) / 8.f : 0.5f + (1.f - u / av) / 8.f;
    }
    return u > 0.f ? 0.25f + (v / au + 1.f) / 8.f : 0.75f + (1.f - v / au) / 8.f;
}

// turns the hue of 0xRRGGBB by deg and multiplies its brightness
inline auto HueShift(unsigned hex, float deg, float val = 1.f) -> unsigned {
    const float r = float((hex >> 16) & 255) / 255.f, g = float((hex >> 8) & 255) / 255.f, b = float(hex & 255) / 255.f;
    const float mx = std::max({r, g, b}), d = mx - std::min({r, g, b});
    float h = 0.f;
    if (d > 1e-5f) {
        h = mx == r ? std::fmod((g - b) / d, 6.f) : mx == g ? (b - r) / d + 2.f : (r - g) / d + 4.f;
    }
    h = std::fmod(h * 60.f + deg + 720.f, 360.f);
    const float s = mx > 0.f ? d / mx : 0.f, v = std::min(1.f, mx * val);
    // the standard HSV to RGB formula: n = 5, 3, 1 for red, green, blue
    const auto channel = [&](float n) {
        const float k = std::fmod(n + h / 60.f, 6.f);
        return unsigned((v - v * s * std::clamp(std::min(k, 4.f - k), 0.f, 1.f)) * 255.f + 0.5f);
    };
    return (channel(5.f) << 16) | (channel(3.f) << 8) | channel(1.f);
}

// a line of Onyx Shell's theme.ini. true and the colour when it is "accent=RRGGBB".
inline auto ParseAccent(std::string_view line, unsigned& out) -> bool {
    constexpr std::string_view KEY{"accent="};
    if (!line.starts_with(KEY) || line.size() < KEY.size() + 6) {
        return false;
    }
    char hex[7]{};
    for (size_t i = 0; i < 6; i++) {
        const char c = line[KEY.size() + i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) {
            return false;
        }
        hex[i] = c;
    }
    out = static_cast<unsigned>(std::strtoul(hex, nullptr, 16));
    return true;
}

} // namespace sphaira::ui::motion
