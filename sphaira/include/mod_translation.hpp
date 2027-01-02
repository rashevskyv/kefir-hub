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
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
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

namespace detail {

// a JSON string that Text() reads back: at most `max` bytes, no half of a letter at the end, no control characters
inline auto Quoted(std::string_view text, size_t max) -> std::string {
    if (text.size() > max) {
        while (max && (text[max] & 0xC0) == 0x80) max--;
        text = text.substr(0, max);
    }
    std::string out{"\""};
    for (const auto c : text) {
        if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F) continue;
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + "\"";
}

} // namespace detail

// the text of a site without its tags: "<p>One &amp; two</p>" -> "One & two". A paragraph and a <br> start a new line.
inline auto PlainText(std::string_view html) -> std::string {
    static constexpr std::pair<std::string_view, std::string_view> NAMES[]{
        {"amp", "&"}, {"lt", "<"}, {"gt", ">"}, {"quot", "\""}, {"apos", "'"}, {"nbsp", " "},
    };
    std::string out;
    for (size_t i = 0; i < html.size(); i++) {
        const auto c = html[i];
        const auto next = i + 1 < html.size() ? html[i + 1] : ' ';
        if (c == '<' && (next == '/' || release::detail::IsAlpha(next))) { // "<3" is no tag
            const auto end = html.find('>', i);
            if (end == html.npos) break;
            const auto tag = release::detail::Lower(html.substr(i + 1, end - i - 1));
            if (tag.starts_with("br") || tag == "/p" || tag == "/li" || tag == "/div") out += '\n';
            i = end;
            continue;
        }
        if (const auto end = c == '&' ? html.find(';', i) : html.npos; end != html.npos && end - i < 10) {
            const auto name = html.substr(i + 1, end - i - 1);
            const auto known = std::ranges::find(NAMES, name, [](const auto& n) { return n.first; });
            uint32_t code{};
            if (known != std::end(NAMES)) {
                out += known->second;
                i = end;
                continue;
            }
            const bool hex = name.size() > 2 && (name[1] == 'x' || name[1] == 'X');
            if (name.size() > 1 && name[0] == '#' &&
                std::from_chars(name.data() + (hex ? 2 : 1), name.data() + name.size(), code, hex ? 16 : 10).ptr == name.data() + name.size() &&
                code >= 0x20 && code < 0x10000) {
                if (code < 0x80) {
                    out += static_cast<char>(code);
                } else if (code < 0x800) {
                    out += static_cast<char>(0xC0 | code >> 6);
                    out += static_cast<char>(0x80 | (code & 0x3F));
                } else {
                    out += static_cast<char>(0xE0 | code >> 12);
                    out += static_cast<char>(0x80 | (code >> 6 & 0x3F));
                    out += static_cast<char>(0x80 | (code & 0x3F));
                }
                i = end;
                continue;
            }
        }
        if (c != '\r') out += c;
    }
    const auto first = out.find_first_not_of(" \n\t");
    return first == out.npos ? std::string{} : out.substr(first, out.find_last_not_of(" \n\t") - first + 1);
}

