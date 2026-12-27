// Host test for sphaira/include/homebrew_autosort.hpp

#include "homebrew_autosort.hpp"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>

using namespace sphaira;
using namespace sphaira::hb_autosort;
using hb_folders::CreateFolder;
using hb_folders::FindFolder;
using hb_folders::FoldersOf;

namespace {

const NameOf UK = [](std::string_view key) -> std::string {
    return key == "tool" ? "Інструменти" : key == "game" ? "Ігри" : key == "emulator" ? "Емулятори" : "Порти";
};
const auto NO_STAR = [](const std::string&) { return false; };

auto Plan_(const Store& s, const std::vector<App>& apps, Mode mode = Mode::Auto, uint32_t cwd = ROOT) -> Plan {
    return MakePlan(s, apps, mode, cwd, UK, NO_STAR);
}

auto Paths(const Plan& p) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (const auto& m : p.moves) {
        out.push_back(m.path);
    }
    return out;
}

using V = std::vector<std::string>;
using Ids = std::vector<uint32_t>;

void TestTable() {
    Table t;
    ParseTable("f\tdbi\ttool\r\nn\tretro arch\temulator\nf\tbad\tnothing\nx\ty\tgame\nf\tonly\nf\t2048\tport\n", t);
    assert(Lookup(t, "/switch/DBI/DBI.nro", "whatever") == "tool");
    assert(Lookup(t, "/switch/x/DBI.NRO", "") == "tool");
    assert(Lookup(t, "/switch/x_1.2.nro", "  Retro   ARCH ") == "emulator"); // a versioned file: the app name decides
    assert(Lookup(t, "/switch/2048.nro", "retro arch") == "port");           // the file name first
    assert(Lookup(t, "/switch/bad.nro", "bad").empty() && Lookup(t, "/a", "").empty());
    assert(Lower("Ünï AB") == "Ünï ab"); // ASCII only

    // the table that ships
    std::ifstream in("assets/romfs/homebrew_categories.txt", std::ios::binary);
    assert(in);
    std::stringstream text;
    text << in.rdbuf();
    Table real;
    ParseTable(text.str(), real);
    size_t lines = 0;
    for (const char c : text.str()) {
        lines += c == '\n';
    }
    assert(real.files.size() + real.names.size() + real.directories.size() == lines && lines > 2000);
    assert(Lookup(real, "/switch/castlevania-rebirth-recomp-switch/castlevania.nro", "") == "recomp");
    assert(Lookup(real, "/switch/centollos-switchwaker/switchwaker.nro", "") == "decomp");
    assert(Lookup(real, "/switch/cbfd-switch/ConkerRecomp.nro", "") == "recomp");
    assert(Lookup(real, "/switch/conker-lr-recomp/clx-vulkan-v2.nro", "") == "recomp");
    assert(Lookup(real, "/switch/hard-corps-uprising-recompiled/hcu.nro", "") == "recomp");
    assert(Lookup(real, "/switch/tmnt-port/TMNT.nro", "") == "recomp");
    assert(Lookup(real, "/switch/nx-mcp/launcher.nro", "") == "tool");
    assert(Lookup(real, "/switch/unknown/launcher.nro", "").empty());
    assert(Lookup(real, "/switch/NX-Zain-Installer.nro", "NX Zain Installer") == "tool");
    assert(Lookup(real, "/switch/DBI.nro", "DBI") == "tool");
    assert(Lookup(real, "/switch/NXThemesInstaller.nro", "NXThemes Installer") == "tool");
    for (const auto name : {"NXLoad", "TorrentShopNX", "pipensx", "Tinfoil", "Goldleaf", "CyberFoil"}) {
        assert(Lookup(real, "/switch/" + std::string(name) + "/" + name + ".nro", name) == "installer");
    }
    for (const auto name : {"NXLoad", "TorrentShopNX", "pipensx", "CyberFoil"}) {
        assert(Lookup(real, "/switch/" + std::string(name) + "/main.nro", "") == "installer");
    }
}

