#pragma once

// "Sort by category" of the Homebrew menu: every decision, over the virtual folders (homebrew_vfolders.hpp).
// No libnx, so tests/test_homebrew_autosort.cpp runs on the host.
//
// /config/kefir/homebrew_sort.txt, one record per line, tab separated:
//   state <TAB> new|asked|done <TAB> 1 (kept) | 0 (put back) <TAB> boot time of the answer
//   known <TAB> nro path          an app of the last scan: one that is not here is new
//   placed <TAB> id <TAB> path    the automatic sort put the app into folder id
//   made <TAB> id                 the automatic sort made this folder

#include "boot_time.hpp"
#include "homebrew_vfolders.hpp"
#include "path_util.hpp"

#include <functional>
#include <map>

namespace sphaira::hb_autosort {

using hb_folders::ROOT;
using hb_folders::Store;

// apps of one category that an automatic move needs before it makes the folder
inline constexpr size_t MIN_GROUP = 2;

struct Category {
    std::string_view key;
    std::string_view english; // a folder with this name (or the name in the UI language) takes the category
};
inline constexpr Category CATEGORIES[] = {
    {"port", "Ports"}, {"recomp", "Recompilations"}, {"decomp", "Decompilations"},
    {"emulator", "Emulators"}, {"game", "Games"}, {"tool", "Tools"}, {"installer", "Installers"},
};

// the name of a category's folder in the UI language
using NameOf = std::function<std::string(std::string_view category)>;

inline auto FindCategory(std::string_view key) -> const Category* {
    for (const auto& c : CATEGORIES) {
        if (c.key == key) {
            return &c;
        }
    }
    return nullptr;
}

// ---- the table: romfs:/homebrew_categories.txt ----------------------------------------------------

struct Table {
    std::map<std::string, std::string, std::less<>> files{}; // nro file name without .nro
    std::map<std::string, std::string, std::less<>> names{}; // app name
    std::map<std::string, std::string, std::less<>> directories{}; // EmuRadar package directory
};

// as tools/dev/make_homebrew_categories.py makes its keys: ASCII lower case, single spaces
inline auto Lower(std::string_view text) -> std::string {
    std::string out;
    bool space = false;
    for (char c : text) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            space = !out.empty();
            continue;
        }
        if (space) {
            out += ' ';
            space = false;
        }
        out += c >= 'A' && c <= 'Z' ? static_cast<char>(c + 'a' - 'A') : c;
    }
    return out;
}

// adds to `table`; a later line wins. Bad lines are dropped.
inline void ParseTable(std::string_view text, Table& table) {
    while (!text.empty()) {
        const auto eol = text.find('\n');
        auto line = text.substr(0, eol);
        text = eol == std::string_view::npos ? std::string_view{} : text.substr(eol + 1);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (line.size() < 3 || line[1] != '\t' || (line[0] != 'f' && line[0] != 'n' && line[0] != 'd')) {
            continue;
        }
        const auto tab = line.find('\t', 2);
        if (tab == std::string_view::npos || !FindCategory(line.substr(tab + 1))) {
            continue;
        }
        auto& map = line[0] == 'f' ? table.files : line[0] == 'n' ? table.names : table.directories;
        map[std::string{line.substr(2, tab - 2)}] = line.substr(tab + 1);
    }
}

// the file name, then the EmuRadar package directory, then the app name; empty = unknown
inline auto Lookup(const Table& table, std::string_view path, std::string_view app_name) -> std::string {
    auto file = path.substr(path.rfind('/') + 1);
    if (path::EqualsIC(file.substr(file.size() < 4 ? 0 : file.size() - 4), ".nro")) {
        file.remove_suffix(4);
    }
    if (const auto it = table.files.find(Lower(file)); it != table.files.end()) {
        return it->second;
    }
    const auto slash = path.rfind('/');
    if (slash != std::string_view::npos && slash > 0) {
        const auto parent = path.substr(0, slash);
        const auto parent_slash = parent.rfind('/');
        const auto dir = parent.substr(parent_slash == std::string_view::npos ? 0 : parent_slash + 1);
        if (!path::EqualsIC(dir, "switch")) {
            if (const auto it = table.directories.find(Lower(dir)); it != table.directories.end()) return it->second;
        }
    }
    if (const auto it = table.names.find(Lower(app_name)); it != table.names.end()) {
        return it->second;
    }
    return {};
}

