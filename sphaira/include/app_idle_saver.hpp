#pragma once

#include "ui/types.hpp"

namespace sphaira::idle_saver {

// once per frame from App::Update(). `can_start`: only the plain Hub is on screen and no job runs.
// Returns true while the saver owns the input: the caller must not update the widgets.
auto Update(const Controller* controller, const TouchInfo* touch, bool can_start) -> bool;

// seconds since the last press, stick move or touch (tracked in Update, even while a dialog is open).
auto SecondsSinceInput() -> double;

// at app exit: gives the screen back if the saver is active (brightness, auto-brightness, lbl).
void Exit();

// the saver covers the whole screen: nothing under it needs to move.
auto OwnsScreen() -> bool;

// last thing drawn before the notifications; paints nothing unless the saver owns the screen.
void Draw(NVGcontext* vg, Theme* theme);

} // namespace sphaira::idle_saver
