#pragma once

// The rows of the "All games" tab (Switch 2 Games screen) and their order.
// libnx-free so it has a host test (tests/test_all_games_sort.cpp).

#include <cstdint>
#include <string>
#include <strings.h>

namespace sphaira::ui::menu::games {

struct Row {
    bool file{};       // a game from a file (`path`), else an installed one (`app_id`)
    uint64_t app_id{};
    std::string path;
    std::string name;
    uint64_t size{};

    bool SameGame(const Row& o) const {
        return file == o.file && (file ? path == o.path : app_id == o.app_id);
    }
};

// stored in the config: append only
enum SortBy { SortBy_Name, SortBy_Size, SortBy_FilesFirst, SortBy_InstalledFirst };

// `descending` turns the names and the sizes around, never which kind comes first
inline bool Before(const Row& a, const Row& b, int64_t sort, bool descending) {
    if (a.file != b.file && sort == SortBy_FilesFirst) {
        return a.file;
    }
    if (a.file != b.file && sort == SortBy_InstalledFirst) {
        return b.file;
    }
    int c = sort == SortBy_Size ? (a.size > b.size) - (a.size < b.size) : 0;
    if (!c) {
        c = strcasecmp(a.name.c_str(), b.name.c_str());
    }
    return descending ? c > 0 : c < 0;
}

} // namespace sphaira::ui::menu::games
