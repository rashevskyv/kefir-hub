#pragma once

// The distances of Onyx Shell for the lists of the Hub: side margins of 64, rows and cards with a gap around them.
// Pure logic, no libnx: host test in tests/test_onyx_layout.cpp.

#include <algorithm>

namespace sphaira::ui::onyx {

constexpr float EDGE = 64.f;             // the side margin of every screen
constexpr float WIDTH = 1280.f - EDGE * 2.f;
constexpr float SCROLLBAR_X = 1240.f;

// The menus ask for texts of 13 to 16 px, too small on the 5.5 inch screen of a Switch Lite. Onyx draws the small ones
// larger (13 -> 18, 16 -> 19, 20 -> 21) and keeps the large ones. Continuous: a loop that shrinks a text still ends.
constexpr auto TextSize(float size) -> float {
    return size < 10.f ? size * 1.65f : std::max(size, 12.f + size * 0.45f);
}

struct Box {
    float x, y, w, h;
};

struct ListGeometry {
    Box view;           // what the list may draw in
    Box item;           // the first item
    float pad_x, pad_y; // to the next item
};

// a row is a card of its own from this size. Narrower lists are columns of categories, lower rows are lines of text.
// item: as the menu asked for it, before Relayout().
constexpr auto IsCardRow(int columns, const Box& item) -> bool {
    return columns == 1 && item.w >= 330.f && item.h >= 44.f;
}

// Where a list of the Hub goes under the Onyx theme. A page keeps its number of items: rows keep their step,
// only the game tiles get a taller one, for the name under each tile.
constexpr auto Relayout(int columns, ListGeometry g) -> ListGeometry {
    const bool left = g.item.x >= 70.f && g.item.x <= 95.f;
    const bool card = IsCardRow(columns, g.item);

    if (columns == 6 && g.item.w == 174.f) {
        // the saves (148) start lower: the name of the first group of backups stands between the tabs and the tiles
        g.item = {EDGE, g.view.y + (g.view.y == 148.f ? 40.f : 18.f), 172.f, 172.f};
        g.pad_x = 24.f;
        g.pad_y = 44.f;
    } else if (columns == 3 && g.item.w == 370.f && left) {
        g.pad_x = 20.f;
        g.item.x = EDGE;
        g.item.w = (WIDTH - g.pad_x * 2.f) / 3.f;
        g.pad_y += 10.f;
        g.item.h -= 10.f;
    } else if (columns == 1 && left && g.item.w >= 1060.f) {
        g.item.x = g.view.x = EDGE;
        g.item.w = g.view.w = WIDTH;
    } else if (columns == 1 && left && g.item.w >= 280.f && g.item.w <= 310.f) {
        // the categories of the settings and, below, their rows
        g.item.w = g.view.w = g.item.w + g.item.x - EDGE;
        g.item.x = g.view.x = EDGE;
    } else if (columns == 1 && g.item.x == 420.f && g.item.w == 780.f) {
        g.item.x = g.view.x = 406.f;
        g.item.w = g.view.w = 1280.f - EDGE - 406.f;
    } else if (columns == 1 && g.item.x < 60.f && g.item.w == 285.f) {
        // the sources of the file browser and, below, the files beside them
        g.item.w += g.item.x - EDGE;
        g.item.x = EDGE;
    } else if (columns == 1 && g.item.x >= 350.f && g.item.x <= 370.f && g.item.w >= 830.f) {
        g.item.w = 1280.f - EDGE - g.item.x;
    }

    if (card) {
        const float step = g.item.h + g.pad_y;
        g.pad_y = std::max(g.pad_y, step >= 70.f ? 10.f : step >= 66.f ? 8.f : 4.f);
        g.item.h = step - g.pad_y;
    }
    return g;
}

} // namespace sphaira::ui::onyx
