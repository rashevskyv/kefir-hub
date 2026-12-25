// Host test for sphaira/include/web_part_range.hpp
//
// g++ -std=c++20 -Wall -Wextra -Werror -I sphaira/include tests/test_web_part_range.cpp -o /tmp/t && /tmp/t

#include "web_part_range.hpp"

#include <cstdint>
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
    using sphaira::WebPartRangeOk;
    using sphaira::WEB_PART_MAX;

    CHECK(WebPartRangeOk(0, 1024, 1024));
    CHECK(WebPartRangeOk(1024, 1, 1025));
    CHECK(!WebPartRangeOk(1024, 1, 1024));       // starts at the end
    CHECK(!WebPartRangeOk(0, 1025, 1024));       // runs past the end
    CHECK(!WebPartRangeOk(-1, 10, 100));
    CHECK(!WebPartRangeOk(0, 0, 100));           // empty part
    CHECK(!WebPartRangeOk(0, -5, 100));
    CHECK(WebPartRangeOk(0, WEB_PART_MAX, 10 * WEB_PART_MAX));
    CHECK(!WebPartRangeOk(0, WEB_PART_MAX + 1, 10 * WEB_PART_MAX));
    CHECK(!WebPartRangeOk(INT64_MAX, 10, INT64_MAX)); // offset + len would overflow
    CHECK(WebPartRangeOk(5LL << 30, 1 << 20, 6LL << 30)); // offsets past 4 GiB

    // the Range header of a download
    int64_t a = -1, b = -1;
    const auto range = [&](const char* h, int64_t size) { a = b = -1; return sphaira::WebParseRange(h, size, a, b); };
    CHECK(range("bytes=0-", 1000) && a == 0 && b == 999);
    CHECK(range("bytes=0-1", 1000) && a == 0 && b == 1); // the first question of an iPhone
    CHECK(range("bytes=500-", 1000) && a == 500 && b == 999);
    CHECK(range("bytes=999-5000", 1000) && a == 999 && b == 999);
    CHECK(range("bytes=5368709120-", 6LL << 30) && a == 5LL << 30 && b == (6LL << 30) - 1);
    CHECK(!range("", 1000) && a == -1 && b == -1);       // no header: the caller's values stay
    CHECK(!range("bytes=1000-", 1000));                  // starts at the end
    CHECK(!range("bytes=0-", 0));                        // empty file
    CHECK(!range("bytes=9-3", 1000));
    CHECK(!range("bytes=-500", 1000));
    CHECK(!range("bytes=0-1,5-9", 1000));
    CHECK(!range("bytes=x-", 1000));
    CHECK(!range("items=0-1", 1000));

    std::printf("ok %d checks\n", g_checks);
    return 0;
}
