// host test for the text viewer helpers (text_search.hpp). Run by tests/run.sh.
#include "text_search.hpp"
#include <cassert>
#include <cstdio>

using namespace text_search;

int main() {
    // line break style
    assert(DetectBreaks("") == BreakStyle::Lf);
    assert(DetectBreaks("a\nb\n") == BreakStyle::Lf);
    assert(DetectBreaks("a\r\nb\r\n") == BreakStyle::Crlf);
    assert(DetectBreaks("a\r\nb\n") == BreakStyle::Mixed);
    assert(DetectBreaks("a\nb\r\n") == BreakStyle::Mixed);
    assert(DetectBreaks("\n\r\n") == BreakStyle::Mixed);
    assert(DetectBreaks("one line, no break") == BreakStyle::Lf);

    assert(HasCr("a\r") && !HasCr("a") && !HasCr(""));
    assert(StripCr("a\r") == "a" && StripCr("a") == "a" && StripCr("").empty());

    // keyboard length: UTF-16 units
    assert(FitsKeyboard(std::string(500, 'a')));
    assert(!FitsKeyboard(std::string(501, 'a')));
    {
        std::string two_byte;
        for (int i = 0; i < 500; i++) two_byte += "\xC3\xA9"; // 500 characters, 1000 bytes
        assert(FitsKeyboard(two_byte));
        std::string emoji;
        for (int i = 0; i < 250; i++) emoji += "\xF0\x9F\x98\x80"; // 250 characters, 500 units
        assert(FitsKeyboard(emoji));
        emoji += "\xF0\x9F\x98\x80";
        assert(!FitsKeyboard(emoji));
    }

    // search
    assert(Contains("Hello World", "world"));
    assert(Contains("Hello World", "HELLO"));
    assert(!Contains("Hello", "x"));
    assert(!Contains("Hello", ""));
    assert(!Contains("", "a"));

    const std::vector<std::string> lines{"alpha", "Beta", "gamma", "beta again", "delta"};
    assert(FindLine(lines, "beta", 0, true) == 1);
    assert(FindLine(lines, "beta", 1, true) == 3);
    assert(FindLine(lines, "beta", 3, true) == 1);   // wraps
    assert(FindLine(lines, "beta", 1, false) == 3);  // wraps backwards
    assert(FindLine(lines, "beta", 3, false) == 1);
    assert(FindLine(lines, "delta", 4, true) == 4);  // a single match finds itself
    assert(FindLine(lines, "zzz", 0, true) == -1);
    assert(FindLine({}, "a", 0, true) == -1);
    assert(FindLine(lines, "beta", -1, true) == 1);

    const auto t = Count(lines, "beta", 3);
    assert(t.total == 2 && t.position == 2);
    assert(Count(lines, "beta", 0).position == 0);
    assert(Count(lines, "zzz", 0).total == 0);

    std::puts("test_text_search: ok");
    return 0;
}
