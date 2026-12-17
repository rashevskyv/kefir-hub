#pragma once

// The language list of the romfs: romfs:/i18n/index.tsv, written by cmake/compress_i18n.cmake.
// One line per language: "<code>\t<__language_name>\n". No libnx, so it runs in host tests.

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
#include <strings.h>

namespace sphaira::i18n {

struct IndexEntry {
    std::string code;
    std::string name;
};

// "ru" is dropped (the app does not offer it); the list is sorted by name, then by name bytes.
inline std::vector<IndexEntry> ParseLanguageIndex(std::string_view text) {
    std::vector<IndexEntry> out;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        text = (end == std::string_view::npos) ? std::string_view{} : text.substr(end + 1);

        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        const auto tab = line.find('\t');
        if (tab == std::string_view::npos || tab == 0 || tab + 1 >= line.size()) {
            continue;
        }
        const auto code = line.substr(0, tab);
        if (code == "ru") {
            continue;
        }
        out.push_back({std::string{code}, std::string{line.substr(tab + 1)}});
    }

    std::sort(out.begin(), out.end(), [](const IndexEntry& a, const IndexEntry& b) {
        const int cmp = strcasecmp(a.name.c_str(), b.name.c_str());
        return cmp != 0 ? cmp < 0 : a.name < b.name;
    });
    return out;
}

} // namespace sphaira::i18n