void TestReclassify() {
    Store store;
    const auto tools = CreateFolder(store, "Tools");
    const auto mine = CreateFolder(store, "Mine");
    store.kinds.push_back({tools, "tool"});
    hb_folders::Move(store, "/switch/a.nro", ROOT, tools);
    hb_folders::Move(store, "/switch/b.nro", ROOT, mine);
    State state;
    state.placed = {{tools, "/switch/a.nro"}, {tools, "/switch/b.nro"}};
    auto changes = Reclassify(store, state, {{"/switch/a.nro", "installer"}, {"/switch/b.nro", "recomp"}});
    assert(changes.size() == 1 && changes[0].from == tools && changes[0].move.category == "installer");
    assert(Reclassify(store, state, {{"/switch/a.nro", ""}}).empty());
    assert(Reclassify(store, state, {{"/switch/a.nro", "tool"}}).empty());
    assert(Reclassify(store, state, {{"/switch/a.nro", "installer", true}}).empty());
}

void TestAuto() {
    const std::vector<App> apps{
        {"/switch/a.nro", "tool"}, {"/switch/b.nro", "tool"}, {"/switch/c.nro", "game"},
        {"/switch/d.nro", ""}, {"/switch/u.nro", "tool", false, true}, {"/switch/h.nro", "tool", true},
    };
    Store s;
    // the group rule: two tools make a folder, one game waits; unknown, fixed and hidden stay
    assert((Paths(Plan_(s, apps)) == V{"/switch/a.nro", "/switch/b.nro"}));

    // stars stay on the top level, and they do not count for the group
    V asked;
    const auto star_a = [&](const std::string& p) { asked.push_back(p); return p == "/switch/a.nro"; };
    assert(MakePlan(s, apps, Mode::Auto, ROOT, UK, star_a).moves.empty());
    assert((asked == V{"/switch/a.nro", "/switch/b.nro", "/switch/c.nro"})); // only apps that would move

    // with a folder one app is enough: found by the UI name, by the English name, by its K line
    for (const auto name : {"Ігри", "Games"}) {
        Store f;
        CreateFolder(f, name);
        assert((Paths(Plan_(f, {apps[2]})) == V{"/switch/c.nro"}));
    }
    {
        Store f;
        f.kinds.push_back({CreateFolder(f, "My renamed one"), "game"});
        assert((Paths(Plan_(f, {apps[2]})) == V{"/switch/c.nro"}));
        Apply(f, Plan_(f, {apps[2]}).moves, ROOT, UK, nullptr);
        assert(f.folders.size() == 1 && (FoldersOf(f, "/switch/c.nro") == Ids{1}));
    }

    // the user's order wins: in a folder, or taken out of one (A 0), also in another letter case
    Store u;
    const auto mine = CreateFolder(u, "Mine");
    hb_folders::Move(u, "/switch/a.nro", ROOT, mine);
    hb_folders::Move(u, "/switch/B.nro", ROOT, mine);
    hb_folders::Remove(u, "/switch/B.nro", mine);
    assert(HasRecord(u, "/switch/b.nro"));
    assert(Plan_(u, apps).moves.empty());
}

void TestUserRecords() {
    // "Remove from this folder", "Move to" the top level and deleting the folder leave "A 0"
    Store s;
    const auto f = CreateFolder(s, "F");
    const auto g = CreateFolder(s, "G");
    hb_folders::Move(s, "/switch/a.nro", ROOT, f);
    hb_folders::Move(s, "/switch/b.nro", ROOT, f);
    hb_folders::Move(s, "/switch/c.nro", ROOT, f);
    hb_folders::Add(s, "/switch/c.nro", g);
    hb_folders::Remove(s, "/switch/a.nro", f);
    hb_folders::Move(s, "/switch/b.nro", f, ROOT);
    s.kinds.push_back({f, "tool"});
    hb_folders::DeleteFolder(s, f);
    assert(s.kinds.empty());
    for (const auto p : {"/switch/a.nro", "/switch/b.nro"}) {
        assert(HasRecord(s, p) && !InAFolder(s, p));
    }
    assert((FoldersOf(s, "/switch/c.nro") == Ids{g}));
    s.kinds.push_back({g, "game"});

    // the file keeps them; an older Hub skips the K line
    const auto text = hb_folders::Format(s);
    assert(text.find("A\t0\t/switch/a.nro\n") != std::string::npos && text.find("K\t2\tgame\n") != std::string::npos);
    const auto back = hb_folders::Parse(text);
    assert(HasRecord(back, "/switch/a.nro") && back.kinds.size() == 1 && back.kinds[0].id == g);
    assert(hb_folders::Format(back) == text);
    // an old file (no K, no A 0) reads as before; a K of a missing folder is dropped
    const auto old = hb_folders::Parse("F\t1\tTools\r\nA\t1\t/switch/a.nro\r\nK\t7\ttool\r\n");
    assert(old.folders.size() == 1 && old.members.size() == 1 && old.kinds.empty());
}

