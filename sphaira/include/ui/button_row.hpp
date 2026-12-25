#pragma once

// Two buttons in one row of a dialog. Pure logic, no libnx: host test in tests/test_button_row.cpp.

namespace sphaira::ui {

// The width of the left button. Each one says what its text and good margins need. Halves when both fit. Otherwise
// the button with the long text takes room from its neighbour until the margins of both are the same.
constexpr auto SplitRow(float width, float need_left, float need_right) -> float {
    const float half = width / 2.f;
    if (need_left <= half && need_right <= half) {
        return half;
    }
    const float need = need_left + need_right;
    return need <= width ? need_left + (width - need) / 2.f : width * need_left / need;
}

} // namespace sphaira::ui
