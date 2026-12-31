#include "ui/scrolling_text.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include <cstdarg>

namespace sphaira::ui {
namespace {

auto GetTextScrollSpeed() -> float {
    switch (App::GetTextScrollSpeed()) {
        case 0: return 0.5;
        default: case 1: return 1.0;
        case 2: return 1.5;
    }
}

void DrawClipped(NVGcontext* vg, const Vec4& clip, float x, float y, float size, int align, const NVGcolor& colour, const std::string& str, bool bold) {
    nvgSave(vg);
    nvgIntersectScissor(vg, clip.x, clip.y, clip.w, clip.h); // clip
    if (bold) {
        gfx::drawTextBold(vg, x, y, size, colour, str.c_str(), align);
    } else {
        gfx::drawText(vg, x, y, size, colour, str.c_str(), align);
    }
    nvgRestore(vg);
}

} // namespace

void ScrollingText::Draw(NVGcontext* vg, bool focus, float x, float y, float w, float size, int align, const NVGcolor& colour, const std::string& text_entry, bool bold) {
    const Vec4 clip{x, 0, w, SCREEN_HEIGHT};

    if (!focus) {
        if (!gfx::isOnyx()) {
            DrawClipped(vg, clip, x, y, size, align, colour, text_entry, bold);
            return;
        }
        gfx::fontSize(vg, size);
        gfx::useBoldFont(vg, bold);
        const auto text = gfx::fitText(vg, text_entry, w);
        gfx::useBoldFont(vg, false);
        DrawClipped(vg, clip, x, y, size, align, colour, text, bold);
        return;
    }

    if (m_str != text_entry) {
        Reset(text_entry);
    }

    float bounds[4];
    auto value_str = text_entry;
    gfx::fontSize(vg, size);
    gfx::useBoldFont(vg, bold);
    nvgTextAlign(vg, align);
    nvgTextBounds(vg, 0, 0, value_str.c_str(), nullptr, bounds);

    if (focus) {
        const auto scroll_amount = GetTextScrollSpeed();
        if (bounds[2] > w) {
            frame_pacing::MarkActive(); // scrolls on each frame
            const auto ticks = frame_pacing::g_ticks;
            value_str += "        ";
            nvgTextBounds(vg, 0, 0, value_str.c_str(), nullptr, bounds);

            if (!m_text_xoff) {
                m_tick += ticks;
                if (m_tick >= 60) {
                    m_tick = 0;
                    m_text_xoff += scroll_amount * ticks;
                }
            } else if (bounds[2] > m_text_xoff) {
                m_text_xoff += std::min(scroll_amount * ticks, bounds[2] - m_text_xoff);
            } else {
                m_text_xoff = 0;
            }

            value_str += text_entry;
        }
    }

    gfx::useBoldFont(vg, false);
    x -= m_text_xoff;
    DrawClipped(vg, clip, x, y, size, align, colour, value_str, bold);
}

void ScrollingText::Reset(const std::string& text_entry) {
    m_str = text_entry;
    m_tick = 0;
    m_text_xoff = 0;
}

} // namespace sphaira::ui
