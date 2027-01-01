#pragma once

// kefir_pack.json in the root of an NSP / NSZ: what lies next to the titles (docs/dev/NSP-EXTRAS-DESIGN.md).
// {"format":1,"title_id":"0100...000","min_hub":"0.14.863","items":[{"type":"mod","v":1,"file":"kefir_mod_uk.zip",...}]}
// Written by SWUK Shop NX (core/mod_pack.py). Pure logic, host-tested in tests/test_pack_manifest.cpp.

#include "forced_language.hpp"
#include "mod_translation.hpp"
#include "release_text.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sphaira::pack_extras {

inline constexpr std::string_view PACK_FILE{"kefir_pack.json"};
inline constexpr size_t MAX_PACK_FILE = 64 * 1024;

struct ModItem {
    std::string file; // the archive's name in the package
    std::string name; // raw UTF-8, shown as it is
    std::string lang;
    std::string version;
    std::string game_version;
    std::string game_language; // forced_language code the game must start in
};

struct Manifest {
    std::uint64_t title_id{};
    std::string min_hub;
    std::vector<ModItem> mods;
    bool newer{}; // something in it is made for a later Kefir Hub
};

// an archive the manifest may name. A stream install copies these before it knows the manifest.
inline auto IsModFile(std::string_view name) -> bool {
    const auto low = release::detail::Lower(name);
    return low.starts_with("kefir_mod") && low.ends_with(".zip") && low.size() <= 64 && low.find_first_of("/\\:") == low.npos;
}

namespace detail {

// text that is shown, or written into another JSON file: no escapes, no control characters.
inline auto Plain(std::string_view s, size_t max) -> std::string {
    if (s.size() > max) return {};
    for (const unsigned char c : s) {
        if (c < 0x20 || c == 0x7F || c == '\\') return {};
    }
    return std::string{s};
}

// the members of an object: `on` reads the value and says whether it was well formed.
template <typename F>
bool Members(mods::detail::Json& doc, F&& on) {
    if (!doc.Eat('{')) return false;
    if (doc.Eat('}')) return true;
    do {
        std::string_view key;
        if (!doc.String(key) || !doc.Eat(':') || !on(key)) return false;
    } while (doc.Eat(','));
    return doc.Eat('}');
}

// any value, as written; a string without its quotes.
inline bool Raw(mods::detail::Json& doc, std::string_view& out) {
    doc.Space();
    const auto start = doc.i;
    std::string_view found;
    if (!doc.Value(nullptr, 0, found)) return false;
    out = doc.s.substr(start, doc.i - start);
    if (out.size() >= 2 && out.front() == '"') out = out.substr(1, out.size() - 2);
    return true;
}

inline bool ReadItem(mods::detail::Json& doc, Manifest& out) {
    ModItem item;
    std::string_view type, version;
    const bool ok = Members(doc, [&](std::string_view key) {
        std::string_view v;
        if (!Raw(doc, v)) return false;
        if (key == "type") type = v;
        else if (key == "v") version = v;
        else if (key == "file") item.file = Plain(v, 64);
        else if (key == "name") item.name = Plain(v, 64);
        else if (key == "lang") item.lang = Plain(v, 16);
        else if (key == "version") item.version = Plain(v, 16);
        else if (key == "game_version") item.game_version = Plain(v, 16);
        else if (key == "game_language" && forced_language::IndexOf(v) >= 0) item.game_language = v;
        return true;
    });
    if (!ok) return false;
    if (type != "mod" || version != "1") {
        out.newer = true;
    } else if (IsModFile(item.file)) {
        if (item.name.empty()) item.name = "Mod";
        out.mods.push_back(std::move(item));
    }
    return true;
}

} // namespace detail

// false: broken, or not a manifest. A later format gives no mods and `newer`.
inline bool ParseManifest(std::string_view json, Manifest& out) {
    out = {};
    if (json.size() > MAX_PACK_FILE) return false;
    if (json.starts_with("\xEF\xBB\xBF")) json.remove_prefix(3);

    mods::detail::Json doc{json};
    std::string_view format;
    const bool ok = detail::Members(doc, [&](std::string_view key) {
        std::string_view v;
        if (key == "items") {
            if (!doc.Eat('[')) return false;
            if (doc.Eat(']')) return true;
            do {
                if (!detail::ReadItem(doc, out)) return false;
            } while (doc.Eat(','));
            return doc.Eat(']');
        }
        if (!detail::Raw(doc, v)) return false;
        if (key == "format") format = v;
        else if (key == "title_id") out.title_id = forced_language::ParseTitleId(v);
        else if (key == "min_hub") out.min_hub = detail::Plain(v, 16);
        return true;
    });
    doc.Space();
    if (!ok || doc.i != json.size() || format.empty() || !out.title_id) return false;
    if (format != "1") {
        out.mods.clear();
        out.newer = true;
    }
    return true;
}

// translation.json for an installed mod whose archive has none (mod_translation.hpp): its title and version in the Mods tab.
inline auto TranslationJson(std::uint64_t title_id, const ModItem& item) -> std::string {
    std::string hex;
    for (int shift = 60; shift >= 0; shift -= 4) hex += "0123456789ABCDEF"[(title_id >> shift) & 0xF];
    std::string out = "{\"format\":1,\"title_id\":\"" + hex + "\",\"translation\":{\"name\":\"" + item.name + "\"";
    if (!item.lang.empty()) out += ",\"lang\":\"" + item.lang + "\"";
    if (!item.version.empty()) out += ",\"version\":\"" + item.version + "\"";
    if (!item.game_language.empty()) out += ",\"game_language\":\"" + item.game_language + "\""; // a known code
    return out + "}}\n";
}

} // namespace sphaira::pack_extras
