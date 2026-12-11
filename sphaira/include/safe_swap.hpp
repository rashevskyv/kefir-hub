#pragma once

// Put a new file or folder in place of an old one without a window in which neither exists.
// libnx-free (stdio and dirent only), so it runs in the host tests.

#include <cstddef>
#include <functional>
#include <string>

namespace sphaira::safe_swap {

// Names next to the target. Never ".ini" or ".nro": hekate and hbmenu must not read them.
inline constexpr const char* NEW_SUFFIX = ".khub_new";
inline constexpr const char* OLD_SUFFIX = ".khub_old";

// Deletes a file or a folder (the caller knows how on the SD card).
using Discard = std::function<void(const std::string&)>;

// `next` (already complete) takes the place of `dest`:
//   dest -> dest.khub_old, next -> dest, delete dest.khub_old.
// A failure puts the old `dest` back. A cut in the middle leaves dest.khub_old, which Sweep restores.
auto Swap(const std::string& dest, const std::string& next, const Discard& discard) -> bool;

// Cleans up after an interrupted run, in `dir` and `depth` levels below it:
// "<x>.khub_old" goes back to "<x>" when that is missing, else it is deleted; "<x>.khub_new" is deleted.
// Returns how many entries it handled.
auto Sweep(const std::string& dir, int depth, const Discard& discard) -> std::size_t;

} // namespace sphaira::safe_swap
