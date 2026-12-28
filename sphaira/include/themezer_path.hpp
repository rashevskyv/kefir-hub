#pragma once

// Path building for downloaded Themezer files.
// libnx-free so host tests in tests/test_themezer_path.cpp can verify it.

#include "sd_name.hpp"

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

// SanitizeSegment in Latin letters (sd_name.hpp), at most `max` characters, never empty.
inline auto LatinSegment(std::string_view value, std::string_view fallback, std::size_t max) -> std::string {
    const auto out = SanitizeSegment(sd_name::ShortLatin(SanitizeSegment(value, ""), max), "");
    return out.find_first_not_of("_ .") == std::string::npos ? std::string{fallback} : out;
}

// The path the file gets on the card: NXThemes Installer reads it by this name. It stays under the ~255 characters
// that the console takes. Two files never share a path (the theme id is in the name). Two packs with different names
// do not share a folder: when the name or the author had to change, the pack id is added.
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

    const auto p_id = LatinSegment(pack_id, sd_name::ShortHash(std::string{pack_name} + "\n" + std::string{author}), 16);
    const auto p_name = LatinSegment(pack_name, pack_id.empty() ? "Themezer Pack" : p_id, 60);
    const auto p_author = LatinSegment(author, "Unknown", 30);
    const auto t_id = LatinSegment(theme_id, "theme", 16);
    const auto t_name = LatinSegment(theme_name, theme_id.empty() ? "Theme" : t_id, 60);
    const auto t_target = LatinSegment(target, "Theme", 20);
    const bool changed = (p_name != pack_name && p_name != p_id) || (p_author != author && !author.empty());

    std::string out;
    out.reserve(root.size() + p_name.size() + p_author.size() + p_id.size() + t_name.size() + t_target.size() + t_id.size() + 24);
    out.append(root);
    if (out.empty() || out.back() != '/') {
        out.push_back('/');
    }
    out.append(p_name);
    out.append(" - By ");
    out.append(p_author);
    if (changed) {
        out.append(" (" + p_id + ")");
    }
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
