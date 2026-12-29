#include "ui/pages.hpp"
#include "ui/menus/menu_base.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"
#include "ui/offscreen.hpp"
#include "ui/page_pose.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace sphaira::ui::pages {
namespace {

constexpr float SECS = 0.36f;
constexpr float DIM = 0.5f; // the page next to the glass loses this much of its light
constexpr int STRIPS = 96;  // of a page in the flight, each of them is flat
constexpr int FROST_W = 320, FROST_H = 180;
constexpr float STRIP_W = 64.f; // the part of the lower page that is in sight at rest, a little wider than SIDE

// one level that lies over another one
struct Level {
    Widget* page{};                 // a page of the stack, or
    const menu::MenuBase* folder{}; // the menu that shows a folder
    int frost{};                    // the lower level, blurred
    int strip{};                    // its left side, sharp
    DrawFunc redraw{};              // the level under a folder
};

struct Flight {
    Level level; // it owns the pictures of a level that closes; the ones of an open level belong to s_levels
    float t{};   // 0 = the glass is away
    int frames{};
    bool on{}, closing{};
    bool fresh{}; // the second page has no picture yet
};

enum class Picture { None, Lower, Upper };

// main thread only
std::vector<Level> s_levels;
Flight s_flight;
int s_lower{}, s_upper{}; // as large as the screen, made once
int s_small{};
Picture s_picture{};
bool s_refresh{};

void Free(int& image) {
    if (image) {
        nvgDeleteImage(App::GetVg(), std::exchange(image, 0));
    }
}

void Free(Level& level) {
    Free(level.frost);
    Free(level.strip);
}

void Finish() {
    if (s_flight.on && s_flight.closing) {
        Free(s_flight.level);
    }
    s_flight = {};
}

auto DrawOf(Widget& widget) -> DrawFunc {
    return [&widget](NVGcontext* vg, Theme* theme) { widget.Draw(vg, theme); };
}

void Quad(NVGcontext* vg, float x, float y, float w, float h, int image, float alpha) {
    nvgBeginPath(vg);
    nvgRect(vg, x, y, w, h);
    nvgFillPaint(vg, nvgImagePattern(vg, x, y, w, h, 0.f, image, alpha));
    nvgFill(vg);
}

// a page as it is on the screen
auto Take(int& image, Picture picture, const DrawFunc& draw) -> bool {
    const int w = std::lround(SCREEN_WIDTH * offscreen::Scale()), h = std::lround(SCREEN_HEIGHT * offscreen::Scale());
    int image_w{}, image_h{};
    if (image) {
        nvgImageSize(App::GetVg(), image, &image_w, &image_h);
    }
    if (image_w != w || image_h != h) { // the first one, or the console went into its dock
        Free(image);
        image = offscreen::Create(w, h);
    }
    s_picture = picture;
    const bool ok = offscreen::Draw(image, SCREEN_WIDTH, SCREEN_HEIGHT, [&draw](NVGcontext* vg) {
        draw(vg, &App::GetApp()->m_theme);
    });
    s_picture = Picture::None;
    return ok;
}

// nine copies next to each other. The step is in units of the page.
auto Smear(int to, int from, float dx, float dy, float x = 0.f) -> bool {
    return offscreen::Draw(to, SCREEN_WIDTH, SCREEN_HEIGHT, [=](NVGcontext* vg) {
        nvgGlobalCompositeBlendFunc(vg, NVG_ONE, NVG_ONE);
        nvgShapeAntiAlias(vg, 0);
        for (int i = -4; i <= 4; i++) {
            nvgBeginPath(vg);
            nvgRect(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT);
            nvgFillPaint(vg, nvgImagePattern(vg, x + i * dx, i * dy, SCREEN_WIDTH, SCREEN_HEIGHT, 0.f, from, 1.f / 9.f));
            nvgFill(vg);
        }
    });
}

// from the picture of the lower page, as it stands when the glass is at rest
auto MakeGlass(Level& level) -> bool {
    constexpr float STEP = 7.f;
    if (!s_small) {
        s_small = offscreen::Create(FROST_W, FROST_H);
    }
    if (!level.frost) {
        level.frost = offscreen::Create(FROST_W, FROST_H);
        level.strip = offscreen::Create(std::lround(STRIP_W * offscreen::Scale()), std::lround(SCREEN_HEIGHT * offscreen::Scale()));
    }
    // twice: one box looks like a box
    return Smear(s_small, s_lower, STEP, 0.f, -SHIFT) && Smear(level.frost, s_small, 0.f, STEP)
        && Smear(s_small, level.frost, STEP, 0.f) && Smear(level.frost, s_small, 0.f, STEP)
        && offscreen::Draw(level.strip, STRIP_W, SCREEN_HEIGHT, [](NVGcontext* vg) {
            nvgShapeAntiAlias(vg, 0);
            Quad(vg, -SHIFT, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, s_lower, 1.f);
        });
}

// draw: the level under the new one, that is still on screen
void Open(Level level, const DrawFunc& draw, bool fly) {
    Finish();
    if (!Take(s_lower, Picture::Lower, draw) || !MakeGlass(level)) {
        Free(level);
        return; // no memory: the level shows at once, without glass
    }
    s_levels.emplace_back(level);
    if (fly) {
        s_flight = {.level = std::move(level), .on = true, .fresh = true};
    }
}

// draw: the level that goes, it is still on screen
void Close(Level level, const DrawFunc& draw) {
    if (s_flight.on && !s_flight.closing && s_flight.level.frost == level.frost) {
        s_flight.closing = true; // back from where it is
        if (s_flight.fresh) {
            Finish();
        }
        return;
    }
    if (s_flight.on && s_flight.closing && s_flight.fresh) { // several go at once: the first one was on screen
        Free(s_flight.level);
        s_flight.level = std::move(level);
        return;
    }
    Finish();
    if (!Take(s_upper, Picture::Upper, draw)) {
        Free(level);
        return;
    }
    s_flight = {.level = std::move(level), .t = 1.f, .on = true, .closing = true, .fresh = true};
}

// a page of the flight, painted in flat strips. right: nothing of it is seen past this line.
void Warp(NVGcontext* vg, int image, const Pose& pose, float alpha, float right) {
    constexpr float W = SCREEN_WIDTH / STRIPS;
    nvgSave(vg);
    nvgShapeAntiAlias(vg, 0);
    for (int i = 0; i < STRIPS; i++) {
        const float x = i * W;
        const float x0 = Project(pose, x, 0.f).x, x1 = Project(pose, x + W, 0.f).x;
        if (std::max(x0, x1) < 0.f || std::min(x0, x1) > right) {
            continue;
        }
        const float a = (x1 - x0) / W, k = FOCAL / Depth(pose, x + W / 2.f);
        nvgSave(vg);
        nvgTransform(vg, a, 0.f, 0.f, k, x0 - a * x, MID_Y + k * (pose.y - MID_Y));
        nvgBeginPath(vg);
        nvgRect(vg, x, 0.f, W, SCREEN_HEIGHT);
        nvgFillPaint(vg, nvgImagePattern(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, 0.f, image, alpha));
        nvgFill(vg);
        nvgRestore(vg);
    }
    nvgRestore(vg);
}

void GlassPath(NVGcontext* vg, const Pose& pose) {
    constexpr float RIGHT = 1340.f, TOP = -40.f, BOTTOM = 760.f;
    const Point corners[]{Project(pose, SIDE, TOP), Project(pose, RIGHT, TOP), Project(pose, RIGHT, BOTTOM), Project(pose, SIDE, BOTTOM)};
    nvgBeginPath(vg);
    nvgMoveTo(vg, corners[0].x, corners[0].y);
    for (int i = 1; i < 4; i++) {
        nvgLineTo(vg, corners[i].x, corners[i].y);
    }
    nvgClosePath(vg);
}

// a band over the whole height that goes from one colour to the other
void Band(NVGcontext* vg, float x, float w, NVGcolor from, NVGcolor to) {
    nvgBeginPath(vg);
    nvgRect(vg, x, 0.f, w, SCREEN_HEIGHT);
    nvgFillPaint(vg, nvgLinearGradient(vg, x, 0.f, x + w, 0.f, from, to));
    nvgFill(vg);
}

auto IsLight(const Theme* theme) -> bool {
    const auto text = theme->GetColour(ThemeEntryID_TEXT);
    return text.r + text.g + text.b < 1.5f;
}

// the thickness of the glass: its left side, t wide, up to the front edge
void DrawSide(NVGcontext* vg, float edge, float t, int frost, float shown, bool light) {
    const float side = edge - t;
    const auto white = [shown](int a) { return nvgRGBA(226, 240, 255, a * shown); };
    const auto black = [shown](int a) { return nvgRGBA(0, 0, 0, a * shown); };
    Band(vg, side - 26.f, 26.f, black(0), black(light ? 70 : 150)); // its shadow on the page under it
    nvgBeginPath(vg); // the page bent by the glass
    nvgRect(vg, side, 0.f, t, SCREEN_HEIGHT);
    nvgFillPaint(vg, nvgImagePattern(vg, t * 2.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, 0.f, frost, shown));
    nvgFill(vg);
    Band(vg, side, t, white(light ? 190 : 96), white(light ? 90 : 30));
    Band(vg, side, 1.5f, white(120), white(120));
    Band(vg, edge - 2.f, 2.f, white(215), white(215));
    Band(vg, edge, 22.f, light ? black(18) : white(34), light ? black(0) : white(0));
}

// everything but the page on the glass. t: where the flight is, 1 at rest.
void Paint(NVGcontext* vg, const Theme* theme, const Level& level, float t) {
    const bool light = IsLight(theme);
    const float e = Ease(t);
    const auto glass = Glass(e);
    const float edge = Project(glass, SIDE, 0.f).x;
    const float shown = std::min(1.f, e * 2.2f);
    nvgSave(vg);

    if (edge > 0.f) {
        nvgSave(vg);
        nvgIntersectScissor(vg, 0.f, 0.f, std::min(edge, SCREEN_WIDTH), SCREEN_HEIGHT);
        if (t < 1.f) {
            Warp(vg, s_lower, Under(e), 1.f - DIM * e, edge);
        } else {
            Quad(vg, 0.f, 0.f, STRIP_W, SCREEN_HEIGHT, level.strip, 1.f - DIM);
        }
        nvgRestore(vg);
    }

    if (shown > 0.01f && edge < SCREEN_WIDTH) {
        const float pass = 360.f * e * (1.f - e); // thicker while it moves
        GlassPath(vg, glass);
        nvgFillColor(vg, light ? nvgRGBA(255, 255, 255, std::min(255.f, 120.f + pass) * shown) : nvgRGBA(8, 14, 22, (70.f + pass) * shown));
        nvgFill(vg);
        GlassPath(vg, glass);
        nvgFillPaint(vg, nvgImagePattern(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, 0.f, level.frost, 0.6f * shown));
        nvgFill(vg);
        DrawSide(vg, edge, 12.f * std::clamp(FOCAL / Depth(glass, SIDE), 1.f, 2.5f), level.frost, shown, light);

        if (t < 1.f) { // a light runs over the glass
            const float at = 250.f + 1100.f * e;
            const auto on = nvgRGBA(255, 255, 255, 30 * shown), off = nvgRGBA(255, 255, 255, 0);
            for (const float x : {at - 90.f, at}) {
                nvgSave(vg);
                nvgIntersectScissor(vg, x, 0.f, 90.f, SCREEN_HEIGHT);
                GlassPath(vg, glass);
                nvgFillPaint(vg, nvgLinearGradient(vg, x, 0.f, x + 90.f, 0.f, x < at ? off : on, x < at ? on : off));
                nvgFill(vg);
                nvgRestore(vg);
            }
        }
    }
    nvgRestore(vg);
}

} // namespace

