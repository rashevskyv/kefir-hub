#include "mod_plan.hpp"
#include "mod_translation.hpp"
#include "mod_staged.hpp"

#include <cassert>
#include <cstdio>
#include <set>

using namespace sphaira::mods;

namespace {

// the title folder in memory: every file and folder as a path; folders end in '/'.
using Tree = std::set<std::string>;

// what the loader can do while a test runs: Kefir with patch 0040 stacks mod folders.
bool g_stack = false;

auto Read(const Tree& tree) -> Title {
    Title t;
    t.stack = g_stack;
    const auto children = [&](const std::string& dir) {
        std::vector<std::string> out;
        for (const auto& p : tree) {
            if (p.size() > dir.size() && p.starts_with(dir)) {
                auto rest = p.substr(dir.size());
                const auto slash = rest.find('/');
                if (slash == rest.npos || slash == rest.size() - 1) {
                    out.push_back(rest.substr(0, slash));
                }
            }
        }
        return out;
    };
    for (const auto& name : children("")) {
        if (IsPart(name)) {
            t.top.push_back(name);
        } else if (auto f = ParseFolderName(name)) {
            for (const auto& inner : children(name + "/")) {
                if (IsPart(inner)) f->parts.push_back(inner);
            }
            t.folders.push_back(*f);
        }
    }
    return t;
}

// one step like the card does it: never over an existing target.
void Do(Tree& tree, const Step& s) {
    assert(!tree.count(s.to) && !tree.count(s.to + "/"));
    if (s.make_dir) {
        tree.insert(s.to + "/");
        return;
    }
    Tree out;
    bool found = false;
    for (const auto& p : tree) {
        if (p == s.from || p.starts_with(s.from + "/")) {
            out.insert(s.to + p.substr(s.from.size()));
            found = true;
        } else {
            out.insert(p);
        }
    }
    assert(found);
    tree = out;
}

void Run(Tree& tree, const Plan& plan, size_t steps = 999) {
    assert(plan);
    for (size_t i = 0; i < plan->size() && i < steps; i++) {
        Do(tree, (*plan)[i]);
    }
}

// the content files, whatever folder they are in.
auto Files(const Tree& tree) -> std::multiset<std::string> {
    std::multiset<std::string> out;
    for (const auto& p : tree) {
        if (!p.ends_with("/")) out.insert(p.substr(p.rfind('/') + 1));
    }
    return out;
}

auto StateOf(const Tree& tree, std::string_view name) -> std::optional<State> {
    for (const auto& m : ReadTitle(Read(tree))) {
        if (Same(m.name, name)) return m.state;
    }
    return std::nullopt;
}

const Tree kStart{
    "romfs/", "romfs/hd.bin", "enabled_HD/",
    "disabled_Uk/", "disabled_Uk/romfs/", "disabled_Uk/romfs/uk.bin", "disabled_Uk/exefs/", "disabled_Uk/exefs/main",
    "cheats/", "cheats/a.txt", "config.ini", "romfs_metadata.bin",
};

const Tree kUkOn{
    "disabled_HD/", "disabled_HD/romfs/", "disabled_HD/romfs/hd.bin",
    "enabled_Uk/", "romfs/", "romfs/uk.bin", "exefs/", "exefs/main",
    "cheats/", "cheats/a.txt", "config.ini", "romfs_metadata.bin",
};

void Names() {
    assert(SafeName("a/b:c?") == "a_b_c_");
    assert(SafeName("..") == "Mod");
    assert(SafeName("New_TMP") == "Mod" && SafeName(" new_tmp. ") == "Mod"); // the staging folder

    // what makes a game show the LayeredFS badge
    assert(IsModEntry("romfs", true) && IsModEntry("exefs", true) && IsModEntry("romfs.bin", false));
    assert(IsModEntry("disabled_HD", true) && IsModEntry("enabled_HD", true));
    assert(!IsModEntry("config.ini", false) && !IsModEntry("cheats", true) && !IsModEntry("flags", true));
    assert(!IsModEntry("romfs", false) && !IsModEntry("disabled_x", false));
    assert(IsModEntry("romfs.bin", true) && IsModEntry("romfs.replace", false) && !IsModEntry("romfs.replace", true));

    // RomFSLite files go off and on together with the exefs code that reads them
    Tree lite{"exefs/", "exefs/subsdk9", "RomFSLiteEX/", "RomFSLiteEX/data.bin", "enabled_Lite/"};
    Run(lite, PlanDisable(Read(lite), "Lite"));
    assert((lite == Tree{"disabled_Lite/", "disabled_Lite/exefs/", "disabled_Lite/exefs/subsdk9",
                         "disabled_Lite/RomFSLiteEX/", "disabled_Lite/RomFSLiteEX/data.bin"}));
    Run(lite, PlanEnable(Read(lite), "Lite"));
    assert(lite.count("RomFSLiteEX/data.bin") && lite.count("exefs/subsdk9"));
    assert(IsModEntry("romfslite", true));

    // Switch 2: a title folder that a game loader owns. The journal is the one read from a console.
    assert(JournalFolder("nx2-flow layered 1\nhome\tsdmc:/nx2-brerun/native-switch/010007400ff24000-d3143bcc40bd7b2d\n"
                         "folder\t01002da013484000\nkept\t0\ndonor\t01002da013484000\n") == 0x01002DA013484000ULL);
    assert(JournalFolder("folder\t01002DA013484000\r\n") == 0x01002DA013484000ULL);
    assert(JournalFolder("layered 01002da013484000 sdmc:/x\n") == 0x01002DA013484000ULL); // the older format
    assert(!JournalFolder("") && !JournalFolder("   ") && !JournalFolder("nx2-flow layered 1\n") && !JournalFolder("folder\tx\n"));
    assert(LooksStaged({"exefs", "romfs.bin", "romfs.whole", "romfs.replace"}, {"main", "main.npdm", "sdk"}));
    assert(LooksStaged({"exefs"}, {"sdk.nx2"}) && LooksStaged({"nx2.ini"}, {}));
    assert(!LooksStaged({"romfs"}, {}) && !LooksStaged({"romfs.bin", "romfs.replace"}, {}) && !LooksStaged({"exefs"}, {"main"}));
    assert(SafeName("  .name. ") == "name");
    assert(SafeName(std::string(100, 'x')).size() == MAX_NAME);
    // the console does not list a folder with other letters: the name is the one the card will have
    assert(SafeName("Українізація") == "Ukrainizatsiia");
    assert(UniqueName({"mod", "Mod 2"}, "Mod") == "Mod 3");
    assert(DefaultModName("HD textures [0100ABCD12345000] (v1.2).zip") == "HD textures");
    assert(DefaultModName("pack.tar.gz") == "pack");
    assert(DefaultModName("Mod (Ukrainian)") == "Mod (Ukrainian)");
}

void States() {
    assert(StateOf(kStart, "HD") == State::On);
    assert(StateOf(kStart, "Uk") == State::Off);
    assert(StateOf({"enabled_X/", "enabled_X/romfs/"}, "X") == State::Fix);
    assert(StateOf({"enabled_X/"}, "X") == State::On);
    assert(StateOf({"romfs/"}, "") == State::On);
    assert(StateOf({"romfs/", "enabled_X/", "enabled_X/romfs/"}, "X") == State::Blocked);
    assert(StateOf({"enabled_A/", "enabled_B/", "romfs/"}, "A") == State::On);
    assert(StateOf({"enabled_A/", "enabled_B/", "romfs/"}, "B") == State::Fix);
    assert(ReadTitle(Read({"cheats/", "config.ini", "new_tmp/"})).empty());
    // nothing to do without overwriting
    assert(!PlanDisable(Read({"romfs/", "enabled_X/", "enabled_X/romfs/"}), "X"));
    assert(!PlanEnable(Read({"enabled_X/", "disabled_X/"}), "X"));
    assert(!PlanEnable(Read(kStart), "nope"));
}

void Switching() {
    auto tree = kStart;
    Run(tree, PlanEnable(Read(tree), "Uk"));
    assert(tree == kUkOn);
    Run(tree, PlanEnable(Read(tree), "HD"));
    assert(tree == kStart);
    Run(tree, PlanDisable(Read(tree), "HD"));
    assert(StateOf(tree, "HD") == State::Off && Read(tree).top.empty());

    // the unnamed mod gets a name the first time it is switched off
    Tree hand{"romfs/", "romfs/h.bin", "romfs.bin", "disabled_Mod/"};
    Run(hand, PlanDisable(Read(hand), ""));
    assert(StateOf(hand, "Mod 2") == State::Off);
    assert(hand.count("disabled_Mod 2/romfs/h.bin") && hand.count("disabled_Mod 2/romfs.bin"));

    // enabling another mod switches the unnamed one off
    Tree both{"exefs/", "disabled_B/", "disabled_B/romfs/"};
    Run(both, PlanEnable(Read(both), "B"));
    assert(StateOf(both, "B") == State::On && StateOf(both, "Mod") == State::Off);

    // a second enabled folder made by hand goes off, the wanted one keeps its parts
    Tree two{"enabled_A/", "enabled_B/", "enabled_B/exefs/", "romfs/"};
    Run(two, PlanEnable(Read(two), "B"));
    assert(StateOf(two, "A") == State::Off && StateOf(two, "B") == State::On);
    assert(two.count("exefs/") && two.count("disabled_A/romfs/") && !two.count("romfs/"));
}

// stop after every possible step; whatever shows as active can be finished either way,
// and no file is ever lost.
void CheckInterrupted(const Tree& start, const Plan& plan, int depth) {
    for (size_t k = 0; k <= plan->size(); k++) {
        auto tree = start;
        Run(tree, plan, k);
        assert(Files(tree) == Files(start));
        // a mod never falls apart into two
        assert(ReadTitle(Read(tree)).size() == ReadTitle(Read(start)).size());
        for (const auto& m : ReadTitle(Read(tree))) {
            assert(m.state != State::Blocked);
            auto off = tree;
            if (const auto p = PlanDisable(Read(off), m.name)) {
                Run(off, p);
                assert(Files(off) == Files(start));
                if (!m.name.empty()) assert(StateOf(off, m.name) == State::Off);
            } else {
                assert(false);
            }
            if (!m.name.empty()) {
                auto on = tree;
                const auto p = PlanEnable(Read(on), m.name);
                Run(on, p);
                assert(StateOf(on, m.name) == State::On);
                assert(Files(on) == Files(start));
                if (depth > 0) {
                    CheckInterrupted(tree, p, depth - 1); // a second power cut while finishing
                }
            }
        }
    }
}

void Interrupted() {
    CheckInterrupted(kStart, PlanEnable(Read(kStart), "Uk"), 1);
    CheckInterrupted(kStart, PlanDisable(Read(kStart), "HD"), 1);
    CheckInterrupted(kUkOn, PlanDisable(Read(kUkOn), "Uk"), 1);
    const Tree hand{"romfs/", "romfs/h.bin", "exefs/", "exefs/main"};
    CheckInterrupted(hand, PlanDisable(Read(hand), ""), 1);
}

// Kefir reads the romfs of every enabled_ folder: mods that are only a romfs are on together.
void Stacking() {
    const Tree start{
        "disabled_A/", "disabled_A/romfs/", "disabled_A/romfs/a.bin",
        "disabled_B/", "disabled_B/romfs/", "disabled_B/romfs/b.bin",
        "disabled_C/", "disabled_C/romfs/", "disabled_C/romfs/c.bin", "disabled_C/exefs/", "disabled_C/exefs/main",
        "disabled_D/", "disabled_D/exefs.nsp",
    };
    g_stack = true;
    auto tree = start;
    assert(Displaced(Read(tree), "A").empty());
    assert(PlanEnable(Read(tree), "A")->size() == 1); // one rename
    Run(tree, PlanEnable(Read(tree), "A"));
    Run(tree, PlanEnable(Read(tree), "B"));
    assert(tree.count("enabled_A/romfs/a.bin") && tree.count("enabled_B/romfs/b.bin"));
    assert(StateOf(tree, "A") == State::On && StateOf(tree, "B") == State::On);
    assert(PlanEnable(Read(tree), "A")->empty()); // already on

    // a mod with an exefs goes to the top and leaves the stacked ones on
    assert(Displaced(Read(tree), "C").empty());
    Run(tree, PlanEnable(Read(tree), "C"));
    assert(tree.count("romfs/c.bin") && tree.count("exefs/main") && tree.count("enabled_C/"));
    assert(StateOf(tree, "A") == State::On && StateOf(tree, "B") == State::On && StateOf(tree, "C") == State::On);
    // the next one at the top switches off only the one that was there
    assert(Displaced(Read(tree), "D") == std::vector<std::string>{"C"});
    Run(tree, PlanEnable(Read(tree), "D"));
    assert(StateOf(tree, "C") == State::Off && StateOf(tree, "D") == State::On && StateOf(tree, "A") == State::On);
    assert(tree.count("exefs.nsp") && tree.count("disabled_C/romfs/c.bin"));

    // off again is one rename, and takes nothing from the top
    assert(PlanDisable(Read(tree), "A")->size() == 1);
    Run(tree, PlanDisable(Read(tree), "A"));
    assert(StateOf(tree, "A") == State::Off && tree.count("disabled_A/romfs/a.bin") && tree.count("exefs.nsp"));
    assert(*DeleteTargets(Read(tree), "B") == std::vector<std::string>{"enabled_B"});
    Run(tree, PlanRename(Read(tree), "B", "B2"));
    assert(StateOf(tree, "B2") == State::On && tree.count("enabled_B2/romfs/b.bin"));

    // parts put at the top by hand are their own mod next to a stacked one
    const Tree hand{"romfs/", "romfs/h.bin", "enabled_X/", "enabled_X/romfs/", "enabled_X/romfs/x.bin"};
    assert(StateOf(hand, "X") == State::On && StateOf(hand, "") == State::On);
    assert(*DeleteTargets(Read(hand), "") == std::vector<std::string>{"romfs"});
    // the mod that was on in the old way (parts at the top) stacks after its next switch
    auto old = kStart;
    Run(old, PlanDisable(Read(old), "HD"));
    Run(old, PlanEnable(Read(old), "HD"));
    assert(old.count("enabled_HD/romfs/hd.bin") && StateOf(old, "HD") == State::On);

    // what the loader does not read is not on: a longer folder name, a 32nd folder
    const auto long_name = std::string(MAX_FOLDER - ENABLED_PREFIX.size() + 1, 'x');
    assert(StateOf({"enabled_" + long_name + "/", "enabled_" + long_name + "/romfs/"}, long_name) == State::Fix);
    assert(StateOf({"enabled_" + long_name.substr(1) + "/", "enabled_" + long_name.substr(1) + "/romfs/"}, long_name.substr(1)) == State::On);
    Tree many{"disabled_last/", "disabled_last/romfs/"};
    for (size_t i = 0; i < MAX_STACKED - 1; i++) {
        many.insert("enabled_m" + std::to_string(i) + "/");
        many.insert("enabled_m" + std::to_string(i) + "/romfs/");
    }
    assert(PlanEnable(Read(many), "last"));
    many.insert("enabled_one_more/");
    many.insert("enabled_one_more/romfs/");
    assert(!PlanEnable(Read(many), "last"));

    // a switch that is interrupted: the mod with an exefs never passes for a stacked one
    Interrupted();
    CheckInterrupted(start, PlanEnable(Read(start), "C"), 1);
    tree = start;
    Run(tree, PlanEnable(Read(tree), "C"));
    CheckInterrupted(tree, PlanDisable(Read(tree), "C"), 1);

    // the same folders on a loader that does not stack (the setting went off, Kefir was
    // downgraded): nothing is on by itself, and one press makes one mod the active one
    const Tree two{"enabled_A/", "enabled_A/romfs/", "enabled_A/romfs/a.bin", "enabled_B/", "enabled_B/romfs/", "enabled_B/romfs/b.bin"};
    assert(StateOf(two, "A") == State::On && StateOf(two, "B") == State::On);
    const Tree mixed{"romfs/", "romfs/c.bin", "enabled_C/", "enabled_A/", "enabled_A/romfs/", "enabled_A/romfs/a.bin"};
    assert(StateOf(mixed, "A") == State::On && StateOf(mixed, "C") == State::On);
    g_stack = false;
    assert(StateOf(two, "A") == State::Fix && StateOf(two, "B") == State::Fix);
    assert(Displaced(Read(two), "B") == std::vector<std::string>{"A"});
    tree = two;
    Run(tree, PlanEnable(Read(tree), "B"));
    assert(StateOf(tree, "B") == State::On && StateOf(tree, "A") == State::Off && tree.count("romfs/b.bin"));
    // the parts at the top stay with the empty folder, whatever the names are
    assert(StateOf(mixed, "C") == State::On && StateOf(mixed, "A") == State::Fix);
    tree = mixed;
    Run(tree, PlanDisable(Read(tree), "A"));
    assert(StateOf(tree, "A") == State::Off && StateOf(tree, "C") == State::On && tree.count("romfs/c.bin"));
    tree = mixed;
    Run(tree, PlanEnable(Read(tree), "A"));
    assert(StateOf(tree, "A") == State::On && StateOf(tree, "C") == State::Off && tree.count("disabled_C/romfs/c.bin"));
}

void UntouchedFiles() {
    const auto plan = PlanEnable(Read(kStart), "Uk"); // a range-for over the temporary would dangle
    for (const auto& step : *plan) {
        for (const auto& path : {step.from, step.to}) {
            assert(path.find("cheats") == path.npos && path.find("config.ini") == path.npos &&
                path.find("romfs_metadata") == path.npos);
        }
    }
}

void RenameAndDelete() {
    auto tree = kStart;
    Run(tree, PlanRename(Read(tree), "Uk", "Ukrainian"));
    assert(StateOf(tree, "Ukrainian") == State::Off && Files(tree) == Files(kStart));
    Run(tree, PlanRename(Read(tree), "HD", "HD 2"));
    assert(StateOf(tree, "HD 2") == State::On);
    assert(!PlanRename(Read(tree), "HD 2", "ukrainian")); // taken
    assert(PlanRename(Read(tree), "HD 2", "hd 2")->empty());
    Tree hand{"romfs/"};
    Run(hand, PlanRename(Read(hand), "", "Mine"));
    assert(StateOf(hand, "Mine") == State::On && hand.count("romfs/"));

    // a mod that is off never takes the active mod's files with it
    assert(*DeleteTargets(Read(kStart), "Uk") == std::vector<std::string>{"disabled_Uk"});
    assert((*DeleteTargets(Read(kStart), "HD") == std::vector<std::string>{"romfs", "enabled_HD"}));
    assert(*DeleteTargets(Read({"romfs/"}), "") == std::vector<std::string>{"romfs"});
    // the second enabled folder does not own the parts at the top
    assert(*DeleteTargets(Read({"enabled_A/", "enabled_B/", "romfs/"}), "B") == std::vector<std::string>{"enabled_B"});
    assert(!DeleteTargets(Read({"romfs/", "enabled_X/", "enabled_X/romfs/"}), "X"));
    assert(!DeleteTargets(Read(kStart), "nope"));
    assert(!DeleteTargets(Read(kStart), ""));
}

void Patches() {
    const std::vector<std::string> files{"AA.ips", "BB.ips", "readme.txt"};
    assert(PatchState(files) == State::On);
    const auto off = PlanPatches(files, false);
    assert(off && off->size() == 2 && (*off)[0].to == "AA.ips.off");
    assert(PatchState({"AA.ips.off"}) == State::Off);
    assert(PatchState({"AA.ips.off", "BB.ips"}) == State::Fix);
    assert(!PatchState({"readme.txt"}));
    assert((*PlanPatches({"AA.ips.off"}, true))[0].to == "AA.ips");
    assert(!PlanPatches({"AA.ips", "AA.ips.off"}, true));

    // patch folders put there by hand
    assert(IsLoosePatchFolder("60fps") && IsLoosePatchFolder("0100ABCD12340000"));
    assert(!IsLoosePatchFolder("0100ABCD12340000 60fps") && !IsLoosePatchFolder("Nextendo_ssl") && !IsLoosePatchFolder("openpak_ssl"));
    const ModuleId id{0xAB, 0xCD, 0x01}; // the rest is zero
    assert(IsPatchFor("ABCD01.ips", id) && IsPatchFor("abcd010000.ips.off", id));
    assert(!IsPatchFor("ABCD.ips", id) && !IsPatchFor("ABCD02.ips", id) && !IsPatchFor("ABCD01.txt", id));
    assert(!IsPatchFor(".ips", id) && !IsPatchFor("ABC.ips", id));

    assert(Combine({State::On, State::On}) == State::On);
    assert(Combine({State::On, State::Off}) == State::Fix);
    assert(Combine({State::Off}) == State::Off);
    assert(Combine({State::On, State::Blocked}) == State::Blocked);
}

void Translation() {
    // the contract's file; Cyrillic raw or \u-escaped, unknown keys are ignored
    assert(TranslationVersion(R"({"format": 1, "title_id": "0400486024DEC000",
        "translation": {"name": "Українізація", "lang": "uk", "version": "9"}})") == "v9");
    assert(TranslationVersion(R"({"new": [1, {"version": "x"}], "translation": {"name": "\u0423 \"a\"", "version": "9"}})") == "v9");
    for (const auto* bad : {"", "{", "[]", R"({"version": "9"})", R"({"translation": {"version": 9}})",
             R"({"translation": {"version": "9"}} x)", R"({"translation": {"version": "9"})"}) {
        assert(TranslationVersion(bad).empty());
    }
    assert(TranslationName(R"({"translation": {"name": "Українізація", "version": "9"}})") == "Українізація");
    assert(TranslationName(R"({"translation": {"name": "\u0423", "version": "9"}})").empty());
    assert(TranslationName("{}").empty());
    // over the publisher limit of 16 characters
    for (const auto* bad : {R"({"translation": {"version": "12345678901234567"}})"}) {
        assert(TranslationVersion(bad).empty());
    }

    // the file is not a part: it changes no state and only travels with its folder
    assert(!IsPartEntry(TRANSLATION_FILE, false) && !IsModEntry(TRANSLATION_FILE, false));
    Tree tree{"romfs/", "romfs/a", "enabled_U/", "enabled_U/kefir_translation.json"};
    assert(ReadTitle(Read(tree))[0].state == State::On);
    Run(tree, PlanDisable(Read(tree), "U"));
    assert(tree.count("disabled_U/kefir_translation.json") && tree.count("disabled_U/romfs/a"));
    Run(tree, PlanEnable(Read(tree), "U"));
    assert(tree.count("enabled_U/kefir_translation.json") && tree.count("romfs/a"));
}

} // namespace

int main() {
    Translation();
    Names();
    States();
    Switching();
    Interrupted();
    Stacking();
    UntouchedFiles();
    RenameAndDelete();
    Patches();
    std::puts("test_mod_plan: ok");
}
