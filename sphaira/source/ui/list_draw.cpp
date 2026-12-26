#include "ui/list.hpp"
#include "ui/list_draw_order.hpp"
#include "ui/layout.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/onyx_layout.hpp"
#include "frame_pacing.hpp"
#include <algorithm>
#include <cmath>
#include <optional>

namespace sphaira::ui {
namespace {

// extra scissor margin left around the list so the selection highlight
// (border + drop shadow drawn just outside each item rect) isn't clipped.
constexpr float SELECTION_PAD = gfx::SELECTION_OUTLINE_PAD;

// Clips a list to its own bounds, plus the selection margin - but never past
// the header/footer separators. Without the clamp that margin let the top and
// bottom rows of a scrolled list paint 10px into the chrome, which is how a
// half scrolled entry ended up sitting on the separator line.
void ScissorContent(NVGcontext* vg, const Vec4& pos) {
    const auto clip = layout::PaddedContentClipY(pos.y, pos.h, SELECTION_PAD);
    nvgIntersectScissor(vg, pos.x - SELECTION_PAD, clip.y, pos.w + SELECTION_PAD * 2.f, clip.h);
}

} // namespace

void List::StepAnimation() const {
    motion::StepFocus(m_focus_anim);
    if (m_shift != 0.f) {
        frame_pacing::MarkActive();
        m_shift = motion::Approach(m_shift, 0.f, motion::FrameDelta(), 12.f, 0.25f);
    }
}

auto List::GetRect(s64 index, s64 count) const -> Vec4 {
    auto v = m_v;
    if (m_layout == Layout::HOME) {
        v.x += index * GetMaxX() - ClampX(m_yoff + m_y_prog, count);
    } else {
        v.x += (index % m_row) * GetMaxX();
        v.y += GetItemY(index) - ClampY(m_yoff + m_y_prog, count);
    }
    return v;
}

void List::Draw(NVGcontext* vg, Theme* theme, s64 count, s64 focus_index, Callback _callback, const Moving* moving) const {
    StepAnimation();

    const auto clip = layout::PaddedContentClipY(m_pos.y, m_pos.h, SELECTION_PAD);
    const Vec4 view{m_pos.x, clip.y, m_pos.w, clip.h};
    const Callback callback = [&](NVGcontext* vg, Theme* theme, const Vec4& rest, s64 i) {
        const auto [v, alpha, scale] = moving ? moving->pose(i, rest) : Pose{rest};
        std::optional<motion::Fade> fade; // also takes the scale back
        if (alpha != 1.f || scale != 1.f) {
            fade.emplace(vg, alpha);
            const float cx = v.x + v.w / 2.f, cy = v.y + v.h / 2.f;
            nvgTranslate(vg, cx, cy);
            nvgScale(vg, scale, scale);
            nvgTranslate(vg, -cx, -cy);
        }
        const auto kind = m_row > 1 ? motion::ItemScope::Tile
            : m_cards && !(m_caption && m_caption(i)) ? motion::ItemScope::Card : motion::ItemScope::Line;
        if (i != focus_index) {
            const motion::ItemScope item{vg, theme, v, view, kind, false};
            _callback(vg, theme, v, i);
            return;
        }
        const motion::FocusScope scope{vg, m_focus_anim, v};
        const motion::ItemScope item{vg, theme, v, view, kind, true};
        _callback(vg, theme, v, i);
    };

    if (moving && !moving->leaving.empty()) {
        nvgSave(vg);
        ScissorContent(vg, m_pos);
        for (const auto i : moving->leaving) {
            callback(vg, theme, GetRect(i, count), i);
        }
        nvgRestore(vg);
    }

    switch (m_layout) {
        case Layout::HOME:
            DrawHome(vg, theme, count, focus_index, callback);
            break;
        case Layout::GRID:
            DrawGrid(vg, theme, count, focus_index, callback);
            break;
    }
}

// a thin bar at the edge of the screen that is there only while the list moves
void List::DrawScrollbarOnyx(NVGcontext* vg, const Theme* theme, s64 count, float yoff) const {
    if (count <= m_page) {
        return;
    }
    m_bar_fade.Step(yoff, motion::FrameDelta());
    if (m_bar_fade.Fading()) {
        frame_pacing::MarkActive();
    }

    const float page = static_cast<float>(m_page / m_row) * GetMaxY();
    const float total = std::max(page, GetItemY(count - 1) + GetMaxY());
    // the edge of the screen for a page, the edge of the panel for a panel
    const float x = m_scrollbar.x >= 1180.f && m_scrollbar.x < 1245.f ? onyx::SCROLLBAR_X : m_scrollbar.x;
    const float bar_h = std::max(36.f, m_scrollbar.h * page / total);
    const float at = total > page ? std::clamp(yoff / (total - page), 0.f, 1.f) : 0.f;

    const motion::Fade fade{vg, 0.65f * m_bar_fade.alpha};
    gfx::drawRect(vg, x, m_scrollbar.y + at * (m_scrollbar.h - bar_h), 5.f, bar_h, theme->GetColour(ThemeEntryID_TEXT), 2.5f);
}

void List::DrawHome(NVGcontext* vg, Theme* theme, s64 count, s64 focus_index, Callback callback) const {
    const auto yoff = ClampX(m_yoff + m_y_prog, count) + m_shift;
    auto v = m_v;
    v.x -= yoff;

    nvgSave(vg);
    // the selection highlight (drawRectOutline) draws its border + drop shadow a
    // few px OUTSIDE each item rect. clipping exactly at the list bounds cut the
    // highlight of edge items, making it look sunken; pad the scissor so it can
    // render on top. see drawRectOutlineInternal() in nvg_util.cpp.
    ScissorContent(vg, m_pos);

    draw_order::TraverseHome(
        v,
        v.w + m_pad.x,
        GetX(),
        GetX() + GetW(),
        count,
        focus_index,
        [&](const Vec4& item_v, s64 i) {
            callback(vg, theme, item_v, i);
        }
    );

    nvgRestore(vg);
}

void List::DrawGrid(NVGcontext* vg, Theme* theme, s64 count, s64 focus_index, Callback callback) const {
    const auto yoff = ClampY(m_yoff + m_y_prog, count) + m_shift;
    s64 start = std::max(0.f, yoff) / GetMaxY() * m_row;
    if (m_gap_after >= 0 && count > m_gap_after + 1) {
        const float total_h = ((count + m_row - 1) / m_row) * GetMaxY() + m_gap_size;
        const float max_scroll = std::max(1.f, total_h - m_pos.h);
        const float max_start = std::max<float>(0.f, static_cast<float>(count - m_page));
        start = static_cast<s64>(std::round((yoff / max_scroll) * max_start));
    }
    if (theme->onyx) {
        DrawScrollbarOnyx(vg, theme, count, yoff);
    } else {
        gfx::drawScrollbar2(vg, theme, m_scrollbar.x, m_scrollbar.y, m_scrollbar.h, start, count, m_row, m_page);
    }

    auto v = m_v;
    v.y -= yoff;

    nvgSave(vg);
    // pad the scissor so the selection highlight of edge items isn't clipped;
    // see the note in DrawHome().
    ScissorContent(vg, m_pos);

    if (m_gap_after >= 0 && count > m_gap_after + 1) {
        const float sep_y = v.y + ((m_gap_after / m_row) + 1) * (m_v.h + m_pad.y) + m_gap_size / 2.f;
        if (sep_y >= m_pos.y && sep_y <= m_pos.y + m_pos.h) {
            gfx::drawRect(vg, m_v.x, sep_y, m_v.w, 1.f, theme->GetColour(ThemeEntryID_LINE_SEPARATOR));
        }
    }

    draw_order::TraverseGrid(
        v,
        m_row,
        v.w + m_pad.x,
        v.h + m_pad.y,
        GetX(),
        GetX() + GetW(),
        GetY(),
        GetY() + GetH(),
        count,
        focus_index,
        [&](const Vec4& item_v, s64 i) {
            callback(vg, theme, item_v, i);
        },
        m_gap_after,
        m_gap_size
    );

    nvgRestore(vg);
}

} // namespace sphaira::ui
