#include "nup_badges.hpp"

#include <cstdio>
#include <cstring>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

using namespace sphaira::nup_badges;

int main() {
    CHECK(Make({}).empty());

    const auto all = Make({true, true, 2, 3});
    CHECK(all.size() == 4);
    CHECK(!std::strcmp(all[0].kind, "Base") && all[0].text == "Base");
    CHECK(!std::strcmp(all[1].kind, "DLC") && all[1].text == "DLC 2");
    CHECK(!std::strcmp(all[2].kind, "Update") && all[2].text == "Update");
    CHECK(!std::strcmp(all[3].kind, "LayeredFS") && all[3].text == "LayeredFS 3");

    // one DLC / one mod set: no count; an update-only NUP has no Base pill
    const auto one = Make({false, true, 1, 1});
    CHECK(one.size() == 3 && one[0].text == "DLC" && one[1].text == "Update" && one[2].text == "LayeredFS");

    // a Switch 1 dump: only its own pill, in the Base colour
    const auto sw1 = Make({false, false, 0, 0, true});
    CHECK(sw1.size() == 1 && !std::strcmp(sw1[0].kind, "Base") && sw1[0].text == "Switch 1");

    std::printf("test_nup_badges: %d checks passed\n", g_checks);
    return 0;
}
