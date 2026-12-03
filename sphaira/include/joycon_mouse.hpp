#pragma once

#include <switch.h>
#include "nanovg.h"

// Switch 2 Joy-Con mouse (port of Fire 33a9cced): a Joy-Con set down on a
// surface moves a cursor, and its ZL or ZR is a touch at the cursor.
// Main thread only. On Switch 1 every call is a no-op.
namespace sphaira::joycon_mouse {

#if defined(__SWITCH2__)
void Init();
void Exit();
// Adds a touch at the cursor while the click is held and no finger touches.
void Update(HidTouchScreenState& state);
// Buttons the mouse owns while the cursor shows; mask them out of the pad.
auto ClaimedButtons() -> u64;
void Draw(NVGcontext* vg);
#else
inline void Init() {}
inline void Exit() {}
inline void Update(HidTouchScreenState&) {}
inline auto ClaimedButtons() -> u64 { return 0; }
inline void Draw(NVGcontext*) {}
#endif

} // namespace sphaira::joycon_mouse