// ---- the plan ------------------------------------------------------------------------------------

struct App {
    std::string path{};
    std::string category{}; // empty = unknown
    bool hidden{};
    bool fixed{};  // never moved (the Kefir Updater tile)
    bool marked{}; // marked with X
};

enum class Mode {
    Auto,   // the first tidy and new apps: only apps the user never placed, the group rule
    All,    // "Sort by category": everything on the top level
    Marked, // "Sort by category" with marks: exactly the marked apps
};

struct Move {
    std::string path{};
    std::string category{};
};

struct Plan {
    std::vector<Move> moves{};
    size_t unknown{}; // asked for by the user, but of no known category
};

// the user has said where the app is (also "on the top level")
inline auto HasRecord(const Store& s, std::string_view path) -> bool {
    return std::any_of(s.members.begin(), s.members.end(), [&](const auto& m) { return path::EqualsIC(m.path, path); });
}

inline auto InAFolder(const Store& s, std::string_view path) -> bool {
    return std::any_of(s.members.begin(), s.members.end(), [&](const auto& m) { return m.id != ROOT && path::EqualsIC(m.path, path); });
}

// the folder of a category: the one its K line names, else one with the category's name; ROOT = none
inline auto FindCategoryFolder(const Store& s, std::string_view category, std::string_view name) -> uint32_t {
    for (const auto& k : s.kinds) {
        if (k.category == category && hb_folders::FindFolder(s, k.id)) {
            return k.id;
        }
    }
    const auto c = FindCategory(category);
    for (const auto wanted : {name, c ? c->english : name}) {
        if (const auto f = hb_folders::FindFolderByName(s, wanted)) {
            return f->id;
        }
    }
    return ROOT;
}

// cwd: the folder on screen (Marked only). starred is asked only about apps that would move.
inline auto MakePlan(const Store& s, const std::vector<App>& apps, Mode mode, uint32_t cwd, const NameOf& name_of,
    const std::function<bool(const std::string& path)>& starred) -> Plan {
    Plan plan;
    for (const auto& a : apps) {
        if (a.fixed) {
            continue;
        }
        if (mode == Mode::Marked) {
            if (!a.marked) {
                continue;
            }
        } else if (a.hidden || (mode == Mode::Auto ? HasRecord(s, a.path) : InAFolder(s, a.path))) {
            continue;
        }
        if (a.category.empty()) {
            plan.unknown++;
            continue;
        }
        if (mode == Mode::Marked) {
            const auto to = FindCategoryFolder(s, a.category, name_of(a.category));
            if (to != ROOT && hb_folders::IsIn(s, a.path, to) && (cwd == to || !hb_folders::IsIn(s, a.path, cwd))) {
                continue; // already there
            }
        } else if (starred(a.path)) {
            continue;
        }
        plan.moves.push_back({a.path, a.category});
    }
    if (mode == Mode::Auto) {
        // one app alone does not make a folder
        std::map<std::string, size_t> count;
        for (const auto& m : plan.moves) {
            count[m.category]++;
        }
        std::erase_if(plan.moves, [&](const Move& m) {
            return count[m.category] < MIN_GROUP && FindCategoryFolder(s, m.category, name_of(m.category)) == ROOT;
        });
    }
    return plan;
}

// ---- the state file ------------------------------------------------------------------------------

enum class Phase {
    New,   // the first tidy has not run
    Asked, // it ran; after the next restart of the console the user is asked once more
    Done,  // never ask again
};

struct State {
    Phase phase{Phase::New};
    bool kept{true}; // the answer to the first question
    std::int64_t boot{};
    std::vector<std::string> known{};
    std::vector<hb_folders::Member> placed{};
    std::vector<uint32_t> made{};
};

