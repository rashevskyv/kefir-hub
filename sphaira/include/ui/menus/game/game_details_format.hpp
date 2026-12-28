#pragma once

#include <string>
#include <string_view>

namespace sphaira::ui::menu::game {

inline auto StripTrailingColon(std::string_view s) -> std::string {
    while (!s.empty()) {
        const unsigned char last = static_cast<unsigned char>(s.back());
        if (last == ' ' || last == '\t' || last == ':') {
            s.remove_suffix(1);
            continue;
        }
        // UTF-8 full-width colon '：' (EF BC 9A)
        if (s.size() >= 3 &&
            static_cast<unsigned char>(s[s.size() - 3]) == 0xEF &&
            static_cast<unsigned char>(s[s.size() - 2]) == 0xBC &&
            static_cast<unsigned char>(s[s.size() - 1]) == 0x9A) {
            s.remove_suffix(3);
            continue;
        }
        break;
    }
    return std::string{s};
}

inline auto FormatSaveDataJournal(std::string_view allocated_fmt, std::string_view data_size, std::string_view journal_size) -> std::string {
    constexpr std::string_view kMiddleDot = "\xC2\xB7"; // UTF-8 '·'
    const auto dot = allocated_fmt.find(kMiddleDot);
    if (dot != std::string_view::npos) {
        auto tail = allocated_fmt.substr(dot + kMiddleDot.size());
        while (!tail.empty() && (tail.front() == ' ' || tail.front() == '\t')) {
            tail.remove_prefix(1);
        }
        const auto p1 = tail.find("%s");
        if (p1 != std::string_view::npos) {
            const auto p2 = tail.find("%s", p1 + 2);
            if (p2 != std::string_view::npos) {
                std::string out;
                out.reserve(tail.size() + data_size.size() + journal_size.size());
                out.append(tail.substr(0, p1));
                out.append(data_size);
                out.append(tail.substr(p1 + 2, p2 - (p1 + 2)));
                out.append(journal_size);
                out.append(tail.substr(p2 + 2));
                return out;
            }
        }
    }
    std::string fallback{"Data: "};
    fallback.append(data_size);
    fallback.append(" \xC2\xB7 Journal: ");
    fallback.append(journal_size);
    return fallback;
}

inline auto FormatSaveRankIndex(std::string_view rank, std::string_view index_label, unsigned index) -> std::string {
    std::string out{rank};
    out.append(" \xC2\xB7 ");
    out.append(StripTrailingColon(index_label));
    out.push_back(' ');
    out.append(std::to_string(index));
    return out;
}

} // namespace sphaira::ui::menu::game
