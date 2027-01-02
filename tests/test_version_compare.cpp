// Host test for sphaira/include/version_compare.hpp -- the dotted-version logic
// that firmware_menu.cpp and kefir_firmware.cpp used to each carry their own
// copy of. Nothing here needs a Switch, so it builds and runs anywhere:
//
//     g++ -std=c++20 -I sphaira/include tests/test_version_compare.cpp -o /tmp/t && /tmp/t
//
// or just: tests/run.sh

#include "version_compare.hpp"

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace sphaira;

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

static int test_parse() {
    CHECK((version::Parse("20.1.5") == std::vector<int>{20, 1, 5}));
    CHECK((version::Parse("1.0.0") == std::vector<int>{1, 0, 0}));
    CHECK((version::Parse("20") == std::vector<int>{20}));
    CHECK((version::Parse("") == std::vector<int>{}));

    // empty segments are skipped, not treated as zero
    CHECK((version::Parse("1..2") == std::vector<int>{1, 2}));
    CHECK((version::Parse(".1.2") == std::vector<int>{1, 2}));

    // parsing stops at the first non-numeric segment
    CHECK((version::Parse("1.2.beta") == std::vector<int>{1, 2}));
    CHECK((version::Parse("beta") == std::vector<int>{}));

    // more than three components is preserved -- this is what makes it NOT
    // interchangeable with App::GetVersionFromString
    CHECK((version::Parse("1.2.3.4") == std::vector<int>{1, 2, 3, 4}));

    CHECK((version::Parse("v0.13.565") == std::vector<int>{0, 13, 565}));
    CHECK((version::Parse("V0.13.500") == std::vector<int>{0, 13, 500}));
    CHECK(!version::IsLower("v0.13.565", "0.13.563"));
    CHECK(version::IsLower("0.13.563", "v0.13.565"));

    // trailing junk inside an otherwise numeric segment: strtol takes the number
    CHECK((version::Parse("20.1rc.5") == std::vector<int>{20, 1, 5}));
    return 0;
}

static int test_is_lower() {
    // the case the firmware menu actually asks: is the target older than what
    // is installed (i.e. would installing it be a downgrade)?
    CHECK(version::IsLower("19.0.1", "20.0.0"));
    CHECK(!version::IsLower("20.0.0", "19.0.1"));
    CHECK(!version::IsLower("20.0.0", "20.0.0"));

    // ordering must be per-component, not lexicographic: "9" > "10" as strings
    CHECK(version::IsLower("9.0.0", "10.0.0"));
    CHECK(!version::IsLower("10.0.0", "9.0.0"));

    // and not decimal either: 20.10 is newer than 20.9
    CHECK(version::IsLower("20.9.0", "20.10.0"));

    // missing components count as zero
    CHECK(!version::IsLower("20", "20.0.0"));
    CHECK(!version::IsLower("20.0.0", "20"));
    CHECK(version::IsLower("20", "20.0.1"));
    CHECK(version::IsLower("20.0", "20.1"));

    // differences in later components still decide it
    CHECK(version::IsLower("20.1.4", "20.1.5"));
    CHECK(!version::IsLower("20.1.5", "20.1.4"));

    // unparseable compares as empty, i.e. all zeroes
    CHECK(version::IsLower("beta", "1.0.0"));
    CHECK(!version::IsLower("1.0.0", "beta"));
    CHECK(!version::IsLower("", ""));

    // kefir release numbers (is installed older than target update)
    CHECK(version::IsLower("725", "726"));
    CHECK(!version::IsLower("726", "725"));
    CHECK(!version::IsLower("726", "726"));

    // app release version comparison (patch numbers > 255)
    CHECK(!version::IsLower("0.13.782", "0.13.601"));
    CHECK(version::IsLower("0.13.601", "0.13.782"));
    CHECK(!version::IsLower("0.13.782", "0.13.782"));
    CHECK(version::IsLower("0.13.782", "0.13.783"));
    CHECK(version::IsLower("0.13.782", "0.14.0"));
    CHECK(version::IsLower("0.13.782", "1.0.0"));
    CHECK(version::IsLower("0.13.782", "v0.13.800"));
    CHECK(!version::IsLower("v0.13.782", "0.13.601"));
    return 0;
}

