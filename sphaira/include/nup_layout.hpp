#pragma once

// NUP archive layout (the KaiDump format): 0x80 header, TOC, file data at 16-byte
// alignment, then per-package meta blocks. All fields little-endian and packed.
// libnx-free so it has a host test (tests/test_nup_layout.cpp). The caller hashes
// the file data and passes a SHA-256 function for the TOC hash and the uuid.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace sphaira::nup {

using Hash = std::array<uint8_t, 32>;
using ShaFn = Hash (*)(const void* data, size_t size);

// one directory entry; children stay in readdir order (the indices follow it).
struct Node {
    std::string name;
    bool dir{};
    uint64_t size{};     // file only
    Hash sha{};          // file only, filled by the caller while it writes the data
    uint64_t offset{};   // file only, set by Plan (0 for an empty file)
    uint32_t index{};    // set by Plan
    std::vector<Node> children{};
};

enum Kind : uint8_t { Kind_Base = 0, Kind_Update = 1, Kind_Addon = 2, Kind_AddonUpdate = 3 };

struct Package {
    uint64_t title_id{};
    uint32_t version{};
    uint8_t kind{};
    Node root{"", true}; // children: an "exefs" and/or a "romfs" dir
};

struct Layout {
    std::vector<Node*> dirs;   // index order
    std::vector<Node*> files;  // index order
    uint64_t children_count{};
    uint64_t pool_size{};
    uint64_t toc_size{};
    uint64_t blob_offset{};
    uint64_t file_size{};
};

constexpr uint64_t HeaderSize = 0x80;
constexpr uint32_t NoDir = 0xFFFFFFFF;

inline uint64_t Align16(uint64_t v) { return (v + 15) & ~uint64_t{15}; }

namespace detail {

inline void Index(Node& n, Layout& l) {
    if (!n.dir) {
        n.index = static_cast<uint32_t>(l.files.size());
        l.files.push_back(&n);
        l.pool_size += n.name.size();
        return;
    }
    n.index = static_cast<uint32_t>(l.dirs.size());
    l.dirs.push_back(&n);
    l.pool_size += n.name.size();
    l.children_count += n.children.size();
    for (auto& c : n.children) {
        Index(c, l);
    }
}

inline void Put(std::vector<uint8_t>& b, size_t off, uint64_t v, size_t bytes) {
    for (size_t i = 0; i < bytes; i++) {
        b[off + i] = static_cast<uint8_t>(v >> (8 * i));
    }
}

inline uint32_t ChildDir(const Node& root, const char* name) {
    for (const auto& c : root.children) {
        if (c.dir && c.name == name) {
            return c.index;
        }
    }
    return NoDir;
}

} // namespace detail

// assigns indices and offsets. The packages must not move or change shape afterwards.
inline Layout Plan(std::vector<Package>& packages) {
    Layout l;
    for (auto& p : packages) {
        detail::Index(p.root, l);
    }
    l.toc_size = 0x30 + 0x40 * packages.size() + 0x18 * l.dirs.size() + 0x50 * l.files.size()
        + 4 * l.children_count + l.pool_size;
    l.blob_offset = Align16(HeaderSize + l.toc_size);
    uint64_t cur = l.blob_offset;
    for (auto* f : l.files) {
        if (f->size) {
            cur = Align16(cur);
            f->offset = cur;
            cur += f->size;
        } else {
            f->offset = 0;
        }
    }
    l.file_size = cur; // no meta blocks yet: every package has meta_size 0
    return l;
}

