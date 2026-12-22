#pragma once

#include "ui/types.hpp"
#include "nanovg.h"

namespace sphaira::ui::gfx {

// Draws the Switch 2 style cursor ring around v (inner edge on v, rounded by
// radius, size px wide). Returns false (draws nothing) when neither the
// option nor the theme asks for it, so the caller draws the classic cursor.
bool drawCursorSwitch2(NVGcontext* vg, const Theme* theme, float size, const Vec4& v, float radius);

// The same wheel as a plain ring without a glow, for the Onyx theme: inner edge on v, size px wide.
// Here the colours also change along the corners, so circles and pills look right.
void drawWheelRing(NVGcontext* vg, float size, const Vec4& v, float radius);

} // namespace sphaira::ui::gfx
