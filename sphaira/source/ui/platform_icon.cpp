#include "ui/platform_icon.hpp"
#include "ui/nvg_util.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace sphaira::ui::gfx {
namespace {

using rom::PlatformIcon;

constexpr float STRIP_TWO = 46.f, STRIP_ONE = 28.f;

// Shapes in a 100 x 100 box. One Begin() and one Fill() for each layer: parts that overlap must not get darker.
struct Pen {
    NVGcontext* vg;
    float alpha;

    void Begin() const { nvgBeginPath(vg); }
    void Fill(float layer) const {
        nvgFillColor(vg, nvgRGBAf(1.f, 1.f, 1.f, layer * alpha));
        nvgFill(vg);
    }
    void Back() const { Fill(0.5f); Begin(); }
    void Front() const { Fill(1.f); }

    void Rect(float x, float y, float w, float h, float r) const { nvgRoundedRect(vg, x, y, w, h, r); }
    void Circle(float x, float y, float r) const { nvgCircle(vg, x, y, r); }
    void Dpad(float x, float y, float s) const {
        Rect(x - s, y - s / 3, s * 2, s / 1.5f, s / 6);
        Rect(x - s / 3, y - s, s / 1.5f, s * 2, s / 6);
    }
    void Four(float x, float y, float g, float r) const {
        Circle(x - g, y, r); Circle(x + g, y, r); Circle(x, y - g, r); Circle(x, y + g, r);
    }
    // the path of an SVG file, as the mockup has it: M H V L Q C Z, absolute
    void Path(const char* d) const {
        float x = 0, y = 0;
        const auto number = [&d]() {
            while (*d == ' ') d++;
            char* end;
            const auto v = std::strtof(d, &end);
            d = end;
            return v;
        };
        while (*d) {
            switch (*d++) {
                case 'M': x = number(); y = number(); nvgMoveTo(vg, x, y); break;
                case 'L': x = number(); y = number(); nvgLineTo(vg, x, y); break;
                case 'H': x = number(); nvgLineTo(vg, x, y); break;
                case 'V': y = number(); nvgLineTo(vg, x, y); break;
                case 'Q': { const auto a = number(), b = number(); x = number(); y = number(); nvgQuadTo(vg, a, b, x, y); break; }
                case 'C': { const auto a = number(), b = number(), c = number(), e = number(); x = number(); y = number(); nvgBezierTo(vg, a, b, c, e, x, y); break; }
                case 'Z': nvgClosePath(vg); break;
            }
        }
    }
};

void Draw(const Pen& p, PlatformIcon icon) {
    p.Begin();
    switch (icon) {
        case PlatformIcon::Nes:
            p.Rect(4, 28, 92, 44, 6); p.Back();
            p.Dpad(22, 52, 11); p.Rect(40, 54, 9, 5, 2.5f); p.Rect(52, 54, 9, 5, 2.5f); p.Circle(72, 53, 6); p.Circle(86, 53, 6); p.Front();
            break;
        case PlatformIcon::Snes:
            p.Circle(27, 50, 22); p.Circle(73, 50, 22); p.Rect(27, 31, 46, 30, 0); p.Back();
            p.Dpad(27, 50, 11); p.Four(73, 50, 9, 4.8f); p.Rect(42, 48, 6, 4, 2); p.Rect(52, 48, 6, 4, 2); p.Front();
            break;
        case PlatformIcon::N64:
            p.Path("M14 30Q14 18 27 18H73Q86 18 86 30L93 70Q93 82 84 82Q77 82 75 72L70 56H61L59 84Q58 94 50 94Q42 94 41 84L39 56H30L25 72Q23 82 16 82Q7 82 7 70Z"); p.Back();
            p.Dpad(25, 37, 9); p.Circle(50, 50, 7.5f); p.Four(75, 37, 7.5f, 3.8f); p.Front();
            break;
        case PlatformIcon::MegaDrive:
            p.Path("M5 53C5 30 28 26 50 26C72 26 95 30 95 53C95 71 87 80 78 77C69 74 66 63 50 63C34 63 31 74 22 77C13 80 5 71 5 53Z"); p.Back();
            p.Dpad(26, 49, 11); p.Circle(62, 53, 5); p.Circle(74, 48, 5); p.Circle(86, 43, 5); p.Front();
            break;
        case PlatformIcon::PlayStation:
            p.Path("M24 24H76C88 24 95 52 96 74C96 87 82 87 77 76L70 62H30L23 76C18 87 4 87 4 74C5 52 12 24 24 24Z"); p.Back();
            p.Dpad(26, 42, 9.5f); p.Four(74, 42, 8, 4); p.Circle(41, 55, 6); p.Circle(59, 55, 6); p.Front();
            break;
        case PlatformIcon::GameBoy:
            p.Rect(21, 5, 58, 90, 10); p.Back();
            p.Rect(30, 14, 40, 33, 5); p.Dpad(38.5f, 67.5f, 10.5f); p.Circle(69, 61, 5); p.Circle(58, 72, 5); p.Front();
            break;
        case PlatformIcon::Gba:
            p.Path("M20 26H80C92 26 96 36 96 48C96 66 90 74 80 74H20C10 74 4 66 4 48C4 36 8 26 20 26Z"); p.Back();
            p.Rect(30, 34, 40, 29, 4); p.Dpad(17, 49, 7.5f); p.Circle(79, 53, 4.2f); p.Circle(88, 46, 4.2f); p.Front();
            break;
        case PlatformIcon::Nds:
            p.Rect(14, 6, 72, 42, 7); p.Rect(14, 52, 72, 42, 7); p.Back();
            p.Rect(29, 13, 42, 28, 3); p.Rect(29, 59, 42, 28, 3); p.Dpad(21.5f, 73, 5.5f); p.Circle(78.5f, 70, 3); p.Circle(78.5f, 77, 3); p.Front();
            break;
        case PlatformIcon::Psp:
            p.Rect(3, 26, 94, 48, 24); p.Back();
            p.Rect(26, 32, 48, 36, 3); p.Dpad(14.5f, 50, 6.5f); p.Four(85.5f, 50, 5.5f, 2.6f); p.Front();
            break;
        case PlatformIcon::Arcade:
            p.Path("M27 5H73Q77 5 77 9V34L85 58V91Q85 95 81 95H19Q15 95 15 91V58L23 34V9Q23 5 27 5Z"); p.Back();
            p.Rect(32, 13, 36, 23, 4); p.Rect(32, 47, 5, 13, 2); p.Circle(34.5f, 46, 5.5f); p.Circle(54, 56, 4.4f); p.Circle(66, 56, 4.4f); p.Rect(38, 72, 24, 14, 3); p.Front();
            break;
        case PlatformIcon::Disc:
            p.Circle(50, 50, 45); p.Back();
            p.Circle(50, 50, 18); p.Circle(50, 50, 7); nvgPathWinding(p.vg, NVG_HOLE); p.Front();
            p.Begin(); // the light on the disc
            nvgArc(p.vg, 50, 50, 39, -NVG_PI / 2, 0, NVG_CW);
            nvgArc(p.vg, 50, 50, 29, 0, -NVG_PI / 2, NVG_CCW);
            nvgClosePath(p.vg); p.Front();
            break;
        case PlatformIcon::Computer:
            p.Rect(14, 8, 72, 54, 8); p.Rect(4, 70, 92, 22, 6); p.Back();
            p.Rect(23, 17, 54, 36, 3);
            for (const auto x : {13.f, 24.f, 69.f, 80.f}) p.Rect(x, 77, 7, 8, 2);
            p.Rect(35, 77, 30, 8, 2); p.Front();
            break;
    }
}

// a rounded frame of dashes (9 on, 7 off); nanovg has no dashes of its own
void DashedFrame(NVGcontext* vg, const Vec4& v, float r) {
    r = std::min({r, v.w / 2, v.h / 2});
    const float sides[]{v.w - r * 2, v.h - r * 2, v.w - r * 2, v.h - r * 2};
    const float corner = r * NVG_PI / 2;
    const float length = (v.w + v.h - r * 4) * 2 + corner * 4;
    const auto at = [&](float t) -> Vec2 { // from the top left corner, clockwise
        const float starts[][2]{{v.x + r, v.y}, {v.x + v.w, v.y + r}, {v.x + v.w - r, v.y + v.h}, {v.x, v.y + v.h - r}};
        t = std::fmod(t, length);
        for (int i = 0; i < 4; i++) {
            const float a = i * NVG_PI / 2, c = std::cos(a), s = std::sin(a);
            if (t < sides[i]) return {starts[i][0] + c * t, starts[i][1] + s * t};
            t -= sides[i];
            if (t < corner) {
                const float turn = a - NVG_PI / 2 + t / r;
                return {starts[i][0] + c * sides[i] - s * r + std::cos(turn) * r, starts[i][1] + s * sides[i] + c * r + std::sin(turn) * r};
            }
            t -= corner;
        }
        return {starts[0][0], starts[0][1]};
    };
    const int dashes = std::max(1, static_cast<int>(length / 16.f));
    const float step = length / dashes;
    nvgBeginPath(vg);
    for (int i = 0; i < dashes; i++) {
        for (int k = 0; k <= 3; k++) {
            const auto p = at(i * step + step * (9.f / 16.f) * k / 3);
            k ? nvgLineTo(vg, p.x, p.y) : nvgMoveTo(vg, p.x, p.y);
        }
    }
    nvgStroke(vg);
}

} // namespace

