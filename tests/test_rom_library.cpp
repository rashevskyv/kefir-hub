// host test for the ROM library's pure part (rom_library.hpp). Run by tests/run.sh.
#include "rom_library.hpp"
#include <cassert>
#include <cstdio>

using namespace sphaira::rom;

int main() {
    // collections file: round trip, tolerant parse
    std::vector<Collection> list{{"snes", "my-snes-set", "My SNES set"}, {"nes", "shooter_nes", "shooter_nes"}};
    const auto text = Format(list);
    assert(text == "snes\tmy-snes-set\tMy SNES set\nnes\tshooter_nes\tshooter_nes\n");
    const auto back = Parse(text + "junk line\r\n\tno-console\npsx\tonly-id\r\n");
    assert(back.size() == 3);
    assert(back[0].console == "snes" && back[0].item == "my-snes-set" && back[0].label == "My SNES set");
    assert(back[2].console == "psx" && back[2].item == "only-id" && back[2].label == "only-id");

    // what the user may paste
    assert(ItemFromInput("shooter_nes") == "shooter_nes");
    assert(ItemFromInput(" https://archive.org/details/shooter_nes/ ") == "shooter_nes");
    assert(ItemFromInput("https://archive.org/download/shooter_nes/Shooterv1.11.nes") == "shooter_nes");
    assert(ItemFromInput("archive.org/metadata/abc") == "abc");

    // which files of an item are content
    assert(IsContent("original", "Unknown", 24592));
    assert(IsContent("original", "ZIP", 1));
    assert(!IsContent("original", "Metadata", 980));
    assert(!IsContent("metadata", "Archive BitTorrent", 1992));
    assert(!IsContent("derivative", "ZIP", 5));
    assert(!IsContent("original", "Unknown", 0));

    // urls and destinations
    assert(MetadataUrl("shooter_nes") == "https://archive.org/metadata/shooter_nes");
    assert(DownloadUrl("abc", "Nintendo - DS.zip") == "https://archive.org/download/abc/Nintendo%20-%20DS.zip");
    assert(DownloadUrl("abc", "sub/dir/game (USA).nes") == "https://archive.org/download/abc/sub/dir/game%20%28USA%29.nes");
    assert(DestPath("nes", "sub/dir/game (USA).nes") == "/roms/nes/game (USA).nes");
    assert(DestPath("psx", "disc.chd") == "/roms/psx/disc.chd");

    // the console table
    assert(std::string{ConsoleName("snes")} == "Nintendo - SNES");
    assert(std::string{ConsoleName("nope")}.empty());
    for (const auto& c : Consoles()) {
        for (const char* p = c.folder; *p; p++) {
            assert((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '-');
        }
        assert(*c.terms);
    }

    // the archive.org search: login-only items are left out; the popular list names the system, wants a set and drops other systems
    {
        const auto popular = SearchQuery("nes", "");
        assert(popular.starts_with("mediatype:software AND NOT access-restricted-item:true AND title:(nes OR famicom OR \"nintendo entertainment system\")"));
        assert(popular.find("title:(roms OR romset OR \"rom set\" OR games OR collection") != std::string::npos);
        assert(popular.find(" OR \"snes\"") != std::string::npos && popular.find(" OR \"gba\"") != std::string::npos);
        assert(popular.find(" OR \"nes\"") == std::string::npos); // not itself
        // a system named inside this one's own name is not excluded
        const auto pocket = SearchQuery("neo-geo-pocket", "");
        assert(pocket.find(" OR \"neo-geo\"") == std::string::npos && pocket.find(" OR \"neo-geo-cd\"") != std::string::npos);
        // typed words: the looser match on title or subject, the words narrow it
        assert(SearchQuery("gc", "mario") == "mediatype:software AND NOT access-restricted-item:true AND (title:(gamecube) OR subject:(gamecube)) AND (mario)");
        assert(SearchQuery("nope", "zelda") == "mediatype:software AND NOT access-restricted-item:true AND (zelda)");
        assert(SearchQuery("nope", "") == "mediatype:software AND NOT access-restricted-item:true");
    }
    const auto url = SearchUrl(SearchQuery("gc", "mario"));
    assert(url.starts_with("https://archive.org/advancedsearch.php?q=mediatype%3Asoftware%20AND%20NOT%20access-restricted-item%3Atrue%20AND%20%28title%3A%28gamecube%29"));
    assert(url.find("&fl%5B%5D=identifier&fl%5B%5D=title&fl%5B%5D=downloads&fl%5B%5D=item_size&fl%5B%5D=publicdate&rows=50&sort%5B%5D=downloads+desc&output=json") != std::string::npos);

    // whole-set archives: which ones are opened, and the page archive.org gives for them
    assert(IsArchiveName("Set.ZIP") && IsArchiveName("a.7z") && IsArchiveName("# - C.rar"));
    assert(!IsArchiveName("game.nes") && !IsArchiveName(".zip") && !IsArchiveName("disc.chd"));
    assert(LookInside("set.zip", 316ull * 1024 * 1024, 500));  // a big archive is a set, whatever the item holds
    assert(LookInside("fds.7z", 6ull * 1024 * 1024, 1));       // a small set in an item of a few archives
    assert(!LookInside("one game.7z", 903704, 1));             // under 1 MB: one game, downloaded as it is
    assert(!LookInside("game.zip", 6ull * 1024 * 1024, 3000)); // a catalogue of many archives: one game each
    assert(LookInside("game.zip", 6ull * 1024 * 1024, 20) && !LookInside("game.zip", 6ull * 1024 * 1024, 21));
    assert(!LookInside("big.chd", 900ull * 1024 * 1024, 1));
    assert(ArchiveListUrl("abc", "Nintendo - DS.zip") == "https://archive.org/download/abc/Nintendo%20-%20DS.zip/");

    const std::string page =
        "<html><table><tr><td><a href=\"/\">parent</a><td><td><td></tr>\n"
        "<tr><td><a href=\"//archive.org/download/N64-Roms-Col/%23%20-%20C.rar/%23%20-%20C%2F1080F.V64\"># - C/1080F.V64</a><td><td>1998-03-25 17:27<td id=\"size\">16777216</tr>\n"
        "<tr><td><a href=\"//archive.org/download/x/a.7z/Tom%20%26%20Jerry~1.32x\">Tom &amp; Jerry~1.32x</a><td><td>1996-12-25 04:32:00<td id=\"size\">2097152</tr>\n"
        "<tr><td><a href=\"//archive.org/download/x/a.7z/folder/\">folder/</a><td><td>1996<td id=\"size\"></tr>\n"
        "<tr><td><a href=\"//archive.org/download/x/a.7z/empty\">empty</a><td><td>1996<td id=\"size\">0</tr>\n"
        "</table></html>";
    const auto rows = ParseArchiveListing(page);
    assert(rows.size() == 2);
    assert(rows[0].name == "# - C/1080F.V64" && rows[0].size == 16777216);
    assert(rows[0].url == "https://archive.org/download/N64-Roms-Col/%23%20-%20C.rar/%23%20-%20C%2F1080F.V64");
    assert(rows[1].name == "Tom & Jerry~1.32x" && rows[1].size == 2097152);
    assert(DestPath("n64", rows[0].name) == "/roms/n64/1080F.V64");
    assert(ParseArchiveListing("").empty() && ParseArchiveListing("<tr><td><a href=\"//a\">broken").empty());
    assert(HtmlUnescape("a &lt;b&gt; &quot;c&quot; &#39;d&#39; &unknown; &") == "a <b> \"c\" 'd' &unknown; &");

    assert(MatchesWords("Super Mario 64 (USA).z64", ""));
    assert(MatchesWords("Super Mario 64 (USA).z64", "mario USA"));
    assert(MatchesWords("Super Mario 64 (USA).z64", "  mario  "));
    assert(!MatchesWords("Super Mario 64 (USA).z64", "mario europe"));

    assert(ThumbName("Roms/Advance Wars (USA) (Rev 1).gba") == "Advance Wars (USA) (Rev 1)");
    assert(ThumbName("Tom & Jerry: The \"Hunt\"?.gba") == "Tom _ Jerry_ The _Hunt__");
    assert(ThumbUrl("gba", "Advance Wars (USA).gba") == "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Game_Boy_Advance/master/Named_Snaps/Advance%20Wars%20%28USA%29.png"
        || ThumbUrl("gba", "Advance Wars (USA).gba").find("Named_Snaps/Advance%20Wars") != std::string::npos);
    assert(ThumbUrl("atari-2600", "a.bin").empty());
    assert(ThumbUrl("ps2", "God Hand (USA).iso").find("Sony_-_PlayStation_2/master/Named_Snaps/God%20Hand") != std::string::npos);
    assert(ThumbRawUrl("ps2", "Named_Boxarts", "God Hand (USA)").find("Sony_-_PlayStation_2/master/Named_Boxarts/God%20Hand") != std::string::npos);
    assert(ThumbTreeUrl("ps2", "Named_Boxarts") == "https://api.github.com/repos/libretro-thumbnails/Sony_-_PlayStation_2/git/trees/master:Named_Boxarts");
    assert(ThumbTreeUrl("atari-2600", "Named_Boxarts").empty());
    const auto tree = ParseThumbTree("{\"tree\":[{\"path\":\"Aladdin (USA).png\",\"mode\":\"100644\"},{\"path\":\"Say \\\"Hi\\\".png\"},{\"path\":\"readme.txt\"}]}");
    assert(tree.size() == 2 && tree[0] == "Aladdin (USA)" && tree[1] == "Say \"Hi\"");

    // a loose name finds its picture
    const std::vector<std::string> names{"Aladdin (Europe)", "Aladdin (USA) (Beta)", "Aladdin (USA)", "Aladdin (Japan)", "Disney's Aladdin (USA)", "Aladdin II (USA)", "Contra III - The Alien Wars (USA)", "Super Mario World (USA)", "Super Mario World 2 - Yoshi's Island (USA)"};
    assert(PickThumb(names, "Aladdin (U).smc") == "Aladdin (USA)");
    assert(PickThumb(names, "Aladdin (E) [!].zip") == "Aladdin (Europe)");
    assert(PickThumb(names, "Aladdin (J).smc") == "Aladdin (Japan)");
    assert(PickThumb(names, "Aladdin.sfc") == "Aladdin (USA)");
    assert(PickThumb({"Disney's Aladdin (USA)"}, "Aladdin (U).smc") == "Disney's Aladdin (USA)");
    assert(PickThumb(names, "Contra 3 (U).smc").empty());
    assert(PickThumb(names, "Contra III - The Alien Wars (U).smc") == "Contra III - The Alien Wars (USA)");
    assert(PickThumb(names, "Super Mario World (U) [!].smc") == "Super Mario World (USA)");
    assert(PickThumb(names, "Nothing Like It (U).smc").empty());
    assert(ThumbDirUrl("snes", "Named_Boxarts") == "https://thumbnails.libretro.com/Nintendo%20-%20Super%20Nintendo%20Entertainment%20System/Named_Boxarts/");
    assert(ThumbDirUrl("atari-2600", "Named_Boxarts").empty());
    const auto parsed = ParseThumbIndex("<a href=\"?C=N;O=D\">Name</a><a href=\"/up/\">x</a><a href=\"Aladdin%20(USA).png\">a</a><a href=\"Tom%20_%20Jerry.png\">b</a>");
    assert(parsed.size() == 2 && parsed[0] == "Aladdin (USA)" && parsed[1] == "Tom _ Jerry");

    // the sort modes of a file list: by name (case aside), by size, by the day it was added; equal keys keep archive.org's order
    {
        std::vector<RemoteFile> files{{"b.iso", "", 30, 200}, {"A.iso", "", 10, 300}, {"c.iso", "", 30, 100}, {"d.iso", "", 20, 0}};
        const auto names_of = [](const std::vector<RemoteFile>& v) { std::string s; for (const auto& f : v) s += f.name + ","; return s; };
        auto v = files;
        SortFiles(v, SortMode::Listed);
        assert(names_of(v) == "b.iso,A.iso,c.iso,d.iso,");
        SortFiles(v, SortMode::Name);
        assert(names_of(v) == "A.iso,b.iso,c.iso,d.iso,");
        v = files;
        SortFiles(v, SortMode::Biggest);
        assert(names_of(v) == "b.iso,c.iso,d.iso,A.iso,");
        v = files;
        SortFiles(v, SortMode::Smallest);
        assert(names_of(v) == "A.iso,d.iso,b.iso,c.iso,");
        v = files;
        SortFiles(v, SortMode::Newest);
        assert(names_of(v) == "A.iso,b.iso,c.iso,d.iso,");
        v = files;
        SortFiles(v, SortMode::Oldest);
        assert(names_of(v) == "d.iso,c.iso,b.iso,A.iso,");
        std::vector<ArchiveEntry> inside{{"z.bin", "", 5}, {"y.bin", "", 9}};
        SortFiles(inside, SortMode::Newest); // an entry has no date: the order stays
        assert(inside[0].name == "z.bin");
        SortFiles(inside, SortMode::Biggest);
        assert(inside[0].name == "y.bin");
    }

    {
        std::vector<SearchHit> hits{{"a", "Zelda", 9, 300, "2020-01-01T00:00:00Z"}, {"b", "alpha", 5, 100, "2022-05-05T00:00:00Z"}, {"c", "Mario", 1, 200, ""}};
        const auto ids = [](const std::vector<SearchHit>& v) { std::string s; for (const auto& h : v) s += h.identifier; return s; };
        auto v = hits;
        SortHits(v, SortMode::Listed);
        assert(ids(v) == "abc");
        SortHits(v, SortMode::Name);
        assert(ids(v) == "bca");
        v = hits;
        SortHits(v, SortMode::Biggest);
        assert(ids(v) == "acb");
        v = hits;
        SortHits(v, SortMode::Newest);
        assert(ids(v) == "bac");
        v = hits;
        SortHits(v, SortMode::Oldest);
        assert(ids(v) == "cab");
    }

    std::puts("test_rom_library: ok");
    return 0;
}
