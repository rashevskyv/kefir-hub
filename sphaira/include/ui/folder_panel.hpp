#pragma once

// Where an open Homebrew folder stands: a centred panel over the dimmed top level,
// with the same three layouts as the menu, one size smaller.

namespace sphaira::ui::folder_panel {

struct Box {
    float x, y, w, h;
};

struct Geometry {
    Box panel;
    Box view; // what the list may draw in
    Box item; // the first item
    float pad_x, pad_y;
    int columns, page;
};

constexpr float RADIUS = 22.f;

// layout: grid::LayoutType_ (0 list, 1 icons, 2 cards). Onyx names a tile under it, so its rows stand apart.
constexpr auto Make(int layout, bool onyx) -> Geometry {
    Geometry g{};
    float content{};
    if (layout == 0) {
        g = {{}, {}, {154.f, 0.f, 972.f, 58.f}, 0.f, 2.f, 1, 7};
        content = 7 * 60.f - 2.f;
    } else if (layout == 1) {
        const float pad = onyx ? 44.f : 24.f;
        g = {{}, {}, {155.f, 0.f, 140.f, 140.f}, 26.f, pad, 6, 12};
        content = 2 * 140.f + pad + (onyx ? pad : 0.f);
    } else {
        g = {{}, {}, {154.f, 0.f, 316.f, 134.f}, 12.f, 12.f, 3, 9};
        content = 3 * 134.f + 24.f;
    }

    const float height = content + 82.f;
    const float y = static_cast<int>(366.f - height / 2.f);
    g.panel = {130.f, y, 1020.f, height};
    g.item.y = y + 60.f;
    g.view = {g.item.x, g.item.y, 972.f, content};
    return g;
}

// between the header (87) and the footer (646) of a menu
constexpr auto Fits(const Geometry& g) -> bool {
    return g.panel.y >= 87.f && g.panel.y + g.panel.h <= 646.f;
}
static_assert(Fits(Make(0, false)) && Fits(Make(1, false)) && Fits(Make(1, true)) && Fits(Make(2, false)));

} // namespace sphaira::ui::folder_panel
