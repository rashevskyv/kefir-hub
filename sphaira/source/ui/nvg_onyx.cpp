// The Onyx theme: radii, the focus ring and the motion of Onyx Shell.
// Ported from Onyx Shell (GPLv3): https://github.com/dmhol/onyxshell by Uzu, fork https://github.com/rashevskyv/onyxshell.
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"
#include "ui/widget.hpp"
#include "frame_pacing.hpp"

#include <switch.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace sphaira::ui {
namespace {

constexpr float RADIUS_CARD = 12.f;
constexpr float RADIUS_SHEET = 20.f;
constexpr float RADIUS_DIALOG = 28.f;
constexpr const char* ONYX_THEME_INI = "sdmc:/config/onyxshell/theme.ini";

// main thread only: everything here runs inside App::Draw
u64 s_frame_ns{};
float s_frame_dt{};
float s_ring_scale{1.f};
float s_page_offset{};

auto ToHex(const NVGcolor& c) -> unsigned {
    const auto q = [](float f) { return static_cast<unsigned>(std::clamp(f, 0.f, 1.f) * 255.f + 0.5f); };
    return (q(c.r) << 16) | (q(c.g) << 8) | q(c.b);
}

auto FromHex(unsigned hex, float alpha = 1.f) -> NVGcolor {
    return nvgRGBAf(float((hex >> 16) & 255) / 255.f, float((hex >> 8) & 255) / 255.f, float(hex & 255) / 255.f, alpha);
}

} // namespace

namespace gfx {

auto cardRadius(const Theme* theme, float fallback) -> float {
    return theme->onyx ? RADIUS_CARD : fallback;
}

auto disabledColour(const Theme* theme) -> NVGcolor {
    return theme->onyx ? nvgRGB(140, 140, 140) : nvgRGB(135, 138, 148);
}

void drawDialog(NVGcontext* vg, const Theme* theme, const Vec4& v, float fallback) {
    drawRect(vg, v, theme->GetColour(ThemeEntryID_POPUP), theme->onyx ? RADIUS_DIALOG : fallback);
}

void drawSheet(NVGcontext* vg, const Theme* theme, const Vec4& v, ThemeEntryID id) {
    if (!theme->onyx) {
        drawRect(vg, v, theme->GetColour(id));
        return;
    }
    // a sheet as wide as the screen has its free sides above and below, a side panel to the left and to the right
    const bool wide = v.w >= SCREEN_WIDTH;
    const auto r = [](bool is_free) { return is_free ? RADIUS_SHEET : 0.f; };
    const float left = r(v.x > 0.f), right = r(v.x + v.w < SCREEN_WIDTH);
    const float top = r(v.y > 0.f), bottom = r(v.y + v.h < SCREEN_HEIGHT);
    drawRectVarying(vg, v, theme->GetColour(id), wide ? top : left, wide ? top : right, wide ? bottom : right, wide ? bottom : left);
}

bool drawCursorOnyx(NVGcontext* vg, const Theme* theme, float size, const Vec4& v, float radius) {
    if (!theme->onyx) {
        return false;
    }

    const float side = std::min(v.w, v.h);
    // a thin outline (size 1-2) has no gap. Rows sit 2 px apart: a wide gap would cover the neighbours.
    const float gap = size < 3.f ? 0.f : side < 90.f ? 2.f : 4.f;
    const float pop = (side + 2.f * (gap + size)) * (s_ring_scale - 1.f) / 2.f;
    const float out = gap + size / 2.f + pop;
    const Vec4 r{v.x - out, v.y - out, v.w + out * 2.f, v.h + out * 2.f};
    const float ring_radius = std::max(2.f, radius + out);

    // the dark gap between the item and the ring
    drawRect(vg, r, nvgRGB(12, 12, 12), ring_radius);

    const unsigned accent = ToHex(theme->GetColour(ThemeEntryID_HIGHLIGHT_1));
    const float turn = std::fmod(static_cast<double>(armTicksToNs(armGetSystemTick())) / 1e9 * 0.9, 2.0 * M_PI);
    const float dx = std::cos(turn) * r.w / 2.f;
    const float dy = std::sin(turn) * r.h / 2.f;
    const float cx = r.x + r.w / 2.f, cy = r.y + r.h / 2.f;

    const auto stroke = [&](float ox, float oy, unsigned from, unsigned to, float alpha) {
        nvgBeginPath(vg);
        nvgRoundedRect(vg, r.x, r.y, r.w, r.h, ring_radius);
        nvgStrokeWidth(vg, size);
        nvgStrokePaint(vg, nvgLinearGradient(vg, cx - ox, cy - oy, cx + ox, cy + oy, FromHex(from, alpha), FromHex(to, alpha)));
        nvgStroke(vg);
    };
    stroke(dx, dy, motion::HueShift(accent, 35.f), motion::HueShift(accent, -10.f), 1.f);
    stroke(-dy * r.w / r.h, dx * r.h / r.w, motion::HueShift(accent, 85.f, 1.25f), motion::HueShift(accent, -40.f, 1.25f), 0.55f);
    return true;
}

void applyOnyxAccent(Theme& theme) {
    auto* f = std::fopen(ONYX_THEME_INI, "r");
    if (!f) {
        return;
    }
    char line[64];
    unsigned accent{};
    bool found = false;
    while (!found && std::fgets(line, sizeof(line), f)) {
        found = motion::ParseAccent(line, accent);
    }
    std::fclose(f);
    if (found) {
        theme.elements[ThemeEntryID_HIGHLIGHT_1].colour = FromHex(accent);
        theme.elements[ThemeEntryID_PROGRESSBAR].colour = FromHex(accent);
        theme.elements[ThemeEntryID_HIGHLIGHT_2].colour = FromHex(motion::HueShift(accent, 35.f));
    }
}

} // namespace gfx

