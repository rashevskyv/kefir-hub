// Host test for sphaira/include/fresh_cache.hpp and content_changes.hpp: how long a downloaded list is used again.
//
//     g++ -std=c++20 -I sphaira/include tests/test_fresh_cache.cpp -o /tmp/t && /tmp/t

#include "content_changes.hpp"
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
    const std::vector<std::uint8_t> first{1, 2}, second{3};

    FreshCache cache;
    const std::uint32_t before = g_content_changes;
    CHECK(!cache.Get("a", before));
    cache.Put("a", first, before);
    CHECK(cache.Get("a", g_content_changes) == first);
    CHECK(!cache.Get("b", before));

    // an install or a transfer makes the answer old, and a new one is kept for the new state
    NoteContentChange();
    CHECK(g_content_changes != before);
    CHECK(!cache.Get("a", g_content_changes));
    cache.Put("a", second, g_content_changes);
    CHECK(cache.Get("a", g_content_changes) == second);

    // an answer asked for before a change is not used after it
    const std::uint32_t asked = g_content_changes;
    NoteContentChange();
    cache.Put("a", first, asked);
    CHECK(!cache.Get("a", g_content_changes));

    cache.Put("a", second, g_content_changes);
    cache.Clear();
    CHECK(!cache.Get("a", g_content_changes));

    // a list on screen: one read, a second after the card went quiet
    constexpr std::uint64_t SEC = 1'000'000'000;
    ContentWatch watch;
    CHECK(!watch.Due(0, false));
    NoteContentChange();
    CHECK(!watch.Due(1 * SEC, false));
    NoteContentChange(); // the copy goes on: the second starts again
    CHECK(!watch.Due(2 * SEC - 1, false));
    CHECK(!watch.Due(4 * SEC, true)); // a box or ticks: it waits
    CHECK(watch.Due(5 * SEC, false));
    CHECK(!watch.Due(9 * SEC, false));
    NoteContentChange();
    watch.Looked(); // read for another reason
    CHECK(!watch.Due(20 * SEC, false));

    std::printf("ok  fresh_cache: %d checks passed\n", g_checks);
    return 0;
}
