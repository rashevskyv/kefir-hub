#include "themezer_path.hpp"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <set>

using namespace sphaira::themezer_path;

int main() {
    // Trailing slash on root must not create "//".
    const auto p1 = BuildThemePath("/themes/sphaira/", "SpiderManByLex", "25A56", "XanderFlower", "Home", "25A58", "Home Menu");
    assert(p1 == "/themes/sphaira/SpiderManByLex - By XanderFlower/Home (Home Menu-25A58).nxtheme");
    assert(p1.find("//") == std::string::npos);

    const auto p2 = BuildThemePath("/themes/sphaira", "SpiderManByLex", "25A56", "XanderFlower", "Home", "25A58", "Home Menu");
    assert(p2 == p1);

    // Illegal characters are replaced and consecutive ones collapsed.
    assert(SanitizeSegment("A:*/?\"<>|\\B", "fb") == "A_B");
    assert(SanitizeSegment("Line1\nLine2\t!", "fb") == "Line1_Line2_!");

    // Leading spaces and trailing dots/spaces are trimmed for FAT32/Horizon FS.
    assert(SanitizeSegment("  My Pack... ", "fb") == "My Pack");
    assert(SanitizeSegment("Author. ", "fb") == "Author");

    const auto p3 = BuildThemePath("/themes/sphaira/", "My Pack...", "P1", "Author. ", "Theme.. ", "T1", "Lock Screen");
    assert(p3 == "/themes/sphaira/My Pack - By Author (P1)/Theme (Lock Screen-T1).nxtheme");
    assert(p3.find("//") == std::string::npos);

    // Empty or dots/spaces-only values fall back cleanly.
    assert(SanitizeSegment("", "Fallback") == "Fallback");
    assert(SanitizeSegment("  ...  ", "Fallback") == "Fallback");
    const auto p4 = BuildThemePath("/themes/sphaira/", "...", "PACK9", "", "  ", "", "");
    assert(p4 == "/themes/sphaira/PACK9 - By Unknown/Theme (Theme-theme).nxtheme");

    // the theme the console refused, KH-DB3G2 (2026-12-28), written with whole and with split letters
    const auto viet = "/themes/sphaira/cat - By truong-bui (9F1)/cat (Home Menu-177D3).nxtheme";
    assert(BuildThemePath("/themes/sphaira", "cat", "9F1", "trường-bùi", "cat", "177D3", "Home Menu") == viet);
    assert(BuildThemePath("/themes/sphaira", "cat", "9F1", "tru\xCC\x9Bo\xCC\x9B\xCC\x80ng-bu\xCC\x80i", "cat", "177D3", "Home Menu") == viet);

    // any script, emoji, broken UTF-8, separators in disguise, nothing left, very long: a path the console takes,
    // with three parts below /themes, and one folder per pack
    std::string many;
    for (int i = 0; i < 100; i++) {
        many += "森";
    }
    const std::string names[] = {
        "мій", "мії", "Pokémon", "Pokemon", "Pokemon.", "ゼルダの伝説", "塞尔达传说", "젤다의 전설", "ธีมสีดำ", "ثيم أسود", "ערכת נושא", "काला विषय",
        "Θέμα", "Թեմա", "თემა", "ገጽታ", "😀", "👨‍👩‍👧", "🇺🇦", "™", "ь", "...", " ", "", "a/b", "a:b", "..", "../..", "\xE0\x80\xAF", "\xFF\xFE", "\xD0",
        "\xED\xA0\x80", "\xF4\x90\x80\x80", "Ｆｕｌｌ", many, many + "林", std::string(300, 'x'), std::string(300, 'x') + "y", "a\nb", "CON ", "x\x7F",
    };
    std::set<std::string> folders;
    int id = 0;
    for (const auto& name : names) {
        const auto pack_id = "P" + std::to_string(id++);
        for (const auto& author : {std::string{"Bob"}, name}) {
            const auto path = BuildThemePath("/themes/sphaira", name, pack_id, author, name, "T1", name);
            assert(path.size() <= 240 && path.starts_with("/themes/sphaira/") && path.ends_with("-T1).nxtheme"));
            const auto rest = path.substr(16);
            const auto slash = rest.find('/');
            assert(slash != rest.npos && rest.find('/', slash + 1) == rest.npos);
            const auto folder = rest.substr(0, slash);
            assert(folder.back() != ' ' && folder.back() != '.' && folder.front() != ' ');
            for (const unsigned char c : rest) {
                assert(c >= 0x20 && c < 0x7F && std::string_view{"\\:*?\"<>|"}.find(static_cast<char>(c)) == std::string_view::npos);
            }
            assert(folders.insert(folder).second);
        }
    }

    std::puts("test_themezer_path: ok");
    return 0;
}
