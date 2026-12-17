#pragma once

// Where each video was stopped: the pure logic (parse, serialize, bounded update, "watched").
// The store file and the lookups for the UI are in source/video/video_resume.cpp.
// File format: one line per video, oldest first: position \t duration \t time \t full path.

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::video_resume {

inline constexpr size_t MAX_ENTRIES = 500;
inline constexpr double WATCHED_FRACTION = 0.95;
inline constexpr double MIN_POSITION = 5.0;    // stopped earlier than this: nothing to continue
inline constexpr double REWIND = 3.0;          // playback continues this much before the stored place

struct Entry {
    std::string path;
    double position{};
    double duration{};
    uint64_t time{};
};

inline bool Watched(const Entry& e) {
    return e.duration > 0 && e.position > e.duration * WATCHED_FRACTION;
}

// 0..1, for the strip under the name in the file browser
inline double Fraction(const Entry& e) {
    return e.duration > 0 ? std::clamp(e.position / e.duration, 0.0, 1.0) : 0.0;
}

// where a new play starts: a bit before the stored place; from the start when it was watched to the end
inline double StartPosition(const Entry& e) {
    if (Watched(e) || e.position < MIN_POSITION) {
        return 0.0;
    }
    return std::max(e.position - REWIND, 0.0);
}

inline auto Find(const std::vector<Entry>& list, std::string_view path) -> const Entry* {
    for (const auto& e : list) {
        if (e.path == path) {
            return &e;
        }
    }
    return nullptr;
}

// the newest entry goes last; one entry per path; the oldest are dropped past `max`.
// A stop in the first seconds forgets the file.
inline void Update(std::vector<Entry>& list, Entry entry, size_t max = MAX_ENTRIES) {
    std::erase_if(list, [&](const Entry& e) { return e.path == entry.path; });
    if (entry.position >= MIN_POSITION && !entry.path.empty()) {
        list.push_back(std::move(entry));
    }
    if (list.size() > max) {
        list.erase(list.begin(), list.begin() + static_cast<std::ptrdiff_t>(list.size() - max));
    }
}

inline auto Serialize(const std::vector<Entry>& list) -> std::string {
    std::string out;
    for (const auto& e : list) {
        char head[96];
        std::snprintf(head, sizeof(head), "%.1f\t%.1f\t%llu\t", e.position, e.duration, static_cast<unsigned long long>(e.time));
        out += head;
        out += e.path;
        out += '\n';
    }
    return out;
}

// a bad line is skipped; the list is cut to the newest MAX_ENTRIES.
inline auto Parse(std::string_view data) -> std::vector<Entry> {
    std::vector<Entry> list;
    size_t pos = 0;
    while (pos < data.size()) {
        auto end = data.find('\n', pos);
        end = end == std::string_view::npos ? data.size() : end;
        std::string line{data.substr(pos, end - pos)};
        pos = end + 1;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        const auto t1 = line.find('\t');
        const auto t2 = t1 == std::string::npos ? t1 : line.find('\t', t1 + 1);
        const auto t3 = t2 == std::string::npos ? t2 : line.find('\t', t2 + 1);
        if (t3 == std::string::npos || t3 + 1 >= line.size()) {
            continue;
        }
        Entry e;
        e.position = std::atof(line.c_str());
        e.duration = std::atof(line.c_str() + t1 + 1);
        e.time = std::strtoull(line.c_str() + t2 + 1, nullptr, 10);
        e.path = line.substr(t3 + 1);
        if (e.position >= 0 && e.duration >= 0) {
            Update(list, std::move(e));
        }
    }
    return list;
}

} // namespace sphaira::video_resume
