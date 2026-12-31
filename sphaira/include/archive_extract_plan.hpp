#pragma once

#include "path_util.hpp"
#include "zip_extract_plan.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace sphaira::archive {

// extracted with libarchive; zip keeps its own minizip path.
inline constexpr std::string_view EXTENSIONS[] = {
    "rar", "7z", "tar", "gz", "tgz", "xz", "txz", "bz2", "tbz2",
};

// whether libarchive may read the file as one bare compressed stream (its "raw" format accepts any bytes).
// Not a split volume (".001", ".r00"): part 1 alone would be written out as a whole file.
inline auto AllowRaw(std::string_view archive_path) -> bool {
    auto ext = path::Extension(archive_path);
    if (!ext.empty() && (ext.front() == 'r' || ext.front() == 'R')) {
        ext.remove_prefix(1);
    }
    return ext.empty() || ext.find_first_not_of("0123456789") != ext.npos;
}

// where an archive entry lands, relative to the target folder; nullopt = skip it.
// `raw` is a bare compressed stream (file.gz, file.xz): its one entry has no name,
// so it is named after the archive without the compression extension.
inline auto OutputPath(std::string_view entry, bool raw, std::string_view archive_path) -> std::optional<std::string> {
    if (raw) {
        const auto slash = archive_path.find_last_of('/');
        auto name = slash == archive_path.npos ? archive_path : archive_path.substr(slash + 1);
        if (const auto ext = path::Extension(name); !ext.empty()) {
            name.remove_suffix(ext.size() + 1);
        }
        if (name.empty() || !path::IsSafeArchiveEntry(name)) {
            return std::nullopt;
        }
        return std::string{name};
    }

    auto n = zip_extract::NormalizeZipEntry(entry);
    while (!n.empty() && n.back() == '/') {
        n.pop_back();
    }
    if (!path::IsSafeArchiveEntry(n)) {
        return std::nullopt;
    }
    return n;
}

// what Extract does with a file that is already at an entry's place; the user picks it when any are
// (2026-12-05: a .kefir-sd.tar was written silently over a copy of the same game).
enum class Overwrite { All, Older, Keep };

// Only used to serialize potentially identical SD destinations. A collision just waits
// for another file to close. Treat non-ASCII case variants conservatively.
inline auto DestinationKey(std::string_view path) -> std::string {
    std::string key;
    key.reserve(path.size());
    for (unsigned char c : path) {
        if (c == '/' && !key.empty() && key.back() == '/') continue;
        if (c >= 0x80 && c < 0xc0) continue; // UTF-8 continuation
        if (c >= 0xc0) c = '?';
        key += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c);
    }
    return key;
}

// whether the entry is written. `have` and `entry` are unix seconds; 0 = unknown, and an unknown
// time is not "older": Older replaces only what is known to be older than the archive's copy.
inline bool ShouldWrite(bool exists, Overwrite ow, long long have, long long entry) {
    if (!exists || ow == Overwrite::All) {
        return true;
    }
    return ow == Overwrite::Older && have > 0 && entry > 0 && have < entry;
}

} // namespace sphaira::archive
