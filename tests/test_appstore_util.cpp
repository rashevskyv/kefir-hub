#include "ui/menus/appstore_util.hpp"
#include <cassert>
#include <cstring>
#include <iostream>

int main() {
    using namespace sphaira::ui::menu::appstore;

    // Test RetroArch detection
    assert(IsRetroArchPackageName("RetroNX", "Retroarch"));
    assert(IsRetroArchPackageName("retroarch", "RetroArch"));
    assert(IsRetroArchPackageName("custom_ra", "RetroArch Emulator"));
    assert(!IsRetroArchPackageName("ftpd", "FTP Server"));
    assert(!IsRetroArchPackageName("edizon", "EdiZon"));

    // "Launch" is offered for an .nro only (SaltyNX's binary is an .elf: NroBadMagic on launch)
    assert(IsLaunchableBinary("/switch/ftpd/ftpd.nro") && IsLaunchableBinary("/switch/A.NRO"));
    assert(!IsLaunchableBinary("/SaltySD/saltynx_core32.elf"));
    assert(!IsLaunchableBinary("none") && !IsLaunchableBinary("") && !IsLaunchableBinary(".nro"));

    // the original Onyx Shell and our fork share their folders: only the original takes the store's package
    assert(IsShellFork("Kefir Shell", "1.0.390", "1.0.400") && IsShellFork("Onyx Shell", "1.0.388", "1.0.386"));
    assert(!IsShellFork("Onyx Shell", "1.0.385", "1.0.386") && !IsShellFork("Onyx Shell", "1.0.386", "1.0.386"));

    // filesize is in KiB: 300 MiB and up go to the SD card, smaller zips stay in memory
    assert(!IsLargeAppstoreDownload(27848));            // a 27 MiB app
    assert(!IsLargeAppstoreDownload(300 * 1024 - 1));
    assert(IsLargeAppstoreDownload(300 * 1024));        // 300 MiB
    assert(IsLargeAppstoreDownload(2 * 1024 * 1024));   // a 2 GiB app (was downloaded to memory and failed near 1 GiB)

    // Test Zip URL resolution
    const std::string base = "https://switch.cdn.fortheusers.org";
    assert(ResolveAppstoreZipUrl("RetroNX", "Retroarch", base) == RETROARCH_NIGHTLY_URL);
    assert(ResolveAppstoreZipUrl("ftpd", "FTP Server", base) == "https://switch.cdn.fortheusers.org/zips/ftpd.zip");
    // a direct url wins over the store layout and over the RetroArch special case
    assert(ResolveAppstoreZipUrl("sm64", "Super Mario 64", base, "https://x.y/sm64.zip") == "https://x.y/sm64.zip");
    assert(ResolveAppstoreZipUrl("RetroNX", "Retroarch", base, "https://x.y/ra.zip") == "https://x.y/ra.zip");

    // Source list: defaults first, then the user file (comments, blanks, CRLF, trailing slash, duplicates)
    auto sources = DefaultSources();
    assert(sources.size() == 2 && sources[0] == SOURCE_FORTHEUSERS && sources[1] == SOURCE_EMURADAR_PORTS);
    AppendSourceList("# my stores\r\n\r\n  https://a.b/store/  # trailing slash\r\nftp://nope\nhttps://a.b/store\nhttp://c.d\n", sources);
    assert(sources.size() == 4);
    assert(sources[2] == "https://a.b/store");
    assert(sources[3] == "http://c.d");
    AppendSourceList(std::string(SOURCE_FORTHEUSERS) + "/", sources); // a default repeated is ignored
    assert(sources.size() == 4);
    AppendSourceList("", sources);
    assert(sources.size() == 4);

    // Switch 2 catalogs: a source that is a catalog file is fetched as is
    assert(RepoUrl(SOURCE_FORTHEUSERS) == std::string(SOURCE_FORTHEUSERS) + "/repo.json");
    assert(RepoUrl(SOURCE_BREWSTORE) == SOURCE_BREWSTORE);
    assert(RepoUrl(SOURCE_CHEESE) == SOURCE_CHEESE);
    assert(RepoUrl(SOURCE_EMURADAR_SWITCH2) == SOURCE_EMURADAR_SWITCH2);

    assert(CatalogTarget("", "ftpd") == "/switch/ftpd");
    assert(CatalogTarget("sdmc:/switch/x/", "ftpd") == "/switch/x");
    assert(CatalogTarget("sdmc:/", "ftpd") == "/");
    assert(CatalogTarget("switch/x", "ftpd") == "/switch/x");
    assert(CatalogTarget("sdmc:/switch/../..", "ftpd").empty());
    assert(IsSafeCatalogName("ftpd") && IsSafeCatalogName("KaiDump.nro"));
    assert(!IsSafeCatalogName("") && !IsSafeCatalogName("..") && !IsSafeCatalogName("a/b") && !IsSafeCatalogName("a\\b") && !IsSafeCatalogName("../x"));

    assert(StripCatalogPrefix("pkg/switch/a.nro", "pkg/") == "switch/a.nro");
    assert(StripCatalogPrefix("other/a.nro", "pkg").empty());
    assert(StripCatalogPrefix("pkgx/a.nro", "pkg").empty());
    assert(StripCatalogPrefix("pkg/dir/", "pkg").empty());
    assert(StripCatalogPrefix("../evil", "").empty());
    assert(StripCatalogPrefix("a/b.txt", "") == "a/b.txt");

    assert(CatalogCategory("Games") == "game" && CatalogCategory("Utilities") == "tool");
    assert(CatalogCategory("Emulators") == "emu" && CatalogCategory("Misc") == "misc");

    const auto apps = ParseCheeseTsv(
        "IZSTORE3\r\n"
        "app\tfoo\tnro\t1.2\tFoo App\tme\tTools\tdoes foo\r\n"
        "repository\thttps://github.com/me/foo\r\n"
        "file\t1024\tabcd\tfoo.nro\r\n"
        "file\t9\tzzzz\tfoo2.nro\r\n"
        "github\thttps://github.com/me/foo/releases/download/v1/foo.nro\r\n"
        "app\tbar\tiza\t1\tBar\tme\tGames\tplatform only\n"
        "github\thttps://x/bar.iza\n"
        "app\tnodl\tnro\t1\tNo DL\tme\tGames\tno link\n");
    assert(apps.size() == 1);
    assert(apps[0].name == "foo" && apps[0].version == "1.2" && apps[0].category == "tool");
    assert(apps[0].binary == "/switch/foo/foo.nro" && apps[0].size == 1024 && apps[0].sha256 == "abcd");
    assert(apps[0].download == "https://github.com/me/foo/releases/download/v1/foo.nro");
    assert(ParseCheeseTsv("{\"packages\":[]}").empty());

    // the same app in two catalogs is listed once, the first source wins
    std::vector<CatalogApp> dup(4);
    dup[0].name = "chromium-nx"; dup[0].title = "Chromium NX";
    dup[1].name = "Chromium-NX"; dup[1].title = "Chromium NX (Switch 2)";   // same name
    dup[2].name = "chocolate-doom"; dup[2].title = "chromium nx";           // same title
    dup[3].name = "kaidump"; dup[3].title = "KaiDump";
    DropDuplicateApps(dup);
    assert(dup.size() == 2 && dup[0].title == "Chromium NX" && dup[1].name == "kaidump");

    // the same file under other names (brewstore "cemu", Cheese "cemu-nx2") is listed once
    std::vector<CatalogApp> same_file(3);
    same_file[0].name = "cemu"; same_file[0].title = "Cemu"; same_file[0].sha256 = "2E3F";
    same_file[1].name = "cemu-nx2"; same_file[1].title = "Cemu-NX2"; same_file[1].sha256 = "2e3f";
    same_file[2].name = "other"; same_file[2].title = "Other";  // no hash: never matches another empty one
    same_file.push_back(same_file[2]); same_file[3].name = "other2"; same_file[3].title = "Other2";
    DropDuplicateApps(same_file);
    assert(same_file.size() == 3 && same_file[0].name == "cemu" && same_file[2].name == "other2");

    // Cheese artwork.bin: header, count, 48-byte name + 96x96 RGBA per app
    assert(ArtworkUrl(SOURCE_CHEESE) == "https://raw.githubusercontent.com/dadadush/switch2-homebrew-catalog/main/catalog/artwork.bin");
    std::string art = "IZART1\n";
    art += char(2);
    for (const char* n : {"foo", "foobar"}) {
        std::string rec(48 + ARTWORK_PIXELS, '\0');
        rec.replace(0, std::strlen(n), n);
        rec[48] = n[3] ? 'B' : 'A'; // first pixel tells the records apart
        art += rec;
    }
    assert(FindArtworkIcon(art, "foo") && FindArtworkIcon(art, "foo")[0] == 'A');
    assert(FindArtworkIcon(art, "foobar") && FindArtworkIcon(art, "foobar")[0] == 'B');
    assert(!FindArtworkIcon(art, "fo") && !FindArtworkIcon(art, "bar"));
    assert(!FindArtworkIcon(art.substr(0, art.size() - 1), "foobar")); // truncated file
    assert(!FindArtworkIcon("IZSTORE3\n", "foo"));

    std::cout << "test_appstore_util passed\n";
    return 0;
}
