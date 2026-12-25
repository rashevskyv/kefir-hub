#pragma once

// Pure byte range checks for the web server: the multi-connection upload
// (PUT /upload?part=<id>&offset=N) and the Range header of a download.
// Kept free of libnx so tests/test_web_part_range.cpp can run on the host.

#include <cstdint>
#include <cstdlib>
#include <string>

namespace sphaira {

constexpr int64_t WEB_PART_MAX = 4 * 1024 * 1024; // one part body is held in RAM

// A part must lie fully inside the preallocated file and stay under WEB_PART_MAX.
// Overlapping parts are allowed on purpose: a client retry rewrites the same bytes.
constexpr bool WebPartRangeOk(int64_t offset, int64_t len, int64_t total) {
    return offset >= 0 && len > 0 && len <= WEB_PART_MAX && total >= 0 && offset <= total && len <= total - offset;
}

// "bytes=START-" or "bytes=START-END" for a file of `size` bytes; `end` is the last byte sent.
// false for anything else ("bytes=-N" and lists too): the whole file is a valid answer to those.
inline bool WebParseRange(const std::string& header, int64_t size, int64_t& start, int64_t& end) {
    if (!header.starts_with("bytes=")) {
        return false;
    }
    const char* p = header.c_str() + 6;
    char* stop{};
    const int64_t from = std::strtoll(p, &stop, 10);
    if (stop == p || *stop != '-' || from < 0 || from >= size) {
        return false;
    }
    p = stop + 1;
    int64_t to = size - 1;
    if (*p) {
        to = std::strtoll(p, &stop, 10);
        if (stop == p || *stop || to < from) {
            return false;
        }
    }
    start = from;
    end = to < size ? to : size - 1;
    return true;
}

} // namespace sphaira
