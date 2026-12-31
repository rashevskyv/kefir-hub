// The Onyx theme: radii, the focus ring and the motion of Onyx Shell.
// Ported from Onyx Shell (GPLv3): https://github.com/dmhol/onyxshell by Uzu, fork https://github.com/rashevskyv/onyxshell.
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_cursor_s2.hpp"
#include "ui/onyx_layout.hpp"
#include "ui/file_icon.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/widget.hpp"
#include "frame_pacing.hpp"
#include "log.hpp"

#include <switch.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>

namespace sphaira::ui {
namespace {

constexpr float RADIUS_CARD = 12.f;
constexpr float RADIUS_SHEET = 20.f;
constexpr float RADIUS_DIALOG = 28.f;
constexpr float TAB_PAD = 5.f;
constexpr const char* ONYX_THEME_INI = "sdmc:/config/onyxshell/theme.ini";

// main thread only: everything here runs inside App::Draw
u64 s_frame_ns{};
float s_frame_dt{};
float s_ring_scale{1.f};
float s_focus_lift{1.f};
motion::Cursor* s_cursor{}; // scoped to the focused list item on the UI thread
float s_alpha{1.f}; // of the innermost motion::Fade
float s_hint_idle{}, s_hint_alpha{1.f};
bool s_onyx{};
int s_font{-1}, s_font_bold{-1};
// how visible each image is. An id is never used twice, so an entry is a few bytes for each icon seen since the start
std::unordered_map<int, float> s_image_seen;

// the dialog that closed last: only where it was, the widget itself is gone
struct {
    Vec4 pos{};
    Widget::OpenStyle style{};
    float shown{};
    bool blocks{}; // it hid the page under it
} s_closed;

// moves what is drawn next away from its place. rest: 1 = as far as it starts from, 0 = in its place
void Place(NVGcontext* vg, Widget::OpenStyle style, float x, float rest) {
    if (style == Widget::OpenStyle::Dialog) {
        const float scale = 1.f - 0.035f * rest;
        nvgTranslate(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f + rest * 12.f);
        nvgScale(vg, scale, scale);
        nvgTranslate(vg, -SCREEN_WIDTH / 2.f, -SCREEN_HEIGHT / 2.f);
    } else if (style == Widget::OpenStyle::Bottom) {
        nvgTranslate(vg, 0.f, rest * 48.f);
    } else if (style == Widget::OpenStyle::Side) {
        nvgTranslate(vg, x > 0.f ? rest * 48.f : rest * -48.f, 0.f);
    }
}

auto FromHex(unsigned hex, float alpha = 1.f) -> NVGcolor {
    return nvgRGBAf(float((hex >> 16) & 255) / 255.f, float((hex >> 8) & 255) / 255.f, float(hex & 255) / 255.f, alpha);
}

} // namespace

namespace gfx {

bool isOnyx() {
    return s_onyx;
}

void loadOnyxFonts(NVGcontext* vg) {
    s_font = nvgCreateFont(vg, "Onest", "romfs:/fonts/onest-medium.ttf");
    s_font_bold = nvgCreateFont(vg, "OnestSemiBold", "romfs:/fonts/onest-semibold.ttf");
    if (s_font < 0 || s_font_bold < 0) {
        log_write("failed to load the Onest font\n");
    }
}

void addOnyxFallback(NVGcontext* vg, int font) {
    for (const auto base : {s_font, s_font_bold}) {
        if (base >= 0 && font >= 0) {
            nvgAddFallbackFontId(vg, base, font);
        }
    }
}

void useThemeFont(NVGcontext* vg, const Theme& theme) {
    s_onyx = theme.onyx;
    nvgFontFaceId(vg, s_onyx && s_font >= 0 ? s_font : 0); // 0: the system font, created first
}

bool useBoldFont(NVGcontext* vg, bool bold) {
    if (!s_onyx || s_font < 0 || s_font_bold < 0) {
        return false;
    }
    nvgFontFaceId(vg, bold ? s_font_bold : s_font);
    return true;
}

auto fitText(NVGcontext* vg, const std::string& text, float w) -> std::string {
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE); // the positions below start at 0
    float bounds[4];
    nvgTextBounds(vg, 0.f, 0.f, text.c_str(), nullptr, bounds);
    if (bounds[2] <= w + 0.5f) { // the right edge of the last letter, as the callers measure it
        return text;
    }
    constexpr const char* DOTS = "…";
    const float room = w - nvgTextBounds(vg, 0.f, 0.f, DOTS, nullptr, nullptr);
    NVGglyphPosition glyphs[128];
    const int count = nvgTextGlyphPositions(vg, 0.f, 0.f, text.c_str(), nullptr, glyphs, int(std::size(glyphs)));
    int fits = 0;
    while (fits < count && glyphs[fits].maxx <= room) {
        fits++;
    }
    if (fits == count) {
        return text; // longer than the buffer, never as narrow as a column
    }
    return text.substr(0, size_t(glyphs[fits].str - text.c_str())) + DOTS;
}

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

void drawChromeLine(NVGcontext* vg, const Theme* theme, float x, float y, float w, ThemeEntryID id) {
    if (!theme->onyx) {
        drawRect(vg, x, y, w, 1.f, theme->GetColour(id));
    }
}

bool drawCursorOnyx(NVGcontext* vg, const Theme* theme, float size, const Vec4& v, float radius) {
    if (!theme->onyx) {
        return false;
    }

    const float side = std::min(v.w, v.h);
    // a thin outline (size 1-2) has no gap. Rows sit 2 px apart: a wide gap would cover the neighbours.
    const float gap = size < 3.f ? 0.f : side < 90.f ? 2.f : 4.f;
    const float pop = (side + 2.f * (gap + size)) * (s_ring_scale - 1.f) / 2.f;
    const float in = gap + pop, dark = in + size / 2.f;
    const float ring_radius = std::max(2.f, radius + in);

    // the dark gap between the item and the ring, it ends under the middle of the ring. Hollow: the item is glass.
    nvgBeginPath(vg);
    nvgRoundedRect(vg, v.x - dark, v.y - dark, v.w + dark * 2.f, v.h + dark * 2.f, ring_radius + size / 2.f);
    nvgRoundedRect(vg, v.x + 0.5f, v.y + 0.5f, v.w - 1.f, v.h - 1.f, radius);
    nvgPathWinding(vg, NVG_HOLE);
    nvgFillColor(vg, nvgRGB(12, 12, 12));
    nvgFill(vg);
    drawWheelRing(vg, size, {v.x - in, v.y - in, v.w + in * 2.f, v.h + in * 2.f}, ring_radius);
    return true;
}

auto tabBody(const Vec4& bar, s64 count) -> Vec4 {
    if (!s_onyx || count <= 0) {
        return bar;
    }
    constexpr float KEYS = 48.f; // for the L and R beside the capsule
    const float gaps = TAB_GAP * float(count - 1);
    const float w = std::min(210.f, (bar.w - (KEYS + TAB_PAD) * 2.f - gaps) / float(count)) * float(count) + gaps;
    return {bar.x + (bar.w - w) / 2.f, bar.y + TAB_PAD, w, bar.h - TAB_PAD * 2.f};
}

void drawTabCapsule(NVGcontext* vg, const Theme* theme, const Vec4& body, const char* const* labels, s64 count, s64 selected) {
    // where the light pill is, in tabs. Another tab bar starts with it in place.
    static struct { float x{}, y{}; s64 count{}; motion::Spring at{}; } s_pill;
    const float target = float(selected);
    if (s_pill.x != body.x || s_pill.y != body.y || s_pill.count != count) {
        s_pill = {body.x, body.y, count, {target, 0.f}};
    }
    if (!s_pill.at.Settled(target)) {
        frame_pacing::MarkActive();
        s_pill.at.Step(target, s_frame_dt, 5.f, 0.85f);
    }

    const Vec4 capsule{body.x - TAB_PAD, body.y - TAB_PAD, body.w + TAB_PAD * 2.f, body.h + TAB_PAD * 2.f};
    const float w = (body.w - TAB_GAP * float(count - 1)) / float(count);
    const float cy = body.y + body.h / 2.f;
    drawRect(vg, capsule, nvgRGBA(0, 0, 0, 175), capsule.h / 2.f);
    if (selected >= 0) {
        drawRect(vg, body.x + s_pill.at.x * (w + TAB_GAP), body.y, w, body.h, nvgRGBA(255, 255, 255, 40), body.h / 2.f);
    }

    for (s64 i = 0; i < count; i++) {
        // the text lights up as the pill comes under it
        const float lit = std::clamp(1.f - std::fabs(s_pill.at.x - float(i)), 0.f, 1.f);
        const auto colour = nvgLerpRGBA(disabledColour(theme), theme->GetColour(ThemeEntryID_TEXT), lit);
        float size = 18.f;
        useBoldFont(vg, true);
        for (fontSize(vg, size); size > 8.f && nvgTextBounds(vg, 0.f, 0.f, labels[i], nullptr, nullptr) > w - 16.f; fontSize(vg, size)) {
            size -= 1.f;
        }
        useBoldFont(vg, false);
        drawTextBold(vg, body.x + float(i) * (w + TAB_GAP) + w / 2.f, cy, size, colour, labels[i], NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }

    const auto key = [&](float x, Button button, bool usable) {
        drawText(vg, x, cy, 26.f, usable ? theme->GetColour(ThemeEntryID_TEXT_INFO) : nvgRGB(90, 90, 90), getButton(button), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    };
    key(capsule.x - 26.f, Button::L, selected > 0);
    key(capsule.x + capsule.w + 26.f, Button::R, selected + 1 < count);
}

auto drawStatusRow(NVGcontext* vg, const Theme* theme, float right, float cy, const StatusRow& s) -> float {
    const auto ink = theme->GetColour(ThemeEntryID_TEXT);
    constexpr auto RIGHT = NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE;

    // the battery of the HOME Menu: 54 x 32 units, 18 px high
    constexpr float K = 18.f / 32.f;
    float x = right - 54.f * K;
    const float top = cy - 9.f;
    nvgBeginPath(vg);
    nvgRoundedRect(vg, x + 2.f * K, top + 2.f * K, 44.f * K, 28.f * K, 3.f * K);
    nvgStrokeColor(vg, ink);
    nvgStrokeWidth(vg, 4.f * K);
    nvgStroke(vg);
    drawRectVarying(vg, {x + 48.f * K, top + 10.f * K, 6.f * K, 12.f * K}, ink, 0.f, 2.f * K, 2.f * K, 0.f);
    const auto level = s.charging ? FromHex(0x5ccf5a) : s.battery <= 15 ? theme->GetColour(ThemeEntryID_ERROR) : ink;
    drawRect(vg, x + 8.f * K, top + 8.f * K, 32.f * K * std::clamp(float(s.battery) / 100.f, 0.1f, 1.f), 16.f * K, level, 2.f * K);

    x -= 10.f;
    nvgFontSize(vg, 14.f); // the sign stays smaller than its number
    nvgTextAlign(vg, RIGHT);
    nvgFillColor(vg, ink);
    nvgText(vg, x, cy + 1.5f, "%", nullptr);
    x -= nvgTextBounds(vg, 0.f, 0.f, "%", nullptr, nullptr) + 1.f;
    char text[8];
    std::snprintf(text, sizeof(text), "%u", s.battery);
    drawText(vg, x, cy, 18.f, ink, text, RIGHT);

    // the clock and the Wi-Fi stay in place while the digits of the battery change
    x = right - 54.f * K - 10.f - 48.f - 14.f;
    if (s.wifi >= 0) {
        const float cx = x - 12.f, base = cy + 8.f;
        nvgLineCap(vg, NVG_BUTT);
        for (int bar = 0; bar < 3; bar++) {
            const auto colour = bar < s.wifi ? ink : nvgTransRGBA(ink, 70);
            nvgBeginPath(vg);
            if (bar == 0) {
                nvgMoveTo(vg, cx, base);
                nvgArc(vg, cx, base, 5.5f, -NVG_PI * 0.75f, -NVG_PI * 0.25f, NVG_CW);
                nvgFillColor(vg, colour);
                nvgFill(vg);
            } else {
                nvgArc(vg, cx, base, 3.f + 6.f * float(bar), -NVG_PI * 0.75f, -NVG_PI * 0.25f, NVG_CW);
                nvgStrokeColor(vg, colour);
                nvgStrokeWidth(vg, 2.6f);
                nvgStroke(vg);
            }
        }
        x -= 24.f + 14.f;
    }

    drawTextBold(vg, x, cy, 20.f, ink, s.clock, RIGHT);
    return x - (std::char_traits<char>::length(s.clock) > 5 ? 98.f : 62.f);
}

void drawTileShadow(NVGcontext* vg, const Vec4& v) {
    const float drop = 14.f * s_focus_lift;
    const auto shadow = nvgBoxGradient(vg, v.x, v.y + drop, v.w, v.h, RADIUS_CARD, 30.f, nvgRGBA(0, 0, 0, u8(170.f * s_focus_lift)), nvgRGBA(0, 0, 0, 0));
    drawRect(vg, {v.x - 30.f, v.y - 30.f + drop, v.w + 60.f, v.h + 60.f}, shadow);
}

void drawTileName(NVGcontext* vg, const Theme* theme, ScrollingText& scroll, const Vec4& v, bool selected, const char* name) {
    constexpr float SIZE = 18.f;
    const float cx = v.x + v.w / 2.f, y = v.y + v.h + 24.f;
    const float room = selected ? v.w + 30.f : v.w;
    auto colour = theme->GetColour(selected ? ThemeEntryID_TEXT : ThemeEntryID_TEXT_INFO);

    useBoldFont(vg, true);
    fontSize(vg, SIZE);
    const bool fits = nvgTextBounds(vg, 0.f, 0.f, name, nullptr, nullptr) <= room;
    const auto shown = fits || selected ? std::string{name} : fitText(vg, name, room);
    // the tile under the cursor has two lines for a long name; the second one scrolls what is still left
    NVGtextRow row{};
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
    const bool two = selected && !fits && nvgTextBreakLines(vg, name, nullptr, room, &row, 1) == 1 && row.next && *row.next;
    const bool rest_fits = two && nvgTextBounds(vg, 0.f, 0.f, row.next, nullptr, nullptr) <= room;
    useBoldFont(vg, false);

    const motion::Fade fade{vg, selected ? s_focus_lift : 1.f};
    constexpr auto MID = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    if (two) {
        drawTextBold(vg, cx, y - 8.f, SIZE, colour, std::string{row.start, row.end}.c_str(), MID);
    }
    const char* last = two ? row.next : name;
    const float last_y = two ? y + 11.f : y;
    if (fits || !selected) {
        drawTextBold(vg, cx, y, SIZE, colour, shown.c_str(), MID);
    } else if (rest_fits) {
        drawTextBold(vg, cx, last_y, SIZE, colour, last, MID);
    } else {
        scroll.Draw(vg, true, cx - room / 2.f, last_y, room, SIZE, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, colour, last, true);
    }
}

auto cardPicture(const Theme* theme, const Vec4& v) -> Vec4 {
    return theme->onyx ? Vec4{v.x + 12.f, v.y + 12.f, v.h - 24.f, v.h - 24.f} : Vec4{v.x + 20.f, v.y + 20.f, 115.f, 115.f};
}

void drawToolIcon(NVGcontext* vg, const Theme* theme, const Vec4& v, VectorIcon icon) {
    const float size = v.w * 0.82f;
    const auto colour = theme->onyx ? file_icon::TypeColour(theme, ThemeEntryID_ICON_FOLDER) : nvgRGB(53, 221, 220);
    drawVectorIcon(vg, v.x + (v.w - size) / 2.f, v.y + (v.h - size) / 2.f, size, icon, colour);
}

void drawCardTexts(NVGcontext* vg, const Vec4& v, std::initializer_list<CardText> texts) {
    constexpr float GAP = 6.f;
    const float x = v.x + v.h + 2.f, w = v.x + v.w - 14.f - x;
    // the first round measures the block, the second one draws it
    float y = 0.f;
    for (const bool draw : {false, true}) {
        for (const auto& t : texts) {
            if (t.text.empty()) {
                continue;
            }
            float b[4]{};
            fontSize(vg, t.size);
            nvgTextLineHeight(vg, 1.f);
            nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
            nvgTextBoxBounds(vg, x, 0.f, w, t.text.c_str(), nullptr, b);
            if (draw) {
                drawTextBox(vg, x, y, t.size, w, t.colour, t.text.c_str());
            }
            y += b[3] - b[1] + GAP;
        }
        y = v.y + (v.h - (y - GAP)) / 2.f;
    }
}

void drawToggle(NVGcontext* vg, const Theme* theme, float x, float cy, bool on, bool focused) {
    // only the value under the cursor can change: one knob is enough, it belongs to the place it is drawn at
    static struct { float x{}, cy{}, at{}; } s_knob;
    const float target = on ? 1.f : 0.f;
    float at = target;
    if (focused) {
        if (s_knob.x != x || s_knob.cy != cy) {
            s_knob = {x, cy, target};
        }
        if (s_knob.at != target) {
            frame_pacing::MarkActive();
            s_knob.at = motion::Approach(s_knob.at, target, s_frame_dt, 18.f, 0.01f);
        }
        at = s_knob.at;
    }

    constexpr float W = 46.f, H = 28.f, KNOB = 11.f;
    const float left = x - W;
    drawRect(vg, left, cy - H / 2.f, W, H, nvgLerpRGBA(theme->GetColour(ThemeEntryID_PROGRESSBAR_BACKGROUND), theme->GetColour(ThemeEntryID_HIGHLIGHT_1), at), H / 2.f);
    nvgBeginPath(vg);
    nvgCircle(vg, left + H / 2.f + at * (W - H), cy, KNOB);
    nvgFillColor(vg, theme->GetColour(ThemeEntryID_TEXT));
    nvgFill(vg);
}

auto imageFade(int image) -> float {
    if (!s_onyx || image <= 0) {
        return 1.f;
    }
    auto& at = s_image_seen[image];
    if (at < 1.f) {
        frame_pacing::MarkActive();
        at = std::min(1.f, at + std::min(s_frame_dt, 1.f / 30.f) / 0.22f);
    }
    return at;
}

void imageReady(int image) {
    if (image > 0) {
        s_image_seen[image] = 1.f;
    }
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

FocusScope::FocusScope(NVGcontext* vg, const Focus& focus, Cursor& cursor, const Vec4& v) : m_vg{vg}, m_old_cursor{s_cursor} {
    s_cursor = &cursor;
    s_ring_scale = focus.ring.x;
    s_focus_lift = focus.lift;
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
    s_cursor = m_old_cursor;
    s_ring_scale = 1.f;
    s_focus_lift = 1.f;
}

auto OutlineRect(const Vec4& target) -> Vec4 {
    if (!s_cursor) return target;
    s_cursor->Step(target.x, target.y, target.w, target.h, s_frame_dt);
    if (!s_cursor->Settled(target.x, target.y, target.w, target.h)) frame_pacing::MarkActive();
    return {s_cursor->x.x, s_cursor->y.x, std::max(1.f, s_cursor->w.x), std::max(1.f, s_cursor->h.x)};
}

CursorScope::CursorScope(Cursor& cursor) : m_old_cursor{s_cursor} { s_cursor = &cursor; }
CursorScope::~CursorScope() { s_cursor = m_old_cursor; }

auto FocusLift() -> float {
    return s_focus_lift;
}

Fade::Fade(NVGcontext* vg, float alpha) : m_vg{vg}, m_old{s_alpha} {
    s_alpha *= alpha;
    nvgSave(vg);
    nvgGlobalAlpha(vg, s_alpha);
}

Fade::~Fade() {
    nvgRestore(m_vg);
    s_alpha = m_old;
}

void Recolour::Set(ThemeEntryID id, const NVGcolor& colour) {
    if (m_count < std::size(m_old)) {
        m_old[m_count++] = {id, m_theme->elements[id].colour};
        m_theme->elements[id].colour = colour;
    }
}

Recolour::~Recolour() {
    while (m_count) {
        const auto& [id, colour] = m_old[--m_count];
        m_theme->elements[id].colour = colour;
    }
}

ItemScope::ItemScope(NVGcontext* vg, Theme* theme, const Vec4& v, const Vec4& view, Kind kind, bool focused)
: m_fade{vg, theme->onyx && !focused ? EdgeFade(v.y, v.h, view.y, view.y + view.h) : 1.f}, m_colours{theme} {
    if (!theme->onyx) {
        return;
    }
    if (focused) {
        // the ring and the lighter card say it, the text stays white
        m_colours.Set(ThemeEntryID_TEXT_SELECTED, theme->GetColour(ThemeEntryID_TEXT));
    }
    if (kind != Tile) {
        m_colours.Set(ThemeEntryID_LINE_SEPARATOR, NVGcolor{});
    }
    if (kind == Card) {
        // under the cursor the card gives way to the cursor's fill as that one darkens in
        if (!focused || s_focus_lift < 1.f) {
            auto card = theme->GetColour(ThemeEntryID_GRID);
            card.a *= focused ? 1.f - s_focus_lift : 1.f;
            gfx::drawRect(vg, v, card, RADIUS_CARD);
        }
        m_colours.Set(ThemeEntryID_GRID, NVGcolor{}); // some menus draw this card themselves
    }
}

OpenScope::OpenScope(NVGcontext* vg, Theme* theme, Widget& widget) : m_vg{vg}, m_alpha{s_alpha}, m_colours{theme} {
    nvgSave(vg);
    const auto style = widget.GetOpenStyle();
    if (theme->onyx && (style == Widget::OpenStyle::Dialog || style == Widget::OpenStyle::Bottom || style == Widget::OpenStyle::Side)) {
        m_colours.Set(ThemeEntryID_GRID, FromHex(0x3d3d3d));
        m_colours.Set(ThemeEntryID_SELECTED_BACKGROUND, FromHex(0x4a4a4a));
    }
    if (widget.m_open >= 1.f || style == Widget::OpenStyle::Page) { // a page: ui/pages.hpp
        return;
    }
    frame_pacing::MarkActive();
    // the first frame shows the start: the time spent on building the widget is not a part of its animation.
    // The first draw is often slow too (images, text layout), so a step is never longer than two frames.
    widget.m_open = widget.m_open == 0.f ? 0.001f : Approach(widget.m_open, 1.f, std::min(s_frame_dt, 1.f / 30.f), 20.f, 0.01f);
    const float rest = 1.f - widget.m_open;

    if (style == Widget::OpenStyle::None) {
        return;
    }
    Place(vg, style, widget.GetX(), rest);
    s_alpha *= widget.m_open;
    nvgGlobalAlpha(vg, s_alpha);
}

OpenScope::~OpenScope() {
    nvgRestore(m_vg);
    s_alpha = m_alpha;
}

void Closed(const Widget& widget) {
    s_closed = {widget.GetPos(), widget.GetOpenStyle(), widget.IsMinimized() || widget.IsHidden() ? 0.f : widget.m_open, widget.BlocksDrawUnder()};
}

void Revealed(Widget& widget) {
    // one progress box right after another (the check of each save before a bulk restore): the new one goes on from where
    // the old one was. An animation for each of them flashed the whole screen.
    if (s_closed.blocks && widget.BlocksDrawUnder() && widget.m_open == 0.f) {
        widget.m_open = s_closed.shown;
        s_closed.shown = 0.f;
    }
}

void DrawClosed(NVGcontext* vg, const Theme* theme) {
    const auto& [pos, style, shown, blocks] = s_closed;
    if (!theme->onyx || shown <= 0.f || style == Widget::OpenStyle::None || style == Widget::OpenStyle::Page) {
        return;
    }
    frame_pacing::MarkActive();
    s_closed.shown = Approach(shown, 0.f, std::min(s_frame_dt, 1.f / 30.f), 20.f, 0.02f);
    const Fade fade{vg, shown};
    Place(vg, style, pos.x, 1.f - shown);
    if (style != Widget::OpenStyle::Side) {
        gfx::dimBackground(vg);
    }
    if (pos.w < SCREEN_WIDTH || pos.h < SCREEN_HEIGHT) { // some boxes keep the whole screen as their place
        if (style == Widget::OpenStyle::Dialog) {
            gfx::drawDialog(vg, theme, pos, 0.f);
        } else {
            gfx::drawSheet(vg, theme, pos, style == Widget::OpenStyle::Side ? ThemeEntryID_SIDEBAR : ThemeEntryID_POPUP);
        }
    }
}

auto HintFade(bool input) -> float {
    if (!s_onyx || DOCS_DEMO) {
        return 1.f;
    }
    s_hint_idle = input ? 0.f : s_hint_idle + s_frame_dt;
    const bool show = s_hint_idle < 3.5f;
    if (s_hint_alpha != (show ? 1.f : 0.f)) {
        frame_pacing::MarkActive();
        s_hint_alpha = Approach(s_hint_alpha, show ? 1.f : 0.f, s_frame_dt, show ? 14.f : 6.f, 0.01f);
    }
    return s_hint_alpha;
}

} // namespace motion
} // namespace sphaira::ui
