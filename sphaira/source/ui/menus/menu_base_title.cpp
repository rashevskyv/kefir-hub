#include "ui/menus/menu_base.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"

#include <switch.h>
#include <algorithm>
#include <cctype>

namespace sphaira::ui::menu {

void MenuBase::DrawTitle(NVGcontext* vg, Theme* theme, float title_x, float start_y, float status_left, bool draw_status, float alpha, float dx) {
    float bounds[4];

    // the row above the title: the version or the way back, the path of the file browser
    const float top_row_y = start_y - (theme->onyx ? 34.f : 28.f);

    constexpr float GAP_MARGIN = 30.f;
    constexpr float GAP_INNER = 20.f;
    const float gap_right = status_left - GAP_MARGIN;

    // the counter ends the row above the title, unless the menu writes its sub heading there
    float counter_w = 0.f;
    if (!m_sub_heading.empty() && draw_status && gap_right > title_x + 100.f) {
        // Pin the right edge at gap_right. The slot is as wide as "N / N" for
        // this list so 1/13 vs 2/13 does not shift the counter (or start a
        // 1px scroll because measured width != drawn width).
        gfx::fontSize(vg, 18.f);
        gfx::textBounds(vg, 0, 0, bounds, m_sub_heading.c_str());
        float slot_w = bounds[2] - bounds[0];
        const auto slash = m_sub_heading.rfind(" / ");
        if (slash != std::string::npos) {
            const auto total = m_sub_heading.substr(slash + 3);
            if (!total.empty() && std::all_of(total.begin(), total.end(), [](unsigned char c) {
                return std::isdigit(c);
            })) {
                const auto probe = total + " / " + total;
                gfx::textBounds(vg, 0, 0, bounds, probe.c_str());
                slot_w = std::max(slot_w, bounds[2] - bounds[0]);
            }
        }
        counter_w = std::min(slot_w, gap_right - title_x - 100.f);
    }

    gfx::fontSize(vg, 14.f);
    const float path_max = m_title_sub_heading_top_row ? 260.f : std::min(420.f, gap_right - counter_w - GAP_INNER - title_x);
    const auto path = gfx::fitText(vg, PathText(), path_max);
    gfx::textBounds(vg, 0, 0, bounds, path.c_str());
    const float path_w = bounds[2] - bounds[0];
    gfx::drawText(vg, title_x, top_row_y, 14.f, theme->GetColour(ThemeEntryID_TEXT_INFO), path.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM);

    // all the rest follows the page slide; the version row above stays: both pages write the same there
    const motion::Fade fade{vg, alpha};
    nvgTranslate(vg, dx, 0.f); // Fade saves the state and restores it

    if (counter_w > 0.f) {
        nvgSave(vg);
        nvgIntersectScissor(vg, gap_right - counter_w, 0.f, counter_w + 1.f, SCREEN_HEIGHT);
        gfx::drawText(vg, gap_right, m_title_sub_heading_top_row ? start_y : top_row_y, 18.f, theme->GetColour(ThemeEntryID_TEXT),
            m_sub_heading.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_BOTTOM);
        nvgRestore(vg);
    }

    const float sub_right = counter_w && m_title_sub_heading_top_row ? gap_right - counter_w - GAP_INNER : gap_right;

    // Optional stat block right after the title: two small stacked lines
    float stat_w = 0.f;
    if (!m_title_stat_top.empty() || !m_title_stat_bottom.empty()) {
        gfx::fontSize(vg, 15.f);
        for (const auto* line : {&m_title_stat_top, &m_title_stat_bottom}) {
            if (line->empty()) continue;
            gfx::textBounds(vg, 0, 0, bounds, line->c_str());
            stat_w = std::max(stat_w, bounds[2] - bounds[0]);
        }
    }

    const float avail_title_w = std::max(50.f, sub_right - title_x - (stat_w > 0.f ? stat_w + 14.f : 0.f));

    // Dynamic title scaling: base 28px, reduce up to 40% (min 16.8px), then scroll
    constexpr float BASE_TITLE_FONT = 28.f;
    const float min_scale = theme->onyx ? 0.79f : 0.60f; // below 22 px Onyx draws text larger, see gfx::textSize
    const float MIN_TITLE_FONT = BASE_TITLE_FONT * min_scale;

    gfx::fontSize(vg, BASE_TITLE_FONT);
    gfx::textBounds(vg, 0, 0, bounds, m_title.c_str());
    const float title_unscaled_w = bounds[2] - bounds[0];

    float title_font_size = BASE_TITLE_FONT;
    bool title_needs_scroll = false;

    if (title_unscaled_w <= avail_title_w || avail_title_w <= 0.f) {
        title_font_size = BASE_TITLE_FONT;
    } else {
        const float scale = avail_title_w / title_unscaled_w;
        if (scale >= min_scale) {
            title_font_size = BASE_TITLE_FONT * scale;
        } else {
            title_font_size = MIN_TITLE_FONT;
            title_needs_scroll = true;
        }
    }

    if (title_needs_scroll) {
        m_scroll_title.Draw(vg, true, title_x, start_y, avail_title_w, title_font_size,
            NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM, theme->GetColour(ThemeEntryID_TEXT), m_title);
    } else if (theme->onyx) {
        m_scroll_title.Reset(m_title);
        gfx::drawTextBold(vg, title_x, start_y, title_font_size, theme->GetColour(ThemeEntryID_TEXT), m_title.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM);
    } else {
        m_scroll_title.Reset(m_title);
        gfx::drawTextArgs(vg, title_x, start_y, title_font_size,
            NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM, theme->GetColour(ThemeEntryID_TEXT), "%s", m_title.c_str());
    }

    gfx::fontSize(vg, title_font_size);
    gfx::textBounds(vg, 0, 0, bounds, m_title.c_str());
    const float rendered_title_w = std::min(bounds[2] - bounds[0], avail_title_w);
    float title_sub_x = title_x + rendered_title_w + 10.f;

    if (!m_title_stat_top.empty() || !m_title_stat_bottom.empty()) {
        const auto stat_col = theme->GetColour(ThemeEntryID_TEXT_INFO);
        gfx::drawTextArgs(vg, title_sub_x, start_y - (theme->onyx ? 19.f : 16.f), 15.f, NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM, stat_col, "%s", m_title_stat_top.c_str());
        gfx::drawTextArgs(vg, title_sub_x, start_y, 15.f, NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM, stat_col, "%s", m_title_stat_bottom.c_str());
        title_sub_x += stat_w + 14.f;
    }

    const float gap_left = title_sub_x + GAP_MARGIN - 10.f;

    if (!m_title_sub_heading.empty()) {
        if (m_title_sub_heading_top_row) {
            // Upper expanded slot after the version or the way back (10px gap)
            const float top_left = title_x + path_w + 10.f;
            const float top_w = gap_right - top_left;
            if (top_w > 0) {
                m_scroll_title_sub_heading.Draw(vg, true, top_left, top_row_y, top_w, 16,
                    NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM, theme->GetColour(ThemeEntryID_TEXT_INFO), m_title_sub_heading.c_str());
            }
        } else {
            // Lower row slot between title/stats and counter
            const float lower_w = sub_right - gap_left;
            if (lower_w > 0) {
                m_scroll_title_sub_heading.Draw(vg, true, gap_left, start_y, lower_w, 16,
                    NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM, theme->GetColour(ThemeEntryID_TEXT_INFO), m_title_sub_heading.c_str());
            }
        }
    }
}

} // namespace sphaira::ui::menu
