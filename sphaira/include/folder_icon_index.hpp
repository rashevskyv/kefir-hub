#pragma once

// Which folder has which own icon. The pictures are <id>.jpg in /config/kefir/folder_icons, the index is the text file
// beside them, one line for each folder: id <TAB> key. Nothing is written into the folders themselves.
// No libnx, so tests/test_folder_icon_index.cpp runs on the host.

#include "device_last_path.hpp"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::folder_icons {

struct Entry {
    uint32_t id{};
    std::string key;
};

using Index = std::vector<Entry>;

// source: "sd", the name of a device or the address of a network folder; a mount name changes from plug to plug.
// any_case: the names of this source do not differ by case. Empty: the root, or a name that the file cannot hold.
inline auto Key(std::string_view source, std::string_view root, std::string_view path, bool any_case = false) -> std::string {
    while (source.ends_with('/')) {
        source.remove_suffix(1);
    }
    auto below = device_last_path::Relative(root, path);
    if (below.empty() || below.find_first_of("\t\r\n") != std::string::npos) {
        return {};
    }
    if (any_case) {
        std::ranges::transform(below, below.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; });
    }
    return std::string{source} + "/" + below;
}

inline auto Parse(std::string_view text) -> Index {
    Index out;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        text = end == text.npos ? std::string_view{} : text.substr(end + 1);
        if (line.ends_with('\r')) {
            line.remove_suffix(1);
        }
        const auto tab = line.find('\t');
        Entry e;
        if (tab == line.npos || std::from_chars(line.data(), line.data() + tab, e.id).ptr != line.data() + tab || !e.id || tab + 1 == line.size()) {
            continue;
        }
        e.key = line.substr(tab + 1);
        out.push_back(std::move(e));
    }
    return out;
}

inline auto Format(const Index& index) -> std::string {
    std::string out;
    for (const auto& e : index) {
        out += std::to_string(e.id) + '\t' + e.key + '\n';
    }
    return out;
}

inline auto Find(const Index& index, std::string_view key) -> uint32_t { // 0: no own icon
    const auto it = std::ranges::find(index, key, &Entry::key);
    return it == index.end() ? 0 : it->id;
}

// a new number for each new picture, so nobody shows the old one
inline auto NextId(const Index& index) -> uint32_t {
    uint32_t id = 0;
    for (const auto& e : index) {
        id = std::max(id, e.id);
    }
    return id + 1;
}

inline auto IsAtOrBelow(std::string_view key, std::string_view folder) -> bool {
    return !folder.empty() && key.starts_with(folder) && (key.size() == folder.size() || key[folder.size()] == '/');
}

// the folder and all below it lose their icons. Returns the pictures nobody needs any more.
inline auto Drop(Index& index, std::string_view folder) -> std::vector<uint32_t> {
    std::vector<uint32_t> gone;
    std::erase_if(index, [&](const Entry& e) {
        const bool drop = IsAtOrBelow(e.key, folder);
        if (drop) {
            gone.push_back(e.id);
        }
        return drop;
    });
    return gone;
}

// The folder has another place now, and all below it. An icon that waited at the new place gives way. Returns the
// pictures nobody needs any more; moved: something changed.
inline auto Move(Index& index, std::string_view from, std::string_view to, bool& moved) -> std::vector<uint32_t> {
    std::vector<uint32_t> gone;
    moved = false;
    if (from == to || to.empty()) {
        return gone;
    }
    Index there;
    std::erase_if(index, [&](const Entry& e) {
        const bool take = IsAtOrBelow(e.key, from);
        if (take) {
            there.push_back({e.id, std::string{to} + e.key.substr(from.size())});
        }
        return take;
    });
    for (auto& e : there) {
        std::erase_if(index, [&](const Entry& old) {
            const bool same = old.key == e.key;
            if (same) {
                gone.push_back(old.id);
            }
            return same;
        });
        index.push_back(std::move(e));
        moved = true;
    }
    return gone;
}

} // namespace sphaira::folder_icons