void Prepare(std::span<const std::unique_ptr<Widget>> widgets, bool hidden) {
    const bool refresh = std::exchange(s_refresh, false);
    if (refresh) {
        Finish();
        for (auto it = s_levels.begin(); it != s_levels.end();) {
            if (it->folder && (!it->redraw || !Take(s_lower, Picture::Lower, it->redraw) || !MakeGlass(*it))) {
                Free(*it); // the old colours would be wrong
                it = s_levels.erase(it);
            } else {
                it++;
            }
        }
    }

    Widget* top{};
    bool covered{}; // by a box that hides the page
    for (const auto& w : widgets) {
        if (w->IsHidden() || w->IsMinimized()) {
            continue;
        }
        if (!w->IsMenu()) {
            const bool fading = w->GetOpenStyle() == Widget::OpenStyle::Dialog && w->m_open < 1.f;
            covered |= w->BlocksDrawUnder() && !fading;
            continue;
        }
        covered = false;
        if (w->GetOpenStyle() == Widget::OpenStyle::Page && w->m_open < 1.f) {
            w->m_open = 1.f;
            // a view that takes the whole screen (video, picture) is not a level
            if (top && top->WantsChrome() && w->WantsChrome()) {
                Open({.page = w.get()}, DrawOf(*top), true);
            }
        } else if (refresh && top) {
            const auto level = std::ranges::find(s_levels, w.get(), &Level::page);
            if (level != s_levels.end() && Take(s_lower, Picture::Lower, DrawOf(*top))) {
                MakeGlass(*level);
            }
        }
        top = w.get();
    }

    auto& f = s_flight;
    if (!f.on) {
        return;
    }
    if (!top || covered || hidden) {
        Finish();
        return;
    }
    frame_pacing::MarkActive();
    if (f.fresh) {
        const bool ok = f.closing ? Take(s_lower, Picture::Lower, DrawOf(*top)) : Take(s_upper, Picture::Upper, DrawOf(*top));
        // a folder that was not entered from the level above it has no glass of its own yet
        if (!ok || (!f.level.frost && !MakeGlass(f.level))) {
            Finish();
        }
        f.fresh = false;
        return;
    }
    // a slow frame (a page that loads its content) does not eat the flight
    const float step = std::min(motion::FrameDelta(), 1.f / 30.f) / SECS;
    f.t += f.closing ? -step : step;
    if (f.t <= 0.f || f.t >= 1.f) {
        Finish();
    } else if (!f.closing && ++f.frames % 4 == 0) {
        Take(s_upper, Picture::Upper, DrawOf(*top)); // what the page has loaded meanwhile
    }
}

