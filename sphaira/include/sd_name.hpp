#pragma once

// Latin names for the SD card. The console's file system reads a file name as Japanese Shift-JIS. A name with other
// than ASCII letters is refused (0x202: "enabled_Українізація"), lost right after it is created ("Українська"), or
// opens by its path but is missing from every folder list ("Гра", "Pokémon"; firmware 23.6.0, 2026-12-24).
// A new name is therefore written in Latin letters. libnx-free, tests/test_sd_name.cpp runs it on the host;
// source/sd_name.cpp applies it to every path that goes to the SD card.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

namespace sphaira::sd_name {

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

// one file or folder name in ASCII. An ASCII name comes back as it is.
// ponytail: "мій" and "мії" both give "mii"; two such names in one folder become one. Add a hash if that ever happens.
inline auto ToLatin(std::string_view name) -> std::string {
    static constexpr std::string_view FROM_00C0 =
        "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo-ouuuuyty"
        "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    static_assert(FROM_00C0.size() == 0x180 - 0xC0);

    if (IsAscii(name)) {
        return std::string{name};
    }

    std::string out;
    bool in_word = false, after_z = false;
    for (std::size_t i = 0; i < name.size();) {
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
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) {
        out.pop_back();
    }
    return out.empty() ? "_" : out;
}

// The path to use on the card. A non-Latin name that `exists(path)` finds there stays as it is, so names written by
// older versions keep working; any other one becomes Latin. An ASCII path never asks the card.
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
            out += ToLatin(name);
        }
        if (slash == path.npos) {
            break;
        }
        out += '/';
        path.remove_prefix(slash + 1);
    }
    return out;
}

} // namespace sphaira::sd_name
