#pragma once

// A page that was opened from another page lies over it like a sheet of frosted glass: a narrow edge of the lower level
// stays in sight around it. The sheet comes from the front when it opens and goes back there when it closes.

#include "ui/nvg_onyx.hpp"
#include "ui/page_pose.hpp"
#include "ui/widget.hpp"

namespace sphaira::ui::pages {

// once per drawn frame, before the pages. top: the page on screen, nullptr when a box hides it. The answer is Moving().
auto BeginFrame(const Widget* top) -> bool;

// true while a page opens or closes: App draws the background once, in its place, and the pages leave it out
auto Moving() -> bool;

// before the widget goes: the one under it comes back to the front, see DrawClosed
void Closed(const Widget& widget);

// the sheet of the page that closed. Only the glass: the page itself is gone.
void DrawClosed(NVGcontext* vg, Theme* theme);

// the glass of a page. levels: how many pages are under it.
void DrawSheet(NVGcontext* vg, const Theme* theme, size_t levels);

// one frame of a move from 0 to 1 or back. A slow frame (a page that loads its content) does not eat the animation.
auto Step(float cur, float target) -> float;

// around the drawing of a page that moves. Other widgets stay as they are.
struct Scope {
    Scope(NVGcontext* vg, Widget& widget);
    Scope(NVGcontext* vg, const Pose& pose);
private:
    motion::Fade m_fade;
};

} // namespace sphaira::ui::pages
