// How the page of a translation looks: layout and drawing. What it does: translation_page.cpp.
#include "ui/menus/translation_page.hpp"

#include "ui/menus/game/game_internal.hpp" // GameBadgeInk
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"

#include "app.hpp"
#include "i18n.hpp"

#include <algorithm>
#include <cmath>

namespace sphaira::ui::menu::translations {
namespace {

// the left side: pictures and texts, they scroll
constexpr float PAGE_X = 65.f, PAGE_W = 720.f, BOTTOM = 640.f; // above the line of the plain themes
constexpr float PICTURE_H = 405.f, THUMB_W = 94.f, THUMB_H = 53.f, THUMB_GAP = 10.f;
constexpr s64 THUMBS = 7; // in one row
constexpr float SECTION_GAP = 26.f, HEADING_H = 40.f, BLOCK_GAP = 12.f;
constexpr float TEXT_SIZE = 19.f, TEXT_LINE = 30.f, FACT_SIZE = 18.f, FACT_LINE = 27.f;
constexpr float CODE_SIZE = 156.f, CODE_W = 222.f, CODE_GAP = 26.f, CODE_H = CODE_SIZE + 8.f + 23.f * 3.f;
constexpr float PAGE_PAD = 24.f;

// the right side: it does not scroll
constexpr float SIDE_X = 827.f, SIDE_W = 388.f, SIDE_BOTTOM = 632.f;
constexpr float CHIP_H = 28.f, CHIP_FONT = 15.f, CHIP_GAP = 8.f;
constexpr float SIDE_GAP = 14.f, BUTTON_H = 60.f, REQUEST_H = 40.f;
constexpr float WARNING_PAD = 14.f, WARNING_SIZE = 16.f, WARNING_LINE = 21.f;

constexpr int TOP_LEFT = NVG_ALIGN_LEFT | NVG_ALIGN_TOP;

auto CountLines(NVGcontext* vg, const std::string& text, float size, float w) -> int {
    gfx::fontSize(vg, size);
    nvgTextAlign(vg, TOP_LEFT);
    int lines{};
    NVGtextRow rows[16];
    const char* start = text.c_str();
    while (const int n = nvgTextBreakLines(vg, start, nullptr, w, rows, std::size(rows))) {
        lines += n;
        start = rows[n - 1].next;
    }
    return lines;
}

// text in lines `line` pixels high
void DrawLines(NVGcontext* vg, float x, float y, float size, float line, float w, const NVGcolor& colour, const std::string& text) {
    gfx::fontSize(vg, size);
    float font_line{};
    nvgTextMetrics(vg, nullptr, nullptr, &font_line);
    gfx::drawTextBox(vg, x, y + (line - font_line) / 2.f, size, w, colour, text.c_str(), TOP_LEFT, nullptr, line / font_line);
}

auto TextWidth(NVGcontext* vg, const std::string& text, float size, bool bold) -> float {
    gfx::useBoldFont(vg, bold);
    gfx::fontSize(vg, size);
    const auto w = nvgTextBounds(vg, 0, 0, text.c_str(), nullptr, nullptr);
    gfx::useBoldFont(vg, false);
    return w;
}

// bold, one line, cut to `w`
void DrawBold(NVGcontext* vg, float x, float y, float size, float w, const NVGcolor& colour, const std::string& text, int align = NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE) {
    gfx::useBoldFont(vg, true);
    gfx::fontSize(vg, size);
    const auto fit = gfx::fitText(vg, text, w);
    gfx::useBoldFont(vg, false);
    gfx::drawTextBold(vg, x, y, size, colour, fit.c_str(), align);
}

} // namespace

void Facts::Add(std::string label, std::string value, Row::Tone tone, int lines, bool movable) {
    if (!value.empty()) {
        rows.push_back({std::move(label), std::move(value), tone, lines, movable});
    }
}

void Facts::Measure(NVGcontext* vg, float w, float line_, float gap_) {
    line = line_;
    gap = gap_;
    label_w = 0;
    for (const auto& row : rows) {
        label_w = std::max(label_w, TextWidth(vg, row.label, FACT_SIZE, true));
    }
    label_w = std::min(label_w, w * 0.6f) + 20.f;
    h = 0;
    for (auto& row : rows) {
        const auto value_w = w - label_w;
        auto lines = CountLines(vg, row.value, FACT_SIZE, value_w);
        if (lines > row.lines) {
            NVGtextRow rows_[8];
            const int n = nvgTextBreakLines(vg, row.value.c_str(), nullptr, value_w, rows_, std::min<int>(row.lines, std::size(rows_)));
            const size_t last = rows_[n - 1].start - row.value.c_str();
            // the last line goes on past the edge, so it gets its dots
            row.value = row.value.substr(0, last) + gfx::fitText(vg, row.value.substr(last), value_w);
            lines = n;
        }
        row.h = std::max(1, lines) * line;
        h += row.h + (h > 0 ? gap : 0);
    }
}

void Facts::Draw(NVGcontext* vg, Theme* theme, float x, float y, float w) const {
    const auto text = theme->GetColour(ThemeEntryID_TEXT);
    for (const auto& row : rows) {
        DrawBold(vg, x, y + line / 2.f, FACT_SIZE, label_w - 10.f, text, row.label);
        DrawLines(vg, x + label_w, y, FACT_SIZE, line, w - label_w, row.tone == Row::Tone::Good ? nvgRGB(60, 190, 80) :
            row.tone == Row::Tone::Bad ? theme->GetColour(ThemeEntryID_ERROR) : text, row.value);
        y += row.h + gap;
    }
}

auto Page::ClipTop() const -> float {
    return m_tabs.size() > 1 ? 142.f : 94.f; // under the edge of the panel
}

auto Page::Top() const -> float {
    return m_tabs.size() > 1 ? 150.f : 104.f;
}

auto Page::ThumbRect(s64 index) const -> Vec4 {
    const auto count = static_cast<s64>(m_pictures.size());
    const auto first = std::clamp<s64>(m_picture - THUMBS / 2, 0, std::max<s64>(0, count - THUMBS)); // the strip follows the picture
    if (count < 2 || index < first || index >= first + THUMBS) {
        return {};
    }
    return {PAGE_X + (index - first) * (THUMB_W + THUMB_GAP), Top() - m_scroll + PICTURE_H + THUMB_GAP, THUMB_W, THUMB_H};
}

auto Page::MaxScroll() const -> float {
    return std::max(0.f, m_content_h + PAGE_PAD - (BOTTOM - Top()));
}

void Page::ScrollTo(float y) {
    m_scroll_target = std::clamp(y, 0.f, MaxScroll());
}

void Page::Layout(NVGcontext* vg) {
    m_dirty = false;

    // the right side first: what has no room there goes to the left one
    float x = SIDE_X;
    m_side_y = Top();
    for (auto& chip : m_chips) {
        const auto w = std::min(gfx::capsuleTextWidth(vg, CHIP_FONT, chip.label.c_str()) + 24.f, SIDE_W);
        if (x > SIDE_X && x + w > SIDE_X + SIDE_W) {
            x = SIDE_X;
            m_side_y += CHIP_H + CHIP_GAP;
        }
        chip.pos = {x, m_side_y, w, CHIP_H};
        x += w + CHIP_GAP;
    }
    m_side_y += CHIP_H + SIDE_GAP;

    m_warning_h = 0;
    if (!m_warning.empty()) {
        m_warning_text_h = CountLines(vg, m_warning, WARNING_SIZE, SIDE_W - WARNING_PAD * 2.f) * WARNING_LINE;
        m_warning_h = WARNING_PAD * 2.f + 25.f + m_warning_text_h + (m_request == Request::None ? 0 : REQUEST_H + 10.f);
    }
    const auto room = SIDE_BOTTOM - BUTTON_H - SIDE_GAP - m_side_y - (m_warning_h > 0 ? m_warning_h + SIDE_GAP : 0) - SIDE_GAP * 2.f;
    const auto fits = [&](float line, float gap) {
        m_about.Measure(vg, SIDE_W, line, gap);
        m_versions.Measure(vg, SIDE_W, line, gap);
        return m_about.h + m_versions.h <= room;
    };
    while (!fits(FACT_LINE, 7.f) && !fits(25.f, 5.f) && !fits(23.f, 3.f)) {
        const auto it = std::ranges::find_if(m_about.rows.rbegin(), m_about.rows.rend(), [](const auto& row) { return row.movable; });
        if (it == m_about.rows.rend()) {
            break;
        }
        const auto heading = "About the translation"_i18n;
        if (m_sections.empty() || m_sections[0].heading != heading) {
            m_sections.insert(m_sections.begin(), Section{.heading = heading});
        }
        m_sections[0].facts.rows.insert(m_sections[0].facts.rows.begin(), *it);
        m_about.rows.erase(std::next(it).base());
    }

    float y = 0;
    if (!m_loaded || !m_pictures.empty()) {
        y = PICTURE_H + (m_pictures.size() > 1 ? THUMB_GAP + THUMB_H : 0);
    }
    for (auto& s : m_sections) {
        s.y = y + (y > 0 ? SECTION_GAP : 0);
        y = s.y + HEADING_H;
        const auto place = [&y](float& at, float h) {
            at = y;
            y += h > 0 ? h + BLOCK_GAP : 0;
        };
        s.text_h = s.text.empty() ? 0 : CountLines(vg, s.text, TEXT_SIZE, PAGE_W) * TEXT_LINE;
        s.facts.Measure(vg, PAGE_W, FACT_LINE, 0);
        place(s.text_y, s.text_h);
        place(s.facts_y, s.facts.h);
        place(s.links_y, s.links.empty() ? 0 : CODE_H);
        y -= BLOCK_GAP;
    }
    m_content_h = y;
    ScrollTo(m_scroll_target);
    m_scroll = std::min(m_scroll, MaxScroll());
}

void Page::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);
    if (m_dirty) { // here, and not where it changed: the font of the theme is set now
        Layout(vg);
    }

    const auto top = Top() - m_scroll;
    nvgSave(vg);
    nvgIntersectScissor(vg, PAGE_X - 10.f, ClipTop(), PAGE_W + 20.f, BOTTOM - ClipTop());
    DrawPictures(vg, theme, top);
    DrawSections(vg, theme, top);
    nvgRestore(vg);

    if (const auto max = MaxScroll(); max > 0) {
        const auto view = BOTTOM - Top() - 10.f;
        const auto h = view * view / (view + max);
        gfx::drawRect(vg, 799.f, Top(), 4.f, view, theme->GetColour(ThemeEntryID_SCROLLBAR_BACKGROUND), 2.f);
        gfx::drawRect(vg, 799.f, Top() + (view - h) * m_scroll / max, 4.f, h, theme->GetColour(ThemeEntryID_SCROLLBAR), 2.f);
    }
    DrawSide(vg, theme);
}