static int test_is_newer() {
    // Current vs Remote check
    CHECK(!version::IsNewer("0.13.786", "0.13.601"));
    CHECK(!version::IsNewer("0.13.785", "0.13.601"));
    CHECK(!version::IsNewer("0.13.786", "0.13.786"));
    // robot releases (prelude-sync): released version + index; a suffix like -1 would read as the same version
    CHECK(version::IsNewer("0.14.395", "0.14.395.1"));
    CHECK(version::IsNewer("0.14.395.1", "0.14.395.2"));
    CHECK(version::IsNewer("0.14.395.2", "0.14.396"));
    CHECK(!version::IsNewer("0.14.396", "0.14.395.9"));
    CHECK(!version::IsNewer("0.14.395", "0.14.395-1"));
    CHECK(!version::IsNewer("v0.13.786", "0.13.601"));
    CHECK(!version::IsNewer("0.13.786", "v0.13.601"));

    // Actually newer remote versions
    CHECK(version::IsNewer("0.13.601", "0.13.786"));
    CHECK(version::IsNewer("0.13.785", "0.13.786"));
    CHECK(version::IsNewer("0.13.785", "0.14.0"));
    CHECK(version::IsNewer("0.14.999", "0.15.001")); // after .999 comes the next minor, padded
    CHECK(version::IsNewer("0.13.785", "1.0.0"));

    // Fail-safe: empty or unparseable candidate or current must NEVER trigger update
    CHECK(!version::IsNewer("", "0.13.601"));
    CHECK(!version::IsNewer("beta", "0.13.601"));
    CHECK(!version::IsNewer("0.13.786", ""));
    CHECK(!version::IsNewer("0.13.786", "beta"));
    CHECK(!version::IsNewer("", ""));
    return 0;
}

static int test_is_equal() {
    CHECK(version::IsEqual("20.0.0", "20.0.0"));
    CHECK(version::IsEqual("20", "20.0.0"));
    CHECK(version::IsEqual("v0.13.565", "0.13.565"));
    CHECK(version::IsEqual("", ""));
    CHECK(!version::IsEqual("0.13.565", "0.13.566"));
    CHECK(!version::IsEqual("v0.13.565", "0.13.500"));
    return 0;
}

static int test_format_packed() {
    // layout: major << 26 | minor << 20 | micro << 16
    const auto pack = [](std::uint32_t maj, std::uint32_t min, std::uint32_t mic) {
        return (maj << 26) | (min << 20) | (mic << 16);
    };
    CHECK(version::FormatPacked(pack(20, 1, 5)) == "20.1.5");
    CHECK(version::FormatPacked(pack(1, 0, 0)) == "1.0.0");
    CHECK(version::FormatPacked(pack(4, 0, 0)) == "4.0.0");
    CHECK(version::FormatPacked(4 << 26) == "4.0.0");
    CHECK(version::FormatPacked(0) == "0.0.0");

    // each field is masked to its own width, so the low 16 bits are ignored
    CHECK(version::FormatPacked(pack(20, 1, 5) | 0xFFFF) == "20.1.5");

    // widest values each field can hold
    CHECK(version::FormatPacked(pack(31, 31, 15)) == "31.31.15");

    // a real one: 20.1.5 as amssu reports it
    CHECK(version::FormatPacked(0x50100000) == "20.1.0");

    // round trip through Parse
    CHECK((version::Parse(version::FormatPacked(pack(18, 1, 0)))
           == std::vector<int>{18, 1, 0}));
    return 0;
}

static int test_format_sdk_version() {
    CHECK(version::FormatSdkVersion(0) == "");
    CHECK(version::FormatSdkVersion((17 << 24) | (4 << 16) | (1 << 8) | 0) == "17.4.1.0");
    CHECK(version::FormatSdkVersion((12 << 24) | (3 << 16) | (0 << 8) | 5) == "12.3.0.5");
    CHECK(version::FormatSdkVersion(0x000C1100) == "0.12.17.0");
    return 0;
}

static int test_is_firmware_lower() {
    // 0 means no requirement
    CHECK(!version::IsFirmwareLower("17.0.1", 0));
    CHECK(!version::IsFirmwareLower("0.0.0", 0));

    const auto pack = [](std::uint32_t maj, std::uint32_t min, std::uint32_t mic) {
        return (maj << 26) | (min << 20) | (mic << 16);
    };

    // Unknown or empty installed firmware must not trigger a warning
    CHECK(!version::IsFirmwareLower("Unknown", pack(18, 0, 0)));
    CHECK(!version::IsFirmwareLower("", pack(18, 0, 0)));
    CHECK(!version::IsFirmwareLower("invalid", pack(18, 0, 0)));

    // Installed firmware is lower than required
    CHECK(version::IsFirmwareLower("17.0.1", pack(18, 0, 0)));
    CHECK(version::IsFirmwareLower("18.0.0", pack(18, 1, 0)));
    CHECK(version::IsFirmwareLower("18.0.0", pack(19, 0, 0)));

    // Installed firmware is equal to or higher than required
    CHECK(!version::IsFirmwareLower("18.0.0", pack(18, 0, 0)));
    CHECK(!version::IsFirmwareLower("18.1.0", pack(18, 0, 0)));
    CHECK(!version::IsFirmwareLower("19.0.1", pack(18, 0, 0)));
    return 0;
}

int main() {
    if (test_parse() || test_is_lower() || test_is_newer() || test_is_equal() || test_format_packed() || test_format_sdk_version() || test_is_firmware_lower()) {
        return 1;
    }
    std::printf("ok  version_compare: %d checks passed\n", g_checks);
    return 0;
}