void drawPlatformIcon(NVGcontext* vg, float x, float y, float size, PlatformIcon icon, float alpha) {
    nvgSave(vg);
    nvgTranslate(vg, x, y);
    nvgScale(vg, size / 100.f, size / 100.f);
    Draw({vg, alpha}, icon);
    nvgRestore(vg);
}

void drawPlatformTile(NVGcontext* vg, const Vec4& v, const rom::PlatformLook& look, float radius, float strip, float alpha) {
    drawRect(vg, v, nvgRGB(look.rgb >> 16, (look.rgb >> 8) & 255, look.rgb & 255), radius);
    const auto size = (v.h - strip) * (strip ? 0.82f : 0.7f);
    drawPlatformIcon(vg, v.x + (v.w - size) / 2, v.y + (v.h - strip - size) / 2, size, look.icon, alpha);
}

auto tileStripHeight(bool two_lines) -> float {
    return two_lines ? STRIP_TWO : STRIP_ONE;
}

void drawTileStrip(NVGcontext* vg, const Vec4& v, float radius, const char* first, const char* second, bool picture) {
    const bool two = second && *second;
    const auto h = tileStripHeight(two);
    const auto x = v.x + v.w / 2, y = v.y + v.h;
    constexpr int align = NVG_ALIGN_CENTER | NVG_ALIGN_BASELINE;
    drawRectVarying(vg, Vec4{v.x, y - h, v.w, h}, nvgRGBA(0, 0, 0, picture ? 235 : 187), 0, 0, radius, radius);
    // a text wider than the tile gets smaller, never cut
    const auto line = [&](float baseline, float size, const NVGcolor& colour, const char* text) {
        fontSize(vg, size);
        const auto w = nvgTextBounds(vg, 0, 0, text, nullptr, nullptr);
        drawText(vg, x, baseline, size * std::min(1.f, (v.w - 12.f) / std::max(w, 1.f)), colour, text, align);
    };
    line(two ? y - 26 : y - 9, two ? 17.f : 15.f, nvgRGB(255, 255, 255), first);
    if (two) line(y - 8, 14.f, nvgRGB(213, 222, 228), second);
}

