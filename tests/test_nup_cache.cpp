#include "nup_cache.hpp"

#include <cstdio>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

using namespace sphaira::nup;

static Node File(const char* name, uint64_t size, uint8_t tag) {
    Node n{name, false};
    n.size = size;
    n.sha.fill(tag);
    return n;
}

static Node SampleRoot() {
    Node root{"", true};
    Node exefs{"exefs", true};
    exefs.children.push_back(File("main", 100, 1));
    exefs.children.push_back(File("main.npdm", 0, 2));
    Node romfs{"romfs", true};
    Node data{"data dir", true};
    data.children.push_back(File("a b.bin", 33, 3));
    data.children.push_back(Node{"empty", true});
    romfs.children.push_back(std::move(data));
    romfs.children.push_back(File("z.txt", 17, 4));
    root.children.push_back(std::move(exefs));
    root.children.push_back(std::move(romfs));
    return root;
}

int main() {
    const auto root = SampleRoot();
    const auto text = FormatTree(root);

    // round trip keeps names (with spaces), order, sizes and hashes.
    Node back;
    CHECK(ParseTree(text, back));
    CHECK(FormatTree(back) == text);
    CHECK(back.children.size() == 2);
    CHECK(back.children[1].children[0].name == "data dir");
    CHECK(back.children[1].children[0].children[0].name == "a b.bin");
    CHECK(back.children[1].children[0].children[0].sha[31] == 3);
    CHECK(back.children[1].children[0].children[1].dir);
    CHECK(back.children[1].children[1].size == 17);

    // the parsed tree plans to the same layout as the original.
    std::vector<Package> a(1), b(1);
    a[0].root = root;
    b[0].root = back;
    const auto la = Plan(a), lb = Plan(b);
    CHECK(la.file_size == lb.file_size);
    CHECK(la.files.size() == lb.files.size());
    for (size_t i = 0; i < la.files.size(); i++) {
        CHECK(la.files[i]->offset == lb.files[i]->offset);
    }

    // broken lines are refused.
    Node bad;
    CHECK(!ParseTree("D 2 deep\n", bad));
    CHECK(!ParseTree("F 1 12 abcd name\n", bad));
    CHECK(!ParseTree("X 1 name\n", bad));
    CHECK(!ParseTree("F 1 5 " + std::string(64, '0') + " f\nD 2 under_a_file\n", bad));
    CHECK(ParseTree("", bad) && bad.children.empty());

    // offset lookup: the data files only, padding and the empty file give -1.
    const auto files = DataFiles(la);
    CHECK(files.size() == 3);
    const auto size = la.file_size;
    // main (100 bytes) ends unaligned: 12 bytes of padding before the next file.
    CHECK(FindAt(files, files[0]->offset, size).index == 0);
    CHECK(FindAt(files, files[0]->offset, size).len == 100);
    CHECK(FindAt(files, files[0]->offset + 99, size).len == 1);
    const auto pad = FindAt(files, files[0]->offset + 100, size);
    CHECK(pad.index == -1);
    CHECK(pad.len == files[1]->offset - files[0]->offset - 100);
    CHECK(pad.len == 12);
    CHECK(FindAt(files, files[1]->offset + 5, size).index == 1);
    CHECK(FindAt(files, files[2]->offset + 16, size).index == 2);
    // past the last file: padding to the end of the archive.
    const auto tail = FindAt(files, files[2]->offset + 17, size);
    CHECK(tail.index == -1);
    CHECK(tail.len == size - files[2]->offset - 17);

    // progress of a part: finished files survive a stop; a line cut by the stop is dropped.
    std::string part;
    DoneFile main_file{100, {}};
    main_file.sha.fill(0xab);
    FormatDone("exefs/main", main_file, part);
    FormatDone("romfs/dir/name with space.bin", DoneFile{0, {}}, part);
    const auto whole = ParseDone(part);
    CHECK(whole.size() == 2);
    CHECK(whole.at("exefs/main").size == 100 && whole.at("exefs/main").sha == main_file.sha);
    CHECK(whole.at("romfs/dir/name with space.bin").size == 0);
    const auto cut = ParseDone(part.substr(0, part.size() - 5));
    CHECK(cut.size() == 1 && cut.count("exefs/main"));
    CHECK(ParseDone("12 zz\n5\n\n").empty());
    CHECK(ParseDone("").empty());

    // a refusal: nothing came out, or a base gave its data without its code. A base with code
    // and no data is whole (its data is in the update).
    const Node nothing{"", true};
    Node code{"", true}, romfs_only{"", true};
    code.children.push_back(root.children[0]);
    romfs_only.children.push_back(root.children[1]);
    CHECK(Refused(nothing, Kind_Base) && Refused(nothing, Kind_Update) && Refused(nothing, Kind_Addon));
    CHECK(Refused(romfs_only, Kind_Base) && !Refused(romfs_only, Kind_Addon));
    CHECK(!Refused(code, Kind_Base) && !Refused(code, Kind_Update) && Refused(code, Kind_Addon));
    CHECK(!Refused(root, Kind_Base));

    std::printf("test_nup_cache: %d checks ok\n", g_checks);
    return 0;
}
