#pragma once

// Reveal: where a list has to stand so that the cursor is in sight, with one more row past it on both sides: the list moves
// when the cursor goes to the row before the last one, not when it falls off the edge.
// Pure logic, no libnx: host test in tests/test_list_scroll.cpp.

#include <algorithm>
#include <cstdint>

namespace sphaira::ui::list_scroll {

// all in pixels: yoff = the scroll now, top = the place of the row, row = its height with the gap,
// view = the height of the whole rows on screen, total = the height of all rows.
// A tap keeps the rows under the finger: no margin then. With two rows on screen there is no place for one.
inline auto Reveal(float yoff, float top, float row, float view, float total, bool margin = true) -> float {
    const float extra = margin && view > row * 2.5f ? row : 0.f;
    if (top - extra < yoff) {
        yoff = top - extra;
    } else if (top + row + extra > yoff + view) {
        yoff = top + row + extra - view;
    }
    return std::clamp(yoff, 0.f, std::max(0.f, total - view));
}

// The cursor after one press down or up. `row` = cells in a row; `step` = `row` for Down and Up, 1 for Left and Right.
// Past the end the cursor comes round; Down and Up stay in their column.
inline auto Down(int64_t index, int64_t step, int64_t row, int64_t count, bool wrap) -> int64_t {
    if (index + step < count) return index + step;
    // only the last row comes round: off a full row above a short one the cursor lands on the last entry
    if (wrap && index >= (count - 1) / row * row) return step == row ? index % row : 0;
    return count - 1;
}

inline auto Up(int64_t index, int64_t step, int64_t row, int64_t count, bool wrap) -> int64_t {
    if (index >= step) return index - step;
    if (!wrap) return 0;
    // the column may have no entry in a short last row: the last entry then
    return step == row ? std::min((count - 1) / row * row + index, count - 1) : count - 1;
}

// A grid with empty cells (the room of a section label, the rest of a short row): where Up or Down (dir -1, 1) goes
// from the cell it landed on. The filled cell of that row at its column or left of it; a row with none is passed
// over, round the ends. A filled cell stays. -1: no filled cell at all.
template <typename F>
auto SkipGap(int64_t cell, int64_t dir, int64_t row, int64_t count, F&& filled) -> int64_t {
    const auto rows = (count + row - 1) / row;
    auto line = cell / row;
    for (int64_t n = 0; n < rows; n++, line = (line + dir + rows) % rows) {
        for (auto i = line * row + cell % row; i >= line * row; i--) {
            if (i < count && filled(i)) return i;
        }
    }
    return -1;
}

// Calls visit(index) for the rows first..last-1, then for up to `reach` rows past each end, the nearest first.
// Stops when visit() returns true, and returns that.
template <typename F>
auto VisitNear(int64_t first, int64_t last, int64_t count, int64_t reach, F&& visit) -> bool {
    first = std::clamp<int64_t>(first, 0, count);
    last = std::clamp<int64_t>(last, first, count);
    for (auto i = first; i < last; i++) {
        if (visit(i)) return true;
    }
    for (int64_t d = 0; d < reach; d++) {
        if (last + d < count && visit(last + d)) return true;
        if (first - 1 - d >= 0 && visit(first - 1 - d)) return true;
    }
    return false;
}

} // namespace sphaira::ui::list_scroll
