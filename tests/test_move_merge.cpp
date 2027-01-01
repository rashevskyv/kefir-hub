// Host test for sphaira/include/move_merge.hpp on a fake card.
//
//     g++ -std=c++20 -I sphaira/include tests/test_move_merge.cpp -o /tmp/t && /tmp/t

#include "move_merge.hpp"

#include <cstdio>
#include <map>
#include <set>

using namespace sphaira;

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

// files: path -> content. dirs: paths. Failures of a real card: a rename onto something fails.
struct Card {
    std::map<std::string, int> files;
    std::set<std::string> dirs;
    int until_cancel = -1; // entries to move before the user cancels; -1 = never

    // once cancelled it stays cancelled, like the progress box
    std::uint32_t Cancelled() {
        if (until_cancel == 0) {
            return 7;
        }
        until_cancel -= until_cancel > 0;
        return 0;
    }

    static bool Child(const std::string& path, const std::string& dir) {
        return path.starts_with(dir + "/") && path.find('/', dir.size() + 1) == std::string::npos;
    }

    std::uint32_t List(const std::string& dir, std::vector<std::pair<std::string, bool>>& out) {
        for (const auto& d : dirs) if (Child(d, dir)) out.emplace_back(d.substr(dir.size() + 1), true);
        for (const auto& [f, _] : files) if (Child(f, dir)) out.emplace_back(f.substr(dir.size() + 1), false);
        return dirs.contains(dir) ? 0 : 1;
    }
    bool DirExists(const std::string& p) { return dirs.contains(p); }
    bool FileExists(const std::string& p) { return files.contains(p); }
    std::uint32_t DeleteFile(const std::string& p) { return files.erase(p) ? 0 : 1; }
    std::uint32_t RenameFile(const std::string& from, const std::string& to) {
        if (!files.contains(from) || files.contains(to) || dirs.contains(to)) return MERGE_OVERLAP;
        files[to] = files[from];
        files.erase(from);
        return 0;
    }
    std::uint32_t RenameDirectory(const std::string& from, const std::string& to) {
        if (!dirs.contains(from) || files.contains(to) || dirs.contains(to)) return MERGE_OVERLAP;
        std::set<std::string> new_dirs;
        for (const auto& d : dirs) new_dirs.insert(d == from || d.starts_with(from + "/") ? to + d.substr(from.size()) : d);
        dirs = new_dirs;
        std::map<std::string, int> new_files;
        for (const auto& [f, v] : files) new_files[f.starts_with(from + "/") ? to + f.substr(from.size()) : f] = v;
        files = new_files;
        return 0;
    }
    std::uint32_t DeleteDirectory(const std::string& p) {
        for (const auto& d : dirs) if (Child(d, p)) return 1;
        for (const auto& [f, _] : files) if (Child(f, p)) return 1;
        return dirs.erase(p) ? 0 : 1;
    }
};

static Card Sample() {
    Card c;
    c.dirs = {"/in", "/in/mod", "/in/mod/new", "/in/mod/both", "/sd", "/sd/mod", "/sd/mod/both"};
    c.files = {{"/in/mod/a", 1}, {"/in/mod/new/n", 2}, {"/in/mod/both/b", 3}, {"/sd/mod/both/b", 4}, {"/sd/mod/keep", 5}};
    return c;
}

int main() {
    // Replace: everything arrives, what was only at the target stays, the source is gone.
    {
        auto c = Sample();
        CHECK(MergeMove(c, "/in/mod", "/sd/mod", true) == 0);
        CHECK((c.files == std::map<std::string, int>{{"/sd/mod/a", 1}, {"/sd/mod/new/n", 2}, {"/sd/mod/both/b", 3}, {"/sd/mod/keep", 5}}));
        CHECK(!c.dirs.contains("/in/mod"));
        CHECK(c.dirs.contains("/sd/mod/new"));
    }
    // without Replace a clash keeps both files, the rest still moves
    {
        auto c = Sample();
        CHECK(MergeMove(c, "/in/mod", "/sd/mod", false) != 0);
        CHECK(c.files["/sd/mod/both/b"] == 4);
        CHECK(c.files["/in/mod/both/b"] == 3);
        CHECK(c.files["/sd/mod/a"] == 1);
        CHECK(c.dirs.contains("/in/mod/both"));
    }
    // a cancel stops at once: what did not move is still at the source
    {
        auto c = Sample();
        c.until_cancel = 1;
        CHECK(MergeMove(c, "/in/mod", "/sd/mod", true) == 7);
        CHECK(c.files.size() == 5);
        CHECK(c.dirs.contains("/in/mod"));
        CHECK(c.files.contains("/in/mod/a"));
    }
    // a source inside the target (or the reverse) is refused: nothing is touched
    {
        Card c;
        c.dirs = {"/a", "/a/b", "/a/b/b", "/a/b/b/b"};
        c.files = {{"/a/b/b/x", 1}, {"/a/b/b/b/x", 2}};
        const auto before = c.files;
        CHECK(MergeMove(c, "/a/b/b", "/a/b", true) == MERGE_OVERLAP);
        CHECK(MergeMove(c, "/a/B", "/a/b", true) == MERGE_OVERLAP);
        CHECK(c.files == before);
    }

    std::printf("ok: %d checks\n", g_checks);
    return 0;
}
