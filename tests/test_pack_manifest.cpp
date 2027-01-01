// kefir_pack.json: the mods inside an NSP / NSZ (sphaira/include/pack_manifest.hpp).
#include "mod_install_plan.hpp"
#include "pack_manifest.hpp"

#include <cassert>
#include <cstdio>
#include <string>

using namespace sphaira;
using namespace sphaira::pack_extras;

namespace {

auto WithItem(const std::string& item) -> std::string {
    return R"({"format": 1, "title_id": "0100AAAA00000000", "items": [)" + item + "]}";
}

} // namespace

int main() {
    Manifest m;

    // as SWUK Shop NX writes it
    assert(ParseManifest(R"({
  "format": 1,
  "title_id": "0100AAAA00000000",
  "min_hub": "0.14.863",
  "items": [
    {"type": "mod", "v": 1, "file": "kefir_mod_uk.zip", "name": "Українізація", "lang": "uk",
     "version": "2026-10-07", "game_version": "1.2.0", "game_language": "en-US"}
  ]
})", m));
    assert(m.title_id == 0x0100AAAA00000000 && m.min_hub == "0.14.863" && !m.newer && m.mods.size() == 1);
    const auto mod = m.mods[0];
    assert(mod.file == "kefir_mod_uk.zip" && mod.name == "Українізація" && mod.game_version == "1.2.0" && mod.game_language == "en-US");

    // the files in the archive SWUK Shop NX makes are one mod of this game
    const auto variants = mods::Variants({"atmosphere/contents/0100AAAA00000000/romfs/text.bin", "atmosphere/exefs_patches/font/ABCD.ips"});
    assert(variants.size() == 1 && mods::Resolve(variants[0], m.title_id).size() == 2);

    // what the Mods tab reads back
    const auto json = TranslationJson(m.title_id, mod);
    const auto passport = mods::ReadPassport(json);
    assert(passport.name == "Українізація" && passport.version == "v2026-10-07" && passport.language == "en-US");
    assert(json.find("\"title_id\":\"0100AAAA00000000\"") != json.npos);

    // a later Hub's item is reported, the known one still installs; unknown keys do not matter
    assert(ParseManifest(WithItem(R"({"type":"save","v":1,"file":"kefir_save_100.zip","who":["a",{"b":null}]},
        {"new":{"x":[1,2]},"type":"mod","v":1,"file":"kefir_mod.zip"})"), m));
    assert(m.newer && m.mods.size() == 1 && m.mods[0].name == "Mod" && m.mods[0].game_language.empty());
    assert(ParseManifest(WithItem(R"({"type":"mod","v":2,"file":"kefir_mod.zip"})"), m) && m.newer && m.mods.empty());
    assert(ParseManifest(R"({"format":2,"title_id":"0100AAAA00000000","min_hub":"9.0","items":[{"type":"mod","v":1,"file":"kefir_mod.zip"}]})", m));
    assert(m.newer && m.mods.empty() && m.min_hub == "9.0");
    assert(ParseManifest(WithItem(""), m) && !m.newer && m.mods.empty());

    // names that must not reach the card or the screen
    for (const char* file : {"../kefir_mod.zip", "kefir_mod/../../x.zip", "kefir_mod\\\\x.zip", "game.nca", ""}) {
        assert(ParseManifest(WithItem(R"({"type":"mod","v":1,"file":")" + std::string{file} + "\"}"), m) && m.mods.empty());
    }
    assert(ParseManifest(WithItem(R"({"type":"mod","v":1,"file":"kefir_mod.zip","name":"a\"b","game_language":"uk"})"), m));
    assert(m.mods[0].name == "Mod" && m.mods[0].game_language.empty());

    // broken files
    for (const char* bad : {"", "[]", "{}", R"({"format":1})", R"({"format":1,"title_id":"xyz","items":[]})",
                            R"({"format":1,"title_id":"0100AAAA00000000","items":[)",
                            R"({"format":1,"title_id":"0100AAAA00000000","items":{}})",
                            R"({"format":1,"title_id":"0100AAAA00000000"} x)"}) {
        assert(!ParseManifest(bad, m));
    }
    assert(!ParseManifest(std::string(MAX_PACK_FILE + 1, ' '), m));

    assert(IsModFile("kefir_mod_uk.zip") && IsModFile("Kefir_Mod.ZIP") && !IsModFile("kefir_save_100.zip") && !IsModFile("kefir_pack.json"));
    std::puts("test_pack_manifest: ok");
}