auto Moving() -> bool {
    return s_flight.on;
}

void DrawFlight(NVGcontext* vg, const Theme* theme) {
    Paint(vg, theme, s_flight.level, s_flight.t);
    const float e = Ease(s_flight.t);
    nvgSave(vg);
    nvgIntersectScissor(vg, 0.f, 87.f, SCREEN_WIDTH, 559.f); // it is large while it is near: not over the header and the footer
    Warp(vg, s_upper, Glass(e), std::min(1.f, e * 2.2f), SCREEN_WIDTH);
    nvgRestore(vg);
}

void Closed(Widget& widget) {
    const auto it = std::ranges::find(s_levels, &widget, &Level::page);
    if (it == s_levels.end()) {
        return;
    }
    auto level = std::move(*it);
    s_levels.erase(it);
    if (widget.IsHidden() || widget.IsMinimized()) {
        Free(level);
    } else {
        Close(std::move(level), DrawOf(widget));
    }
}

void OpenFolder(menu::MenuBase& menu, DrawFunc redraw) {
    Open({.folder = &menu, .redraw = std::move(redraw)}, DrawOf(menu), true);
}

void CloseFolder(menu::MenuBase& menu) {
    Level level{.folder = &menu};
    const auto it = std::ranges::find(s_levels.rbegin(), s_levels.rend(), &menu, &Level::folder);
    if (it != s_levels.rend()) {
        level = std::move(*it);
        s_levels.erase(std::next(it).base());
    }
    Close(std::move(level), DrawOf(menu));
}

