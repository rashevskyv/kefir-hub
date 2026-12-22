#pragma once

#include "ui/types.hpp"
#include "ui/motion.hpp"
#include "nanovg.h"

// The look of the Onyx theme (Theme::onyx) and the state of the animations.
// Every shape helper here draws exactly the old shape for the other themes.
namespace sphaira::ui::gfx {

// Onyx: every card, row and tile has one radius. Other themes: the radius that the caller had.
auto cardRadius(const Theme* theme, float fallback) -> float;

// text of a row that cannot be used now
auto disabledColour(const Theme* theme) -> NVGcolor;

// a dialog in the middle of the screen
void drawDialog(NVGcontext* vg, const Theme* theme, const Vec4& v, float fallback = 5.f);

// a panel at an edge of the screen: Onyx rounds the corners that look into the screen, other themes keep it square.
void drawSheet(NVGcontext* vg, const Theme* theme, const Vec4& v, ThemeEntryID id);

// the focus ring of Onyx Shell: the colour wheel of the Switch 2 cursor behind a dark gap, no glow. false (nothing drawn) for the other themes.
bool drawCursorOnyx(NVGcontext* vg, const Theme* theme, float size, const Vec4& v, float radius);

// sets the accent colours of the theme to the one picked in Onyx Shell (its theme.ini on the SD card)
void applyOnyxAccent(Theme& theme);

} // namespace sphaira::ui::gfx

namespace sphaira::ui {
struct Widget;
}

namespace sphaira::ui::motion {

// once per drawn frame: measures the time since the last one
void BeginFrame();
auto FrameDelta() -> float; // seconds

// steps the animation of the item under the cursor and keeps 60 fps until it is at rest
void StepFocus(Focus& focus);

// around the drawing of the item under the cursor: scales it while it is pressed and tells the ring how far it popped
struct FocusScope {
    FocusScope(NVGcontext* vg, const Focus& focus, const Vec4& v);
    ~FocusScope();
    FocusScope(const FocusScope&) = delete;
private:
    NVGcontext* const m_vg;
};

// around the first frames of a widget: a page rises, a dialog grows, a panel slides in from its edge
struct OpenScope {
    OpenScope(NVGcontext* vg, Widget& widget);
    ~OpenScope();
    OpenScope(const OpenScope&) = delete;
private:
    NVGcontext* const m_vg;
};

// how far the page that is drawn now still has to rise. Its background cancels it: only the content moves.
auto PageOffset() -> float;

} // namespace sphaira::ui::motion
