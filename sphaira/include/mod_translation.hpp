#pragma once

// The passport of a translation: translation.json next to romfs/ in the archive, and in the mod's enabled_/disabled_
// folder on the card (docs/dev/TRANSLATION-REPACK-META.md, "Published contract"). Files made before 2027 are called
// kefir_translation.json and have only the name and the version; both names are read, and no file is renamed.
// It is not a mod part: it only travels with its folder. Host-tested in tests/test_mod_translation.cpp.

#include "release_text.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::mods {

inline constexpr std::string_view TRANSLATION_FILE{"translation.json"};
inline constexpr std::string_view OLD_TRANSLATION_FILE{"kefir_translation.json"};
inline constexpr size_t MAX_TRANSLATION_FILE = 4096;

// the name as the Hub writes it; empty for any other file.
inline auto TranslationFileName(std::string_view name) -> std::string_view {
    const auto low = release::detail::Lower(name);
    return low == TRANSLATION_FILE ? TRANSLATION_FILE : low == OLD_TRANSLATION_FILE ? OLD_TRANSLATION_FILE : std::string_view{};
}

struct Passport {
    std::string name{};          // the title shown instead of the folder's name
    std::string version{};       // "v9", shown after it
    std::string lang{};          // what it is translated to; empty: any other mod of a package, which only has a title
    std::string language{};      // the language of the game it replaces ("en-US")
    std::string id{};            // one translation of the catalog, whatever its game, version and title are
    std::string game_version{};  // the version of the game it is made for; "*": any
    std::string sha256{};        // of its content: another one in the catalog means an update
    std::string index_url{};     // the catalog

    explicit operator bool() const { return !name.empty() || !version.empty() || !id.empty(); }
};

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
    // escapes are kept as written (see Text).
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

// the string at `path` as raw UTF-8; empty when it is not there, is longer than `max` bytes, or holds a control
// character or an escape other than \" \\ \/ (publishers write UTF-8, not \u).
inline auto Text(std::string_view json, std::initializer_list<std::string_view> path, size_t max) -> std::string {
    Json doc{json};
    std::string_view raw;
    if (!doc.Value(path.begin(), path.size(), raw)) return {};
    std::string out;
    for (size_t i = 0; i < raw.size(); i++) {
        const auto escaped = raw[i] == '\\';
        if (escaped) i++; // Json::String lets no string end with a lone backslash
        const auto c = static_cast<unsigned char>(raw[i]);
        if (c < 0x20 || c == 0x7F || (escaped && c != '"' && c != '\\' && c != '/')) return {};
        out += raw[i];
    }
    return out.size() <= max ? out : std::string{};
}

} // namespace detail

// "1.0.0" -> "v1.0.0"; "beta" stays.
inline auto VersionLabel(std::string version) -> std::string {
    return !version.empty() && release::detail::IsDigit(version[0]) ? "v" + version : version;
}

// empty for a broken file, which then shows as no file.
inline auto ReadPassport(std::string_view json) -> Passport {
    if (json.size() > MAX_TRANSLATION_FILE) return {};
    if (json.starts_with("\xEF\xBB\xBF")) json.remove_prefix(3);
    detail::Json doc{json};
    std::string_view none;
    if (!doc.Value(nullptr, 0, none)) return {};
    doc.Space();
    if (doc.i != json.size()) return {};

    Passport out;
    out.name = detail::Text(json, {"translation", "name"}, 64);
    out.version = VersionLabel(detail::Text(json, {"translation", "version"}, 16));
    out.lang = detail::Text(json, {"translation", "lang"}, 16);
    out.language = detail::Text(json, {"translation", "game_language"}, 8);
    out.id = detail::Text(json, {"update", "translation_id"}, 64);
    out.game_version = detail::Text(json, {"update", "game_version"}, 32);
    out.sha256 = detail::Text(json, {"update", "content_sha256"}, 64);
    out.index_url = detail::Text(json, {"update", "index_url"}, 256);
    if (!out.index_url.starts_with("https://")) {
        out.index_url.clear();
    }
    return out;
}