void SetFolder(menu::MenuBase& menu, DrawFunc redraw) {
    DropFolders(menu);
    const auto draw = redraw;
    Open({.folder = &menu, .redraw = std::move(redraw)}, draw, false);
}

void DropFolders(const menu::MenuBase& menu) {
    if (s_flight.on && s_flight.level.folder == &menu) {
        Finish();
    }
    for (auto it = s_levels.begin(); it != s_levels.end();) {
        if (it->folder == &menu) {
            Free(*it);
            it = s_levels.erase(it);
        } else {
            it++;
        }
    }
}

auto InPicture() -> bool {
    return s_picture != Picture::None;
}

void DrawGlass(NVGcontext* vg, const Theme* theme, const menu::MenuBase& menu) {
    if (s_picture == Picture::Upper) { // the glass flies on its own
        return;
    }
    for (auto it = s_levels.rbegin(); it != s_levels.rend(); it++) {
        if (it->folder ? it->folder == &menu : it->page->GetChromeOwner() == &menu) {
            Paint(vg, theme, *it, 1.f);
            return;
        }
    }
}

void Refresh() {
    s_refresh = true;
}

void Exit() {
    Finish();
    for (auto& level : s_levels) {
        Free(level);
    }
    s_levels.clear();
    for (auto* image : {&s_lower, &s_upper, &s_small}) {
        Free(*image);
    }
    offscreen::Exit();
}

} // namespace sphaira::ui::pages
