// Two buttons of a dialog share their row: a long text gets the room that its neighbour does not use.
#include "ui/button_row.hpp"

#include <cassert>
#include <cstdio>
#include <utility>

using sphaira::ui::SplitRow;

int main() {
    constexpr float W = 770.f;

    // both fit, or not measured yet: two halves
    assert(SplitRow(W, 0.f, 0.f) == 385.f);
    assert(SplitRow(W, 385.f, 120.f) == 385.f);

    // "Cancel | Link and reboot" in Ukrainian: both get at least what they need, whichever side the long one is on
    for (const auto& [a, b] : {std::pair{206.f, 431.f}, std::pair{431.f, 206.f}, std::pair{382.f, 388.f}}) {
        const float left = SplitRow(W, a, b);
        assert(left >= a && W - left >= b);
    }

    // the room that is left over goes to both in equal parts, so the texts have equal margins
    assert(SplitRow(W, 206.f, 431.f) == 206.f + 66.5f);

    // too much for the row: both lose the same share, none disappears
    const float left = SplitRow(W, 400.f, 600.f);
    assert(left > 307.9f && left < 308.1f);

    std::puts("test_button_row: ok");
}
