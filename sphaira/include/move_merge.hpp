#pragma once

// Cut and paste of a folder onto a folder of the same name (issue 87): the two are merged.
// Only renames, nothing is copied. Libnx-free: tests/test_move_merge.cpp.

#include "path_util.hpp"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace sphaira {

// 2002-0002 "path already exists": what a plain rename onto that folder answers.
inline constexpr std::uint32_t MERGE_OVERLAP = 0x402;

// ops: List(dir, out) fills {name, is_dir}; Cancelled, DirExists, FileExists, RenameDirectory,
// RenameFile, DeleteFile, DeleteDirectory. A result of 0 is success. A failed entry does not stop
// the others, a cancel does.
// Only for a file system where a rename never overwrites and DeleteDirectory fails while anything
// is left inside (the microSD card): what stays behind is safe only because of that. On WebDAV
// both are false.
template<typename Ops>
std::uint32_t MergeMove(Ops& ops, const std::string& src, const std::string& dst, bool replace) {
    // one folder inside the other: moving file by file would eat its own source.
    if (path::IsSubpathOf(src, dst) || path::IsSubpathOf(dst, src)) {
        return MERGE_OVERLAP;
    }

    std::vector<std::pair<std::string, bool>> entries;
    if (const std::uint32_t rc = ops.List(src, entries)) {
        return rc;
    }

    std::uint32_t first{};
    for (const auto& [name, is_dir] : entries) {
        if (const std::uint32_t rc = ops.Cancelled()) {
            return rc;
        }
        const auto from = src + "/" + name;
        const auto to = dst + "/" + name;
        std::uint32_t rc{};
        if (is_dir) {
            rc = ops.DirExists(to) ? MergeMove(ops, from, to, replace) : ops.RenameDirectory(from, to);
        } else {
            if (replace && ops.FileExists(to)) {
                rc = ops.DeleteFile(to);
            }
            if (!rc) {
                rc = ops.RenameFile(from, to);
            }
        }
        first = first ? first : rc;
    }

    // what stayed keeps its folder
    return first ? first : ops.DeleteDirectory(src);
}

} // namespace sphaira
