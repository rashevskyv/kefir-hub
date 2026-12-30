#pragma once

#include "nanovg.h"
#include "rom_games.hpp"
#include "ui/types.hpp"

namespace sphaira::ui::gfx {

// the pad, the console or the disc of a system as two white layers, like the icons of vector_icon.hpp
void drawPlatformIcon(NVGcontext* vg, float x, float y, float size, rom::PlatformIcon icon, float alpha = 1.f);

// a tile in the colour of the system with its icon in the middle of the part above `strip` (the height of the band
// with the numbers at the bottom, 0: none). alpha: how solid the icon is
void drawPlatformTile(NVGcontext* vg, const Vec4& v, const rom::PlatformLook& look, float radius, float strip = 0.f, float alpha = 1.f);

// the dark band at the bottom of a tile with one or two centred lines; `second` may be empty. picture: the tile is a
// picture of the user, the band is darker
void drawTileStrip(NVGcontext* vg, const Vec4& v, float radius, const char* first, const char* second, bool picture = false);
auto tileStripHeight(bool two_lines) -> float;

// a tile that is an action, not a thing: a dashed frame with a plus or a download arrow
void drawActionTile(NVGcontext* vg, const Vec4& v, float radius, const NVGcolor& colour, bool download);

} // namespace sphaira::ui::gfx
