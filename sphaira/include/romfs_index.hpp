#pragma once

// RomFS file tables read from a raw data storage (Switch 2: fsp-srv 206 gives a storage,
// not a file system). Builds the nup::Node tree and where each file's data lies.
// libnx-free so it has a host test (tests/test_romfs_index.cpp).

#include "nup_layout.hpp"

#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <unordered_map>

namespace sphaira::romfs {

constexpr uint64_t HeaderSize = 0x50;
constexpr uint32_t None = 0xFFFFFFFF;

struct Header {
    uint64_t dir_meta_off{}, dir_meta_size{};
    uint64_t file_meta_off{}, file_meta_size{};
    uint64_t data_off{};
};

struct File { uint64_t offset{}, size{}; };

// "/dir/name" -> the file's data, relative to Header::data_off.
using Files = std::unordered_map<std::string, File>;

namespace detail {

inline uint64_t Get(std::span<const uint8_t> b, size_t off, size_t bytes) {
    uint64_t v = 0;
    for (size_t i = 0; i < bytes; i++) {
        v |= uint64_t{b[off + i]} << (8 * i);
    }
    return v;
}

struct Walker {
    std::span<const uint8_t> dirs, files;
    Files& out;
    size_t budget; // every entry is visited once: a loop in a broken table stops here

    bool Name(std::span<const uint8_t> t, size_t at, size_t len_off, std::string& name) {
        if (at + len_off + 4 > t.size()) return false;
        const auto len = Get(t, at + len_off, 4);
        if (at + len_off + 4 + len > t.size()) return false;
        name.assign(reinterpret_cast<const char*>(t.data() + at + len_off + 4), len);
        return true;
    }

    bool Dir(uint32_t at, const std::string& path, nup::Node& node) {
        if (!budget--) return false;
        if (at + 0x18 > dirs.size()) return false;
        for (uint32_t c = static_cast<uint32_t>(Get(dirs, at + 8, 4)); c != None; ) {
            nup::Node child{"", true};
            if (!Name(dirs, c, 0x14, child.name) || !Dir(c, path + child.name + "/", child)) return false;
            node.children.emplace_back(std::move(child));
            c = static_cast<uint32_t>(Get(dirs, c + 4, 4));
        }
        for (uint32_t f = static_cast<uint32_t>(Get(dirs, at + 0xC, 4)); f != None; ) {
            if (!budget--) return false;
            nup::Node child{"", false};
            if (!Name(files, f, 0x1C, child.name)) return false;
            child.size = Get(files, f + 0x10, 8);
            out[path + child.name] = File{Get(files, f + 8, 8), child.size};
            node.children.emplace_back(std::move(child));
            f = static_cast<uint32_t>(Get(files, f + 4, 4));
        }
        return true;
    }
};

} // namespace detail

// false unless it is a RomFS header (its first field, the header size, is 0x50).
inline bool ParseHeader(std::span<const uint8_t> h, Header& out) {
    if (h.size() < HeaderSize || detail::Get(h, 0, 8) != HeaderSize) return false;
    out.dir_meta_off = detail::Get(h, 0x18, 8);
    out.dir_meta_size = detail::Get(h, 0x20, 8);
    out.file_meta_off = detail::Get(h, 0x38, 8);
    out.file_meta_size = detail::Get(h, 0x40, 8);
    out.data_off = detail::Get(h, 0x48, 8);
    return true;
}

// dirs, files: the directory and file meta tables. Fills root's children and files.
inline bool Parse(std::span<const uint8_t> dirs, std::span<const uint8_t> files, nup::Node& root, Files& out) {
    detail::Walker w{dirs, files, out, dirs.size() / 0x18 + files.size() / 0x20 + 1};
    return w.Dir(0, "/", root);
}

} // namespace sphaira::romfs