// the same translation, maybe in another version. The title is no proof: two translations of a game may share it.
inline auto SameTranslation(const Passport& a, const Passport& b) -> bool {
    return a.id.empty() && b.id.empty() ? !a.name.empty() && a.name == b.name : a.id == b.id;
}

// ---- the version of the installed game against the one the translation is made for ----

enum class GameVersion : uint8_t {
    Unknown, // one of them does not say, or the translation fits any version
    Same,
    Older, // the installed game is older than the translation expects
    Newer,
    Differs, // not the same, and the names do not say which is older ("1.1.5_64113")
};

inline auto CompareGame(std::string_view installed, std::string_view made_for) -> GameVersion {
    const auto trim = [](std::string_view s) {
        while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
        while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
        if (s.size() > 1 && (s[0] == 'v' || s[0] == 'V') && release::detail::IsDigit(s[1])) s.remove_prefix(1);
        return s;
    };
    installed = trim(installed);
    made_for = trim(made_for);
    if (installed.empty() || made_for.empty() || made_for == "*") return GameVersion::Unknown;
    if (installed == made_for) return GameVersion::Same;

    // "1.10.0" -> 1, 10, 0; empty when it is not only numbers and dots
    const auto numbers = [](std::string_view s) {
        std::vector<uint64_t> out;
        for (const auto* p = s.data(); ; p++) {
            uint64_t n{};
            const auto [end, error] = std::from_chars(p, s.data() + s.size(), n);
            if (error != std::errc{}) return std::vector<uint64_t>{};
            out.push_back(n);
            if (end == s.data() + s.size()) break;
            if (*end != '.') return std::vector<uint64_t>{};
            p = end;
        }
        while (out.size() > 1 && !out.back()) out.pop_back(); // 1.0 is 1.0.0
        return out;
    };
    const auto a = numbers(installed), b = numbers(made_for);
    if (a.empty() || b.empty()) return GameVersion::Differs;
    return a == b ? GameVersion::Same : a < b ? GameVersion::Older : GameVersion::Newer;
}

// ---- the catalog (index.json) ----

struct Build { // one archive of a translation: for one version of the game
    std::string game_version{};
    std::string version{};
    std::string sha256{};
    std::string url{};
    std::string archive_sha256{};
    int64_t size{};
    int64_t updated_at{};
};

// the build to offer: for the installed game, else for the version the mod was made for, else the newest one.
inline auto PickBuild(const std::vector<Build>& builds, std::string_view installed, std::string_view made_for) -> const Build* {
    for (const auto version : {installed, made_for}) {
        for (const auto& b : builds) {
            if (CompareGame(version, b.game_version) == GameVersion::Same) return &b;
        }
    }
    const auto newest = std::ranges::max_element(builds, {}, &Build::updated_at);
    return newest == builds.end() ? nullptr : &*newest;
}

struct CatalogTranslation {
    Passport passport{}; // id, name, language, index_url; the versions are those of a build
    std::string author{};
    std::string kind{};  // who translated it: manual, ai, manual_ai
    std::vector<Build> builds{};
};

// the mark of a game on the "Game translations" page
enum class Mark : uint8_t { None, OtherVersion, Installed, Update };

// `mod`: this translation as the game has it, or null.
inline auto MarkOf(const Passport* mod, const Build& build, std::string_view installed) -> Mark {
    if (mod) return mod->sha256 == build.sha256 ? Mark::Installed : Mark::Update;
    const auto v = CompareGame(installed, build.game_version);
    return v == GameVersion::Same || v == GameVersion::Unknown ? Mark::None : Mark::OtherVersion;
}

// of a game with several translations: the one it has counts, then one that fits.
inline auto MarkOfGame(const std::vector<Mark>& all) -> Mark {
    for (const auto m : {Mark::Update, Mark::Installed, Mark::None}) {
        if (std::ranges::find(all, m) != all.end()) return m;
    }
    return all.empty() ? Mark::None : Mark::OtherVersion;
}

} // namespace sphaira::mods