void Page::DrawPictures(NVGcontext* vg, Theme* theme, float top) {
    if ((m_loaded && m_pictures.empty()) || top + PICTURE_H + THUMB_GAP + THUMB_H < ClipTop()) {
        return;
    }
    const auto grid = theme->GetColour(ThemeEntryID_GRID);
    const Vec4 box{PAGE_X, top, PAGE_W, PICTURE_H};
    // the whole picture, whatever its shape
    const auto draw = [vg](const Vec4& box, int texture, float rounding, float alpha) {
        int w{}, h{};
        nvgImageSize(vg, texture, &w, &h);
        const auto scale = std::min(box.w / std::max(1, w), box.h / std::max(1, h));
        const Vec4 v{box.x + (box.w - w * scale) / 2.f, box.y + (box.h - h * scale) / 2.f, w * scale, h * scale};
        gfx::drawImage(vg, v, texture, rounding, alpha);
    };
    gfx::drawRect(vg, box, grid, 10.f);
    if (m_picture < static_cast<s64>(m_pictures.size()) && m_pictures[m_picture].texture) {
        draw(box, m_pictures[m_picture].texture, 10.f, 1.f);
    } else {
        gfx::drawText(vg, box.x + box.w / 2.f, box.y + box.h / 2.f, 19.f, theme->GetColour(ThemeEntryID_TEXT_INFO), "Loading..."_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
    for (s64 i = 0; i < static_cast<s64>(m_pictures.size()); i++) {
        const auto v = ThumbRect(i);
        if (v.w <= 0) {
            continue;
        }
        if (i == m_picture) { // first: the outline lays a shadow over what it surrounds
            const motion::CursorScope cursor{m_picture_cursor};
            gfx::drawRectOutline(vg, theme, 3.f, v);
        }
        gfx::drawRect(vg, v, grid, 4.f);
        if (m_pictures[i].texture) {
            draw(v, m_pictures[i].texture, 4.f, i == m_picture ? 1.f : 0.6f);
        }
    }
}

void Page::DrawSections(NVGcontext* vg, Theme* theme, float top) {
    const auto text = theme->GetColour(ThemeEntryID_TEXT);
    const auto info = theme->GetColour(ThemeEntryID_TEXT_INFO);
    for (const auto& s : m_sections) {
        DrawBold(vg, PAGE_X, top + s.y + 15.f, 24.f, PAGE_W, text, s.heading);
        if (const auto y = top + s.text_y; s.text_h > 0 && y < BOTTOM && y + s.text_h > ClipTop()) {
            DrawLines(vg, PAGE_X, y, TEXT_SIZE, TEXT_LINE, PAGE_W, text, s.text);
        }
        s.facts.Draw(vg, theme, PAGE_X, top + s.facts_y, PAGE_W);
        float x = PAGE_X;
        for (const auto& link : s.links) {
            const auto y = top + s.links_y;
            gfx::drawImage(vg, x, y, CODE_SIZE, CODE_SIZE, link.code, 8.f);
            DrawBold(vg, x, y + CODE_SIZE + 20.f, FACT_SIZE, CODE_W, text, link.label);
            gfx::fontSize(vg, 17.f);
            gfx::drawText(vg, x, y + CODE_SIZE + 44.f, 17.f, info, gfx::fitText(vg, link.host, CODE_W).c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
            x += CODE_W + CODE_GAP;
        }
    }
}

void Page::DrawSide(NVGcontext* vg, Theme* theme) {
    for (const auto& chip : m_chips) {
        gfx::drawCapsule(vg, chip.pos.x, chip.pos.y, chip.pos.w, chip.pos.h, CHIP_FONT, game::GameBadgeInk(chip.ink), chip.label.c_str(), false);
    }
    auto y = m_side_y;
    m_about.Draw(vg, theme, SIDE_X, y, SIDE_W);
    y += m_about.h + SIDE_GAP;
    gfx::drawRect(vg, SIDE_X, y, SIDE_W, 1.f, theme->GetColour(ThemeEntryID_LINE_SEPARATOR));
    y += SIDE_GAP;
    m_versions.Draw(vg, theme, SIDE_X, y, SIDE_W);
    y += m_versions.h + SIDE_GAP;
    if (m_warning_h > 0) {
        DrawWarning(vg, y);
    }

    m_button_pos = {SIDE_X, SIDE_BOTTOM - BUTTON_H, SIDE_W, BUTTON_H};
    const auto rounding = theme->onyx ? BUTTON_H / 2.f : 5.f;
    gfx::drawRect(vg, m_button_pos, gfx::selectedFill(theme), rounding);
    {
        const motion::CursorScope cursor{m_button_cursor};
        gfx::drawRectOutline(vg, theme, 4.f, m_button_pos, rounding);
    }
    const auto label = std::string{gfx::getButton(Button::A)} + " " + m_button;
    DrawBold(vg, SIDE_X + SIDE_W / 2.f, m_button_pos.y + BUTTON_H / 2.f, 21.f, SIDE_W - 30.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), label, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

void Page::DrawWarning(NVGcontext* vg, float y) {
    const auto ink = game::GameBadgeInk("");
    const auto x = SIDE_X + WARNING_PAD;
    const auto w = SIDE_W - WARNING_PAD * 2.f;
    gfx::drawRect(vg, SIDE_X, y, SIDE_W, m_warning_h, ink.fill, 10.f);
    y += WARNING_PAD;
    DrawBold(vg, x, y + 11.f, FACT_SIZE, w, ink.text, "The translation may not work"_i18n);
    y += 25.f;
    DrawLines(vg, x, y, WARNING_SIZE, WARNING_LINE, w, ink.text, m_warning);
    y += m_warning_text_h + 10.f;
    if (m_request == Request::None) {
        m_request_pos = {};
        return;
    }
    m_request_pos = {x, y, w, REQUEST_H};
    const auto offered = m_request == Request::Offered;
    if (offered) {
        nvgBeginPath(vg);
        nvgRoundedRect(vg, x + 1.f, y + 1.f, w - 2.f, REQUEST_H - 2.f, gfx::isOnyx() ? REQUEST_H / 2.f : 5.f);
        nvgStrokeColor(vg, ink.text);
        nvgStrokeWidth(vg, 1.5f);
        nvgStroke(vg);
    }
    const auto label = offered ? std::string{gfx::getButton(Button::START)} + " " + "Request an update"_i18n : m_request == Request::Sent ? "Request sent"_i18n : "Sending the request..."_i18n;
    DrawBold(vg, SIDE_X + SIDE_W / 2.f, y + REQUEST_H / 2.f, 17.f, w - 16.f, ink.text, label, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

} // namespace sphaira::ui::menu::translations
