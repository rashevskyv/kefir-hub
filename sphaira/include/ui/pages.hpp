#pragma once

// A page that was opened from another one, and an open folder, lie on a sheet of frosted glass over the level before it.
// The glass flies in from the right when the level opens and goes back when it closes. Both pages are pictures during the
// flight (ui/offscreen.hpp); at rest the page is live again and only the glass under it is a picture.
// Main thread only. What takes a picture must not run between nvgBeginFrame and nvgEndFrame.

#include "ui/widget.hpp"

#include <functional>
#include <memory>
#include <span>

namespace sphaira::ui::menu {
struct MenuBase;
}

namespace sphaira::ui::pages {

using DrawFunc = std::function<void(NVGcontext*, Theme*)>;

// once per frame, before anything goes to the screen: starts the flight of a new page and moves the running one.
// hidden: something else owns the screen.
void Prepare(std::span<const std::unique_ptr<Widget>> widgets, bool hidden);

// true while a level opens or closes: DrawFlight takes the place of the page on screen
auto Moving() -> bool;
void DrawFlight(NVGcontext* vg, const Theme* theme);

// before the widget goes
void Closed(Widget& widget);

// Homebrew folders. Both before the menu changes what it shows. The folders of the file browser are not levels: one
// goes through many of them in a row (owner, 2026-12-30).
// redraw: draws the level under the folder at any time (a new theme needs it).
void OpenFolder(menu::MenuBase& menu, DrawFunc redraw);
void CloseFolder(menu::MenuBase& menu);
// the menu shows a folder that was not opened step by step: no flight
void SetFolder(menu::MenuBase& menu, DrawFunc redraw);
// the menu is at its top level again, or it goes
void DropFolders(const menu::MenuBase& menu);

// a picture is being taken: the page leaves the background out
auto InPicture() -> bool;

// the glass under the content of the menu, nothing on a top level
void DrawGlass(NVGcontext* vg, const Theme* theme, const menu::MenuBase& menu);

// dark text, so what lies under it must be light
auto IsLight(const Theme* theme) -> bool;

// the theme changed: new pictures at the next frame
void Refresh();

// before the GPU objects of App go
void Exit();

} // namespace sphaira::ui::pages
