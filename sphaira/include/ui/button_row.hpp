#pragma once

// Two buttons in one row of a dialog. Pure logic, no libnx: host test in tests/test_button_row.cpp.

namespace sphaira::ui {

// The width of the left button. Each one says what its text and margins need. Halves when both fit, otherwise
// the row is shared in proportion: the button with the long text takes the room that its neighbour does not use.
constexpr auto SplitRow(float width, float need_left, float need_right) -> float {
    const float half = width / 2.f;
    if (need_left <= half && need_right <= half) {
        return half;
    }
    return width * need_left / (need_left + need_right);
}

} // namespace sphaira::ui
