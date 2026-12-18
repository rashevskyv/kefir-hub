#pragma once

// The list of a download that is running, kept on the card (/config/kefir/pending_downloads.txt). When the console
// switches off or the Hub dies in the middle, the next start finds the file and offers to go on. The text format is free
// of libnx: tests/test_download_queue.cpp runs on the host. The card part is in source/download_queue.cpp.
//
//   KEFIRQ1
//   title<TAB>the name of the download
//   job<TAB>url<TAB>dest<TAB>hash type<TAB>hash<TAB>size

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::dlqueue {

struct Item {
    std::string url;
    std::string dest; // full SD path
    std::string hash; // hex, empty = no check
    int hash_type{};
    std::uint64_t size{};
};

struct Queue {
    std::string title;
    std::vector<Item> items;
};

inline constexpr std::string_view MAGIC = "KEFIRQ1";
inline constexpr std::uint64_t MAX_HASH_TYPE = 3; // hash::Type: Crc32, Md5, Sha1, Sha256
inline constexpr std::size_t MAX_PATH = 0x301;    // FS_MAX_PATH

// a tab or a line break inside a field would break the format
inline std::string Clean(std::string s) {
    for (auto& c : s) {
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    }
    return s;
}

inline std::string Serialize(const Queue& q) {
    std::string out{MAGIC};
    out += "\ntitle\t" + Clean(q.title) + "\n";
    for (const auto& i : q.items) {
        out += "job\t" + Clean(i.url) + "\t" + Clean(i.dest) + "\t" + std::to_string(i.hash_type) + "\t" + Clean(i.hash) + "\t" + std::to_string(i.size) + "\n";
    }
    return out;
}

inline std::vector<std::string_view> SplitTabs(std::string_view line) {
    std::vector<std::string_view> out;
    for (size_t at = 0;;) {
        const auto tab = line.find('\t', at);
        if (tab == std::string_view::npos) {
            out.push_back(line.substr(at));
            return out;
        }
        out.push_back(line.substr(at, tab - at));
        at = tab + 1;
    }
}

// nullopt for a file that is not ours or holds no job; a bad line is skipped
inline std::optional<Queue> Parse(std::string_view text) {
    Queue q;
    bool first = true;
    for (size_t at = 0; at < text.size();) {
        auto end = text.find('\n', at);
        if (end == std::string_view::npos) end = text.size();
        auto line = text.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (first) {
            if (line != MAGIC) return std::nullopt;
            first = false;
            continue;
        }
        const auto f = SplitTabs(line);
        if (f[0] == "title" && f.size() == 2) {
            q.title = std::string{f[1]};
        } else if (f[0] == "job" && f.size() == 6 && !f[1].empty() && !f[2].empty() && !f[5].empty()) {
            Item i;
            i.url = std::string{f[1]};
            i.dest = std::string{f[2]};
            i.hash = std::string{f[4]};
            // a number that does not parse leaves the field at 0 instead of throwing
            const auto num = [](std::string_view s) {
                std::uint64_t n = 0;
                for (const char c : s) {
                    if (c < '0' || c > '9') return std::uint64_t{0};
                    n = n * 10 + static_cast<std::uint64_t>(c - '0');
                }
                return n;
            };
            const auto type = num(f[3]);
            i.size = num(f[5]);
            // a hash type the Hub does not know, or a path too long for FsPath (".part.map" is added): the job is not trusted
            if (type > MAX_HASH_TYPE || i.dest.size() + 10 >= MAX_PATH) continue;
            i.hash_type = static_cast<int>(type);
            q.items.push_back(std::move(i));
        }
    }
    if (first || q.items.empty()) return std::nullopt;
    return q;
}

inline std::uint64_t TotalSize(const Queue& q) {
    std::uint64_t n = 0;
    for (const auto& i : q.items) n += i.size;
    return n;
}

// the card side
void Save(const Queue& q);
void Clear();

// at the start of the Hub, once: when a list was left unfinished, asks to go on, to ask again next time, or to delete
// the unfinished files
// true when a prompt was pushed.
bool PromptAtStart();

} // namespace sphaira::dlqueue
