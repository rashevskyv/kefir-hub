#pragma once

// Latin names for the SD card. The console's file system reads a file name as Japanese Shift-JIS. A name with other
// than ASCII letters is refused (0x202: "enabled_Українізація"), lost right after it is created ("Українська"), or
// opens by its path but is missing from every folder list ("Гра", "Pokémon"; firmware 23.6.0, 2026-12-24).
// A new name is therefore written in Latin letters. libnx-free, tests/test_sd_name.cpp runs it on the host;
// source/sd_name.cpp applies it to every path that goes to the SD card.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::sd_name {

// the longest Latin name made from another script. The console takes about 255 characters for a whole path, and one
// Japanese letter becomes five.
inline constexpr std::size_t MAX_LATIN = 120;

inline auto IsAscii(std::string_view s) -> bool {
    for (const unsigned char c : s) {
        if (c >= 0x80) {
            return false;
        }
    }
    return true;
}

// one code point at `i` (moved past it); a byte that is not UTF-8 gives 0xFFFFFFFF
inline auto NextCodePoint(std::string_view s, std::size_t& i) -> std::uint32_t {
    const auto lead = static_cast<unsigned char>(s[i++]);
    if (lead < 0x80) {
        return lead;
    }
    const std::size_t more = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : 1;
    if (lead < 0xC2 || lead > 0xF4 || i + more > s.size()) {
        return 0xFFFFFFFF;
    }
    std::uint32_t cp = lead & (0x3F >> more);
    for (std::size_t n = 0; n < more; n++) {
        const auto c = static_cast<unsigned char>(s[i + n]);
        if ((c & 0xC0) != 0x80) {
            return 0xFFFFFFFF;
        }
        cp = cp << 6 | (c & 0x3F);
    }
    // a character in more bytes than it needs ("/" as E0 80 AF), half of a pair, or past the end of Unicode
    if (cp < (more == 3 ? 0x10000u : more == 2 ? 0x800u : 0x80u) || (cp >= 0xD800 && cp < 0xE000) || cp > 0x10FFFF) {
        return 0xFFFFFFFF;
    }
    i += more;
    return cp;
}

// Ukrainian letters follow the official table (Cabinet of Ministers, 2010, No. 55); the other Cyrillic ones are close to it.
// `start`: at the start of a word. nullptr: not a Cyrillic letter.
inline auto CyrillicToLatin(std::uint32_t lower, bool start, bool after_z) -> const char* {
    static constexpr const char* FROM_0430[] = {
        "a", "b", "v", "h", "d", "e", "zh", "z", "y", "i", "k", "l", "m", "n", "o", "p",
        "r", "s", "t", "u", "f", "kh", "ts", "ch", "sh", "shch", "", "y", "", "e", "iu", "ia",
        "e", "io", "dj", "g", "ie", "dz", "i", "i", "j", "lj", "nj", "c", "k", "y", "u", "dz",
    };
    switch (lower) {
        case 0x0491: return "g";                       // ґ
        case 0x0433: return after_z ? "gh" : "h";      // "зг" is "zgh": "zh" is ж
        case 0x0439: return start ? "y" : "i";         // й
        case 0x0454: return start ? "ye" : "ie";       // є
        case 0x0457: return start ? "yi" : "i";        // ї
        case 0x044E: return start ? "yu" : "iu";       // ю
        case 0x044F: return start ? "ya" : "ia";       // я
        default: return lower >= 0x0430 && lower <= 0x045F ? FROM_0430[lower - 0x0430] : nullptr;
    }
}

// FNV-1a of the raw text, 8 hex digits: tells apart names that were cut or changed into the same text
inline auto ShortHash(std::string_view text) -> std::string {
    std::uint32_t h = 2166136261u;
    for (const char c : text) {
        h = (h ^ static_cast<unsigned char>(c)) * 16777619u;
    }
    static constexpr char HEX[] = "0123456789abcdef";
    std::string out(8, '0');
    for (int i = 7; i >= 0; i--, h >>= 4) {
        out[static_cast<std::size_t>(i)] = HEX[h & 15];
    }
    return out;
}