// Previously auto-sorted apps can be reclassified on an explicit sort. Do not touch
// a membership that the user has already removed or an unknown category.
struct ReclassifyMove { uint32_t from; Move move; };
inline auto Reclassify(const Store& store, const State& state, const std::vector<App>& apps) -> std::vector<ReclassifyMove> {
    std::vector<ReclassifyMove> out;
    for (const auto& placed : state.placed) {
        if (!hb_folders::IsIn(store, placed.path, placed.id)) continue;
        const auto kind = std::find_if(store.kinds.begin(), store.kinds.end(), [&](const auto& k) { return k.id == placed.id; });
        if (kind == store.kinds.end()) continue;
        const auto app = std::find_if(apps.begin(), apps.end(), [&](const App& a) { return path::EqualsIC(a.path, placed.path); });
        if (app == apps.end() || app->category.empty() || app->category == kind->category || app->hidden || app->fixed) continue;
        out.push_back({placed.id, {app->path, app->category}});
    }
    return out;
}

inline auto AskAgain(const State& st, std::int64_t boot_now) -> bool {
    return st.phase == Phase::Asked && OtherBoot(st.boot, boot_now);
}

// the paths that the last scan did not have. Nothing recorded yet (the first run): nothing is new.
inline auto NewPaths(const State& st, const std::vector<App>& apps) -> std::vector<std::string> {
    std::vector<std::string> out;
    if (st.known.empty()) {
        return out;
    }
    for (const auto& a : apps) {
        if (std::none_of(st.known.begin(), st.known.end(), [&](const auto& k) { return path::EqualsIC(k, a.path); })) {
            out.push_back(a.path);
        }
    }
    return out;
}

// true when the list changed (the state needs a save)
inline auto SetKnown(State& st, const std::vector<App>& apps) -> bool {
    std::vector<std::string> paths;
    for (const auto& a : apps) {
        paths.push_back(a.path);
    }
    std::sort(paths.begin(), paths.end());
    if (paths == st.known) {
        return false;
    }
    st.known = std::move(paths);
    return true;
}

// a new app moves, and takes along the apps of its category that waited for it; other categories stay
inline void KeepNewCategories(Plan& plan, const std::vector<App>& apps, const std::vector<std::string>& fresh) {
    std::erase_if(plan.moves, [&](const Move& m) {
        return std::none_of(apps.begin(), apps.end(), [&](const App& a) {
            return a.category == m.category && std::find(fresh.begin(), fresh.end(), a.path) != fresh.end();
        });
    });
}

// ---- apply and undo ------------------------------------------------------------------------------

// moves the apps of a plan out of `cwd` (else off the top level) into the folders of their categories,
// making the folders that are missing. record: note what was done, for Undo.
inline void Apply(Store& s, const std::vector<Move>& moves, uint32_t cwd, const NameOf& name_of, State* record) {
    for (const auto& m : moves) {
        const auto name = name_of(m.category);
        auto to = FindCategoryFolder(s, m.category, name);
        if (to == ROOT) {
            to = hb_folders::CreateFolder(s, name);
            if (to == ROOT) {
                continue;
            }
            if (record) {
                record->made.push_back(to);
            }
        }
        if (std::none_of(s.kinds.begin(), s.kinds.end(), [&](const auto& k) { return k.category == m.category; })) {
            s.kinds.push_back({to, m.category});
        }
        hb_folders::Move(s, m.path, hb_folders::IsIn(s, m.path, cwd) ? cwd : ROOT, to);
        if (record) {
            record->placed.push_back({to, m.path});
        }
    }
}

// Folder ids are used again after a delete: only a folder with a K line is one the sort knows.
inline auto IsSortFolder(const Store& s, uint32_t id) -> bool {
    return std::any_of(s.kinds.begin(), s.kinds.end(), [&](const auto& k) { return k.id == id; });
}

