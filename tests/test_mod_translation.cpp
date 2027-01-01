#include "mod_translation.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::mods;

namespace {

void Reading() {
    // as the catalog's archives hold it
    const auto p = ReadPassport(R"json({
  "format": 1,
  "title_id": "01006F8002326000",
  "translation": {"name": "Переклад \"А\" (Automated)", "lang": "uk", "game_language": "en-US", "version": "1.0.0"},
  "update": {"type": "catalog_index", "index_url": "https://files.example.com/catalog/index.json",
    "translation_id": "tr_be48928b", "game_version": "3.0.3", "content_sha256": "ab12"},
  "components": {"has_romfs": true, "extra_title_ids": []},
  "swuk": {"title_id": "nested keys do not count"}
})json");
    assert(p && p.name == "Переклад \"А\" (Automated)" && p.version == "v1.0.0" && p.lang == "uk" && p.language == "en-US");
    assert(p.id == "tr_be48928b" && p.game_version == "3.0.3" && p.sha256 == "ab12");
    assert(p.index_url == "https://files.example.com/catalog/index.json");

    // the file before 2027: a name and a version, and a byte order mark is no error
    const auto old = ReadPassport("\xEF\xBB\xBF" R"({"format": 1, "translation": {"name": "Українізація", "version": "beta"}})");
    assert(old.name == "Українізація" && old.version == "beta" && old.id.empty() && old.index_url.empty());

    // a broken file is no passport; a field that is too long, \u-escaped or not text is left out
    for (const auto* bad : {"", "{", "[]", "{}", R"({"version": "9"})", R"({"translation": {"version": 9}})",
             R"({"translation": {"version": "9"}} x)", R"({"translation": {"version": "9"})", R"({"translation": {"name": "\u0423"}})",
             R"({"translation": {"name": "a\nb"}})", R"({"translation": {"version": "12345678901234567"}})"}) {
        assert(!ReadPassport(bad));
    }
    assert(!ReadPassport(R"({"translation": {"version": "9"}})" + std::string(MAX_TRANSLATION_FILE, ' ')));
    // a catalog is read over https only
    assert(ReadPassport(R"({"update": {"translation_id": "a", "index_url": "http://x/y"}})").index_url.empty());

    assert(TranslationFileName("Translation.JSON") == TRANSLATION_FILE);
    assert(TranslationFileName("kefir_translation.json") == OLD_TRANSLATION_FILE && TranslationFileName("x.json").empty());
}

void Same() {
    const Passport a{.name = "UA", .id = "1"}, b{.name = "UA", .id = "2"}, renamed{.name = "New", .id = "1"}, old{.name = "UA"};
    assert(SameTranslation(a, renamed) && !SameTranslation(a, b) && !SameTranslation(a, old));
    assert(SameTranslation(old, old) && !SameTranslation({}, {}));
}

void GameVersions() {
    using enum GameVersion;
    assert(CompareGame("1.4.1", "1.3.0") == Newer && CompareGame("1.3.0", "1.4.1") == Older);
    assert(CompareGame("1.10.0", "1.9.9") == Newer); // numbers, not text
    assert(CompareGame("1.0", "1.0.0") == Same && CompareGame("v1.2.0 ", "1.2") == Same);
    assert(CompareGame("1.0.0b", "1.0.0b") == Same && CompareGame("1.0.0", "1.0.0b") == Differs);
    assert(CompareGame("1.1.5_64113", "1.1.5") == Differs && CompareGame("1.", "1.0") == Differs && CompareGame("1..2", "1.0") == Differs);
    assert(CompareGame("620212731563138", "620212731563139") == Older);
    assert(CompareGame("", "1.0") == Unknown && CompareGame("1.0", "") == Unknown && CompareGame("1.0", "*") == Unknown);
}

void Catalog() {
    const std::vector<Build> builds{
        {.game_version = "1.0.1m", .updated_at = 1}, {.game_version = "1.1.0", .updated_at = 3}, {.game_version = "1.1.1", .updated_at = 2}};
    assert(PickBuild(builds, "1.1.1", "1.1.0") == &builds[2]); // the installed game first
    assert(PickBuild(builds, "1.2.0", "1.0.1m") == &builds[0]); // then what the mod was made for
    assert(PickBuild(builds, "1.2.0", "0.9") == &builds[1] && PickBuild(builds, "", "") == &builds[1]); // then the newest
    assert(!PickBuild({}, "1.0", ""));
    assert(VersionLabel("1.0.0") == "v1.0.0" && VersionLabel("beta") == "beta" && VersionLabel("").empty());
}

void Marks() {
    const Build build{.game_version = "1.3.0", .sha256 = "new"};
    const Passport current{.id = "1", .sha256 = "new"}, old{.id = "1", .sha256 = "old"};
    assert(MarkOf(nullptr, build, "1.3") == Mark::None && MarkOf(nullptr, build, "") == Mark::None);
    assert(MarkOf(nullptr, build, "1.4.1") == Mark::OtherVersion);
    assert(MarkOf(&current, build, "1.4.1") == Mark::Installed && MarkOf(&old, build, "1.3.0") == Mark::Update);

    assert(MarkOfGame({Mark::OtherVersion, Mark::None}) == Mark::None); // one of them fits
    assert(MarkOfGame({Mark::OtherVersion, Mark::OtherVersion}) == Mark::OtherVersion);
    assert(MarkOfGame({Mark::None, Mark::Installed}) == Mark::Installed);
    assert(MarkOfGame({Mark::Installed, Mark::Update}) == Mark::Update && MarkOfGame({}) == Mark::None);
}

} // namespace

int main() {
    Reading();
    Same();
    GameVersions();
    Catalog();
    Marks();
    std::puts("test_mod_translation: ok");
}
