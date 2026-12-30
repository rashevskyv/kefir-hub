#pragma once

// A badge in the style of the MTP / FTP capsules of the header: a dark fill, a dot of the
// kind and light text. Sizes are screen pixels: the Onyx text scale does not apply.

#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"

namespace sphaira::ui::gfx {

struct CapsuleInk {
    NVGcolor fill, dot, text;
};

constexpr float CAPSULE_DOT_W = 24.f; // the width a capsule with a dot needs besides its text

// bold face, the size in px; leaves the face for dropCapsuleFont()
inline void setCapsuleFont(NVGcontext* vg, float px) {
    useBoldFont(vg, true);
    nvgFontSize(vg, px);
}

inline void dropCapsuleFont(NVGcontext* vg) {
    useBoldFont(vg, false);
}

inline auto capsuleTextWidth(NVGcontext* vg, float px, const char* label) -> float {
    float b[4]{};
    setCapsuleFont(vg, px);
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
    nvgTextBounds(vg, 0.f, 0.f, label, nullptr, b);
    dropCapsuleFont(vg);
    return b[2] - b[0];
}

// The capitals sit in the middle of the capsule: nanovg's own middle alignment centres the
// whole line, descenders included, and the word looks too high or too low.
inline void drawCapsule(NVGcontext* vg, float x, float y, float w, float h, float px,
    const CapsuleInk& ink, const char* label, bool dot, float alpha = 1.f)
{
    auto fill = ink.fill;
    fill.a = alpha;
    drawRect(vg, x, y, w, h, fill, isOnyx() ? h / 2.f : 4.f);

    const float cy = y + h / 2.f;
    if (label[0] == '-' && !label[1]) { // a drawn minus: the glyph never sits in the middle
        drawRect(vg, x + w / 2.f - px * 0.3f, cy - 1.f, px * 0.6f, 2.f, ink.text, 1.f);
        return;
    }
    if (dot) {
        nvgBeginPath(vg);
        nvgCircle(vg, x + 8.f, cy, 3.f);
        nvgFillColor(vg, ink.dot);
        nvgFill(vg);
    }

    // cap height / em: Onest 707 / 1000; the shared font of the console is close to it
    constexpr float CAP = 0.71f;
    const float tx = dot ? x + 15.f : x + w / 2.f;
    const float baseline = cy + px * CAP / 2.f;
    const bool bold = useBoldFont(vg, true);
    nvgFontSize(vg, px);
    nvgTextAlign(vg, (dot ? NVG_ALIGN_LEFT : NVG_ALIGN_CENTER) | NVG_ALIGN_BASELINE);
    nvgFillColor(vg, ink.text);
    nvgText(vg, tx, baseline, label, nullptr);
    if (!bold) { // the shared font has one weight: a second pass reads as semibold
        nvgText(vg, tx + 0.4f, baseline, label, nullptr);
    }
    dropCapsuleFont(vg);
}

} // namespace sphaira::ui::gfx
