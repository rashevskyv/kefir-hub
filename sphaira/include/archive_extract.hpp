#pragma once

#include "fs.hpp"
#include "ui/progress_box.hpp"

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::rar {
enum class Error;
} // namespace sphaira::rar

namespace sphaira::archive {

// the user-facing Result for a RAR backend error (rar_reader.hpp).
Result RarResult(rar::Error e);

// Extracts a rar / 7z / tar(.gz/.xz/.bz2) archive, or a bare .gz/.xz/.bz2 file, from `fs`
// into `out_dir` on the same fs. Entries that would leave `out_dir` are skipped, and so are the
// files `write` turns down: it gets the entry's path in the archive, its place and its mtime.
using WriteFilter = std::function<bool(const std::string& rel, const fs::FsPath& dest, s64 mtime)>;
Result Extract(ui::ProgressBox* pbox, fs::Fs* fs, const fs::FsPath& archive_path, const fs::FsPath& out_dir,
               const WriteFilter& write = {}, bool pipelined = false);

// full path on `fs` for an archive entry; nullopt = skip it.
using EntryMap = std::function<std::optional<std::string>(std::string_view entry)>;
using DestinationFilter = std::function<bool(std::string_view dest)>;

// Extracts the files `map` places (folders are made for them); progress through the install
// interface, so an install session (DBI USB) can run it on its own thread.
// `pipelined` (native fs only): separate threads create and write the files, commits are batched.
// Keep the map independent of earlier writes. The filter may inspect its destination:
// it runs on the reader after any previous write to that path has closed.
Result ExtractMapped(ui::InstallProgress* progress, fs::Fs* fs, const fs::FsPath& archive_path,
                     const EntryMap& map, bool pipelined = false, const DestinationFilter& write = {});

// The names of the files in the archive: headers only, nothing is written.
Result List(ui::InstallProgress* progress, fs::Fs* fs, const fs::FsPath& archive_path, std::vector<std::string>& names);

} // namespace sphaira::archive
