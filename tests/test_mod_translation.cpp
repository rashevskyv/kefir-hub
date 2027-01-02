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

void Writing() {
    Passport p{.name = "Переклад \"А\" \\ Б\n", .version = "v1.2.0", .lang = "uk", .language = "en-US", .id = "gs_1", .game_version = "1.0.5",
        .sha256 = std::string(64, 'a'), .index_url = "https://example.com/index.json"};
    const auto back = ReadPassport(WritePassport(p, "0100D1801A0F4000"));
    assert(back.name == "Переклад \"А\" \\ Б" && back.version == p.version && back.lang == p.lang && back.language == p.language);
    assert(back.id == p.id && back.game_version == p.game_version && back.sha256 == p.sha256 && back.index_url == p.index_url);

    // a long name is cut between two letters, or the whole name would be lost
    p.name.clear();
    for (int i = 0; i < 40; i++) p.name += "Ї";
    p.name = "a" + p.name;
    p.version = "a long version name";
    const auto cut = ReadPassport(WritePassport(p, ""));
    assert(cut.name.size() == 63 && p.name.starts_with(cut.name) && cut.version == "a long version " && cut.id == "gs_1");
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
    // "2.01" of a site is "2.0.1" of the game
    assert(CompareGame("2.0.1", "2.01") == Same && CompareGame("1.41", "1.4.1") == Same && CompareGame("2.0.0", "2.00") == Same);
    assert(CompareGame("2.0.1", "2.00") == Newer && CompareGame("1.4.1", "2.00") == Older && CompareGame("2.0.1", "1.14") == Newer);
    assert(CompareGame("1.1.11", "1.11") == Older && CompareGame("1.10", "1.9") == Newer); // nothing else is split
    assert(CompareGame("2.1", "2.01") == Newer && CompareGame("2.0.10", "2.01") == Newer); // "2.01" is never 2.1
    // the version of a translation is not a version of the game
    assert(CompareVersions("v1.10", "1.9.0") == Newer && CompareVersions("1.2.0", "1.10") == Older);

    // the number of the update decides when both have it
    assert(CompareGame("2.0.1 (v851968)", "9.9 (v851968)") == Same && CompareGame("1.4.1 (v720896)", "1.4.1 (v655360)") == Newer);
    assert(CompareGame("1.0.0 (v0)", "1.0.0 (v65536)") == Older && CompareGame("2.0.1 (v851968)", "2.01") == Same);
    assert(CompareGame("2.0.1", "2.01 (v851968)") == Same && CompareGame("1.4.3 (v131072)", "(v131072)") == Same);
    assert(WithUpdate("2.01", "2.01 (v851968)") == "2.01 (v851968)" && WithUpdate("2.00", "2.00") == "2.00");
    assert(WithUpdate("", "v131072") == "(v131072)" && WithUpdate("*", "* (v1)") == "*" && WithUpdate("", "").empty());
    assert(PassportOf({}, {.game_version = "2.01 (v851968)"}).game_version == "2.01");
    // an archive that only has the number: its lower version is still lower than the mod made of it
    assert(IsLower({.game_version = "(v131072)", .version = "v1.1"}, {.version = "v1.2"}));
}

// Sonic Racing: CrossWorlds as SWUK lists it: one archive for each game version, all imported the same day
void VersionedBuilds() {
    const std::vector<Build> builds{{.game_version = "2.00", .updated_at = 128}, {.game_version = "1.41", .updated_at = 138},
        {.game_version = "2.01", .updated_at = 138}};
    assert(PickBuild(builds, "1.4.1", "") == &builds[1]);
    assert(PickBuild(builds, "2.0", "") == &builds[0]);
    assert(PickBuild(builds, "2.0.1", "") == &builds[2]);
    assert(PickBuild(builds, "2.0.1", "1.41") == &builds[2]); // the installed game wins over the mod on the card
    assert(PickBuild(builds, "2.1.0", "") == &builds[2]);     // none fits: the one for the newest game

    // a version with a letter does not get the later date's advantage, and "1.1.0" is found before "1.10"
    const std::vector<Build> mixed{{.game_version = "2.01", .updated_at = 1}, {.game_version = "1.0.1m", .updated_at = 2},
        {.game_version = "1.41", .updated_at = 3}};
    assert(PickBuild(mixed, "3.0.0", "") == &mixed[0]);
    const std::vector<Build> both{{.game_version = "1.10"}, {.game_version = "1.1.0"}};
    assert(PickBuild(both, "1.1.0", "") == &both[1]);
    const std::vector<Build> any{{.game_version = "1.0.0", .updated_at = 2}, {.game_version = "*", .updated_at = 1}};
    assert(PickBuild(any, "1.5.0", "") == &any[1]);

    // the number of the update wins over a name that is the same for two updates, and over any name
    const std::vector<Build> numbered{{.game_version = "1.4.1 (v655360)"}, {.game_version = "1.4.1"}, {.game_version = "2.01 (v851968)"},
        {.game_version = "1.4.1 (v720896)"}};
    assert(PickBuild(numbered, "1.4.1 (v720896)", "") == &numbered[3]);
    assert(PickBuild(numbered, "Year Two (v851968)", "") == &numbered[2]);
    assert(PickBuild(numbered, "1.4.1 (v786432)", "") == &numbered[1]); // another update: only the name can say
}

