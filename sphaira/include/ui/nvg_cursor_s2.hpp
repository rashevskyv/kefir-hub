#pragma once

#include "ui/types.hpp"
#include "nanovg.h"

namespace sphaira::ui::gfx {

// Draws the Switch 2 style cursor ring around v (inner edge on v, rounded by
// radius, size px wide). Returns false (draws nothing) when neither the
// option nor the theme asks for it, so the caller draws the classic cursor.
bool drawCursorSwitch2(NVGcontext* vg, const Theme* theme, float size, const Vec4& v, float radius);

} // namespace sphaira::ui::gfx