// the Latin letter under the marks of a Vietnamese, Romanian, Pinyin... letter; 0: none
inline auto MarkedLatin(std::uint32_t cp) -> char {
    static constexpr std::string_view FROM_0180 =
        "bB?????Cc?D???EEEFfG???IKkl??NnOOo??Pp?????tTtTUu?VYyZz??????????????????????AaIiOoUuUuUuUuUueAaAa??GgGgKkOo"
        "Oo??j???Gg??NnAa????AaAaEeEeIiIiOoOoRrRrUuUuSsTt??Hh?d??ZzAaEeOoOoOoOoYy??????ACcLT????BU?EeJj??RrYy";
    static constexpr std::string_view FROM_1E00 =
        "AaBbBbBbCcDdDdDdDdDdEeEeEeEeEeFfGgHhHhHhHhHhIiIiKkKkKkLlLlLlLlMmMmMmNnNnNnNnOoOoOoOoPpPpRrRrRrRrSsSsSsSsSsTt"
        "TtTtTtUuUuUuUuUuVvVvWwWwWwWwWwXxXxYyZzZzZzhtwy????SdAaAaAaAaAaAaAaAaAaAaAaAaEeEeEeEeEeEeEeEeIiIiOoOoOoOoOoOo"
        "OoOoOoOoOoOoUuUuUuUuUuUuUuYyYyYyYy??????";
    static_assert(FROM_0180.size() == 0x250 - 0x180 && FROM_1E00.size() == 0x100);

    char c = '?';
    if (cp >= 0x180 && cp < 0x250) {
        c = FROM_0180[cp - 0x180];
    } else if (cp >= 0x1E00 && cp < 0x1F00) {
        c = FROM_1E00[cp - 0x1E00];
    } else if ((cp >= 0xFF10 && cp <= 0xFF19) || (cp >= 0xFF21 && cp <= 0xFF3A) || (cp >= 0xFF41 && cp <= 0xFF5A)) {
        c = static_cast<char>(cp - 0xFEE0); // a wide Latin letter or digit of a Japanese or Chinese keyboard
    }
    return c == '?' ? '\0' : c;
}

