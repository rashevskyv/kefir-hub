// A save can hold a tree whose full path is longer than the system accepts, so
// its deep end cannot be opened. Flatten() moves each such folder to
// /.khub_long/<n> and remembers where it was; Relink() moves them back.
// libnx-free, so tests/test_save_long_paths.cpp runs it on a fake tree.
//
// Io: List(dir, vector<pair<name, is_dir>>&), MakeDir(path), Rename(from, to),
// each returning 0 on success.
#pragma once

#include "path_util.hpp"

#include <string>
#include <utility>
#include <vector>

namespace sphaira::save_long {

inline constexpr const char* DIR = "/.khub_long";
inline constexpr const char* MAP = "/.khub_long/map.json"; // array: [n] = full path of folder n

inline auto Slot(std::size_t n) -> std::string {
    return std::string{DIR} + "/" + std::to_string(n);
}

// `capacity` is the size of a path buffer, terminator included.
template <class Io>
auto Flatten(Io& io, std::string dir, std::size_t capacity, std::vector<std::string>& moved) -> unsigned {
    std::vector<std::pair<std::string, bool>> entries;
    if (const auto rc = io.List(dir, entries)) {
        return rc;
    }

    for (const auto& [name, is_dir] : entries) {
        if (path::JoinFits(dir, name, capacity)) {
            continue;
        }
        if (moved.empty()) {
            if (const auto rc = io.MakeDir(DIR)) {
                return rc;
            }
        }
        const auto to = Slot(moved.size());
        if (const auto rc = io.Rename(dir, to)) {
            return rc;
        }
        moved.push_back(dir);
        dir = to;
        break;
    }

    for (const auto& [name, is_dir] : entries) {
        if (is_dir) {
            const auto child = (dir.ends_with('/') ? dir : dir + "/") + name;
            if (const auto rc = Flatten(io, child, capacity, moved)) {
                return rc;
            }
        }
    }
    return 0;
}

// newest first: a later folder was taken out of an earlier one.
template <class Io>
auto Relink(Io& io, const std::vector<std::string>& moved) -> unsigned {
    for (auto n = moved.size(); n--;) {
        if (const auto rc = io.Rename(Slot(n), moved[n])) {
            return rc;
        }
    }
    return 0;
}

} // namespace sphaira::save_long
