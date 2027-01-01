#include "kaihen_update.hpp"
#include "auto_update.hpp"

#include <cstdio>
#include <map>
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

// only sdcard/ files land on the card; hbmenu moves aside when the Hub is hbmenu; no way out of the card root
static int test_map_entry() {
    using kaihen_update::ParseRepo;
    CHECK(ParseRepo("https://github.com/SeanHeuc/kaihen") == "SeanHeuc/kaihen");
    CHECK(ParseRepo("github.com/a/b.git") == "a/b");
    CHECK(ParseRepo(" https://github.com/a/b/releases/tag/1 ") == "a/b");
    CHECK(ParseRepo("a/b\n") == "a/b");
    CHECK(!ParseRepo("https://example.com/a/b"));
    CHECK(!ParseRepo("https://github.com/a"));
    CHECK(!ParseRepo("a/b/c"));
    CHECK(!ParseRepo("a/.."));
    CHECK(!ParseRepo("a/b?x=1"));

    const auto forks = kaihen_update::ParseForks("a/b\tMine\r\nbroken\nc/d\n");
    CHECK(forks.size() == 2 && forks[0].repo == "a/b" && forks[0].description == "Mine");
    CHECK(forks[1].repo == "c/d" && forks[1].description.empty());
    CHECK(kaihen_update::SkipKey(kaihen_update::REPO, "1") == "1");
    CHECK(kaihen_update::SkipKey("a/b", "1") == "a/b@1");

    using kaihen_update::MapEntry;
    CHECK(MapEntry("sdcard/kaihen/bin/hen/main", false) == "/kaihen/bin/hen/main");
    CHECK(MapEntry("sdcard/switch/ounceshell/ounceshell.nro", true) == "/switch/ounceshell/ounceshell.nro");
    CHECK(MapEntry("sdcard/hbmenu.nro", false) == "/hbmenu.nro");
    CHECK(MapEntry("sdcard/hbmenu.nro", true) == "/switch/hbmenu.nro");
    CHECK(!MapEntry("bootstrap.bin", false));
    CHECK(!MapEntry("licenses/libnx-ISC.txt", false));
    CHECK(!MapEntry("sdcard/", false));
    CHECK(!MapEntry("sdcard/kaihen/", false));
    CHECK(!MapEntry("sdcard/../x", false));
    CHECK(!MapEntry("sdcard/a/../../x", false));
    CHECK(!MapEntry("sdcard/a/..", false));
    CHECK(!MapEntry("sdcard\\..\\x", false));
    CHECK(MapEntry("sdcard/a..b/c", false) == "/a..b/c");
    return 0;
}

static int test_sha256_from_body() {
    const std::string sha = "352ab7668b3bea2aa096718bc9aef687880dcddac31ca634b1229c5d6559d1be";
    CHECK(kaihen_update::Sha256FromBody("notes\n\nSHA-256: " + sha + "\n") == sha);
    CHECK(kaihen_update::Sha256FromBody("SHA-256: `352AB7668B3BEA2AA096718BC9AEF687880DCDDAC31CA634B1229C5D6559D1BE`") == sha);
    CHECK(kaihen_update::Sha256FromBody("SHA-256: 352ab7").empty());
    CHECK(kaihen_update::Sha256FromBody("no hash here").empty());
    return 0;
}

// kaiHEN's notes: product heading, the boilerplate from **Warning:** on dropped, unknown installed = target only
static int test_kaihen_notes() {
    const std::vector<auto_update::ReleaseNote> releases = {
        { .tag = "20261201.1", .body = "FS handle for plugins.\n\n- protocol 14\n\n**Warning:** work in progress\n\nSHA-256: abc" },
        { .tag = "20261201", .body = "Settings file.\n\n**Warning:** work in progress" },
        { .tag = "20261128.1", .body = "Hang fix." },
    };
    const auto text = auto_update::ReleaseNotesBetween(releases, "20261128.1", "20261201.1", "kaiHEN");
    CHECK(text.find("# kaiHEN 20261201.1\n") == 0);
    CHECK(text.find("# kaiHEN 20261201\n") != std::string::npos);
    CHECK(text.find("protocol 14") != std::string::npos);
    CHECK(text.find("Warning") == std::string::npos);
    CHECK(text.find("SHA-256") == std::string::npos);
    CHECK(text.find("Hang fix") == std::string::npos);
    const auto unknown = auto_update::ReleaseNotesBetween(releases, "?", "20261201.1", "kaiHEN");
    CHECK(unknown.find("# kaiHEN 20261201.1\n") == 0);
    CHECK(unknown.find("Settings file") == std::string::npos);
    return 0;
}

// dates came before 1.0.0
static int test_release_order() {
    using version::IsNewerRelease;
    CHECK(auto_update::ReleaseNotesBetween(std::vector<auto_update::ReleaseNote>{{ .tag = "1.0.0", .body = "Reload." }},
        "20261201.1", "1.0.0", "kaiHEN").find("Reload.") != std::string::npos);
    CHECK(IsNewerRelease("20261201", "20261201.1"));
    CHECK(IsNewerRelease("20261201.1", "1.0.0"));
    CHECK(!IsNewerRelease("1.0.0", "20261201.1"));
    CHECK(IsNewerRelease("1.0.0", "1.0.1"));
    CHECK(!IsNewerRelease("1.0.0", "1.0.0"));
    CHECK(!IsNewerRelease("?", "1.0.0"));
    return 0;
}

