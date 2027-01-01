#include "folder_sync.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace sphaira::folder_sync;

    // the link of the screenshot's repo
    const auto e = ParseLink("https://github.com/rashevskyv/ZeldaWW-HD-Ukrainian-translation/tree/main/files/content");
    assert(e && e->repo == "rashevskyv/ZeldaWW-HD-Ukrainian-translation" && e->branch == "main");
    assert(e->remote_dir == "files/content" && e->name == "ZeldaWW-HD-Ukrainian-translation" && e->local_dir == "/switch/content");
    const auto whole = ParseLink(" github.com/a/b/ ");
    assert(whole && whole->repo == "a/b" && whole->remote_dir.empty() && whole->name == "b" && whole->branch == "main");
    assert(ParseLink("a/b")->repo == "a/b");
    assert(!ParseLink("https://github.com/a"));
    assert(!ParseLink("https://github.com/a/b/blob/main/x.txt"));
    assert(!ParseLink("https://github.com/a/b/releases/tag/v1"));
    assert(!ParseLink("https://github.com/a/b/tree/main/../x"));
    assert(!ParseLink("https://evil.com:80/a/b"));

    // paths from the card file and from the repo stay inside their folder
    assert(CleanLocalDir("sdmc:/switch/wwhd/Mods/picoripi-ua/content") == "/switch/wwhd/Mods/picoripi-ua/content");
    assert(CleanLocalDir("/switch/x/") == "/switch/x");
    assert(CleanLocalDir("switch//x") == "/switch/x");
    // the console's own folders are refused in any letter case; a deeper folder of that name is fine
    assert(CleanLocalDir("/Nintendo/Contents").empty() && CleanLocalDir("sdmc:/emuMMC").empty() && CleanLocalDir("/BOOTLOADER/res").empty());
    assert(CleanLocalDir("/Nintendo./x").empty() && CleanLocalDir("/emuMMC /x").empty() && CleanLocalDir("/NINTEN~1/x").empty());
    assert(CleanLocalDir("/switch/bootloader") == "/switch/bootloader" && CleanLocalDir("/nintendo2") == "/nintendo2");
    assert(CleanLocalDir("/switch/../x").empty() && CleanLocalDir("/").empty() && CleanLocalDir("").empty());
    assert(SafeRelPath("a/b.txt") && !SafeRelPath("../a") && !SafeRelPath("a/../b") && !SafeRelPath("a\\b") && !SafeRelPath(""));

    // the URLs: a Cyrillic or spaced path is encoded; the file is pinned to the commit
    assert(UrlEncodePath("a b/ї.txt") == "a%20b/%D1%97.txt");
    assert(CommitsUrl(*e) == "https://api.github.com/repos/rashevskyv/ZeldaWW-HD-Ukrainian-translation/commits?per_page=1&sha=main&path=files/content");
    assert(RawUrl(*e, "abc", "files/content/x y.bin") == "https://raw.githubusercontent.com/rashevskyv/ZeldaWW-HD-Ukrainian-translation/abc/files/content/x%20y.bin");

    // the plan: new + changed + missing on the card are fetched; a file the last sync wrote and the repo dropped is removed
    const std::vector<TreeFile> tree{{"files/content/a.bin", "s1"}, {"files/content/d/b.bin", "s2"}, {"files/content/c.bin", "s3"},
                                     {"files/other/z.bin", "s9"}, {"files/content/../evil", "sx"}};
    const Manifest old{{"a.bin", "s1"}, {"d/b.bin", "OLD"}, {"gone.bin", "s0"}, {"c.bin", "s3"}};
    const auto plan = MakePlan(tree, "files/content", old, [](const std::string& rel) { return rel != "c.bin"; });
    assert(plan.fetch.size() == 2 && plan.fetch[0].path == "d/b.bin" && plan.fetch[1].path == "c.bin");
    assert(plan.remove.size() == 1 && plan.remove[0] == "gone.bin");
    assert(plan.next.size() == 3 && plan.next.at("d/b.bin") == "s2");
    // nothing changed: nothing to do; a user's own file (not in the manifest) is never listed
    const auto same = MakePlan(tree, "files/content", plan.next, [](const std::string&) { return true; });
    assert(same.fetch.empty() && same.remove.empty());

    // git's header of a blob: the size in decimal and a zero byte
    assert(BlobHeader(59) == std::string("blob 59\0", 8) && BlobHeader(0) == std::string("blob 0\0", 7));
    // the size is compared first: a file of another size, no file or an answer without a size is never hashed
    int hashed = 0;
    const auto hash_s1 = [&hashed] { hashed++; return std::string("s1"); };
    assert(!SameBlob({"a", "s1", 10}, 11, hash_s1) && !SameBlob({"a", "s1", 10}, -1, hash_s1) && !SameBlob({"a", "s1"}, -1, hash_s1));
    assert(hashed == 0);
    assert(SameBlob({"a", "s1", 10}, 10, hash_s1) && !SameBlob({"a", "s2", 10}, 10, hash_s1) && hashed == 2);
    assert(!SameBlob({"a", "s1", 10}, 10, [] { return std::string{}; })); // it could not be read

    // an unpacked archive and no manifest: every file is in the plan with its size, so it can be compared with the card
    const std::vector<TreeFile> sized{{"m/1", "s1", 10}, {"m/2", "s2", 20}, {"m/3", "s3", 30}};
    const auto on_card = [](const std::string&) { return true; };
    const auto first = MakePlan(sized, "m", {}, on_card);
    assert(first.fetch.size() == 3 && first.fetch[0].size == 10 && first.fetch[2].size == 30);

    // a sync that stopped after one file: that file is not fetched again. The old files it did not reach stay known:
    // a changed one is fetched, one that the repo dropped is still removed
    const Manifest before{{"2", "OLD"}, {"gone", "s0"}};
    const auto stopped = StoppedManifest(before, MakePlan(sized, "m", before, on_card), 1);
    assert((stopped == Manifest{{"1", "s1"}, {"2", "OLD"}, {"gone", "s0"}}));
    const auto rest = MakePlan(sized, "m", stopped, on_card);
    assert(rest.fetch.size() == 2 && rest.fetch[0].path == "2" && rest.fetch[1].path == "3");
    assert(rest.remove == std::vector<std::string>{"gone"});
    assert(StoppedManifest(before, rest, 0) == before && StoppedManifest(stopped, rest, 2).at("3") == "s3");

    // the whole repo
    const auto root = MakePlan({{"x", "1"}}, "", {}, [](const std::string&) { return false; });
    assert(root.fetch.size() == 1);

    // the list file keeps the shape of the screenshot and quotes survive
    Entry q{"a\"b", "o/r", "main", "files/content", "/switch/x"};
    assert(EntriesToJson({q}).find("\"name\": \"a\\\"b\"") != std::string::npos);
    assert(ManifestToJson("c1", {{"d/b.bin", "s2"}}).find("\"d/b.bin\": \"s2\"") != std::string::npos);
    assert(StateName(*e).find('/') == std::string::npos);
    // the same repo for two local folders: two manifests; the old name has no local folder
    Entry e2 = *e;
    e2.local_dir = "/switch/other";
    assert(StateName(*e) != StateName(e2) && LegacyStateName(*e) == LegacyStateName(e2));
    // names that PathSafeName makes equal still differ; a long name is cut to fit a FAT file name
    Entry e3 = *e, e4 = *e;
    e3.local_dir = "/switch/a.b";
    e4.local_dir = "/switch/a b";
    assert(StateName(e3) != StateName(e4));
    e3.local_dir = "/" + std::string(250, 'x');
    assert(StateName(e3).size() <= 140);
    // a mod's file adds its folder once; a second copy of the mod changes nothing, the user's name stays
    std::vector<Entry> list{q};
    assert(!AddNew(list, {"other name", "o/r", "dev", "files/content", "/switch/x"}));
    assert(AddNew(list, {"b", "o/r", "main", "files/content", "/switch/y"}) && list.size() == 2 && list[0].name == "a\"b");
    // FAT and GitHub names ignore the letter case, a path in git does not
    assert(!AddNew(list, {"c", "O/R", "main", "files/content", "/Switch/Y"}));
    assert(AddNew(list, {"c", "o/r", "main", "Files/content", "/switch/y"}));
    for (const auto* link : {"https://github.com/a/b", "https://github.com/a/b/tree/dev", "https://github.com/a/b/tree/main/files/x"}) {
        assert(EntryLink(*ParseLink(link)) == link);
    }
    std::cout << "ok\n";
}
