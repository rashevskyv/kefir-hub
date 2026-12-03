#pragma once

// The games the Hub has seen on a game card, kept on the SD card (/config/kefir/card_titles.txt) as one
// hex id per line. On Switch 2 nothing else tells a card game with its card out from an archived game:
// ncm lists the card's records only while the card is in. libnx-free: tests/test_card_titles.cpp.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::card_titles {

inline std::vector<uint64_t> Parse(std::string_view text) {
    std::vector<uint64_t> out;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
            line.remove_suffix(1);
        }
        uint64_t id = 0;
        bool ok = line.size() == 16;
        for (char c : line) {
            const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (v < 0) {
                ok = false;
                break;
            }
            id = id << 4 | uint64_t(v);
        }
        if (ok && id && std::ranges::find(out, id) == out.end()) {
            out.push_back(id);
        }
        if (end == std::string_view::npos) {
            break;
        }
        text.remove_prefix(end + 1);
    }
    return out;
}

inline std::string Format(const std::vector<uint64_t>& ids) {
    std::string out;
    char line[18];
    for (const auto id : ids) {
        std::snprintf(line, sizeof(line), "%016llX\n", static_cast<unsigned long long>(id));
        out += line;
    }
    return out;
}

// true when `id` is new (then the list needs saving)
inline bool Add(std::vector<uint64_t>& ids, uint64_t id) {
    if (!id || std::ranges::find(ids, id) != ids.end()) {
        return false;
    }
    ids.push_back(id);
    return true;
}

} // namespace sphaira::card_titles
