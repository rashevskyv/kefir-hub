#pragma once

// What the Hub does with files the PC copied to the microSD over MTP: a microSD bundle
// (sd_bundle_rules.hpp) or any archive in /_install is unpacked by itself, others are offered.
// Pure logic, host-tested in tests/test_sd_inbox_plan.cpp; the UI is ui/menus/sd_inbox.cpp.

#include "archive_extract_plan.hpp"
#include "archive_volumes.hpp"
#include "path_util.hpp"
#include "sd_bundle_rules.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::sd_inbox {

// libhaze names a written object "/<storage name>/<path>"; the microSD storage has an empty name,
// so its files come as "//<path>". Other drives (Install, Saves, Games) give nullopt.
inline auto SdPath(std::string_view mtp_name) -> std::optional<std::string> {
    if (!mtp_name.starts_with("//") || mtp_name.size() <= 2 || mtp_name[2] == '/') {
        return std::nullopt;
    }
    return std::string{mtp_name.substr(1)};
}

inline auto IsArchive(std::string_view path) -> bool {
    const auto ext = path::Extension(path);
    return path::EqualsIC(ext, "zip") || path::IsAnyOfIC(ext, archive::EXTENSIONS) || path::EqualsIC(ext, "001");
}

struct Drops {
    std::vector<std::string> bundles;  // by name, like the inbox
    std::vector<std::string> archives; // in copy order, the first volume of a split archive only
    std::vector<std::string> packages; // .nsp files, in copy order
};

// sorts the microSD paths the PC wrote; a path written twice counts once.
inline auto Split(const std::vector<std::string>& paths) -> Drops {
    const auto dir_of = [](std::string_view p) { return p.substr(0, p.rfind('/') + 1); };
    Drops out;
    for (const auto& p : paths) {
        const auto name = std::string{path::ExtractBasename(p)};
        if (path::EqualsIC(path::Extension(name), "nsp")) {
            if (std::ranges::find(out.packages, p) == out.packages.end()) {
                out.packages.push_back(p);
            }
            continue;
        }
        const bool bundle = sd_bundle::IsBundleName(name) || sd_bundle::IsZipBundleName(name);
        if (!bundle && !IsArchive(name)) {
            continue; // name.r00 and name.7z.002 come with their name.rar / name.7z.001
        }
        std::vector<std::string> siblings;
        for (const auto& s : paths) {
            if (dir_of(s) == dir_of(p)) {
                siblings.emplace_back(path::ExtractBasename(s));
            }
        }
        // name.part2.rar stands for name.part1.rar
        const auto full = std::string{dir_of(p)} + archive::Volumes(name, siblings).front();
        // a bundle, and any archive in the inbox, is unpacked without a question.
        auto& list = bundle || full.starts_with(std::string{sd_bundle::INBOX_DIR} + "/") ? out.bundles : out.archives;
        if (std::ranges::find(list, full) == list.end()) {
            list.push_back(full);
        }
    }
    std::ranges::sort(out.bundles, [](const auto& a, const auto& b) { return path::ExtractBasename(a) < path::ExtractBasename(b); });
    return out;
}

// a bundle the user kept after it was installed: one "name<TAB>size" line each, so the next start
// does not install it again. A new file with the same name but another size is offered again.
// ponytail: lines of deleted bundles stay; trim the file if it ever grows.
inline constexpr const char* KEPT_FILE = "/config/kefir/inbox_kept.txt";

inline auto KeptLine(std::string_view name, long long size) -> std::string {
    return std::string{name} + "\t" + std::to_string(size) + "\n";
}

inline auto IsKept(std::string_view kept, std::string_view name, long long size) -> bool {
    const auto line = KeptLine(name, size);
    return kept.starts_with(line) || kept.find("\n" + line) != std::string_view::npos;
}

// where an archive entry goes when extracting into `dest`; nullopt if the name leaves `dest`.
inline auto Destination(std::string_view dest, std::string_view entry) -> std::optional<std::string> {
    const auto clean = sd_bundle::CleanEntry(entry);
    if (!clean || clean->empty()) {
        return std::nullopt;
    }
    std::string out{dest};
    if (!out.ends_with('/')) {
        out += '/';
    }
    return out + *clean;
}

} // namespace sphaira::sd_inbox