// "Put everything back": the apps the sort placed leave their folder, with no record (they may be sorted
// again), and a folder it made goes when it is empty. Returns the deleted folders.
inline auto Undo(Store& s, State& st, const NameOf& name_of) -> std::vector<uint32_t> {
    for (const auto& p : st.placed) {
        if (IsSortFolder(s, p.id)) {
            std::erase_if(s.members, [&](const auto& m) { return m.id == p.id && m.path == p.path; });
        }
    }
    std::vector<uint32_t> removed;
    for (const auto id : st.made) {
        if (IsSortFolder(s, id) && std::none_of(s.members.begin(), s.members.end(), [&](const auto& m) { return m.id == id; })) {
            hb_folders::DeleteFolder(s, id);
            removed.push_back(id);
        }
    }
    // a user's folder that the sort only reused loses the K line when its name still says the category:
    // the next sort finds it by the name
    for (const auto& p : st.placed) {
        const auto f = hb_folders::FindFolder(s, p.id);
        if (!f || std::find(st.made.begin(), st.made.end(), p.id) != st.made.end()) {
            continue;
        }
        std::erase_if(s.kinds, [&](const auto& k) {
            const auto c = FindCategory(k.category);
            return k.id == p.id && c && (f->name == c->english || f->name == name_of(k.category));
        });
    }
    st.placed.clear();
    st.made.clear();
    return removed;
}

// the user deleted the folder: the sort has nothing to undo there (its id may be used again)
inline void Forget(State& st, uint32_t id) {
    std::erase_if(st.placed, [&](const auto& p) { return p.id == id; });
    std::erase(st.made, id);
}

inline auto Format(const State& st) -> std::string {
    static constexpr const char* PHASES[] = {"new", "asked", "done"};
    std::string out = std::string{"state\t"} + PHASES[static_cast<int>(st.phase)] + "\t" + (st.kept ? "1" : "0") + "\t" + std::to_string(st.boot) + "\n";
    for (const auto& path : st.known) {
        out += "known\t" + path + "\n";
    }
    for (const auto& p : st.placed) {
        out += "placed\t" + std::to_string(p.id) + "\t" + p.path + "\n";
    }
    for (const auto id : st.made) {
        out += "made\t" + std::to_string(id) + "\n";
    }
    return out;
}

// bad lines are dropped; a file without a good state line is damaged and counts as new
inline auto Parse(std::string_view text) -> State {
    State st;
    bool good = false;
    const auto field = [](std::string_view& line) {
        const auto tab = line.find('\t');
        const auto out = line.substr(0, tab);
        line = tab == std::string_view::npos ? std::string_view{} : line.substr(tab + 1);
        return out;
    };
    const auto number = [](std::string_view s) -> std::int64_t {
        if (s.empty() || s.size() > 18 || s.find_first_not_of("0123456789") != std::string_view::npos) {
            return 0;
        }
        return std::stoll(std::string{s});
    };
    while (!text.empty()) {
        const auto eol = text.find('\n');
        auto line = text.substr(0, eol);
        text = eol == std::string_view::npos ? std::string_view{} : text.substr(eol + 1);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        const auto kind = field(line);
        if (kind == "state") {
            const auto phase = field(line);
            if (phase != "new" && phase != "asked" && phase != "done") {
                continue;
            }
            good = true;
            st.phase = phase == "new" ? Phase::New : phase == "asked" ? Phase::Asked : Phase::Done;
            st.kept = field(line) != "0";
            st.boot = number(field(line));
        } else if (kind == "known" && line.starts_with('/')) {
            st.known.emplace_back(line);
        } else if (kind == "placed") {
            const auto id = number(field(line));
            if (id > 0 && line.starts_with('/')) {
                st.placed.push_back({static_cast<uint32_t>(id), std::string{line}});
            }
        } else if (kind == "made") {
            if (const auto id = number(field(line)); id > 0) {
                st.made.push_back(static_cast<uint32_t>(id));
            }
        }
    }
    return good ? st : State{};
}

} // namespace sphaira::hb_autosort