void Catalog() {
    const std::vector<Build> builds{
        {.game_version = "1.0.1m", .updated_at = 1}, {.game_version = "1.1.0", .updated_at = 3}, {.game_version = "1.1.1", .updated_at = 2}};
    assert(PickBuild(builds, "1.1.1", "1.1.0") == &builds[2]); // the installed game first
    assert(PickBuild(builds, "1.2.0", "1.0.1m") == &builds[0]); // then what the mod was made for
    assert(PickBuild(builds, "1.2.0", "0.9") == &builds[2] && PickBuild(builds, "", "") == &builds[2]); // then the newest game
    assert(!PickBuild({}, "1.0", ""));
    assert(VersionLabel("1.0.0") == "v1.0.0" && VersionLabel("beta") == "beta" && VersionLabel("").empty());
}

auto Copy(std::string source, std::string id, std::string game, std::vector<std::string> same = {}) -> CatalogTranslation {
    return {.passport = {.id = id}, .source = {.id = source}, .same_as = same, .builds = {{.game_version = game}}};
}

void Sources() {
    // Tears of the Kingdom and Risk of Rain Returns: one translation on two sites. BioShock: two translations.
    const auto tabs = Group({Copy("swuk", "tr_6f", "1.5.0"), Copy("swuk", "tr_x", "1.0"), Copy("emuradar", "own", "1.0"),
        Copy("gameshelf", "gs_345", "1.5.0", {"tr_6f"}), Copy("new site", "n", "1.0", {"tr_x"})});
    assert(tabs.size() == 3 && tabs[0].size() == 2 && tabs[0][0].passport.id == "gs_345" && tabs[0][1].passport.id == "tr_6f");
    assert(tabs[1].size() == 1 && tabs[1][0].passport.id == "own" && tabs[2].size() == 2 && tabs[2][0].passport.id == "tr_x");
    assert(Has(tabs[0], "tr_6f") && Has(tabs[2], "tr_x") && !Has(tabs[0], "tr_x") && !Has(tabs[0], ""));
    assert(Group({}).empty());

    const Copies two{Copy("gameshelf", "a", "1.0", {"b", "gone"}), Copy("swuk", "b", "1.1")};
    assert(PickCopy(two, nullptr, "1.0") == 0 && PickCopy(two, nullptr, "1.1") == 1); // the one that fits
    assert(PickCopy(two, nullptr, "1.2") == 0 && PickCopy(two, nullptr, "") == 0);    // else the first site
    const Passport mod{.id = "b"}, gone{.id = "gone"};
    assert(PickCopy(two, &mod, "1.0") == 1 && PickCopy(two, &gone, "1.1") == 1); // where it came from, while that exists
    const Copies unknown{Copy("gameshelf", "a", "1.0"), Copy("swuk", "b", "")};
    assert(PickCopy(unknown, nullptr, "1.2") == 1 && PickCopy(unknown, nullptr, "1.0") == 0);

    std::vector<Copies> order{{Copy("gameshelf", "a", "1.0")}, {Copy("emuradar", "b", "1.1")}, {Copy("swuk", "c", "1.1")}, {Copy("swuk", "d", "1.0")}};
    SortTabs(order, {{.id = "d"}}, "1.1");
    assert(order[0][0].passport.id == "d" && order[1][0].passport.id == "b" && order[2][0].passport.id == "c" && order[3][0].passport.id == "a");

    assert(IsBehind(two, "1.2") && !IsBehind(two, "1.1") && !IsBehind(two, "0.9") && !IsBehind(two, "") && !IsBehind(unknown, "1.2"));
    // "Your game has another version" offers the request too
    assert(IsBehind({Copy("swuk", "e", "1.1.5_64113")}, "1.1.5"));
    assert(IsBehind(two, "1.0.5")); // between the archives: none fits
}

