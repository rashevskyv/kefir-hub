// Host test for the scroll margin of every list (sphaira/include/ui/list_scroll.hpp).
//
//     g++ -std=c++20 -Wall -Wextra -Werror -I sphaira/include tests/test_list_scroll.cpp -o /tmp/t && /tmp/t

#include <cmath>
#include <cstdio>
#include <vector>
#include "ui/list_scroll.hpp"

using sphaira::ui::list_scroll::Down;
using sphaira::ui::list_scroll::Reveal;
using sphaira::ui::list_scroll::Up;
using sphaira::ui::list_scroll::VisitNear;

static int g_fail = 0;

#define CHECK(expr)                                                     \
    do {                                                                \
        if (!(expr)) {                                                  \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr); \
            g_fail = 1;                                                 \
        }                                                               \
    } while (0)

// walks the cursor from the first row to the last and back; every step must keep it and its neighbours in sight
static void Walk(int page, int rows, float row_h) {
    const float view = page * row_h, total = rows * row_h;
    const int margin = page >= 3 ? 1 : 0;
    float yoff = 0.f;
    const auto step = [&](int cur) {
        const float old = yoff;
        yoff = Reveal(yoff, cur * row_h, row_h, view, total);
        const int first = static_cast<int>(std::lround(yoff / row_h));
        CHECK(std::fabs(yoff - first * row_h) < 0.01f); // a whole row on top
        CHECK(std::fabs(yoff - old) < row_h * 1.01f);   // one row for one press
        CHECK(cur - margin >= first || first == 0);
        CHECK(cur + margin <= first + page - 1 || first == std::max(0, rows - page));
        CHECK(cur >= first && cur < first + page);
    };
    for (int i = 0; i < rows; i++) step(i);
    for (int i = rows - 1; i >= 0; i--) step(i);
    CHECK(yoff == 0.f);
}

// the icons ahead of the cursor: the rows in sight first, then outwards, never outside the list
static void Near() {
    std::vector<int64_t> seen;
    const auto all = [&](int64_t i) { seen.push_back(i); return false; };
    CHECK(!VisitNear(4, 6, 20, 3, all));
    CHECK((seen == std::vector<int64_t>{4, 5, 6, 3, 7, 2, 8, 1}));
    seen.clear();
    CHECK(!VisitNear(0, 6, 4, 3, all)); // everything is on screen
    CHECK((seen == std::vector<int64_t>{0, 1, 2, 3}));
    seen.clear();
    CHECK(!VisitNear(0, 6, 0, 3, all));
    CHECK(seen.empty());
    // one icon a frame: each call stops at the first row without one, so all rows get theirs one by one
    std::vector<bool> loaded(20);
    int frames = 0;
    while (VisitNear(4, 6, 20, 3, [&](int64_t i) { return !loaded[i] && (loaded[i] = true); })) frames++;
    CHECK(frames == 8);
}

// the cursor comes round in its own column; Left and Right (step 1) run through the whole grid as before
static void Wrap() {
    CHECK(Down(7, 3, 3, 9, true) == 1); // 3 columns, three full rows
    CHECK(Up(1, 3, 3, 9, true) == 7);
    CHECK(Down(5, 3, 3, 8, true) == 7); // a short last row: off a full row above it, the last entry
    CHECK(Down(7, 3, 3, 8, true) == 1);
    CHECK(Up(1, 3, 3, 8, true) == 7);
    CHECK(Up(2, 3, 3, 8, true) == 7); // no entry in this column there
    CHECK(Down(2, 4, 4, 3, true) == 2); // one row only: nothing to come round to
    CHECK(Up(2, 4, 4, 3, true) == 2);
    CHECK(Down(8, 1, 1, 9, true) == 0); // a list
    CHECK(Up(0, 1, 1, 9, true) == 8);
    CHECK(Down(8, 1, 3, 9, true) == 0); // Right and Left in a grid
    CHECK(Up(0, 1, 3, 9, true) == 8);
    CHECK(Down(7, 3, 3, 9, false) == 8); // no wrap
    CHECK(Up(1, 3, 3, 9, false) == 0);
}

// three in a row: an empty label row, five entries (3..7, cell 8 empty), an empty label row, one entry (12)
static void Gaps() {
    using sphaira::ui::list_scroll::SkipGap;
    const auto filled = [](std::int64_t i) { return (i >= 3 && i <= 7) || i == 12; };
    CHECK(SkipGap(4, 1, 3, 13, filled) == 4);    // a filled cell stays
    CHECK(SkipGap(8, 1, 3, 13, filled) == 7);    // down into a short row: its last entry
    CHECK(SkipGap(11, 1, 3, 13, filled) == 12);  // down across a label row
    CHECK(SkipGap(1, 1, 3, 13, filled) == 4);    // down from the bottom, round to the label row: the same column
    CHECK(SkipGap(2, -1, 3, 13, filled) == 12);  // up from the top, round to the last row
    CHECK(SkipGap(10, -1, 3, 13, filled) == 7);  // up across a label row into a short row
}

int main() {
    Near();
    Wrap();
    Gaps();

    for (const int page : {2, 3, 6, 7}) {
        for (const int rows : {1, 2, 3, 7, 8, 50}) {
            Walk(page, rows, 80.f);
            Walk(page, rows, 83.7f);
        }
    }

    // 7 rows on screen: the list still stands on row 5 (index), and moves on the way to the last visible one
    CHECK(Reveal(0.f, 5 * 80.f, 80.f, 7 * 80.f, 50 * 80.f) == 0.f);
    CHECK(Reveal(0.f, 6 * 80.f, 80.f, 7 * 80.f, 50 * 80.f) == 80.f);
    // the same on the way up
    CHECK(Reveal(800.f, 11 * 80.f, 80.f, 7 * 80.f, 50 * 80.f) == 800.f);
    CHECK(Reveal(800.f, 10 * 80.f, 80.f, 7 * 80.f, 50 * 80.f) == 720.f);
    // the ends have no neighbour to show
    CHECK(Reveal(0.f, 49 * 80.f, 80.f, 7 * 80.f, 50 * 80.f) == 43 * 80.f);
    // a tap on the last row does not move the rows under the finger
    CHECK(Reveal(0.f, 6 * 80.f, 80.f, 7 * 80.f, 50 * 80.f, false) == 0.f);
    // a list between two rows after a finger scroll lands on a whole row again
    CHECK(Reveal(37.f, 0.f, 80.f, 7 * 80.f, 50 * 80.f) == 0.f);

    std::printf("list_scroll: %s\n", g_fail ? "FAILED" : "ok");
    return g_fail;
}
