// Host test for sphaira/include/utils/save_tree_path.hpp (FTP / web "saves" paths)
//
// g++ -std=c++20 -Wall -Wextra -Werror -I sphaira/include tests/test_save_tree_path.cpp -o /tmp/t && /tmp/t

#include "utils/save_tree_path.hpp"

#include <cstdio>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

int main() {
    using sphaira::save_tree::Parse;

    CHECK(Parse("").depth == 0);
    CHECK(Parse("/").depth == 0);
    CHECK(Parse("//").depth == 0);

    const auto g = Parse("/Zelda [0100]");
    CHECK(g.depth == 1 && g.game == "Zelda [0100]" && g.type.empty() && g.rest == "/");
    CHECK(Parse("//Zelda/").depth == 1);

    const auto t = Parse("/Zelda/Account (User)/");
    CHECK(t.depth == 2 && t.game == "Zelda" && t.type == "Account (User)" && t.rest == "/");

    const auto f = Parse("/Zelda/User//save/slot 1.bin");
    CHECK(f.depth == 3 && f.game == "Zelda" && f.type == "User" && f.rest == "/save/slot 1.bin");

    const auto d = Parse("Zelda/User/dir/");
    CHECK(d.depth == 3 && d.rest == "/dir");

    std::printf("save_tree_path: %d checks passed\n", g_checks);
    return 0;
}