// the file the Hub puts into a translation from the catalog: most archives have none, and without one the Hub could
// not tell later which version the game has.
inline auto WritePassport(const Passport& p, std::string_view title_id) -> std::string {
    using detail::Quoted;
    const bool number = p.version.size() > 1 && p.version[0] == 'v' && release::detail::IsDigit(p.version[1]);
    return "{\n  \"format\": 1,\n  \"title_id\": " + Quoted(title_id, 16) +
        ",\n  \"translation\": {\n    \"name\": " + Quoted(p.name, 64) + ",\n    \"lang\": " + Quoted(p.lang, 16) +
        ",\n    \"game_language\": " + Quoted(p.language, 8) + ",\n    \"version\": " + Quoted(p.version.substr(number), 15) +
        "\n  },\n  \"update\": {\n    \"type\": \"catalog_index\",\n    \"index_url\": " + Quoted(p.index_url, 256) +
        ",\n    \"translation_id\": " + Quoted(p.id, 64) + ",\n    \"game_version\": " + Quoted(p.game_version, 32) +
        ",\n    \"content_sha256\": " + Quoted(p.sha256, 64) + "\n  }\n}\n";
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

namespace detail {

inline auto Trimmed(std::string_view s) -> std::string_view {
    while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
    while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
    if (s.size() > 1 && (s[0] == 'v' || s[0] == 'V') && release::detail::IsDigit(s[1])) s.remove_prefix(1);
    return s;
}

// the numbers a version starts with: "1.10.0" -> 1, 10. `whole`: nothing when more than numbers and dots is there
inline auto Numbers(std::string_view s, bool whole) -> std::vector<uint64_t> {
    std::vector<uint64_t> out;
    const auto* const last = s.data() + s.size();
    for (const auto* p = s.data(); ; p++) {
        uint64_t n{};
        const auto [end, error] = std::from_chars(p, last, n);
        const bool number = error == std::errc{};
        if (number) out.push_back(n);
        if (number && end == last) break;
        if (!number || *end != '.') {
            if (whole) out.clear();
            break;
        }
        p = end;
    }
    while (out.size() > 1 && !out.back()) out.pop_back(); // 1.0 is 1.0.0
    return out;
}

// a site writes "2.01" where the game says "2.0.1" (SWUK, Sonic Racing: CrossWorlds). "x.0z" is always those two parts,
// "x.yz" only against a version of three parts of one digit each.
// ponytail: a game that had both 1.10 and 1.1.0 would mix them up
inline auto Spread(std::string_view s, std::string_view other) -> std::string {
    std::string out{s};
    const auto dot = s.find('.'), at = other.find('.');
    const bool three = at != other.npos && other.size() == at + 4 && other[at + 2] == '.';
    if (dot != s.npos && s.size() == dot + 3 && release::detail::IsDigit(s[dot + 1]) && release::detail::IsDigit(s[dot + 2]) &&
        (s[dot + 1] == '0' || three)) {
        out.insert(dot + 2, 1, '.');
    }
    return out;
}

} // namespace detail

// two versions as they are written. A translation's own version is compared this way: 1.10 is the tenth one there.
inline auto CompareVersions(std::string_view installed, std::string_view made_for) -> GameVersion {
    installed = detail::Trimmed(installed);
    made_for = detail::Trimmed(made_for);
    if (installed.empty() || made_for.empty() || made_for == "*") return GameVersion::Unknown;
    if (installed == made_for) return GameVersion::Same;
    const auto a = detail::Numbers(installed, true), b = detail::Numbers(made_for, true);
    if (a.empty() || b.empty()) return GameVersion::Differs;
    return a == b ? GameVersion::Same : a < b ? GameVersion::Older : GameVersion::Newer;
}

// "2.0.1 (v851968)" -> "2.0.1" and 851968, the number of the update: SWUK labels an archive this way, and the Hub
// writes the installed game this way
inline auto SplitUpdate(std::string_view s) -> std::pair<std::string_view, std::optional<uint64_t>> {
    s = detail::Trimmed(s);
    const auto at = s.rfind("(v");
    if (at != s.npos && s.ends_with(')')) {
        uint64_t n{};
        const auto* const last = s.data() + s.size() - 1;
        if (const auto [end, error] = std::from_chars(s.data() + at + 2, last, n); error == std::errc{} && end == last) {
            return {detail::Trimmed(s.substr(0, at)), n};
        }
    }
    return {s, std::nullopt};
}

// the version of a build with the number of its update, when the label of the site has one
inline auto WithUpdate(const std::string& game_version, std::string_view label) -> std::string {
    if (game_version == "*") return game_version;
    // EmuRadar: a label that is only the number, "v131072"
    const auto only = game_version.empty() && label.starts_with('v');
    const auto number = SplitUpdate(only ? "(" + std::string{label} + ")" : std::string{label}).second;
    if (!number) return game_version;
    return game_version + (game_version.empty() ? "" : " ") + "(v" + std::to_string(*number) + ")";
}

// two versions of a game
inline auto CompareGame(std::string_view installed, std::string_view made_for) -> GameVersion {
    const auto [a, number] = SplitUpdate(installed);
    const auto [b, wanted] = SplitUpdate(made_for);
    if (number && wanted) { // the number of the update says it exactly, whatever the names are
        return *number == *wanted ? GameVersion::Same : *number < *wanted ? GameVersion::Older : GameVersion::Newer;
    }
    return CompareVersions(detail::Spread(a, b), detail::Spread(b, a));
}

// ---- the catalog (index.json) ----

struct Build { // one archive of a translation: for one version of the game
    std::string game_version{}; // empty: the site does not say it in a form that can be compared
    std::string game_label{};   // as the site shows it: "1.0.5 (v196608)"
    std::string version{};
    std::string sha256{};
    std::string url{};
    std::string archive_sha256{};
    int64_t size{};
    int64_t updated_at{};
};

// the build to offer: for the installed game, else for the version the mod was made for, else for any version ("*"),
// else for the newest game.
inline auto PickBuild(const std::vector<Build>& builds, std::string_view installed, std::string_view made_for) -> const Build* {
    for (const auto version : {installed, made_for}) {
        const auto [name, number] = SplitUpdate(version);
        const Build* best{};
        int rank{-1};
        for (const auto& b : builds) {
            if (CompareGame(version, b.game_version) != GameVersion::Same) continue;
            // by the number of the update, then by the name as written ("1.1.0" before "1.10"), then as a site may write it
            const auto [there, at] = SplitUpdate(b.game_version);
            const int r = at && at == number ? 2 : CompareVersions(name, there) == GameVersion::Same;
            if (r > rank) {
                best = &b;
                rank = r;
            }
        }
        if (best) return best;
    }
    // the date decides only between equals: a site can stamp all its archives with the day it imported them
    const auto newest = std::ranges::max_element(builds, {}, [](const Build& b) {
        auto game = b.game_version == "*" ? std::vector<uint64_t>{UINT64_MAX}
                                          : detail::Numbers(detail::Spread(SplitUpdate(b.game_version).first, {}), false);
        return std::pair{std::move(game), b.updated_at};
    });
    return newest == builds.end() ? nullptr : &*newest;
}

struct Source { // the site a translation comes from
    std::string id{};
    std::string name{};
    std::string url{}; // its page there
};

struct CatalogTranslation {
    Passport passport{}; // id, name, language, index_url; the versions are those of a build
    std::string author{};
    std::string port{};   // who ported it, when that is not the author
    std::string kind{};   // who translated it: manual, ai, manual_ai
    std::string status{}; // wip, beta, done; empty: the site does not say
    bool voice{};         // the voices too
    std::string cover{};  // the picture of the game on the site
    Source source{};
    std::vector<std::string> same_as{}; // this translation in the other catalogs
    std::vector<Build> builds{};
};

// ---- one translation on several sites (docs/dev/TRANSLATION-SOURCES.md, sections 4 and 5) ----

// the copies of one translation, never empty, in the order of the sites. The sites count versions each in its own way,
// so nothing here compares the versions or dates of two copies.
using Copies = std::vector<CatalogTranslation>;

inline auto SourceRank(std::string_view id) -> int {
    return id == "gameshelf" ? 0 : id == "emuradar" ? 1 : id == "swuk" ? 2 : 3;
}

// `id` is one of the copies, or one that its site no longer has.
inline auto Has(const Copies& copies, std::string_view id) -> bool {
    return !id.empty() && std::ranges::any_of(copies, [id](const auto& c) {
        return c.passport.id == id || std::ranges::find(c.same_as, id) != c.same_as.end();
    });
}

inline auto Group(std::vector<CatalogTranslation> all) -> std::vector<Copies> {
    std::ranges::stable_sort(all, {}, [](const auto& t) { return SourceRank(t.source.id); });
    std::vector<Copies> out;
    for (auto& t : all) {
        auto it = std::ranges::find_if(out, [&t](const Copies& c) { // either side may name the other one
            return Has(c, t.passport.id) || std::ranges::any_of(t.same_as, [&c](const auto& id) { return Has(c, id); });
        });
        if (it == out.end()) it = out.insert(out.end(), Copies{});
        it->push_back(std::move(t));
    }
    return out;
}

// 0: made for the installed version of the game, 1: nobody says, 2: made for another one
inline auto Misfit(std::string_view installed, std::string_view made_for) -> int {
    const auto v = CompareGame(installed, made_for);
    return v == GameVersion::Same ? 0 : v == GameVersion::Unknown ? 1 : 2;
}

// the copy to show: where the installed one came from, else one that fits the game, else the first site.
// `mod`: this translation as the game has it, or null.
inline auto PickCopy(const Copies& copies, const Passport* mod, std::string_view installed) -> size_t {
    size_t best{};
    int misfit{3};
    for (size_t i = 0; i < copies.size(); i++) {
        if (mod && copies[i].passport.id == mod->id) return i;
        if (const auto m = Misfit(installed, PickBuild(copies[i].builds, installed, "")->game_version); m < misfit) {
            best = i;
            misfit = m;
        }
    }
    return best;
}

// the tabs of a game: what it has, then what fits it, then the rest; each in the order of the sites (Group).
inline void SortTabs(std::vector<Copies>& tabs, const std::vector<Passport>& mods, std::string_view installed) {
    std::ranges::stable_sort(tabs, {}, [&](const Copies& c) {
        if (std::ranges::any_of(mods, [&c](const auto& m) { return Has(c, m.id); })) return -1;
        return Misfit(installed, PickBuild(c[PickCopy(c, nullptr, installed)].builds, installed, "")->game_version);
    });
}

// no archive fits the game, and it is not just older than all of them: the author may want to know.
inline auto IsBehind(const Copies& copies, std::string_view installed) -> bool {
    bool behind{};
    for (const auto& c : copies) {
        for (const auto& b : c.builds) {
            const auto v = CompareGame(installed, b.game_version);
            if (v == GameVersion::Same || v == GameVersion::Unknown) return false;
            behind |= v != GameVersion::Older;
        }
    }
    return behind;
}

// a translation exists for a higher version than the game has: old versions are not supported, so no request.
// Not a part of IsBehind: translation_news reads that as "the request was answered".
inline auto IsOutdatedGame(const Copies& copies, std::string_view installed) -> bool {
    return std::ranges::any_of(copies, [installed](const auto& c) {
        return std::ranges::any_of(c.builds, [installed](const auto& b) { return CompareGame(installed, b.game_version) == GameVersion::Older; });
    });
}

// the mark of a game on the "Game translations" page
enum class Mark : uint8_t { None, OtherVersion, Installed, Update };

// the site offers a lower version of what the game has
inline auto IsLower(const Build& build, const Passport& mod) -> bool {
    // the mod of an archive with its own passport may say "2.0.1" for the site's "2.01"
    return (SplitUpdate(build.game_version).first == mod.game_version ||
               CompareGame(mod.game_version, build.game_version) == GameVersion::Same) &&
        CompareVersions(mod.version, build.version) == GameVersion::Newer;
}

// `mod`: this translation as the game has it, or null; `id`: of the copy the build belongs to.
inline auto MarkOf(const Passport* mod, std::string_view id, const Build& build, std::string_view installed) -> Mark {
    const auto misfit = Misfit(installed, build.game_version);
    if (!mod) return misfit == 2 ? Mark::OtherVersion : Mark::None;
    if (mod->id != id || mod->sha256 == build.sha256 || IsLower(build, *mod)) return Mark::Installed;
    return misfit == 2 && Misfit(installed, mod->game_version) == 0 ? Mark::Installed : Mark::Update; // the one in use fits, the new one does not
}

// one translation against one game: what the game has of it, and what to offer
struct Offer {
    const Passport* mod{}; // null: the game does not have it
    size_t copy{};         // the site to take it from
    const Build* build{};
    Mark mark{Mark::None};
};

// `mods`: the passports of the mods of the game. `copy`: the site the user chose, else the best one.
// The result points into `copies` and `mods`.
inline auto MakeOffer(const Copies& copies, const std::vector<Passport>& mods, std::string_view installed, std::optional<size_t> copy = {}) -> Offer {
    Offer out;
    const auto mod = std::ranges::find_if(mods, [&copies](const auto& m) { return Has(copies, m.id); });
    out.mod = mod == mods.end() ? nullptr : &*mod;
    out.copy = copy ? *copy : PickCopy(copies, out.mod, installed);
    const auto& from = copies[out.copy];
    out.build = PickBuild(from.builds, installed, out.mod ? out.mod->game_version : "");
    out.mark = MarkOf(out.mod, from.passport.id, *out.build, installed);
    return out;
}

// the passport of the mod that a build makes
inline auto PassportOf(const CatalogTranslation& from, const Build& build) -> Passport {
    auto out = from.passport;
    out.version = build.version;
    out.game_version = SplitUpdate(build.game_version).first; // translation.json holds the name of the version only
    out.sha256 = build.sha256;
    return out;
}

// of a game with several translations: the one it has counts, then one that fits.
inline auto MarkOfGame(const std::vector<Mark>& all) -> Mark {
    for (const auto m : {Mark::Update, Mark::Installed, Mark::None}) {
        if (std::ranges::find(all, m) != all.end()) return m;
    }
    return all.empty() ? Mark::None : Mark::OtherVersion;
}

} // namespace sphaira::mods
