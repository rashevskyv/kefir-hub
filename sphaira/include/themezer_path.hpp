#pragma once

// Path building for downloaded Themezer files.
// libnx-free so host tests in tests/test_themezer_path.cpp can verify it.

#include <cstring>
#include <string>
#include <string_view>

namespace sphaira::themezer_path {

inline auto SanitizeSegment(std::string_view value, std::string_view fallback) -> std::string {
    constexpr std::string_view ILLEGAL = "\\/:*?\"<>|";
    std::string out;
    out.reserve(value.size());

    bool replaced = false;
    for (unsigned char ch : value) {
        if (ch < 0x20 || ch == 0x7F || (ch < 0x80 && ILLEGAL.find(static_cast<char>(ch)) != std::string_view::npos)) {
            if (!replaced) {
                out.push_back('_');
                replaced = true;
            }
        } else {
            out.push_back(static_cast<char>(ch));
            replaced = false;
        }
    }

    while (!out.empty() && out.front() == ' ') {
        out.erase(out.begin());
    }
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) {
        out.pop_back();
    }

    if (out.empty()) {
        return std::string{fallback};
    }
    return out;
}

inline auto BuildThemePath(
    std::string_view root,
    std::string_view pack_name,
    std::string_view pack_id,
    std::string_view author,
    std::string_view theme_name,
    std::string_view theme_id,
    std::string_view target
) -> std::string {
    while (root.size() > 1 && root.back() == '/') {
        root.remove_suffix(1);
    }

    const auto p_name = SanitizeSegment(pack_name, pack_id.empty() ? "Themezer Pack" : pack_id);
    const auto p_author = SanitizeSegment(author, "Unknown");
    const auto t_name = SanitizeSegment(theme_name, theme_id.empty() ? "Theme" : theme_id);
    const auto t_target = SanitizeSegment(target, "Theme");
    const auto t_id = SanitizeSegment(theme_id, "theme");

    std::string out;
    out.reserve(root.size() + p_name.size() + p_author.size() + t_name.size() + t_target.size() + t_id.size() + 24);
    out.append(root);
    if (out.empty() || out.back() != '/') {
        out.push_back('/');
    }
    out.append(p_name);
    out.append(" - By ");
    out.append(p_author);
    out.push_back('/');
    out.append(t_name);
    out.append(" (");
    out.append(t_target);
    out.push_back('-');
    out.append(t_id);
    out.append(").nxtheme");
    return out;
}

} // namespace sphaira::themezer_path
