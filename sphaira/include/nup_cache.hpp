#pragma once

// NUP hash cache: the file tree of one installed part (base, update or DLC) with
// every file's size and SHA-256, so the MTP Games drive can serve a .nup without
// reading the whole game first. One text file per part, one line per entry in
// stored (readdir) order: "D <depth> <name>" or "F <depth> <size> <sha hex> <name>".
// Depth 1 = a child of the package root (the "exefs" / "romfs" dirs).
// libnx-free, host-tested (tests/test_nup_cache.cpp).

#include "nup_layout.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <unordered_map>

namespace sphaira::nup {

namespace detail {

inline void FormatNode(const Node& n, int depth, std::string& out) {
    char buf[128];
    if (n.dir) {
        std::snprintf(buf, sizeof(buf), "D %d ", depth);
        out += buf;
    } else {
        std::snprintf(buf, sizeof(buf), "F %d %llu ", depth, static_cast<unsigned long long>(n.size));
        out += buf;
        for (auto b : n.sha) {
            std::snprintf(buf, sizeof(buf), "%02x", b);
            out += buf;
        }
        out += ' ';
    }
    out += n.name;
    out += '\n';
    for (const auto& c : n.children) {
        FormatNode(c, depth + 1, out);
    }
}

} // namespace detail

inline auto FormatTree(const Node& root) -> std::string {
    std::string out;
    for (const auto& c : root.children) {
        detail::FormatNode(c, 1, out);
    }
    return out;
}

// false on any malformed line: a half-written cache is never served.
inline bool ParseTree(std::string_view text, Node& root) {
    root = Node{"", true};
    std::vector<Node*> stack{&root};
    while (!text.empty()) {
        const auto nl = text.find('\n');
        std::string line{text.substr(0, nl)};
        text = nl == std::string_view::npos ? std::string_view{} : text.substr(nl + 1);
        if (line.empty()) {
            continue;
        }
        if (line.size() < 4 || (line[0] != 'D' && line[0] != 'F') || line[1] != ' ') {
            return false;
        }
        char* end{};
        const long depth = std::strtol(line.c_str() + 2, &end, 10);
        if (*end != ' ' || depth < 1 || depth > static_cast<long>(stack.size())) {
            return false;
        }
        Node n{"", line[0] == 'D'};
        const char* p = end + 1;
        if (!n.dir) {
            n.size = std::strtoull(p, &end, 10);
            if (end == p || *end != ' ') {
                return false;
            }
            p = end + 1;
            for (auto& b : n.sha) {
                unsigned v{};
                if (std::sscanf(p, "%2x", &v) != 1) {
                    return false;
                }
                b = static_cast<uint8_t>(v);
                p += 2;
            }
            if (*p != ' ') {
                return false;
            }
            p++;
        }
        n.name = p;
        if (n.name.empty()) {
            return false;
        }
        stack.resize(static_cast<size_t>(depth));
        auto& parent = *stack.back();
        if (!parent.dir) {
            return false;
        }
        parent.children.emplace_back(std::move(n));
        stack.push_back(&parent.children.back());
    }
    return true;
}

// a cached part without its code (a DLC: without its data): the system had no title key for it then.
// A base may be complete without data of its own: some games keep it all in the update.
inline bool Refused(const Node& cache, Kind kind) {
    const std::string_view want = kind == Kind_Addon ? "romfs" : "exefs";
    return std::none_of(cache.children.begin(), cache.children.end(), [want](const Node& c) { return c.name == want; });
}

// progress of a part that is still being hashed ("<cache>.part"): one line per finished file,
// "<size> <sha hex> <key>". A stop can cut the last line: a bad line is skipped, not fatal.
struct DoneFile {
    uint64_t size{};
    Hash sha{};
};
using DoneFiles = std::unordered_map<std::string, DoneFile>;

inline void FormatDone(const std::string& key, const DoneFile& f, std::string& out) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%llu ", static_cast<unsigned long long>(f.size));
    out += buf;
    for (auto b : f.sha) {
        std::snprintf(buf, sizeof(buf), "%02x", b);
        out += buf;
    }
    out += ' ';
    out += key;
    out += '\n';
}

inline auto ParseDone(std::string_view text) -> DoneFiles {
    DoneFiles out;
    while (!text.empty()) {
        const auto nl = text.find('\n');
        if (nl == std::string_view::npos) {
            break; // no newline: the line was cut by the stop
        }
        const std::string line{text.substr(0, nl)};
        text = text.substr(nl + 1);
        char* end{};
        DoneFile f;
        f.size = std::strtoull(line.c_str(), &end, 10);
        if (end == line.c_str() || *end != ' ' || line.size() < static_cast<size_t>(end - line.c_str()) + 1 + 64 + 2) {
            continue;
        }
        const char* p = end + 1;
        bool ok = true;
        for (auto& b : f.sha) {
            unsigned v{};
            ok = ok && std::sscanf(p, "%2x", &v) == 1;
            b = static_cast<uint8_t>(v);
            p += 2;
        }
        if (ok && *p == ' ' && p[1]) {
            out[p + 1] = f;
        }
    }
    return out;
}

// the files that hold data, in offset order (Plan gives empty files offset 0).
inline auto DataFiles(const Layout& l) -> std::vector<const Node*> {
    std::vector<const Node*> out;
    for (const auto* f : l.files) {
        if (f->size) {
            out.push_back(f);
        }
    }
    return out;
}

// what holds byte off of the data area: index into DataFiles, or -1 for zero padding;
// len = the bytes from off to the end of that file or padding.
struct Hit {
    long index{-1};
    uint64_t len{};
};

inline auto FindAt(const std::vector<const Node*>& files, uint64_t off, uint64_t file_size) -> Hit {
    const auto it = std::upper_bound(files.begin(), files.end(), off,
        [](uint64_t o, const Node* f) { return o < f->offset; });
    if (it != files.begin()) {
        const auto* f = *(it - 1);
        if (off < f->offset + f->size) {
            return {static_cast<long>(it - 1 - files.begin()), f->offset + f->size - off};
        }
    }
    const uint64_t pad_end = it == files.end() ? file_size : (*it)->offset;
    return {-1, pad_end > off ? pad_end - off : 0};
}

} // namespace sphaira::nup