// the nx2-flow fork: its zip names the kaiHEN it is for; only its two files land; "up to date" needs the marker and the card to agree
static int test_fork() {
    using namespace kaihen_update;
    CHECK(ForkVersion("kaihen-nx2-fork-20261208.1.zip") == "20261208.1");
    CHECK(ForkVersion("kaihen-nx2-fork-.zip").empty());
    CHECK(ForkVersion("kaihen-nx2-fork-1/../x.zip").empty());
    CHECK(ForkVersion("nx2-flow-0.9.1.zip").empty());
    CHECK(ForkVersion("kaihen-nx2-fork-20261208.1.nro").empty());
    CHECK(ForkBaseUrl("20261208.1") == "https://github.com/SeanHeuc/kaihen/releases/download/20261208.1/kaiHEN-20261208.1.zip");

    CHECK(MapForkEntry("sdcard/kaihen/bin/hen/main") == "/kaihen/bin/hen/main");
    CHECK(MapForkEntry("sdcard/kaihen/bin/ro/main") == "/kaihen/bin/ro/main");
    CHECK(!MapForkEntry("sdcard/kaihen/bin/game/main"));
    CHECK(!MapForkEntry("sdcard/hbmenu.nro"));
    CHECK(!MapForkEntry("README.txt"));

    CHECK(ForkUpToDate("20261208.1", "20261208.1", "20261208.1"));
    CHECK(!ForkUpToDate("", "20261208.1", "20261208.1"));           // another build was put on the card since
    CHECK(!ForkUpToDate("20261208.1", "20261201.1", "20261208.1")); // an older kaiHEN replaced it
    CHECK(ForkUpToDate("20261208.1", "20261219.1", "20261208.1"));  // a newer kaiHEN is on the card: no downgrade
    CHECK(ForkUpToDate("", "20261219.1", "20261208.1"));
    CHECK(!ForkUpToDate("20261208.1", "20261219.1", "20261219.1")); // the fork for that kaiHEN is out
    CHECK(!ForkUpToDate("20261208.1", "?", "20261208.1"));          // the card's version is not known
    CHECK(!ForkUpToDate("20261208.1", "20261208.1", "20261219.1")); // a newer fork
    CHECK(!ForkUpToDate("20261208.1", "20261208.1", ""));
    CHECK(ParseRepo(FORK_REPO) == FORK_REPO);
    return 0;
}

// 1.0.0 renamed the release zip and does not write "hen_reload"; GitHub's asset digest is the hash check
static int test_release_1_0_0() {
    using namespace kaihen_update;
    CHECK(IsReleaseZip("kaiHEN-20261201.1.zip"));
    CHECK(IsReleaseZip("kaihen_1_0_0.zip"));
    CHECK(IsReleaseZip("kaiHEN-20261227.chlorine.zip"));
    CHECK(!IsReleaseZip("kaihen-nx2-fork-20261208.1.zip"));
    CHECK(!IsReleaseZip("libkaihen-1.0.0.pkg.tar.zst"));
    CHECK(!IsReleaseZip("kaihen.zip"));
    CHECK(!IsReleaseZip("sdcard.zip"));
    CHECK(ForkBaseUrl("1.0.0") == "https://github.com/SeanHeuc/kaihen/releases/download/1.0.0/kaihen_1_0_0.zip");

    const std::string hex(64, 'A');
    CHECK(Sha256FromDigest("sha256:" + hex) == std::string(64, 'a'));
    CHECK(Sha256FromDigest("sha512:" + hex).empty());
    CHECK(Sha256FromDigest("sha256:abc").empty());
    CHECK(Sha256FromDigest("").empty());

    CHECK(CardCanReload("1.0.0", -1));
    CHECK(CardCanReload("1.1.0", -1));
    CHECK(!CardCanReload("20261201.1", -1));
    CHECK(CardCanReload("20261201.1", 1));
    CHECK(!CardCanReload("1.0.0", 2));
    CHECK(!CardCanReload("?", -1));
    return 0;
}

// a swap either puts every staged file in place or leaves the card as it was
static int test_swap() {
    using Card = std::map<std::string, std::string>;
    const std::vector<std::string> targets{"/a", "/b", "/c"};
    const Card before{{"/a", "old a"}, {"/c", "old c"}, {"/s/a", "new a"}, {"/s/b", "new b"}, {"/s/c", "new c"}};
    for (int fail_at = 0; fail_at <= 5; ++fail_at) { // the swap is 5 moves: a->o, s/a, s/b, c->o, s/c
        Card card = before;
        int moves = 0;
        const bool ok = kaihen_update::SwapIn(targets, "/s", "/o",
            [&card](const std::string& p) { return card.contains(p); },
            [&card, &moves, fail_at](const std::string& from, const std::string& to) {
                if (moves++ == fail_at || !card.contains(from) || card.contains(to)) {
                    return false;
                }
                card[to] = card[from];
                card.erase(from);
                return true;
            });
        CHECK(ok == (fail_at == 5));
        if (ok) {
            CHECK((card == Card{{"/a", "new a"}, {"/b", "new b"}, {"/c", "new c"}, {"/o/a", "old a"}, {"/o/c", "old c"}}));
        } else {
            CHECK(card == before);
        }
    }
    // cut short: /a is only in the old folder, /c has both (the new one stays)
    Card card{{"/o/a", "only copy"}, {"/c", "new c"}, {"/o/c", "old c"}};
    CHECK(kaihen_update::PutBack(targets, "/o",
        [&card](const std::string& p) { return card.contains(p); },
        [&card](const std::string& from, const std::string& to) {
            card[to] = card[from];
            card.erase(from);
            return true;
        }));
    CHECK((card == Card{{"/a", "only copy"}, {"/c", "new c"}, {"/o/c", "old c"}}));
    return 0;
}

int main() {
    if (test_swap() || test_map_entry() || test_sha256_from_body() || test_kaihen_notes() || test_release_order() || test_fork() ||
        test_release_1_0_0()) {
        return 1;
    }
    std::printf("test_kaihen_update: %d checks passed\n", g_checks);
    return 0;
}