void drawActionTile(NVGcontext* vg, const Vec4& v, float radius, const NVGcolor& colour, bool download) {
    const auto s = std::min(v.w, v.h);
    const auto x = v.x + v.w / 2, y = v.y + v.h / 2;
    drawRect(vg, v, nvgTransRGBA(colour, 20), radius);
    nvgSave(vg);
    nvgLineCap(vg, NVG_ROUND);
    nvgLineJoin(vg, NVG_ROUND);
    nvgStrokeColor(vg, colour);
    nvgStrokeWidth(vg, 2.5f);
    DashedFrame(vg, Vec4{v.x + 2, v.y + 2, v.w - 4, v.h - 4}, radius);
    nvgStrokeWidth(vg, s * 0.06f);
    nvgBeginPath(vg);
    if (download) {
        nvgMoveTo(vg, x, y - s * 0.2f);
        nvgLineTo(vg, x, y + s * 0.1f);
        nvgMoveTo(vg, x - s * 0.13f, y - s * 0.02f);
        nvgLineTo(vg, x, y + s * 0.11f);
        nvgLineTo(vg, x + s * 0.13f, y - s * 0.02f);
        nvgMoveTo(vg, x - s * 0.2f, y + s * 0.22f);
        nvgLineTo(vg, x + s * 0.2f, y + s * 0.22f);
    } else {
        nvgMoveTo(vg, x, y - s * 0.17f);
        nvgLineTo(vg, x, y + s * 0.17f);
        nvgMoveTo(vg, x - s * 0.17f, y);
        nvgLineTo(vg, x + s * 0.17f, y);
    }
    nvgStroke(vg);
    nvgRestore(vg);
}

} // namespace sphaira::ui::gfx
