// The order of the "All games" tab: by name, by size, one kind first.
#include "ui/menus/all_games_sort.hpp"

#include <algorithm>
#include <cassert>
#include <vector>

using namespace sphaira::ui::menu::games;

static std::string Order(int64_t sort, bool descending) {
    std::vector<Row> rows{
        {false, 1, "", "zelda", 30},
        {true, 2, "/Games/a.nup", "Mario", 20},
        {false, 2, "", "mario", 10},
        {true, 3, "/Games/b.nup", "Animal", 20},
    };
    std::ranges::stable_sort(rows, [&](const Row& a, const Row& b) { return Before(a, b, sort, descending); });
    std::string out;
    for (const auto& r : rows) {
        out += std::string{r.file ? "f:" : "i:"} + r.name + " ";
    }
    return out;
}

int main() {
    assert(Order(SortBy_Name, false) == "f:Animal f:Mario i:mario i:zelda "); // the case does not matter
    assert(Order(SortBy_Name, true) == "i:zelda f:Mario i:mario f:Animal ");
    assert(Order(SortBy_Size, false) == "i:mario f:Animal f:Mario i:zelda "); // the same size: by name
    assert(Order(SortBy_FilesFirst, false) == "f:Animal f:Mario i:mario i:zelda ");
    assert(Order(SortBy_FilesFirst, true) == "f:Mario f:Animal i:zelda i:mario "); // files stay first
    assert(Order(SortBy_InstalledFirst, false) == "i:mario i:zelda f:Animal f:Mario ");

    // one game both installed and as a file is two rows
    const Row installed{false, 2, "", "Mario", 10}, file{true, 2, "/Games/a.nup", "Mario", 20};
    assert(!installed.SameGame(file) && installed.SameGame(installed));
    assert(!file.SameGame(Row{true, 2, "/Games/b.nup", "Mario", 20}));
}