// One file or folder name in ASCII, at most `max` characters: a longer one is cut between two letters and gets a hash
// of the whole name; its extension stays. `v0_14_788`: the spelling of the first versions, for what they left on the card.
// ponytail: "мій" and "мії" both give "mii"; two such names in one folder become one. A caller that gets names from
// strangers adds an id of its own (themezer_path.hpp).
inline auto ShortLatin(std::string_view name, std::size_t max, bool v0_14_788 = false) -> std::string {
    static constexpr std::string_view FROM_00C0 =
        "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo-ouuuuyty"
        "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    static_assert(FROM_00C0.size() == 0x180 - 0xC0);

    std::string out;
    std::vector<std::size_t> letters; // where each letter of `out` starts: a place to cut
    bool in_word = false, after_z = false;
    for (std::size_t i = 0; i < name.size();) {
        letters.push_back(out.size());
        const auto cp = NextCodePoint(name, i);
        const auto upper = (cp >= 0x0400 && cp <= 0x042F) || cp == 0x0490;
        const auto lower = !upper ? cp : cp == 0x0490 ? 0x0491 : cp < 0x0410 ? cp + 0x50 : cp + 0x20;

        if (const auto* latin = CyrillicToLatin(lower, !in_word, after_z)) {
            const auto at = out.size();
            out += latin;
            if (upper && at < out.size()) {
                out[at] -= 'a' - 'A';
            }
            in_word = true;
            after_z = lower == 0x0437;
            continue;
        }

        after_z = false;
        if (cp < 0x80) {
            in_word = (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') || (in_word && cp == '\'');
            out += static_cast<char>(cp);
        } else if (cp >= 0xC0 && cp < 0x180) {
            in_word = true;
            out += FROM_00C0[cp - 0xC0];
        } else if (const auto marked = v0_14_788 ? '\0' : MarkedLatin(cp)) {
            in_word = true;
            out += marked;
        } else if ((cp >= 0x0300 && cp < 0x0370) || cp == 0x2019 || cp == 0x02BC) {
            // an accent written as its own character, an apostrophe: the word goes on
        } else if (cp == 0xAB || cp == 0xBB || cp == 0xAE || cp == 0xA9 || cp == 0x2122 || cp == 0xFE0F ||
                   (cp >= 0x200B && cp <= 0x200F) || (cp >= 0x2018 && cp <= 0x201F) || cp == 0x2026) {
            in_word = false; // quotes, (R) (C) (TM), invisible marks, the ellipsis
        } else if (cp == 0xA0 || cp == 0x3000) {
            in_word = false;
            out += ' ';
        } else if (cp >= 0x2010 && cp <= 0x2015) {
            in_word = false;
            out += '-';
        } else if (cp == 0x2116) {
            in_word = false;
            out += "No";
        } else if (cp == 0xFFFFFFFF) {
            in_word = false;
            char byte[4]; // a zip with names in an old code page: two of them must not become the same file
            std::snprintf(byte, sizeof(byte), "x%02x", static_cast<unsigned char>(name[i - 1]));
            out += byte;
        } else {
            // any other script keeps its code: two Japanese names must not become the same file
            char code[12];
            std::snprintf(code, sizeof(code), "u%04x", static_cast<unsigned>(cp));
            in_word = true;
            out += code;
        }
    }

    // FAT drops a space or a dot at the end
    const auto trim = [](std::string& s) {
        while (!s.empty() && (s.back() == ' ' || s.back() == '.')) {
            s.pop_back();
        }
    };
    trim(out);
    if (out.size() > max && !v0_14_788) {
        const auto dot = out.rfind('.');
        const auto ext = dot != out.npos && out.size() - dot <= 8 && out.find(' ', dot) == out.npos ? out.substr(dot) : std::string{};
        const auto tail = "_" + ShortHash(name) + ext;
        const auto room = max > tail.size() ? max - tail.size() : 0;
        out.resize(*std::prev(std::upper_bound(letters.begin(), letters.end(), room)));
        trim(out);
        out += tail;
    }
    return out.empty() ? "_" : out;
}

// an ASCII name comes back as it is.
inline auto ToLatin(std::string_view name) -> std::string {
    return IsAscii(name) ? std::string{name} : ShortLatin(name, MAX_LATIN);
}

// The path to use on the card. A non-Latin name that `exists(path)` finds there stays as it is, so names written by
// older versions keep working, and so does its Latin spelling of v0.14.788-840; any other one becomes Latin. An ASCII path never asks the card.
template <typename Exists>
auto CardPath(std::string_view path, Exists&& exists) -> std::string {
    std::string out;
    out.reserve(path.size() + 16);
    while (!path.empty()) {
        const auto slash = path.find('/');
        const auto name = path.substr(0, slash);
        const auto at = out.size();
        out += name;
        if (!IsAscii(name) && !exists(out)) {
            out.resize(at);
            const auto latin = ToLatin(name), old = ShortLatin(name, MAX_LATIN, true);
            out += old;
            if (old != latin && !exists(out)) {
                out.resize(at);
                out += latin;
            }
        }
        if (slash == path.npos) {
            break;
        }
        out += '/';
        path.remove_prefix(slash + 1);
    }
    return out;
}

// false: an earlier file of the same batch already has this path on the card. Two source names can be one Latin name
// ("má" and "mạ" are both "ma"), and FAT ignores the case: the second file must not overwrite the first.
inline auto Claim(std::set<std::string>& taken, std::string card_path) -> bool {
    for (auto& c : card_path) {
        c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    }
    return taken.insert(std::move(card_path)).second;
}

#ifdef __SWITCH__
// where `path` lies on the SD card: another program that gets the path must get the name the card has.
auto OnCard(const std::string& path) -> std::string;
#endif

} // namespace sphaira::sd_name
