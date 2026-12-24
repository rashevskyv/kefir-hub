#include "ui/nvg_cursor_s2.hpp"
#include "ui/motion.hpp"
#include "app.hpp"
#include <switch.h>
#include <algorithm>
#include <cmath>

// Switch 2 cursor, matching Ultrahand's colour wheel: four anchors a quarter
// turn apart, the wheel turning clockwise once every 6 s. The ice and pink
// anchors pulse between a bright and a deep value four times a turn.
namespace sphaira::ui::gfx {
namespace {

struct Rgb { float r, g, b; };
constexpr Rgb BLUE       {0x00, 0x66, 0xFF};
constexpr Rgb PERIWINKLE {0x88, 0x77, 0xFF};
constexpr Rgb ICE        {0xEE, 0xFF, 0xFF};
constexpr Rgb ICE_DEEP   {0xAA, 0xEE, 0xFF};
constexpr Rgb PINK       {0xFF, 0xDD, 0xDD};
constexpr Rgb PINK_DEEP  {0xFF, 0xBB, 0xBB};
constexpr float PI = 3.14159265358979F;
constexpr double TURN_SECONDS = 6.0;
constexpr double PINK_LAG = 0.2;

struct Wheel {
    Rgb c[4]; // blue, ice, periwinkle, pink
    float rot; // [0, 1)
};

Rgb lerp(const Rgb& a, const Rgb& b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

Wheel makeWheel() {
    const double t_s = armTicksToNs(armGetSystemTick()) / 1'000'000'000.0;
    const double rot = std::fmod(t_s, TURN_SECONDS) / TURN_SECONDS;
    const float ice_t = (std::cos(2.0 * M_PI * (4.0 * rot)) + 1.0) * 0.5;
    const float pink_t = (std::cos(2.0 * M_PI * (4.0 * rot - PINK_LAG)) + 1.0) * 0.5;
    return {{BLUE, lerp(ICE, ICE_DEEP, ice_t), PERIWINKLE, lerp(PINK, PINK_DEEP, pink_t)}, (float)rot};
}

// s runs clockwise round the ring: 0 top left corner, .25 top right, .5 bottom right, .75 bottom left.
Rgb at(const Wheel& w, float s) {
    s -= w.rot;
    s -= std::floor(s);
    const float seg = s * 4.F;
    const int i = (int)seg & 3;
    return lerp(w.c[(i + 3) & 3], w.c[i], seg - std::floor(seg));
}

NVGcolor col(const Rgb& c, float alpha = 1.F) {
    return nvgRGBAf(c.r / 255.F, c.g / 255.F, c.b / 255.F, alpha);
}

// One straight side from s0 at (ax,ay) to s0+span at (bx,by); split where the wheel crosses an anchor.
void drawSide(NVGcontext* vg, const Wheel& w, float s0, float ax, float ay, float bx, float by, bool horizontal, float band0, float band1, float span = 0.25F, float lap = 0.F) {
    float cut = 0.25F - std::fmod(s0 - w.rot + 4.F, 0.25F);
    if (cut <= 0.0001F || cut >= span - 0.0001F) {
        cut = span;
    }
    const float stops[3] = {0.F, cut, span};
    for (int k = 0; k < 2; k++) {
        const float u0 = stops[k] / span, u1 = stops[k + 1] / span;
        if (u1 - u0 <= 0.F) {
            continue;
        }
        const float px0 = ax + (bx - ax) * u0, py0 = ay + (by - ay) * u0;
        const float px1 = ax + (bx - ax) * u1, py1 = ay + (by - ay) * u1;
        const auto paint = nvgLinearGradient(vg, px0, py0, px1, py1,
            col(at(w, s0 + stops[k])), col(at(w, s0 + stops[k + 1] - 0.00001F)));

        nvgBeginPath(vg);
        if (horizontal) {
            nvgRect(vg, std::min(px0, px1) - lap, band0, std::abs(px1 - px0) + lap * 2.F, band1 - band0);
        } else {
            nvgRect(vg, band0, std::min(py0, py1) - lap, band1 - band0, std::abs(py1 - py0) + lap * 2.F);
        }
        nvgFillPaint(vg, paint);
        nvgFill(vg);
    }
}

void drawCorner(NVGcontext* vg, float cx, float cy, float r_in, float r_out, float a0, float a1, const NVGcolor& c) {
    nvgBeginPath(vg);
    nvgArc(vg, cx, cy, r_out, a0, a1, NVG_CW);
    nvgArc(vg, cx, cy, r_in, a1, a0, NVG_CCW);
    nvgClosePath(vg);
    nvgFillColor(vg, c);
    nvgFill(vg);
}

} // namespace

void drawWheelRing(NVGcontext* vg, float size, const Vec4& v, float radius) {
    const auto w = makeWheel();
    const float hw = v.w * 0.5F, hh = v.h * 0.5F;
    const float cx = v.x + hw, cy = v.y + hh;
    const float R = std::min(radius, std::min(hw, hh));
    const float x0 = v.x, y0 = v.y, x1 = v.x + v.w, y1 = v.y + v.h;
    const float fx = 1.F - R / hw, fy = 1.F - R / hh; // where the straight sides end
    constexpr float lap = 0.5F; // neighbouring pieces overlap by this, so no seam shows

    if (fx > 0.F) {
        const float s = motion::WheelPos(-fx, -1.F);
        drawSide(vg, w, s,        x0 + R, y0, x1 - R, y0, true, y0 - size, y0, fx * 0.25F, lap);
        drawSide(vg, w, s + 0.5F, x1 - R, y1, x0 + R, y1, true, y1, y1 + size, fx * 0.25F, lap);
    }
    if (fy > 0.F) {
        const float s = motion::WheelPos(1.F, -fy);
        drawSide(vg, w, s,        x1, y0 + R, x1, y1 - R, false, x1, x1 + size, fy * 0.25F, lap);
        drawSide(vg, w, s + 0.5F, x0, y1 - R, x0, y0 + R, false, x0 - size, x0, fy * 0.25F, lap);
    }

    // the corners go through the colours in short wedges
    const int wedges = std::clamp((int)std::ceil((R + size) / 5.F), 2, 8);
    const float step = PI * 0.5F / wedges, o = lap / R, mid = R + size * 0.5F;
    const float ccx[4]{x0 + R, x1 - R, x1 - R, x0 + R}, ccy[4]{y0 + R, y0 + R, y1 - R, y1 - R};
    for (int c = 0; c < 4; c++) {
        for (int k = 0; k < wedges; k++) {
            const float a0 = PI + c * PI * 0.5F + k * step, a1 = a0 + step;
            const float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
            const auto colour = [&](float cs, float sn) {
                return col(at(w, motion::WheelPos((ccx[c] + R * cs - cx) / hw, (ccy[c] + R * sn - cy) / hh)));
            };
            nvgBeginPath(vg);
            nvgArc(vg, ccx[c], ccy[c], R + size, a0 - o, a1 + o, NVG_CW);
            nvgArc(vg, ccx[c], ccy[c], R, a1 + o, a0 - o, NVG_CCW);
            nvgClosePath(vg);
            nvgFillPaint(vg, nvgLinearGradient(vg, ccx[c] + mid * c0, ccy[c] + mid * s0,
                ccx[c] + mid * c1, ccy[c] + mid * s1, colour(c0, s0), colour(c1, s1)));
            nvgFill(vg);
        }
    }
}

bool drawCursorSwitch2(NVGcontext* vg, const Theme* theme, float size, const Vec4& v, float radius) {
    if (!theme->cursor_switch2 && !App::GetSwitch2Cursor()) {
        return false;
    }

    const auto w = makeWheel();
    const float T = std::max(size, 2.F);
    const float R = std::clamp(radius, 2.F, std::min(v.w, v.h) * 0.5F);

    // ring hugs the item: inner edge on v (radius R), outer edge T further out.
    const float x0 = v.x, y0 = v.y, x1 = v.x + v.w, y1 = v.y + v.h;
    const float cxL = x0 + R, cxR = x1 - R, cyT = y0 + R, cyB = y1 - R;

    // glow: the four anchors' average, fading out from the ring.
    Rgb avg{};
    for (const auto& c : w.c) {
        avg.r += c.r / 4; avg.g += c.g / 4; avg.b += c.b / 4;
    }
    constexpr float glow_feather = 16.F;
    constexpr float glow_spread = 22.F;
    const auto glow = nvgBoxGradient(vg, x0 - T, y0 - T, v.w + T * 2, v.h + T * 2,
        R + T, glow_feather, col(avg, 0.45F), col(avg, 0.F));
    nvgBeginPath(vg);
    nvgRect(vg, x0 - T - glow_spread, y0 - T - glow_spread, v.w + (T + glow_spread) * 2, v.h + (T + glow_spread) * 2);
    nvgRoundedRect(vg, x0 - T, y0 - T, v.w + T * 2, v.h + T * 2, R + T);
    nvgPathWinding(vg, NVG_HOLE);
    nvgFillPaint(vg, glow);
    nvgFill(vg);

    drawSide(vg, w, 0.00F, cxL, y0, cxR, y0, true,  y0 - T, y0);
    drawSide(vg, w, 0.25F, x1, cyT, x1, cyB, false, x1, x1 + T);
    drawSide(vg, w, 0.50F, cxR, y1, cxL, y1, true,  y1, y1 + T);
    drawSide(vg, w, 0.75F, x0, cyB, x0, cyT, false, x0 - T, x0);

    // corners overlap the sides by half a pixel so no seam shows.
    const float o = 0.5F / R;
    drawCorner(vg, cxL, cyT, R, R + T, PI - o,        PI * 1.5F + o, col(at(w, 0.00F)));
    drawCorner(vg, cxR, cyT, R, R + T, PI * 1.5F - o, PI * 2.F + o,  col(at(w, 0.25F)));
    drawCorner(vg, cxR, cyB, R, R + T, -o,                PI * 0.5F + o, col(at(w, 0.50F)));
    drawCorner(vg, cxL, cyB, R, R + T, PI * 0.5F - o, PI + o,        col(at(w, 0.75F)));
    return true;
}

} // namespace sphaira::ui::gfx
