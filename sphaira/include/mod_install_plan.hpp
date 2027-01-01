#pragma once

// What in an archive or a folder is a mod, and where each file goes
// (docs/dev/MODS-DESIGN.md, section 6). Pure logic, host-tested in tests/test_mod_install_plan.cpp.

#include "mod_plan.hpp"
#include "mod_translation.hpp"
#include "release_plan.hpp"

#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sphaira::mods {

enum class Kind : uint8_t {
    Payload, // goes into contents/<id>
    Patch,   // an IPS file under exefs_patches
    Cheat,   // cheats/<name>.txt
    Skip,
};

struct Entry {
    std::string path; // as the source lists it
    Kind kind{Kind::Skip};
    std::string root; // the folder in the source that holds this variant
    uint64_t tid{};   // 0: the path names no title
    std::string rest; // Payload: the path inside contents/<id>; Patch, Cheat: the file name
    bool loader_mods{}; // Payload from a game loader's own mods/ folder in the source
};

// entries that share a root: one thing the user can install.
struct Variant {
    std::string root;
    std::vector<Entry> entries;
    Passport passport{}; // of a translation: read from its file by the installer, before anything is written
};

struct Write {
    Kind kind{};
    std::string path; // the source entry
    uint64_t tid{};   // the title folder it goes to (Patch, Cheat: the game)
    std::string dest; // Payload: "romfs/..."; Patch: "<buildid>.ips.off"; Cheat: "<buildid>.txt"
};

inline auto GameOf(uint64_t tid) -> uint64_t {
    return release::Package{.path = {}, .tid = tid}.game_tid();
}

namespace detail {

// parts[from] is a mod part with a plausible shape: romfs/..., or the file romfs.bin.
inline auto PartAt(const std::vector<std::string_view>& parts, size_t from) -> bool {
    if (from >= parts.size() || !IsPart(parts[from])) {
        return false;
    }
    return IsFilePart(parts[from]) ? from + 1 == parts.size() : from + 1 < parts.size();
}

// parts[from] is the passport of a translation, in the title folder or in the enabled_ folder older releases pack.
inline auto PassportAt(const std::vector<std::string_view>& parts, size_t from) -> std::string_view {
    if (from + 2 == parts.size() && ParseFolderName(parts[from])) {
        from++;
    }
    return from + 1 == parts.size() ? TranslationFileName(parts[from]) : std::string_view{};
}

} // namespace detail

// a folder that holds one of these gets an "Install as mod" row in the file browser.
// A bare title id counts only inside an archive: on the card it is just a folder.
inline auto LooksLikeMod(std::string_view name, bool is_dir, bool in_archive) -> bool {
    if (!is_dir) {
        return IsFilePart(name);
    }
    for (const std::string_view dir : {"atmosphere", "kaihen", "contents", "exefs_patches", "romfs", "exefs", "romfslite", "romfsliteex"}) {
        if (Same(name, dir)) {
            return true;
        }
    }
    return in_archive && (release::detail::IsHex16(name) || Same(name, "nx2-flow"));
}

inline auto Classify(std::string_view path) -> Entry {
    namespace text = release::detail;
    Entry out;
    out.path = path;
    const auto clean = text::Normalize(path); // zips made on Windows may use backslashes
    const auto parts = text::Split(clean);
    const auto n = parts.size();
    const auto low = [&](size_t i) { return i < n ? text::Lower(parts[i]) : std::string{}; };
    const auto hex16 = [&](size_t i) { return i < n && text::IsHex16(parts[i]); };
    // an entry must not climb out of the folder it is written to
    if (std::any_of(parts.begin(), parts.end(), [](auto p) { return p == ".." || p == "."; })) {
        return out;
    }

    for (size_t i = 0; i < n; i++) {
        // a release packed for the Switch 2 game loaders holds their mods/ folder of the game, which is the RomFS
        // itself: nx2-flow/<id>/mods/..., switch/n-launcher/<id>/mods/... A mods/<name>/romfs/ there is a Switch 1
        // pack of N Launcher: the rules below read it
        const auto id = low(i) == "nx2-flow" ? i + 1 : low(i) == "switch" && low(i + 1) == "n-launcher" ? i + 2 : n;
        if (hex16(id) && low(id + 1) == "mods" && id + 2 < n && low(id + 3) != "romfs" && low(id + 3) != "exefs") {
            const auto file = text::Join(parts, id + 2, n);
            out.tid = text::ParseHex(parts[id]);
            out.root = text::Join(parts, 0, i);
            out.kind = Kind::Payload;
            // the old name only: a game's RomFS may have a translation.json of its own
            out.rest = Same(file, OLD_TRANSLATION_FILE) ? std::string{OLD_TRANSLATION_FILE} : "romfs/" + file;
            out.loader_mods = true;
            return out;
        }

        const auto j = low(i) == "atmosphere" || low(i) == "kaihen" ? i + 1 : i; // the CFW's folder
        size_t rest = n;
        if ((low(j) == "contents" || low(j) == "titles") && hex16(j + 1)) {
            out.tid = text::ParseHex(parts[j + 1]);
            rest = j + 2;
        } else if (hex16(j) && (detail::PartAt(parts, j + 1) || low(j + 1) == "cheats" || !detail::PassportAt(parts, j + 1).empty())) {
            out.tid = text::ParseHex(parts[j]);
            rest = j + 1;
        } else if (low(j) == "exefs_patches" && (j + 2 == n || j + 3 == n) && low(n - 1).ends_with(".ips")) {
            out.root = text::Join(parts, 0, i);
            out.kind = Kind::Patch;
            out.rest = parts[n - 1];
            return out;
        } else if (detail::PartAt(parts, j) || !detail::PassportAt(parts, j).empty()) {
            rest = j;
        } else {
            continue;
        }

        out.root = text::Join(parts, 0, i);
        if (detail::PartAt(parts, rest)) {
            out.kind = Kind::Payload;
            out.rest = low(rest); // Atmosphère opens the part by its lower-case name
            if (rest + 1 < n) {
                out.rest += "/" + text::Join(parts, rest + 1, n);
            }
        } else if (const auto passport = detail::PassportAt(parts, rest); !passport.empty()) {
            out.kind = Kind::Payload;
            out.rest = passport;
        } else if (low(rest) == "cheats" && rest + 2 == n && low(n - 1).ends_with(".txt") && low(n - 1) != "toggles.txt") {
            out.kind = Kind::Cheat;
            out.rest = parts[n - 1];
        }
        return out;
    }
    return out;
}

