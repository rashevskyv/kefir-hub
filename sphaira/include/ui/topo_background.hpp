#pragma once

#include "nanovg.h"

// The slow topographic lines of Onyx Shell behind the menus of the Onyx theme (option "Animated background").
// App::Draw paints them under everything; a menu asks for them with Request() and then skips its own background.
// Main thread only.
namespace sphaira::ui::topo {

// first thing in a frame: the lines are on when a menu asked for them in the last one
void BeginFrame(bool onyx_theme);

// Switch 1: the height map goes to its own textures before the frame's render target is bound,
// the lines go straight to the frame after it.
void DrawField();
void DrawLines();

// applet mode and Switch 2: simpler lines drawn by nanovg, no textures and no shaders of our own.
void DrawFallback(NVGcontext* vg);

// true: the lines are on screen in this frame, do not paint over them. Also keeps them on for the next frame.
auto Request() -> bool;

// before the renderer goes away
void Exit();

} // namespace sphaira::ui::topo
