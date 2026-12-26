#pragma once

#include "nanovg.h"

namespace sphaira::ui::blur {

// Frosted glass: replaces what is already drawn inside the rounded rect (in the current nanovg
// units) with a blurred copy of itself. Draw the tint over it. False where there is no blur
// (Switch 2, no memory): draw the panel nearly opaque then.
auto Draw(NVGcontext* vg, float x, float y, float w, float h, float radius) -> bool;

void Exit();

} // namespace sphaira::ui::blur
