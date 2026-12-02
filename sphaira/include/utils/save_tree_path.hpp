#pragma once

// Path layout of the "saves" tree that FTP and the web server show (the same
// tree as the MTP "Saves" drive): /<game>/<save type>/<path inside the save>.
// libnx-free, so it has a host test (tests/test_save_tree_path.cpp).

#include <string>
#include <string_view>

namespace sphaira::save_tree {

struct Path {
    std::string game; // level 1.
    std::string type; // level 2.
    std::string rest{"/"}; // path inside the mounted save, always starts with '/'.
    int depth{}; // 0 = root, 1 = game, 2 = game/type, 3 = inside the save.
};

// empty components ("//game", "game//x") are skipped, a trailing '/' is ignored.
inline auto Parse(std::string_view path) -> Path {
    Path out{};
    size_t i = 0;
    for (int level = 0; level < 2; level++) {
        while (i < path.size() && path[i] == '/') {
            i++;
        }
        if (i >= path.size()) {
            return out;
        }
        const auto end = path.find('/', i);
        const auto len = (end == std::string_view::npos ? path.size() : end) - i;
        (level == 0 ? out.game : out.type).assign(path.substr(i, len));
        out.depth = level + 1;
        i += len;
    }

    while (i < path.size() && path[i] == '/') {
        i++;
    }
    if (i < path.size()) {
        auto rest = path.substr(i);
        while (rest.size() > 1 && rest.back() == '/') {
            rest.remove_suffix(1);
        }
        out.rest = "/";
        out.rest += rest;
        out.depth = 3;
    }
    return out;
}

} // namespace sphaira::save_tree