inline auto IsPassport(const Entry& e) -> bool {
    return e.kind == Kind::Payload && !TranslationFileName(e.rest).empty();
}

// the file to read the variant's passport from: the new name first. nullptr: it is no translation.
inline auto PassportEntry(const Variant& v) -> const Entry* {
    const Entry* out = nullptr;
    for (const auto& e : v.entries) {
        if (IsPassport(e) && (!out || (out->rest != TRANSLATION_FILE && e.rest == TRANSLATION_FILE))) {
            out = &e;
        }
    }
    return out;
}

// the files replace parts of the game's program, which fits one version of the game only.
inline auto ChangesProgram(const Variant& v) -> bool {
    return std::ranges::any_of(v.entries, [](auto& e) { return e.kind == Kind::Patch || e.rest.starts_with("exefs"); });
}

// sorted by root. A root with nothing but cheats or a passport is not a mod.
inline auto Variants(const std::vector<std::string>& paths) -> std::vector<Variant> {
    std::vector<Variant> out;
    std::set<std::pair<uint64_t, std::string>> copies; // a release holds the same files once per loader
    for (const auto& path : paths) {
        auto e = Classify(path);
        if (e.kind == Kind::Skip || (e.loader_mods && !copies.emplace(e.tid, e.rest).second)) {
            continue;
        }
        auto it = std::find_if(out.begin(), out.end(), [&](auto& v) { return Same(v.root, e.root); });
        if (it == out.end()) {
            it = out.insert(out.end(), {e.root, {}});
        }
        it->entries.push_back(std::move(e));
    }
    std::erase_if(out, [](const Variant& v) {
        return std::none_of(v.entries.begin(), v.entries.end(), [](auto& e) { return e.kind != Kind::Cheat && !IsPassport(e); });
    });
    std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.root < b.root; });
    return out;
}

// true: the variant is a release for the game loaders, and goes into their mods/ folder.
inline auto IsLoaderRelease(const Variant& v) -> bool {
    return std::ranges::any_of(v.entries, &Entry::loader_mods);
}

// the games the variant's paths name.
inline auto Games(const Variant& v) -> std::vector<uint64_t> {
    std::vector<uint64_t> out;
    for (const auto& e : v.entries) {
        const auto game = e.tid ? GameOf(e.tid) : 0;
        if (game && std::find(out.begin(), out.end(), game) == out.end()) {
            out.push_back(game);
        }
    }
    return out;
}

// the files to write when the variant is installed for `game`. A mod made for another
// title id (another region) moves to this one, DLC offsets kept. When the variant covers
// several games, only one game's files are taken.
inline auto Resolve(const Variant& v, uint64_t game) -> std::vector<Write> {
    const auto games = Games(v);
    const bool named = std::find(games.begin(), games.end(), game) != games.end();
    const auto source = named ? game : games.empty() ? 0 : games.front();

    std::vector<Write> out;
    for (const auto& e : v.entries) {
        if (e.tid && GameOf(e.tid) != source) {
            continue;
        }
        Write w{e.kind, e.path, game, e.rest};
        if (e.kind == Kind::Payload && e.tid) {
            w.tid = e.tid - source + game;
        } else if (e.kind == Kind::Patch) {
            w.dest = e.rest.substr(0, e.rest.size() - 4) + ".ips.off"; // switched on at the end
        }
        out.push_back(std::move(w));
    }

    // the passport lies in a folder of the mod. A translation of the DLC only has none in the game's own title: an
    // enabled_ folder with no parts would claim the parts of another mod there. So it goes where the first parts go,
    // and nowhere when the mod is only patches.
    const auto passport = [](const Write& w) { return w.kind == Kind::Payload && !TranslationFileName(w.dest).empty(); };
    const auto part = [&](const Write& w) { return w.kind == Kind::Payload && !passport(w); };
    const auto first = std::ranges::find_if(out, part);
    const auto home = first == out.end() ? 0 : first->tid;
    for (auto& w : out) {
        if (passport(w) && std::ranges::none_of(out, [&](auto& o) { return part(o) && o.tid == w.tid; })) {
            w.tid = home;
        }
    }
    std::erase_if(out, [&](auto& w) { return passport(w) && !w.tid; });
    return out;
}

} // namespace sphaira::mods