void TestMenuModes() {
    Store s;
    const auto mine = CreateFolder(s, "Mine");
    hb_folders::Move(s, "/switch/in.nro", ROOT, mine);
    hb_folders::Add(s, "/switch/copy.nro", mine); // top level and Mine
    hb_folders::Move(s, "/switch/out.nro", ROOT, mine);
    hb_folders::Remove(s, "/switch/out.nro", mine);
    const std::vector<App> apps{
        {"/switch/in.nro", "game"}, {"/switch/copy.nro", "game"}, {"/switch/out.nro", "emulator"},
        {"/switch/star.nro", "game"}, {"/switch/hid.nro", "game", true}, {"/switch/no.nro", ""},
        {"/switch/u.nro", "tool", false, true, true},
    };
    // all: the whole top level, "A 0" too, one app makes its folder; not starred, not hidden, not in a folder
    const auto all = MakePlan(s, apps, Mode::All, ROOT, UK, [](const std::string& p) { return p == "/switch/star.nro"; });
    assert((Paths(all) == V{"/switch/out.nro"}) && all.unknown == 1);

    // marks: exactly the marked ones, also one app, starred, hidden, out of the folder on screen
    auto marked = apps;
    marked[0].marked = marked[3].marked = marked[4].marked = marked[5].marked = true;
    const auto plan = MakePlan(s, marked, Mode::Marked, mine, UK, NO_STAR);
    assert((Paths(plan) == V{"/switch/in.nro", "/switch/star.nro", "/switch/hid.nro"}) && plan.unknown == 1);
    Apply(s, plan.moves, mine, UK, nullptr);
    const auto games = FindCategoryFolder(s, "game", "Ігри");
    assert(FindFolder(s, games)->name == "Ігри");
    assert((FoldersOf(s, "/switch/in.nro") == Ids{games}));
    // already there: nothing to do
    assert(MakePlan(s, marked, Mode::Marked, games, UK, NO_STAR).moves.empty());
}

void TestUndo() {
    Store s;
    const auto mine = CreateFolder(s, "Емулятори"); // a folder name that exists already: it is used
    hb_folders::Move(s, "/switch/user.nro", ROOT, mine);
    const std::vector<App> apps{
        {"/switch/user.nro", "tool"}, {"/switch/a.nro", "tool"}, {"/switch/b.nro", "tool"},
        {"/switch/c.nro", "emulator"}, {"/switch/g1.nro", "game"}, {"/switch/g2.nro", "game"},
    };
    State st;
    Apply(s, Plan_(s, apps).moves, ROOT, UK, &st);
    const auto tools = FindCategoryFolder(s, "tool", "Інструменти");
    const auto games = FindCategoryFolder(s, "game", "Ігри");
    assert(st.made.size() == 2 && st.placed.size() == 5 && s.folders.size() == 3);
    assert((FoldersOf(s, "/switch/c.nro") == Ids{mine}));

    // the user's own changes after the sort
    hb_folders::Add(s, "/switch/own.nro", games);       // into a folder of the sort
    hb_folders::Move(s, "/switch/a.nro", tools, mine);  // a placed app moved elsewhere

    const auto removed = Undo(s, st, UK);
    assert((removed == Ids{tools}));
    assert(FindFolder(s, mine) && FindFolder(s, games) && !FindFolder(s, tools));
    assert((FoldersOf(s, "/switch/a.nro") == Ids{mine}) && (FoldersOf(s, "/switch/user.nro") == Ids{mine}));
    assert((FoldersOf(s, "/switch/own.nro") == Ids{ROOT, games}));
    // no record is left behind: "Sort into folders" finds these apps again
    for (const auto p : {"/switch/b.nro", "/switch/c.nro", "/switch/g1.nro", "/switch/g2.nro"}) {
        assert(!HasRecord(s, p));
    }
    assert(st.placed.empty() && st.made.empty());
    // the reused folder of the user keeps no K line, the folder of the sort that stays keeps its own
    assert(s.kinds.size() == 1 && s.kinds[0].id == games);
    {
        Store r = s;
        State st3;
        Apply(r, Plan_(r, apps).moves, ROOT, UK, &st3);
        hb_folders::RenameFolder(r, mine, "Renamed"); // the name no longer says the category: the K line stays
        Undo(r, st3, UK);
        assert(FindCategoryFolder(r, "emulator", "Емулятори") == mine);
    }
    // the games still have their folder, the one emulator has the user's; the one tool left waits
    assert((Paths(Plan_(s, apps)) == V{"/switch/c.nro", "/switch/g1.nro", "/switch/g2.nro"}));

    // a deleted folder is forgotten: its id goes to the next folder of the user
    State st2;
    Store t;
    Apply(t, Plan_(t, {apps[1], apps[2]}).moves, ROOT, UK, &st2);
    Forget(st2, 1);
    hb_folders::DeleteFolder(t, 1);
    assert(st2.made.empty() && st2.placed.empty());
    const auto reused = CreateFolder(t, "Later");
    assert(reused == 1);
    State stale;
    stale.made = {reused};
    assert(Undo(t, stale, UK).empty() && FindFolder(t, reused)); // no K line: not ours

    // the category folder that the user deleted is made again only for a group
    assert(Plan_(t, {{"/switch/new.nro", "tool"}}).moves.empty());
}

