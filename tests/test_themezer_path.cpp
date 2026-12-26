#include "themezer_path.hpp"

#undef NDEBUG
#include <cassert>
#include <cstdio>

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
    assert(p3 == "/themes/sphaira/My Pack - By Author/Theme (Lock Screen-T1).nxtheme");
    assert(p3.find("//") == std::string::npos);

    // Empty or dots/spaces-only values fall back cleanly.
    assert(SanitizeSegment("", "Fallback") == "Fallback");
    assert(SanitizeSegment("  ...  ", "Fallback") == "Fallback");
    const auto p4 = BuildThemePath("/themes/sphaira/", "...", "PACK9", "", "  ", "", "");
    assert(p4 == "/themes/sphaira/PACK9 - By Unknown/Theme (Theme-theme).nxtheme");

    std::puts("test_themezer_path: ok");
    return 0;
}