namespace motion {

void BeginFrame() {
    const auto now = armTicksToNs(armGetSystemTick());
    s_frame_dt = DeltaSeconds(s_frame_ns, now);
    s_frame_ns = now;
}

auto FrameDelta() -> float {
    return s_frame_dt;
}

void StepFocus(Focus& focus) {
    if (!focus.Settled()) {
        frame_pacing::MarkActive();
        focus.Step(s_frame_dt);
    }
}

FocusScope::FocusScope(NVGcontext* vg, const Focus& focus, const Vec4& v) : m_vg{vg} {
    s_ring_scale = focus.ring.x;
    nvgSave(vg);
    if (focus.press.x != 1.f) {
        const float scale = PressScale(focus.press.x, v.w, v.h);
        const float cx = v.x + v.w / 2.f, cy = v.y + v.h / 2.f;
        nvgTranslate(vg, cx, cy);
        nvgScale(vg, scale, scale);
        nvgTranslate(vg, -cx, -cy);
    }
}

FocusScope::~FocusScope() {
    nvgRestore(m_vg);
    s_ring_scale = 1.f;
}

OpenScope::OpenScope(NVGcontext* vg, Widget& widget) : m_vg{vg} {
    nvgSave(vg);
    if (widget.m_open >= 1.f) {
        return;
    }
    frame_pacing::MarkActive();
    // the first frame shows the start: the time spent on building the widget is not a part of its animation.
    // The first draw is often slow too (images, text layout), so a step is never longer than two frames.
    widget.m_open = widget.m_open == 0.f ? 0.001f : Approach(widget.m_open, 1.f, std::min(s_frame_dt, 1.f / 30.f), 20.f, 0.01f);
    const float rest = 1.f - widget.m_open;

    switch (widget.GetOpenStyle()) {
        case Widget::OpenStyle::None:
            return;
        case Widget::OpenStyle::Page:
            // no fade: a page is opaque and nothing is drawn under it
            s_page_offset = rest * 16.f;
            nvgTranslate(vg, 0.f, s_page_offset);
            return;
        case Widget::OpenStyle::Dialog: {
            const float scale = 1.f - 0.035f * rest;
            nvgTranslate(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f + rest * 12.f);
            nvgScale(vg, scale, scale);
            nvgTranslate(vg, -SCREEN_WIDTH / 2.f, -SCREEN_HEIGHT / 2.f);
        } break;
        case Widget::OpenStyle::Bottom:
            nvgTranslate(vg, 0.f, rest * 48.f);
            break;
        case Widget::OpenStyle::Side:
            nvgTranslate(vg, widget.GetX() > 0.f ? rest * 48.f : rest * -48.f, 0.f);
            break;
    }
    nvgGlobalAlpha(vg, widget.m_open);
}

OpenScope::~OpenScope() {
    nvgRestore(m_vg);
    s_page_offset = 0.f;
}

auto PageOffset() -> float {
    return s_page_offset;
}

} // namespace motion
} // namespace sphaira::ui
