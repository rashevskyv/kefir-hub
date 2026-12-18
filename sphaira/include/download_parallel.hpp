#pragma once

// A big HTTP file of a known size, fetched over several connections at once (HTTP Range) into `path`,
// which is the final .part file the caller renames afterwards. Next to it a `<path>.map` file lists the
// finished segments: when the download stops (cancel, error, power off) both files stay, and the next
// call with the same size goes on from there. After Done the map stays too (a complete map: a repeat call
// does no download), so the caller deletes `<path>.map` when it has moved the file into place.

#include "download.hpp"
#include <string>

namespace sphaira::curl {

enum class ParallelStatus {
    Done,        // `path` holds the whole file
    Cancelled,   // on_progress asked to stop; `path` and its map stay for the next try
    Failed,      // a segment kept failing, or the SD card refused a write; `path` and its map stay
    Unsupported, // the server does not do ranges: nothing is left on the card, use a plain download
};

struct ParallelResult {
    ParallelStatus status{ParallelStatus::Failed};
    long code{}; // the last HTTP status seen, for the log
};

// `on_progress(size, done, 0, 0)` is called about ten times a second from the calling thread; false stops.
auto ToFileParallel(const std::string& url, const Path& path, s64 size, const OnProgress& on_progress) -> ParallelResult;

} // namespace sphaira::curl
