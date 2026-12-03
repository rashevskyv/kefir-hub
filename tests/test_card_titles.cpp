#include "card_titles.hpp"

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

using namespace sphaira::card_titles;

int main() {
    // the file the Hub writes reads back the same
    std::vector<uint64_t> ids;
    CHECK(Add(ids, 0x0400486024DEC000));
    CHECK(Add(ids, 0x010019A01E2F2000));
    CHECK(!Add(ids, 0x0400486024DEC000)); // already known: no save
    CHECK(!Add(ids, 0));
    CHECK(Format(ids) == "0400486024DEC000\n010019A01E2F2000\n");
    CHECK(Parse(Format(ids)) == ids);

    // a hand-edited file: CRLF, lowercase, junk and duplicate lines are fine
    const auto parsed = Parse("0400486024dec000\r\nnot an id\r\n\r\n0400486024DEC000\n12345\n010019A01E2F2000");
    CHECK(parsed.size() == 2);
    CHECK(parsed[0] == 0x0400486024DEC000);
    CHECK(parsed[1] == 0x010019A01E2F2000);
    CHECK(Parse("").empty());
    CHECK(Parse("0000000000000000\n").empty());

    std::printf("test_card_titles: %d checks passed\n", g_checks);
    return 0;
}
