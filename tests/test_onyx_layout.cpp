// The Onyx theme moves the lists of the Hub to the distances of Onyx Shell: nothing leaves the screen, no page changes its size.
#include "ui/onyx_layout.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>

using namespace sphaira::ui::onyx;

namespace {
bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }
float Right(const ListGeometry& g, int columns) {
    return g.item.x + g.item.w * float(columns) + g.pad_x * float(columns - 1);
}
} // namespace

int main() {
    // rows of the games list: the same step of 72, a gap of 10
    const auto rows = Relayout(1, {{40, 97, 1200, 539}, {75, 110, 1130, 70}, 0, 2});
    assert(rows.item.x == EDGE && Near(Right(rows, 1), 1216.f));
    assert(rows.item.h == 62.f && rows.pad_y == 10.f);

    // rows of the file browser touch each other in the other themes
    const auto files = Relayout(1, {{75, 129, 1130, 517}, {75, 129, 1130, 60}, 0, 0});
    assert(files.item.h == 56.f && files.pad_y == 4.f);

    // tiles and detail cards fill the width between the margins
    const auto tiles = Relayout(6, {{40, 97, 1200, 539}, {93, 186, 174, 174}, 10, 10});
    assert(tiles.item.y == 115.f && Near(Right(tiles, 6), 1216.f));
    // the saves: the name of a group is 30 px above its first tile and stays under the tab bar, two rows still fit
    const auto saves = Relayout(6, {{40, 148, 1200, 488}, {93, 202, 174, 174}, 10, 10});
    assert(saves.item.y - 30.f - 12.f > 138.f);
    assert(saves.item.y + saves.item.h * 2.f + saves.pad_y * 2.f <= 148.f + 488.f);
    // the games under their tabs have no such name
    assert(Relayout(6, {{40, 143, 1200, 493}, {93, 232, 174, 174}, 10, 10}).item.y == 161.f);
    const auto cards = Relayout(3, {{40, 97, 1200, 539}, {75, 110, 370, 155}, 10, 10});
    assert(Near(Right(cards, 3), 1216.f) && cards.item.h + cards.pad_y == 165.f);

    // the two columns of the settings: 64 to the left, 64 to the right
    const auto column = Relayout(1, {{76, 138, 300, 448}, {76, 138, 300, 56}, 0, 0});
    assert(column.item.x == EDGE && column.item.w == 312.f && column.item.h == 56.f);
    const auto items = Relayout(1, {{420, 132, 780, 462}, {420, 132, 780, 66}, 0, 0});
    assert(items.item.x == 406.f && Near(Right(items, 1), 1216.f) && items.item.h == 58.f);
    assert(!IsCardRow(1, {76, 138, 300, 56}) && IsCardRow(1, {75, 132, 1130, 44}));

    // the file browser with its sources: both columns end at the margins, the space between them stays
    const auto sources = Relayout(1, {{30, 87, 310, 559}, {40, 130, 285, 60}, 0, 0});
    assert(sources.item.x == EDGE && Near(Right(sources, 1), 325.f));
    const auto beside = Relayout(1, {{340, 87, 880, 559}, {355, 130, 850, 60}, 0, 0});
    assert(beside.item.x == 355.f && Near(Right(beside, 1), 1216.f));

    // a panel and the lines of a log keep their place
    const auto panel = Relayout(1, {{830, 122, 450, 490}, {830, 122, 450, 70}, 0, 0});
    assert(panel.item.x == 830.f && panel.item.w == 450.f && panel.item.h == 60.f);
    const auto log = Relayout(1, {{40, 97, 1200, 539}, {45, 100, 1190, 28}, 0, 0});
    assert(log.item.h == 28.f && log.pad_y == 0.f);

    // text: nothing under 17 px where a menu asks for 11 or more, large text as it is, never a jump
    assert(TextSize(11.f) > 16.9f && TextSize(13.f) > 17.8f && TextSize(28.f) == 28.f);
    for (float s = 1.f; s < 40.f; s += 0.5f) {
        assert(TextSize(s + 0.5f) > TextSize(s) && TextSize(s + 0.5f) - TextSize(s) < 0.9f && TextSize(s) >= s);
    }

    std::puts("test_onyx_layout: ok");
}
