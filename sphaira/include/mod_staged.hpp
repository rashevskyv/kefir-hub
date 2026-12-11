#pragma once

// Switch 2: a game loader (NX2 Flow, NX2 BreRun, N Launcher) puts another game's files into a
// kaiHEN title folder and moves them back later. Such a folder is not a mod: renaming, deleting
// or even adding anything there breaks the way back. Pure logic, host-tested in tests/test_mod_plan.cpp.

#include "mod_plan.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::mods {

// where the loaders note what they moved. A note goes away when the files are back.
inline constexpr const char* LOADER_JOURNALS[]{
    "/nx2-flow/.layered", "/nx2-flow/.layered.previous", "/nx2-flow/.layered.tmp", // all three loaders
    "/nx2/.layered", "/nx2-relink/.layered",                                       // the older nx2-layered
};
// BreRun is returning files: which folder is not read from it, so every folder is left alone.
inline constexpr const char* LOADER_RETURNING = "/nx2-flow/.brerun-file-return";

// the title folder a journal is about. nullopt: it cannot be told, so every folder is locked.
inline auto JournalFolder(std::string_view text) -> std::optional<uint64_t> {
    const auto id = [](std::string_view s) -> std::optional<uint64_t> {
        while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.remove_suffix(1);
        if (!release::detail::IsHex16(s)) return std::nullopt;
        return release::detail::ParseHex(s);
    };
    // "key<TAB>value" lines
    for (size_t at = 0; at < text.size();) {
        const auto end = std::min(text.find('\n', at), text.size());
        const auto line = text.substr(at, end - at);
        if (line.starts_with("folder\t")) return id(line.substr(7));
        at = end + 1;
    }
    // the older format: words, the folder is the second one
    constexpr std::string_view space{" \t\r\n"};
    const auto first_end = text.find_first_of(space, text.find_first_not_of(space));
    const auto start = text.find_first_not_of(space, first_end);
    if (first_end == text.npos || start == text.npos) return std::nullopt;
    return id(text.substr(start, text.find_first_of(space, start) - start));
}

// the loaders' own test for a folder with no journal: game code next to a whole RomFS, or
// their marker files. `top`: the names in the title folder; `exefs`: the names in its exefs.
// ponytail: a total-conversion mod can match too; it is then only editable in Files.
inline auto LooksStaged(const std::vector<std::string>& top, const std::vector<std::string>& exefs) -> bool {
    using detail::Has;
    if (Has(exefs, "sdk.nx2") || Has(top, "nx2.ini")) return true;
    return (Has(exefs, "main") || Has(top, "exefs.nsp")) &&
        (Has(top, "romfs.bin") || Has(top, "romfs.whole") || Has(top, "romfs.layer.bin"));
}

} // namespace sphaira::mods
