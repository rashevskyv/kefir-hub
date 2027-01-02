// Host test for sphaira/include/fresh_cache.hpp: how long a downloaded list is used again.
//
//     g++ -std=c++20 -I sphaira/include tests/test_fresh_cache.cpp -o /tmp/t && /tmp/t

#include "fresh_cache.hpp"

#include <cstdio>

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

int main() {
    using namespace std::chrono_literals;
    const FreshCache::Clock::time_point start{};
    const std::vector<std::uint8_t> first{1, 2}, second{3};

    FreshCache cache{5min};
    CHECK(!cache.Get("a", start));
    cache.Put("a", first, start);
    CHECK(cache.Get("a", start + 4min) == first);
    CHECK(!cache.Get("b", start));
    CHECK(!cache.Get("a", start + 5min));

    // a new download starts the time again
    cache.Put("a", second, start + 6min);
    CHECK(cache.Get("a", start + 10min) == second);

    cache.Clear();
    CHECK(!cache.Get("a", start + 10min));

    std::printf("ok  fresh_cache: %d checks passed\n", g_checks);
    return 0;
}
