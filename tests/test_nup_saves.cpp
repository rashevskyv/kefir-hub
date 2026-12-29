#include "nup_saves.hpp"
#include "path_util.hpp"

#include <cstdio>
#include <set>

static int g_checks = 0;

#define CHECK(expr)                                                           \
    do {                                                                      \
        ++g_checks;                                                           \
        if (!(expr)) {                                                        \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);       \
            return 1;                                                         \
        }                                                                     \
    } while (0)

using namespace sphaira::nup_saves;

// a card with these folders; names match without case, as on the SD
struct Card {
    std::vector<std::string> folders;
    std::vector<std::string> operator()(const std::string& folder) const {
        const auto in = sphaira::nup_launch::FolderKey(folder) + "/";
        std::vector<std::string> out;
        std::set<std::string> seen;
        for (const auto& f : folders) {
            if (!sphaira::nup_launch::FolderKey(f).starts_with(in)) continue;
            const auto name = f.substr(in.size(), f.find('/', in.size()) - in.size());
            if (seen.insert(name).second) out.push_back(name);
        }
        return out;
    }
};

static const Place* At(const std::vector<Place>& places, const std::string& path) {
    for (const auto& p : places) {
        if (p.path == path) return &p;
    }
    return nullptr;
}

int main() {
    // the user folder is the id with the high half first
    uint64_t uid[2]{0x1122334455667788, 0x99aabbccddeeff00};
    CHECK(UserFolder(uid) == "99aabbccddeeff001122334455667788");
    uint64_t back[2]{};
    CHECK(ParseUserFolder("99AABBCCDDEEFF001122334455667788", back) && back[0] == uid[0] && back[1] == uid[1]);
    CHECK(!ParseUserFolder("99aabbccddeeff00112233445566778", back));
    CHECK(!ParseUserFolder("99aabbccddeeff00112233445566778x", back));
    CHECK(!ParseUserFolder("00000000000000000000000000000000", back)); // no user: not a save of anybody

    const std::string user = UserFolder(uid);
    const Card card{{
        // NX2 Flow, full id, lower case
        "/nx2-flow/0400f2c0115b6001/save", "/nx2-flow/0400f2c0115b6001/saves/Second run", "/nx2-flow/0400f2c0115b6001/cache/0000",
        "/nx2-flow/0400f2c0115b6001/lfs-save/" + user, "/nx2-flow/0400f2c0115b6001/lfs-save/device",
        "/nx2-flow/0400f2c0115b6001/lfs-saves/two/" + user, "/nx2-flow/0400f2c0115b6001/save-backups/2026",
        "/nx2-flow/0400f2c0115b6001/lfs-save/notes",
        // N Launcher, with the backup it makes itself
        "/switch/n-launcher/0400f2c0115b6001/lfs-save/" + user, "/switch/n-launcher/0400f2c0115b6001/lfs-save.bak/" + user,
        // BreRun: the id without the program number, upper case
        "/switch/nx2-brerun/contents/0400F2C0115B6000/saves/direct/slot-2",
        "/switch/nx2-brerun/contents/0400F2C0115B6000/saves/direct/slot-10",
        "/switch/nx2-brerun/contents/0400F2C0115B6000/saves/slot-1/" + user,
        "/switch/nx2-brerun/contents/0400F2C0115B6000/saves/slot-1/device",
        "/switch/nx2-brerun/contents/0400F2C0115B6000/backups/slot-1/x", "/switch/nx2-brerun/contents/0400F2C0115B6000/cache/0000",
        "/iz2s/modules/nx2-brerun/contents/0400F2C0115B6000/saves/direct/slot-1",
        "/switch/nx2-brerun/nup-0400F2C0115B6001/save",
        // another game
        "/nx2-flow/0100f2c0115b6000/save",
    }};
    const auto all = Find(0x0400F2C0115B6001, card);
    CHECK(all.size() == 11);
    const std::string flow = "/nx2-flow/0400F2C0115B6001", br = "/switch/nx2-brerun/contents/0400F2C0115B6000/saves";
    CHECK(At(all, flow + "/save") && At(all, flow + "/save")->kind == Kind::Flat && At(all, flow + "/save")->slot.empty());
    CHECK(At(all, flow + "/saves/Second run") && At(all, flow + "/saves/Second run")->slot == "Second run");
    const auto* mine = At(all, flow + "/lfs-save/" + user);
    CHECK(mine && mine->kind == Kind::User && mine->uid[0] == uid[0] && mine->uid[1] == uid[1] && mine->launcher == "NX2 Flow");
    CHECK(At(all, flow + "/lfs-save/device") && At(all, flow + "/lfs-save/device")->kind == Kind::Device);
    CHECK(At(all, flow + "/lfs-saves/two/" + user) && At(all, flow + "/lfs-saves/two/" + user)->slot == "two");
    CHECK(!At(all, flow + "/lfs-save/notes"));
    CHECK(At(all, "/switch/n-launcher/0400F2C0115B6001/lfs-save/" + user));
    CHECK(At(all, br + "/direct/slot-2") && At(all, br + "/direct/slot-2")->slot == "2" && !At(all, br + "/direct/slot-2")->old);
    CHECK(!At(all, br + "/direct/slot-10"));
    CHECK(At(all, br + "/slot-1/" + user) && At(all, br + "/slot-1/device"));
    CHECK(At(all, "/iz2s/modules/nx2-brerun/contents/0400F2C0115B6000/saves/direct/slot-1"));
    CHECK(At(all, "/switch/nx2-brerun/nup-0400F2C0115B6001/save") && At(all, "/switch/nx2-brerun/nup-0400F2C0115B6001/save")->old);
    CHECK(Find(0x0100000000001000, card).empty());

    CHECK(BreRunDirectSlot("") == "1");
    CHECK(BreRunDirectSlot("language = en\r\ndirect_slot = 3\r\n") == "3");
    CHECK(BreRunDirectSlot("direct_slot=3\ndirect_slot = 5 # the last one counts") == "5");
    CHECK(BreRunDirectSlot("direct_slot=12") == "1" && BreRunDirectSlot("direct_slots=4") == "1");

    // where a launcher will look for a save that is not there yet
    CHECK(DefaultPlace("NX2 Flow", "/f", "", false, false, uid).path == "/f/save");
    CHECK(DefaultPlace("NX2 Flow", "/f", "save=two\n", false, false, uid).path == "/f/saves/two");
    CHECK(DefaultPlace("NX2 Flow", "/f", "save=../x\n", false, false, uid).path == "/f/save");
    CHECK(DefaultPlace("NX2 Flow", "/f", "start=layered\n", false, false, uid).path == "/f/lfs-save/" + user);
    CHECK(DefaultPlace("NX2 Flow", "/f", "start=layered\nsave=two\n", false, true, uid).path == "/f/lfs-saves/two/device");
    CHECK(DefaultPlace("N Launcher", "/n", "", true, false, uid).path == "/n/lfs-save/" + user); // a Switch 1 dump
    CHECK(DefaultPlace("N Launcher", "/n", "", false, false, uid).path == "/n/save");
    CHECK(DefaultPlace("N Launcher", "/n", "force_lfs=1", false, true, uid).kind == Kind::Device);
    CHECK(BreRunHomes(0x0400F2C0115B6001)[0] == "/switch/nx2-brerun/contents/0400F2C0115B6000");
    CHECK(DefaultPlace("BreRun", "/b", "direct_slot = 4", true, false, uid).path == "/b/saves/direct/slot-4");

    // the numbers of the NACP
    std::vector<uint8_t> nacp(0x4000);
    const auto put = [&](size_t at, uint64_t v) { for (int i = 0; i < 8; i++) nacp[at + i] = uint8_t(v >> i * 8); };
    put(0x3078, 0x0100F2C0115B6000);
    put(0x3080, 0x700000);
    put(0x3088, 0x100000);
    const auto rules = ReadRules(nacp);
    CHECK(rules.known && rules.owner == 0x0100F2C0115B6000 && rules.user_size == 0x700000 && rules.user_journal == 0x100000 && !rules.device_size);
    CHECK(!ReadRules({nacp.data(), 0x3070}).known); // a NUP can hold a cut NACP: nothing is made up from it

    // a Switch 1 game keeps its id, so the backup fits the installed game
    CHECK(SaveTitle(0x0100F2C0115B6000, rules) == 0x0100F2C0115B6000);
    CHECK(SaveTitle(0x0400F2C0115B6001, rules) == 0x0400F2C0115B6000);
    CHECK(SaveTitle(0x0400F2C0115B6001, {}) == 0x0400F2C0115B6001);

    SaveRules device_only{.known = true, .device_size = 0x100000};
    CHECK(IsDevice({.kind = Kind::Flat}, device_only) && !IsDevice({.kind = Kind::Flat}, rules) && !IsDevice({.kind = Kind::Flat}, {}));
    CHECK(IsDevice({.kind = Kind::Device}, rules) && !IsDevice({.kind = Kind::User}, device_only));

    const uint64_t files[]{1, 0x4000, 0x4001};
    CHECK(DataSize(0x700000, files) == 0x700000 && DataSize(0x4000, files) == 0x10000 && DataSize(0x4000, {}) == 0x4000);
    CHECK(IsLauncherFile(".brerun-donor-0100F2C0115B6000-result.tsv") && !IsLauncherFile("progress.sav"));

    // the names in the archive: the same for a save of the console and for a folder on the card
    using sphaira::path::BelowRoot;
    CHECK(BelowRoot("/slot_00/progress.sav", "/") == "slot_00/progress.sav" && BelowRoot("/", "/").empty());
    CHECK(BelowRoot("/nx2-flow/x/save/slot_00/progress.sav", "/nx2-flow/x/save") == "slot_00/progress.sav");
    CHECK(BelowRoot("/nx2-flow/x/save", "/nx2-flow/x/save").empty());
    CHECK(BelowRoot("ums0:/slot_00", "ums0:") == "slot_00");

    std::printf("test_nup_saves: %d checks passed\n", g_checks);
    return 0;
}
