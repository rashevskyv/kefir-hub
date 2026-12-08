// Host test for sphaira/include/save_long_paths.hpp on an in-memory tree.
//
//     g++ -std=c++20 -I sphaira/include tests/test_save_long_paths.cpp -o /tmp/t && /tmp/t

#include "save_long_paths.hpp"

#include <cstdio>
#include <set>

using namespace sphaira;

namespace {

constexpr std::size_t CAP = 40;

struct FakeFs {
    std::set<std::string> dirs, files;

    // like the real one: a path that does not fit cannot be used.
    auto List(const std::string& dir, std::vector<std::pair<std::string, bool>>& out) -> unsigned {
        if (dir.size() >= CAP) return 1;
        const auto prefix = dir == "/" ? dir : dir + "/";
        for (const auto* set : {&dirs, &files}) {
            for (const auto& p : *set) {
                if (p.starts_with(prefix) && p.find('/', prefix.size()) == std::string::npos) {
                    out.emplace_back(p.substr(prefix.size()), set == &dirs);
                }
            }
        }
        return 0;
    }
    auto MakeDir(const std::string& p) -> unsigned { dirs.insert(p); return 0; }
    auto Rename(const std::string& from, const std::string& to) -> unsigned {
        if (from.size() >= CAP || to.size() >= CAP || !dirs.contains(from)) return 2;
        for (auto* set : {&dirs, &files}) {
            std::set<std::string> next;
            for (const auto& p : *set) {
                next.insert(p == from || p.starts_with(from + "/") ? to + p.substr(from.size()) : p);
            }
            *set = std::move(next);
        }
        return 0;
    }
};

#define CHECK(expr)                                                     \
    do {                                                                \
        if (!(expr)) {                                                  \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr); \
            return 1;                                                   \
        }                                                               \
    } while (0)

} // namespace

int main() {
    // 10 levels of 8 characters: several cuts are needed.
    FakeFs fs;
    std::string deep;
    for (int i = 0; i < 10; i++) {
        deep += "/AAAAAAA" + std::to_string(i % 10);
        fs.dirs.insert(deep);
    }
    fs.files = {deep + "/file", "/keep"};
    const auto before_dirs = fs.dirs;
    const auto before_files = fs.files;

    std::vector<std::string> moved;
    CHECK(save_long::Flatten(fs, "/", CAP, moved) == 0);
    CHECK(moved.size() > 1);
    for (const auto* set : {&fs.dirs, &fs.files}) {
        for (const auto& p : *set) CHECK(p.size() < CAP);
    }

    CHECK(save_long::Relink(fs, moved) == 0);
    fs.dirs.erase(save_long::DIR);
    CHECK(fs.dirs == before_dirs);
    CHECK(fs.files == before_files);

    std::printf("ok  save_long_paths\n");
    return 0;
}
