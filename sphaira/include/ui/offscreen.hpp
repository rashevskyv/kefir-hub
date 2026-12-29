#pragma once

// Pictures that nanovg draws in place of the screen. Main thread only, and never between nvgBeginFrame and nvgEndFrame.

#include "nanovg.h"

#include <functional>

namespace sphaira::ui::offscreen {

using DrawFunc = std::function<void(NVGcontext*)>;

// an empty picture, w by h pixels, to be freed with nvgDeleteImage. 0: no memory for it.
auto Create(int w, int h) -> int;

// clears the picture and draws into it. page_w, page_h: its size in the coordinates of draw.
// Only a picture as large as the screen takes any shape, a smaller one takes rectangles.
auto Draw(int image, float page_w, float page_h, const DrawFunc& draw) -> bool;

// pixels of the screen per unit of a 1280x720 page
auto Scale() -> float;

// before the GPU objects of App go
void Exit();

} // namespace sphaira::ui::offscreen
