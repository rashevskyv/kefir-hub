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