// call after every file hash is filled.
inline std::vector<uint8_t> BuildToc(const std::vector<Package>& packages, const Layout& l) {
    using detail::Put;
    std::vector<uint8_t> b(l.toc_size);
    const uint64_t dir_count = l.dirs.size();
    std::memcpy(b.data(), "TOC\1", 4);
    Put(b, 0x04, packages.size(), 4);
    Put(b, 0x08, dir_count, 8);
    Put(b, 0x10, l.files.size(), 8);
    const uint64_t pkg_off = 0x30;
    const uint64_t dir_off = pkg_off + 0x40 * packages.size();
    const uint64_t file_off = dir_off + 0x18 * dir_count;
    const uint64_t child_off = file_off + 0x50 * l.files.size();
    const uint64_t pool_off = child_off + 4 * l.children_count;
    Put(b, 0x18, pool_off, 8);
    Put(b, 0x20, l.pool_size, 8);

    for (size_t i = 0; i < packages.size(); i++) {
        const auto& p = packages[i];
        const size_t o = pkg_off + 0x40 * i;
        Put(b, o + 0x00, p.title_id, 8);
        Put(b, o + 0x08, p.root.index, 4);
        Put(b, o + 0x0C, detail::ChildDir(p.root, "exefs"), 4);
        Put(b, o + 0x10, detail::ChildDir(p.root, "romfs"), 4);
        Put(b, o + 0x14, p.version, 4);
        b[o + 0x18] = p.kind;
    }

    // string pool: every dir name in index order, then every file name.
    uint64_t pool_cur = 0;
    const auto put_name = [&](size_t rec, const std::string& name) {
        Put(b, rec + 0, pool_cur, 4);
        Put(b, rec + 4, name.size(), 4);
        std::memcpy(b.data() + pool_off + pool_cur, name.data(), name.size());
        pool_cur += name.size();
    };

    uint64_t child_cur = 0;
    for (const auto* d : l.dirs) {
        const size_t o = dir_off + 0x18 * d->index;
        put_name(o, d->name);
        std::vector<const Node*> sorted;
        for (const auto& c : d->children) {
            sorted.push_back(&c);
        }
        std::sort(sorted.begin(), sorted.end(), [](const Node* a, const Node* z) {
            return std::strcmp(a->name.c_str(), z->name.c_str()) < 0;
        });
        Put(b, o + 8, child_cur, 4);
        Put(b, o + 12, sorted.size(), 4);
        for (const auto* c : sorted) {
            Put(b, child_off + 4 * child_cur++, c->dir ? c->index : dir_count + c->index, 4);
        }
    }

    for (const auto* f : l.files) {
        const size_t o = file_off + 0x50 * f->index;
        put_name(o, f->name);
        Put(b, o + 0x08, f->size, 8);
        Put(b, o + 0x10, f->offset, 8);
        Put(b, o + 0x18, f->size, 8);
        std::memcpy(b.data() + o + 0x20, f->sha.data(), 32);
    }
    return b;
}

inline std::vector<uint8_t> BuildHeader(const std::vector<Package>& packages, const Layout& l,
    const std::vector<uint8_t>& toc, ShaFn sha) {
    using detail::Put;
    std::vector<uint8_t> h(HeaderSize);
    std::memcpy(h.data(), "NUP\1", 4);
    Put(h, 0x04, HeaderSize, 2);
    Put(h, 0x06, 1, 2);
    Put(h, 0x08, HeaderSize, 8);
    Put(h, 0x10, toc.size(), 8);
    const auto toc_hash = sha(toc.data(), toc.size());
    std::memcpy(h.data() + 0x18, toc_hash.data(), 32);
    Put(h, 0x38, l.blob_offset, 8);
    Put(h, 0x40, l.file_size, 8);
    Put(h, 0x48, packages.size(), 4);

    std::vector<uint8_t> ids(13 * packages.size());
    for (size_t i = 0; i < packages.size(); i++) {
        Put(ids, 13 * i, packages[i].title_id, 8);
        Put(ids, 13 * i + 8, packages[i].version, 4);
        ids[13 * i + 12] = packages[i].kind;
    }
    const auto uuid = sha(ids.data(), ids.size());
    std::memcpy(h.data() + 0x50, uuid.data(), 16);
    return h;
}

} // namespace sphaira::nup
