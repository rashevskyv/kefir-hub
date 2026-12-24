#pragma once

// microSD bundles from DBI Backend Qt (2.9.11+): a queue entry named "<game> - <option>.kefir-sd.tar"
// is a tar of files for the microSD. Members are written at their own path; ".kefir/rules"
// ("archive prefix<TAB>microSD prefix" lines) maps the entries of the archive member that follows
// it under ".kefir/". Pure logic, host-tested in tests/test_sd_bundle_rules.cpp.

#include "path_util.hpp"
#include "zip_extract_plan.hpp"

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::sd_bundle {

inline constexpr std::string_view SUFFIX = ".kefir-sd.tar";
inline constexpr std::string_view META_DIR = ".kefir/";
inline constexpr std::string_view RULES = ".kefir/rules";

struct Rule {
    std::string src; // ends in '/' for a folder, else one exact entry
    std::string dst;
};

inline auto IsBundleName(std::string_view name) -> bool {
    return name.size() > SUFFIX.size() && name.ends_with(SUFFIX);
}

// the microSD inbox: a bundle copied here (MTP, a card reader) is offered when the Hub starts and
// deleted once it is written. A zip bundle has the tar's layout; it is only read from the microSD.
inline constexpr const char* INBOX_DIR = "/_install";
inline constexpr std::string_view ZIP_SUFFIX = ".kefir-sd.zip";

inline auto IsZipBundleName(std::string_view name) -> bool {
    return name.size() > ZIP_SUFFIX.size() && name.ends_with(ZIP_SUFFIX);
}

inline auto EndsWithAny(std::string_view name, std::initializer_list<std::string_view> suffixes) -> bool {
    return std::ranges::any_of(suffixes, [name](std::string_view s) {
        return name.size() > s.size() && std::ranges::equal(name.substr(name.size() - s.size()), s,
            [](char a, char b) { return (a >= 'A' && a <= 'Z' ? a - 'A' + 'a' : a) == b; });
    });
}

// a tar (plain or compressed) is read forward, so it unpacks while it still arrives.
inline auto IsTarStream(std::string_view name) -> bool {
    return EndsWithAny(name, {".tar", ".tar.gz", ".tgz", ".tar.xz", ".txz", ".tar.bz2", ".tbz2"});
}

// an archive the install drive takes: a tar streams, the rest is copied to INBOX_DIR first.
inline auto IsDropArchive(std::string_view name) -> bool {
    return IsTarStream(name) || EndsWithAny(name, {".zip", ".7z", ".rar"});
}

inline auto ParseRules(std::string_view text) -> std::vector<Rule> {
    std::vector<Rule> out;
    while (!text.empty()) {
        const auto nl = text.find('\n');
        auto line = text.substr(0, nl);
        text = nl == text.npos ? std::string_view{} : text.substr(nl + 1);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        const auto tab = line.find('\t');
        if (tab == line.npos || tab == 0) {
            continue;
        }
        out.push_back({std::string{line.substr(0, tab)}, std::string{line.substr(tab + 1)}});
    }
    return out;
}

// a member or archive entry name as a clean relative path ("./a\\b" -> "a/b"); nullopt if unsafe.
inline auto CleanEntry(std::string_view entry) -> std::optional<std::string> {
    auto n = zip_extract::NormalizeZipEntry(entry);
    while (n.starts_with("./")) {
        n.erase(0, 2);
    }
    if (!path::IsSafeArchiveEntry(n)) {
        return std::nullopt;
    }
    return n;
}

// microSD path for an archive entry: the first rule whose src is the entry or a folder holding it.
// nullopt = not part of the option (readme, other language), skip it.
inline auto MapEntry(std::string_view entry, const std::vector<Rule>& rules) -> std::optional<std::string> {
    const auto clean = CleanEntry(entry);
    if (!clean || clean->ends_with('/')) {
        return std::nullopt; // folders come with their files
    }
    for (const auto& r : rules) {
        if (*clean == r.src) {
            return r.dst;
        }
        if (r.src.ends_with('/') && clean->starts_with(r.src) && clean->size() > r.src.size()) {
            auto out = r.dst + clean->substr(r.src.size());
            if (CleanEntry(out)) {
                return out;
            }
        }
    }
    return std::nullopt;
}

// never written from a bundle: system folders of the microSD (FAT: any letter case).
inline auto IsWritable(std::string_view sd_path) -> bool {
    if (!CleanEntry(sd_path) || sd_path.starts_with(META_DIR)) {
        return false;
    }
    const auto first = sd_path.substr(0, sd_path.find('/'));
    return !path::EqualsIC(first, "Nintendo") && !path::EqualsIC(first, "emuMMC") && !path::EqualsIC(first, "bootloader");
}

// a bundle (.kefir-sd.*) says where its files go. Any other archive dropped into the inbox or
// sent to the install drive is a mod: it may only write into these folders.
enum class Policy { Bundle, Plain };

inline auto PolicyFor(std::string_view name) -> Policy {
    return IsBundleName(name) || IsZipBundleName(name) ? Policy::Bundle : Policy::Plain;
}

inline auto IsPlainWritable(std::string_view sd_path) -> bool {
    if (!IsWritable(sd_path)) {
        return false;
    }
    const auto under = [sd_path](std::string_view dir) {
        return sd_path.size() > dir.size() && sd_path[dir.size()] == '/' && path::EqualsIC(sd_path.substr(0, dir.size()), dir);
    };
    // folder_sync.d: a translation registers its own updates (Updater -> Apps).
#ifdef __SWITCH2__
    const bool mod = under("kaihen/contents") || under("kaihen/exefs_patches");
#else
    const bool mod = under("atmosphere/contents") || under("atmosphere/exefs_patches");
#endif
    return mod || under("switch") || under("config/kefir/folder_sync.d");
}

// copy_files.txt of a Kefir package ("src|dst" lines): the files it may write. A list comes from an
// archive, so a line can not reach outside the folders Kefir manages (FAT: any letter case).
inline auto IsCopyListTarget(std::string_view sd_path) -> bool {
    if (!sd_path.starts_with('/')) {
        return false;
    }
    const auto clean = CleanEntry(sd_path.substr(1));
    if (!clean || clean->ends_with('/')) {
        return false;
    }
    const auto slash = clean->find('/');
    const auto first = std::string_view{*clean}.substr(0, slash);
    if (slash == clean->npos) {
        return path::EqualsIC(first, "payload.bin");
    }
    return std::ranges::any_of(std::initializer_list<std::string_view>{"bootloader", "atmosphere", "switch", "config", "kefir"},
        [first](std::string_view root) { return path::EqualsIC(first, root); });
}

// the source is only read, but it must stay a clean path (no "..").
inline auto IsCopyListSource(std::string_view sd_path) -> bool {
    return CleanEntry(sd_path.starts_with('/') ? sd_path.substr(1) : sd_path).has_value();
}

// a port's own save: kept when the console already has it (a reinstall must not reset progress).
inline auto IsSaveData(std::string_view sd_path) -> bool {
    size_t start = 0;
    while (start < sd_path.size()) {
        auto end = sd_path.find('/', start);
        if (end == sd_path.npos) {
            break; // the file name itself does not count
        }
        auto part = sd_path.substr(start, end - start);
        std::string lower{part};
        for (auto& c : lower) {
            c = (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;
        }
        if (lower == "save" || lower == "saves" || lower == "savedata" || lower == "userdata") {
            return true;
        }
        start = end + 1;
    }
    return false;
}

} // namespace sphaira::sd_bundle
