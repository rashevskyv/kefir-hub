#include "ui/menus/video_osd.hpp"
#include "ui/nvg_util.hpp"
#include "i18n.hpp"

#include <algorithm>
#include <cstdio>

namespace sphaira::ui::menu::video {
namespace {

constexpr float BAR_TOP = 470.f;       // where the shade starts
constexpr float PROGRESS_X = 32.f, PROGRESS_W = 1216.f, PROGRESS_Y = 664.f;
constexpr float BTN_Y = 612.f, BTN_H = 36.f;
struct BarButton { float x, w; PanelKind kind; };
constexpr BarButton BUTTONS[] = {
    {746.f, 164.f, PanelKind::Playback},
    {922.f, 104.f, PanelKind::Audio},
    {1038.f, 60.f, PanelKind::CC},
};

constexpr float PANEL_X = 830.f, PANEL_W = 410.f, PANEL_BOTTOM = 596.f;
constexpr float HEADER_H = 52.f, ROW_H = 44.f, SEP_H = 16.f, LIST_MAX = 460.f;

auto White(int a = 255) { return nvgRGBA(255, 255, 255, a); }

auto Accent(const Theme* theme) { return theme->GetColour(ThemeEntryID_TEXT_SELECTED); }

auto RowHeight(const Row& row) -> float { return row.kind == Row::Kind::Separator ? SEP_H : ROW_H; }

struct PanelLayout {
    Vec4 rect{};
    int first{};
    int count{};   // visible rows
    float top{};   // y of the first visible row
};

auto LayoutPanel(const Osd& osd) -> PanelLayout {
    PanelLayout out;
    const int n = static_cast<int>(osd.rows.size());
    // the first row such that the cursor is in the window
    int first = 0;
    for (; first < n; first++) {
        float sum = 0;
        for (int i = first; i <= std::clamp(osd.cursor, 0, n - 1); i++) {
            sum += RowHeight(osd.rows[i]);
        }
        if (sum <= LIST_MAX) {
            break;
        }
    }
    float used = 0;
    int count = 0;
    for (int i = first; i < n && used + RowHeight(osd.rows[i]) <= LIST_MAX; i++) {
        used += RowHeight(osd.rows[i]);
        count++;
    }
    out.first = first;
    out.count = count;
    const auto height = HEADER_H + used + 12.f;
    out.rect = Vec4{PANEL_X, PANEL_BOTTOM - height, PANEL_W, height};
    out.top = out.rect.y + HEADER_H;
    return out;
}

void Check(NVGcontext* vg, float x, float y, const NVGcolor& c) {
    nvgBeginPath(vg);
    nvgMoveTo(vg, x - 8, y);
    nvgLineTo(vg, x - 2, y + 7);
    nvgLineTo(vg, x + 9, y - 7);
    nvgStrokeColor(vg, c);
    nvgStrokeWidth(vg, 3.f);
    nvgLineCap(vg, NVG_ROUND);
    nvgLineJoin(vg, NVG_ROUND);
    nvgStroke(vg);
}

auto TextWidth(NVGcontext* vg, float size, const std::string& text) -> float {
    float bounds[4];
    gfx::fontSize(vg, size);
    nvgTextBounds(vg, 0, 0, text.c_str(), nullptr, bounds);
    return bounds[2] - bounds[0];
}

// white text with a dark outline: readable on any picture.
void OutlinedText(NVGcontext* vg, float x, float y, float size, const std::string& text, int align) {
    constexpr float d = 2.f;
    const float off[8][2] = {{-d, 0}, {d, 0}, {0, -d}, {0, d}, {-d, -d}, {d, -d}, {-d, d}, {d, d}};
    for (const auto& o : off) {
        gfx::drawText(vg, x + o[0], y + o[1], size, nvgRGBA(0, 0, 0, 230), text.c_str(), align);
    }
    gfx::drawText(vg, x, y, size, White(), text.c_str(), align);
}

void DrawSubtitle(NVGcontext* vg, const Osd& osd) {
    if (osd.subtitle.empty()) {
        return;
    }
    std::vector<std::string> lines;
    for (size_t pos = 0; pos <= osd.subtitle.size();) {
        auto end = osd.subtitle.find('\n', pos);
        end = end == std::string::npos ? osd.subtitle.size() : end;
        if (end > pos) {
            lines.emplace_back(osd.subtitle.substr(pos, end - pos));
        }
        pos = end + 1;
    }
    constexpr float size = 34.f, step = 42.f;
    float y = (osd.bar ? 560.f : 680.f) - step * (lines.size() - 1);
    for (const auto& line : lines) {
        OutlinedText(vg, SCREEN_WIDTH / 2.f, y, size, line, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        y += step;
    }
}

void DrawSlider(NVGcontext* vg, const Theme* theme, float x, float frac, const std::string& text) {
    constexpr float w = 54.f, h = 250.f, y = 235.f;
    gfx::drawRect(vg, x - w / 2, y, w, h, nvgRGBA(0, 0, 0, 170), 27.f);
    const auto fill = (h - 24.f) * std::clamp(frac, 0.f, 1.f);
    gfx::drawRect(vg, x - 6.f, y + h - 12.f - (h - 24.f), 12.f, h - 24.f, White(60), 6.f);
    if (fill > 0) {
        gfx::drawRect(vg, x - 6.f, y + h - 12.f - fill, 12.f, fill, Accent(theme), 6.f);
    }
    gfx::drawText(vg, x, y - 22.f, 20.f, White(), text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

void DrawHints(NVGcontext* vg, const Osd& osd) {
    struct Hint { const char* glyph; std::string label; };
    std::vector<Hint> hints;
    if (osd.pick) {
        hints = {{"", "Take the frame"_i18n}, {"", osd.paused ? "Play"_i18n : "Pause"_i18n}, {"", "5 s"_i18n},
            {"", "1 min"_i18n}, {"", "One frame"_i18n}, {"", "Scrub"_i18n}, {"", "Back"_i18n}};
    } else if (osd.panel == PanelKind::None) {
        hints = {{"", osd.paused ? "Play"_i18n : "Pause"_i18n}, {"", "5 s"_i18n}, {"", "1 min"_i18n},
            {"", "Volume"_i18n}, {"", "Audio"_i18n}, {"", "Subtitles"_i18n}, {"", "Hide"_i18n},
            {"", "Back"_i18n}, {"", "Playback"_i18n}};
    } else {
        hints = {{"", "Select"_i18n}, {"", "Change"_i18n}, {"", "OK"_i18n}, {"", "Back"_i18n}};
    }
    float x = 32.f;
    for (const auto& hint : hints) {
        gfx::drawText(vg, x, 696.f, 20.f, White(235), hint.glyph, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        x += TextWidth(vg, 20.f, hint.glyph) + 8.f;
        gfx::drawText(vg, x, 696.f, 20.f, White(180), hint.label.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        x += TextWidth(vg, 20.f, hint.label) + 26.f;
    }
}

void DrawBar(NVGcontext* vg, const Theme* theme, const Osd& osd) {
    nvgBeginPath(vg);
    nvgRect(vg, 0.f, BAR_TOP, SCREEN_WIDTH, SCREEN_HEIGHT - BAR_TOP);
    nvgFillPaint(vg, nvgLinearGradient(vg, 0.f, BAR_TOP, 0.f, SCREEN_HEIGHT, nvgRGBA(0, 0, 0, 0), nvgRGBA(0, 0, 0, 215)));
    nvgFill(vg);

    // back
    gfx::drawRect(vg, 24.f, 14.f, 44.f, 44.f, nvgRGBA(0, 0, 0, 190), 22.f);
    nvgBeginPath(vg);
    nvgMoveTo(vg, 38.f, 28.f); nvgLineTo(vg, 54.f, 44.f);
    nvgMoveTo(vg, 54.f, 28.f); nvgLineTo(vg, 38.f, 44.f);
    nvgStrokeColor(vg, White());
    nvgStrokeWidth(vg, 3.f);
    nvgLineCap(vg, NVG_ROUND);
    nvgStroke(vg);
    if (osd.pick) {
        const auto text = "Choose a frame for the icon"_i18n;
        const auto w = std::max(280.f, TextWidth(vg, 20.f, text) + 48.f);
        gfx::drawRect(vg, (SCREEN_WIDTH - w) / 2.f, 18.f, w, 44.f, nvgRGBA(0, 0, 0, 187), 22.f);
        gfx::drawText(vg, SCREEN_WIDTH / 2.f, 40.f, 20.f, White(), text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    } else if (!osd.info.empty()) {
        gfx::drawText(vg, SCREEN_WIDTH - 32.f, 36.f, 18.f, White(170), osd.info.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
    }

    // pause / play icon, the name
    if (osd.paused) {
        gfx::drawTriangle(vg, 34.f, 614.f, 34.f, 646.f, 58.f, 630.f, White());
    } else {
        gfx::drawRect(vg, 34.f, 614.f, 8.f, 32.f, White(), 2.f);
        gfx::drawRect(vg, 50.f, 614.f, 8.f, 32.f, White(), 2.f);
    }
    nvgSave(vg);
    nvgIntersectScissor(vg, 72.f, 600.f, 660.f, 60.f);
    gfx::drawTextBold(vg, 72.f, 630.f, 24.f, White(), osd.title.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    nvgRestore(vg);

    // buttons
    const std::string labels[] = {"Playback"_i18n, "Audio"_i18n, "CC"_i18n};
    int label = 0;
    for (const auto& b : BUTTONS) {
        if (osd.pick) {
            break;
        }
        const bool open = osd.panel == b.kind;
        gfx::drawRect(vg, b.x, BTN_Y, b.w, BTN_H, open ? White() : nvgRGBA(60, 60, 66, 235), 6.f);
        // a longer translation shrinks to fit the button
        const auto& text = labels[label++];
        float size = 20.f;
        if (const auto w = TextWidth(vg, size, text); w > b.w - 20.f) {
            size = std::max(12.f, size * (b.w - 20.f) / w);
        }
        gfx::drawTextBold(vg, b.x + b.w / 2, BTN_Y + BTN_H / 2, size, open ? nvgRGB(20, 20, 20) : White(), text.c_str(),
            NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }

    // time, progress
    const auto shown = osd.scrub >= 0 ? osd.scrub : osd.position;
    const auto time = FormatClock(shown) + " / " + FormatClock(osd.duration);
    gfx::drawText(vg, SCREEN_WIDTH - 32.f, 630.f, 22.f, osd.scrub >= 0 ? Accent(theme) : White(), time.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);

    const auto done = osd.duration > 0 ? static_cast<float>(std::clamp(shown / osd.duration, 0.0, 1.0)) : 0.f;
    gfx::drawRect(vg, PROGRESS_X, PROGRESS_Y - 3.f, PROGRESS_W, 6.f, White(70), 3.f);
    gfx::drawRect(vg, PROGRESS_X, PROGRESS_Y - 3.f, PROGRESS_W * done, 6.f, Accent(theme), 3.f);
    for (const auto start : osd.chapters) {
        if (osd.duration > 0 && start > 1.0 && start < osd.duration) {
            gfx::drawRect(vg, PROGRESS_X + PROGRESS_W * static_cast<float>(start / osd.duration) - 1.f, PROGRESS_Y - 3.f, 2.f, 6.f, nvgRGBA(0, 0, 0, 200));
        }
    }
    nvgBeginPath(vg);
    nvgCircle(vg, PROGRESS_X + PROGRESS_W * done, PROGRESS_Y, 8.f);
    nvgFillColor(vg, Accent(theme));
    nvgFill(vg);
    if (osd.scrub >= 0) {
        gfx::drawTextBold(vg, SCREEN_WIDTH / 2.f, 560.f, 44.f, White(), FormatClock(osd.scrub).c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
    DrawHints(vg, osd);
}

void DrawPanel(NVGcontext* vg, const Theme* theme, const Osd& osd) {
    const auto layout = LayoutPanel(osd);
    const auto& r = layout.rect;
    gfx::drawRect(vg, r.x, r.y, r.w, r.h, nvgRGBA(30, 30, 34, 248), 14.f);
    gfx::drawText(vg, r.x + 22.f, r.y + 28.f, 20.f, White(170), osd.panel_title.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);

    float y = layout.top;
    for (int i = layout.first; i < layout.first + layout.count; i++) {
        const auto& row = osd.rows[i];
        const auto h = RowHeight(row);
        const bool cursor = i == osd.cursor;
        const auto mid = y + h / 2;
        if (row.kind == Row::Kind::Separator) {
            gfx::drawRect(vg, r.x + 22.f, mid, r.w - 44.f, 1.f, White(40));
        } else {
            if (cursor) {
                gfx::drawRect(vg, r.x + 10.f, y, r.w - 34.f, h, White(22), 8.f);
                gfx::drawRect(vg, r.x + 4.f, y + 4.f, 4.f, h - 8.f, Accent(theme), 2.f);
            }
            if (row.kind == Row::Kind::Item && row.checked) {
                Check(vg, r.x + 34.f, mid, Accent(theme));
            }
            // the label may be long: it stops before the right-hand text.
            nvgSave(vg);
            nvgIntersectScissor(vg, r.x + 56.f, y, r.w - 130.f, h);
            if (row.kind == Row::Kind::Item) {
                gfx::drawTextBold(vg, r.x + 56.f, mid, 22.f, row.checked || cursor ? White() : White(170), row.label.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
                nvgRestore(vg);
                gfx::drawText(vg, r.x + r.w - 32.f, mid, 18.f, White(110), row.value.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
            } else {
                gfx::drawText(vg, r.x + 56.f, mid, 22.f, White(170), row.label.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
                nvgRestore(vg);
                const auto vx = r.x + r.w - 64.f;
                gfx::drawTextBold(vg, vx, mid, 22.f, Accent(theme), row.value.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
                const auto vw = TextWidth(vg, 22.f, row.value);
                const auto arrow = cursor ? White() : White(90);
                gfx::drawTriangle(vg, vx - vw - 12.f, mid - 8.f, vx - vw - 12.f, mid + 8.f, vx - vw - 22.f, mid, arrow);
                gfx::drawTriangle(vg, vx + 12.f, mid - 8.f, vx + 12.f, mid + 8.f, vx + 22.f, mid, arrow);
            }
        }
        y += h;
    }
    if (layout.count < static_cast<int>(osd.rows.size())) {
        const auto h = r.h - HEADER_H - 12.f;
        const auto thumb = std::max(24.f, h * layout.count / static_cast<float>(osd.rows.size()));
        const auto at = (h - thumb) * layout.first / static_cast<float>(osd.rows.size() - layout.count);
        gfx::drawRect(vg, r.x + r.w - 14.f, layout.top + at, 4.f, thumb, White(70), 2.f);
    }
}

} // namespace

auto FormatClock(double seconds) -> std::string {
    const auto s = static_cast<int>(std::max(seconds, 0.0));
    char buf[24];
    if (s >= 3600) {
        std::snprintf(buf, sizeof(buf), "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    } else {
        std::snprintf(buf, sizeof(buf), "%d:%02d", s / 60, s % 60);
    }
    return buf;
}

auto HitTest(const Osd& osd, float x, float y) -> HitResult {
    if (osd.panel != PanelKind::None) {
        const auto layout = LayoutPanel(osd);
        const auto& r = layout.rect;
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) {
            float row_y = layout.top;
            for (int i = layout.first; i < layout.first + layout.count; i++) {
                const auto h = RowHeight(osd.rows[i]);
                if (y >= row_y && y < row_y + h && osd.rows[i].kind != Row::Kind::Separator) {
                    return {Hit::Row, 0.f, i};
                }
                row_y += h;
            }
            return {Hit::None};
        }
    }
    if (!osd.bar) {
        return {Hit::Outside};
    }
    if (x < 72.f && y < 72.f) {
        return {Hit::Back};
    }
    if (y >= PROGRESS_Y - 16.f && y <= PROGRESS_Y + 16.f && x >= PROGRESS_X - 8.f && x <= PROGRESS_X + PROGRESS_W + 8.f) {
        return {Hit::Seek, std::clamp((x - PROGRESS_X) / PROGRESS_W, 0.f, 1.f)};
    }
    if (y >= BTN_Y && y < BTN_Y + BTN_H) {
        for (const auto& b : BUTTONS) {
            if (!osd.pick && x >= b.x && x < b.x + b.w) {
                return {b.kind == PanelKind::Playback ? Hit::Playback : b.kind == PanelKind::Audio ? Hit::Audio : Hit::CC};
            }
        }
        if (x < 72.f) {
            return {Hit::Pause};
        }
    }
    return {Hit::Outside};
}

void DrawOsd(NVGcontext* vg, const Theme* theme, const Osd& osd) {
    DrawSubtitle(vg, osd);
    if (osd.dim > 0) {
        gfx::drawRect(vg, 0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT, nvgRGBA(0, 0, 0, static_cast<int>(osd.dim * 255)));
    }
    if (osd.bar) {
        DrawBar(vg, theme, osd);
    }
    if (osd.panel != PanelKind::None) {
        DrawPanel(vg, theme, osd);
    }
    if (osd.volume >= 0) {
        DrawSlider(vg, theme, SCREEN_WIDTH - 60.f, osd.volume, osd.volume_text);
    }
    if (osd.brightness >= 0) {
        DrawSlider(vg, theme, 60.f, osd.brightness, osd.brightness_text);
    }
    if (!osd.status.empty()) {
        gfx::drawRect(vg, SCREEN_WIDTH / 2.f - 130.f, SCREEN_HEIGHT / 2.f - 28.f, 260.f, 56.f, nvgRGBA(0, 0, 0, 190), 12.f);
        gfx::drawText(vg, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f, 24.f, White(), osd.status.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
}

} // namespace sphaira::ui::menu::video
