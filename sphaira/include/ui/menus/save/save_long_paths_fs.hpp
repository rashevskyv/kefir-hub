#pragma once

#include "fs.hpp"

namespace sphaira::ui::menu::save {

// Moves folders the system cannot walk into /.khub_long and writes map.json there.
// `save_fs` must be writable. When *out_moved, call RelinkLongPaths before the mount
// closes and do not commit, unless the save is about to be cleared.
Result FlattenLongPaths(fs::Fs* save_fs, bool* out_moved);

// Puts those folders back (also after a restore). The caller commits when *out_changed.
Result RelinkLongPaths(fs::Fs* save_fs, bool* out_changed);

} // namespace sphaira::ui::menu::save