void TestNewApps() {
    Store s;
    std::vector<App> apps{{"/switch/w.nro", "game"}, {"/switch/t1.nro", "tool"}, {"/switch/t2.nro", "tool"}};
    State st;
    assert(NewPaths(st, apps).empty()); // the first run: every app is known afterwards
    assert(SetKnown(st, apps) && !SetKnown(st, apps));
    // the same path in another letter case is the same app
    assert(NewPaths(st, {{"/switch/W.NRO", "game"}}).empty());
    // an update of an app keeps its path, and a download tile becomes a real app at its path: not new
    State tiles;
    const std::vector<App> tile{{"/switch/NXLoad/NXLoad.nro", "tool"}};
    SetKnown(tiles, tile);
    assert(NewPaths(tiles, tile).empty());
    // a folder found by its name gets the K line, so a later rename keeps it
    Store named;
    CreateFolder(named, "Games");
    Apply(named, {{"/switch/w.nro", "game"}}, ROOT, UK, nullptr);
    assert(named.folders.size() == 1 && named.kinds.size() == 1 && named.kinds[0].category == "game");

    apps.push_back({"/switch/g.nro", "game"});
    const auto fresh = NewPaths(st, apps);
    assert((fresh == V{"/switch/g.nro"}));
    auto plan = Plan_(s, apps);
    KeepNewCategories(plan, apps, fresh);
    // the waiting game flies with the new one; the tools do not move without a new tool
    assert((Paths(plan) == V{"/switch/w.nro", "/switch/g.nro"}));
}

void TestState() {
    State st;
    st.phase = Phase::Asked;
    st.kept = false;
    st.boot = 1000000;
    st.known = {"/switch/a b.nro"};
    st.placed = {{2, "/switch/a b.nro"}};
    st.made = {2};
    const auto text = Format(st);
    auto back = Parse(text);
    assert(Format(back) == text && back.phase == Phase::Asked && !back.kept);
    std::string crlf;
    for (const char c : text) {
        crlf += c == '\n' ? std::string{"\r\n"} : std::string{c};
    }
    assert(Format(Parse(crlf)) == text);
    // missing or damaged = new
    for (const auto bad : {"", "garbage", "known\t/switch/a.nro\n", "state\tmaybe\t1\t1\n"}) {
        const auto d = Parse(bad);
        assert(d.phase == Phase::New && d.known.empty());
    }
    assert(Parse("state\tdone\n").phase == Phase::Done); // what the demo card holds
    assert(Parse("state\tdone\nplaced\tx\t/a\nmade\t\nwhat\n").placed.empty());

    // ask again: only after a restart of the console, only once
    assert(!AskAgain(st, st.boot) && !AskAgain(st, st.boot + 60) && !AskAgain(st, 0));
    assert(AskAgain(st, st.boot + 3600));
    st.phase = Phase::Done;
    assert(!AskAgain(st, st.boot + 3600));
}

} // namespace

int main() {
    TestTable();
    TestReclassify();
    TestAuto();
    TestUserRecords();
    TestMenuModes();
    TestUndo();
    TestNewApps();
    TestState();
    std::puts("homebrew autosort: ok");
    return 0;
}
