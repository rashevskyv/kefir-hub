#pragma once

// A list of files whose names hold folders, shown one folder at a time. Pure logic: host test in tests/test_rom_folders.cpp.

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::rom {

template <typename T>
struct FolderLevel {
    std::map<std::string, std::vector<T>> folders; // the folders right inside, each with every file below it
    std::vector<T> files;                          // the files that lie right here, in the order given
};

// what is right inside `dir` ("" or a path that ends with '/')
template <typename T>
auto SplitFolder(const std::vector<T>& all, std::string_view dir) -> FolderLevel<T> {
    FolderLevel<T> out;
    for (const auto& f : all) {
        const std::string_view name{f.name};
        if (!name.starts_with(dir)) continue;
        const auto rest = name.substr(dir.size());
        const auto slash = rest.find('/');
        if (slash == std::string_view::npos) {
            out.files.push_back(f);
        } else {
            out.folders[std::string{rest.substr(0, slash)}].push_back(f);
        }
    }
    return out;
}

} // namespace sphaira::rom
