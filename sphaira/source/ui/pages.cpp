#include "ui/pages.hpp"
#include "ui/nvg_util.hpp"
#include "frame_pacing.hpp"

#include <algorithm>

namespace sphaira::ui::pages {
namespace {

constexpr float SPEED = 12.f; // in place after 0.3 s

// main thread only
float s_closed{}; // how much of the page that closed last is still there
bool s_moving{};

auto PoseOf(Widget& widget) -> Pose {
    if (widget.GetOpenStyle() != Widget::OpenStyle::Page) {
        return {};
    }
    if (widget.m_open < 1.f) {
        widget.m_open = Step(widget.m_open, 1.f);
        return Upper(widget.m_open);
    }
    return Lower(s_closed);
}

auto IsLight(const Theme* theme) -> bool {
    const auto text = theme->GetColour(ThemeEntryID_TEXT);
    return text.r + text.g + text.b < 1.5f;
}

} // namespace

auto Step(float cur, float target) -> float {
    frame_pacing::MarkActive();
    if (cur == 0.f && target > 0.f) {
        return 0.001f; // the first frame shows the start
    }
    return motion::Approach(cur, target, std::min(motion::FrameDelta(), 1.f / 30.f), SPEED, 0.01f);
}

auto BeginFrame(const Widget* top) -> bool {
    const bool opens = top && top->GetOpenStyle() == Widget::OpenStyle::Page && top->m_open < 1.f;
    if (!top || opens) {
        s_closed = 0.f; // hidden by a box, or another page came in its place
    }
    return s_moving = opens || s_closed > 0.f;
}

auto Moving() -> bool {
    return s_moving;
}

void Closed(const Widget& widget) {
    if (widget.GetOpenStyle() == Widget::OpenStyle::Page && !widget.IsHidden() && !widget.IsMinimized()) {
        s_closed = std::max(s_closed, widget.m_open); // several can go at once
    }
}

void DrawClosed(NVGcontext* vg, Theme* theme) {
    if (s_closed > 0.f) {
        const Scope scope{vg, Upper(s_closed)};
        DrawSheet(vg, theme, 1);
        s_closed = Step(s_closed, 0.f);
    }
}

void DrawSheet(NVGcontext* vg, const Theme* theme, size_t levels) {
    if (!levels) {
        return;
    }
    const bool light = IsLight(theme);
    const auto path = [vg](const Sheet& s, float in = 0.f) {
        nvgBeginPath(vg);
        nvgRoundedRect(vg, s.x + in, s.y + in, s.w - 2.f * in, s.h, SHEET_RADIUS - in);
    };
    const auto sheet = SheetAt(0);

    // the lower level around the sheet lies in its shadow
    nvgBeginPath(vg);
    nvgRect(vg, -100.f, -100.f, SCREEN_WIDTH + 200.f, SCREEN_HEIGHT + 200.f);
    nvgRoundedRect(vg, sheet.x, sheet.y, sheet.w, sheet.h, SHEET_RADIUS);
    nvgPathWinding(vg, NVG_HOLE);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, light ? 50 : 120));
    nvgFill(vg);

    // the glass: light falls on it from above
    path(sheet);
    nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, sheet.y, 0.f, 300.f,
        nvgRGBA(255, 255, 255, light ? 150 : 24), nvgRGBA(255, 255, 255, light ? 70 : 9)));
    nvgFill(vg);

    nvgStrokeWidth(vg, 1.5f);
    path(sheet, 0.75f);
    nvgStrokeColor(vg, light ? nvgRGBA(255, 255, 255, 230) : nvgRGBA(255, 255, 255, 64));
    nvgStroke(vg);
    if (levels > 1) {
        path(SheetAt(1), 0.75f);
        nvgStrokeColor(vg, light ? nvgRGBA(255, 255, 255, 140) : nvgRGBA(255, 255, 255, 40));
        nvgStroke(vg);
    }
}

Scope::Scope(NVGcontext* vg, Widget& widget) : Scope{vg, PoseOf(widget)} {}

Scope::Scope(NVGcontext* vg, const Pose& pose) : m_fade{vg, pose.alpha} {
    nvgTranslate(vg, SCREEN_WIDTH / 2.f + pose.x, SCREEN_HEIGHT / 2.f + pose.y);
    nvgScale(vg, pose.scale, pose.scale);
    nvgTranslate(vg, -SCREEN_WIDTH / 2.f, -SCREEN_HEIGHT / 2.f);
}

} // namespace sphaira::ui::pages
