#pragma once

// Pure helpers of the text viewer: search in the lines, line break style, keyboard length.
// Nothing here touches switch.h, so it is tested on the host (tests/test_text_search.cpp).

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace text_search {

// the keyboard takes 500 UTF-16 units and cuts the rest of a longer line.
constexpr int64_t MAX_KEYBOARD_LENGTH = 500;

enum class BreakStyle { Lf, Crlf, Mixed };

// Crlf: every line ends in CR LF. Mixed: both kinds appear, so a save must not turn one into the other.
inline auto DetectBreaks(std::string_view text) -> BreakStyle {
    size_t crlf{}, lf{};
    for (size_t p = text.find('\n'); p != std::string_view::npos; p = text.find('\n', p + 1)) {
        (p > 0 && text[p - 1] == '\r') ? crlf++ : lf++;
    }
    if (crlf && lf) {
        return BreakStyle::Mixed;
    }
    return crlf ? BreakStyle::Crlf : BreakStyle::Lf;
}

inline auto HasCr(std::string_view line) -> bool {
    return !line.empty() && line.back() == '\r';
}

inline auto StripCr(std::string_view line) -> std::string_view {
    return HasCr(line) ? line.substr(0, line.size() - 1) : line;
}

// false when the keyboard would cut the line: it counts UTF-16 units, 4 byte characters take two.
inline auto FitsKeyboard(std::string_view line) -> bool {
    int64_t length{};
    for (const char c : line) {
        const auto b = static_cast<unsigned char>(c);
        if ((b & 0xC0) != 0x80) {
            length += b >= 0xF0 ? 2 : 1;
        }
    }
    return length <= MAX_KEYBOARD_LENGTH;
}

// case does not matter for ASCII; other bytes must match as they are.
inline auto Contains(std::string_view line, std::string_view query) -> bool {
    if (query.empty()) {
        return false;
    }
    return std::search(line.begin(), line.end(), query.begin(), query.end(), [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    }) != line.end();
}

// the next (or previous) line after `from` that holds the query, wrapping around the ends. -1: none.
// `from` itself is the last one tried, so a single match finds itself again.
inline auto FindLine(const std::vector<std::string>& lines, std::string_view query, int64_t from, bool forward) -> int64_t {
    const auto count = static_cast<int64_t>(lines.size());
    for (int64_t i = 1; i <= count; i++) {
        const auto at = ((from + (forward ? i : -i)) % count + count) % count;
        if (Contains(lines[at], query)) {
            return at;
        }
    }
    return -1;
}

// how many lines hold the query, and where `line` stands among them (1 based, 0 when it does not match).
struct Tally { int64_t total{}; int64_t position{}; };
inline auto Count(const std::vector<std::string>& lines, std::string_view query, int64_t line) -> Tally {
    Tally t{};
    for (int64_t i = 0; i < static_cast<int64_t>(lines.size()); i++) {
        if (Contains(lines[i], query)) {
            t.total++;
            if (i == line) {
                t.position = t.total;
            }
        }
    }
    return t;
}

} // namespace text_search
