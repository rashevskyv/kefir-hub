#pragma once

// kefir_translation.json in a mod's enabled_/disabled_ folder, published by the translation
// repos (docs/dev/TRANSLATION-REPACK-META.md, "Published contract"). translation.name (the mod's title) and translation.version are shown.
// It is not a mod part: it only travels with its folder. Host-tested in tests/test_mod_plan.cpp.

#include <cstddef>
#include <string>
#include <string_view>

namespace sphaira::mods {

inline constexpr std::string_view TRANSLATION_FILE{"kefir_translation.json"};
inline constexpr size_t MAX_TRANSLATION_FILE = 4096;

namespace detail {

// just enough JSON to walk to one string. yyjson is not used: host tests cannot link it.
struct Json {
    std::string_view s;
    size_t i{};

    void Space() {
        while (i < s.size() && std::string_view{" \t\r\n"}.find(s[i]) != s.npos) i++;
    }
    bool Eat(char c) {
        Space();
        if (i >= s.size() || s[i] != c) return false;
        i++;
        return true;
    }
    // escapes are kept as written: nothing that is shown has them.
    bool String(std::string_view& out) {
        if (!Eat('"')) return false;
        const auto start = i;
        for (; i < s.size(); i++) {
            if (s[i] == '\\') {
                i++;
            } else if (s[i] == '"') {
                out = s.substr(start, i++ - start);
                return true;
            }
        }
        return false;
    }
    // any value; `path` names the string to fetch from nested objects into `found`.
    bool Value(const std::string_view* path, size_t depth, std::string_view& found, int nesting = 0) {
        if (nesting > 8) return false;
        Space();
        if (i >= s.size()) return false;
        std::string_view str;
        if (s[i] == '"') {
            if (!String(str)) return false;
            if (path && !depth) found = str;
            return true;
        }
        const bool object = s[i] == '{';
        if (object || s[i] == '[') {
            const char close = object ? '}' : ']';
            i++;
            if (Eat(close)) return true;
            do {
                std::string_view key;
                if (object && (!String(key) || !Eat(':'))) return false;
                const bool match = object && path && depth && key == *path;
                if (!Value(match ? path + 1 : nullptr, match ? depth - 1 : 0, found, nesting + 1)) return false;
            } while (Eat(','));
            return Eat(close);
        }
        const auto start = i; // number, true, false, null
        while (i < s.size() && std::string_view{",]} \t\r\n"}.find(s[i]) == s.npos) i++;
        return i > start;
    }
};

} // namespace detail

namespace detail {

// the string translation.<key>, as written; empty when the file is broken or has none.
inline auto TranslationString(std::string_view json, std::string_view key) -> std::string_view {
    if (json.size() > MAX_TRANSLATION_FILE) return {};
    if (json.starts_with("\xEF\xBB\xBF")) json.remove_prefix(3);

    const std::string_view path[]{"translation", key};
    std::string_view found;
    Json doc{json};
    if (!doc.Value(path, 2, found)) return {};
    doc.Space();
    return doc.i == json.size() ? found : std::string_view{};
}

} // namespace detail

// "v9" for the contract's file; empty for a broken one, which then shows as no file.
inline auto TranslationVersion(std::string_view json) -> std::string {
    const auto version = detail::TranslationString(json, "version");
    if (version.empty() || version.size() > 16) return {};
    for (const char c : version) {
        if (c < 0x20 || c > 0x7E || c == '\\') return {};
    }
    const bool number = version[0] >= '0' && version[0] <= '9';
    return (number ? "v" : "") + std::string{version};
}

// the title to show instead of the folder's name: raw UTF-8, at most 64 bytes, no \ escapes.
inline auto TranslationName(std::string_view json) -> std::string {
    const auto name = detail::TranslationString(json, "name");
    if (name.size() > 64) return {};
    for (const unsigned char c : name) {
        if (c < 0x20 || c == 0x7F || c == '\\') return {};
    }
    return std::string{name};
}

} // namespace sphaira::mods