void Marks() {
    const Build build{.game_version = "1.3.0", .version = "v2", .sha256 = "new"};
    const Passport current{.id = "1", .sha256 = "new"}, old{.id = "1", .sha256 = "old"};
    assert(MarkOf(nullptr, "1", build, "1.3") == Mark::None && MarkOf(nullptr, "1", build, "") == Mark::None);
    assert(MarkOf(nullptr, "1", build, "1.4.1") == Mark::OtherVersion);
    assert(MarkOf(&current, "1", build, "1.4.1") == Mark::Installed && MarkOf(&old, "1", build, "1.3.0") == Mark::Update);
    assert(MarkOf(&old, "2", build, "1.3.0") == Mark::Installed); // the copy of another site is no update
    // a lower version is not offered, except for another version of the game
    const Passport higher{.version = "v3", .id = "1", .game_version = "1.3.0", .sha256 = "old"}, other{.version = "v3", .id = "1", .game_version = "1.2", .sha256 = "old"};
    assert(MarkOf(&higher, "1", build, "1.3.0") == Mark::Installed && MarkOf(&other, "1", build, "1.3.0") == Mark::Update);
    assert(MarkOf(&other, "1", build, "1.2.0") == Mark::Installed); // the new one is for a game that is not here

    assert(MarkOfGame({Mark::OtherVersion, Mark::None}) == Mark::None); // one of them fits
    assert(MarkOfGame({Mark::OtherVersion, Mark::OtherVersion}) == Mark::OtherVersion);
    assert(MarkOfGame({Mark::None, Mark::Installed}) == Mark::Installed);
    assert(MarkOfGame({Mark::Installed, Mark::Update}) == Mark::Update && MarkOfGame({}) == Mark::None);
}

void Offers() {
    Copies copies{Copy("emuradar", "a", "1.0", {"gone"}), Copy("swuk", "b", "1.1")};
    copies[1].builds[0].version = "v2";
    copies[1].builds[0].sha256 = "new";
    const auto fresh = MakeOffer(copies, {{.id = "other"}}, "1.1");
    assert(!fresh.mod && fresh.copy == 1 && fresh.build == &copies[1].builds[0] && fresh.mark == Mark::None);
    const std::vector<Passport> mods{{.id = "other"}, {.version = "v1", .id = "b", .game_version = "1.1", .sha256 = "old"}};
    assert(MakeOffer(copies, mods, "1.1").mod == &mods[1] && MakeOffer(copies, mods, "1.1").mark == Mark::Update);
    assert(MakeOffer(copies, mods, "1.1", 0).copy == 0 && MakeOffer(copies, mods, "1.1", 0).mark == Mark::Installed); // another site: no update
    const std::vector<Passport> gone{{.id = "gone"}}; // its site dropped it, the other copies name it
    assert(MakeOffer(copies, gone, "1.1").mod == &gone[0]);

    const auto p = PassportOf(copies[1], copies[1].builds[0]);
    assert(p.id == "b" && p.version == "v2" && p.game_version == "1.1" && p.sha256 == "new");
}

// report #108: v0 and a translation for a later update. The build without a number makes IsBehind true.
void OutdatedGame() {
    const Copies copies{{.builds = {{.game_version = "1.0.2"}, {.game_version = "1.0.5 (v327680)"}}}};
    assert(IsBehind(copies, "HL.A (v0)") && IsOutdatedGame(copies, "HL.A (v0)"));
    assert(IsBehind(copies, "1.0.7 (v458752)") && !IsOutdatedGame(copies, "1.0.7 (v458752)"));
}

void Texts() {
    assert(PlainText("<p>One &amp; <b>two</b></p>\r\n<p>I &lt;3 &#8217;it&#x27;s&nbsp;5 < 6</p>\n") == "One & two\n\nI <3 \u2019it's 5 < 6");
    assert(PlainText("a<br/>b") == "a\nb" && PlainText("R&D; &#0; &#zz; & co") == "R&D; &#0; &#zz; & co");
    assert(PlainText("").empty() && PlainText(" <p> </p> ").empty() && PlainText("cut <a href=") == "cut");
}

} // namespace

int main() {
    Reading();
    Writing();
    Same();
    GameVersions();
    VersionedBuilds();
    Catalog();
    Sources();
    Marks();
    Offers();
    OutdatedGame();
    Texts();
    std::puts("test_mod_translation: ok");
}
