#include "mod_plan.hpp"
#include "mod_staged.hpp"

#include <cassert>
#include <cstdio>
#include <set>

using namespace sphaira::mods;

namespace {

// the title folder in memory: every file and folder as a path; folders end in '/'.
using Tree = std::set<std::string>;

auto Read(const Tree& tree) -> Title {
    Title t;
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
    // 2-byte letters: the cut keeps whole characters
    std::string cyr;
    for (int i = 0; i < 40; i++) cyr += "ж";
    assert(SafeName(cyr).size() == MAX_NAME);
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
    assert(!IsLoosePatchFolder("0100ABCD12340000 60fps") && !IsLoosePatchFolder("Nextendo_ssl"));
    const ModuleId id{0xAB, 0xCD, 0x01}; // the rest is zero
    assert(IsPatchFor("ABCD01.ips", id) && IsPatchFor("abcd010000.ips.off", id));
    assert(!IsPatchFor("ABCD.ips", id) && !IsPatchFor("ABCD02.ips", id) && !IsPatchFor("ABCD01.txt", id));
    assert(!IsPatchFor(".ips", id) && !IsPatchFor("ABC.ips", id));

    assert(Combine({State::On, State::On}) == State::On);
    assert(Combine({State::On, State::Off}) == State::Fix);
    assert(Combine({State::Off}) == State::Off);
    assert(Combine({State::On, State::Blocked}) == State::Blocked);
}

} // namespace

int main() {
    Names();
    States();
    Switching();
    Interrupted();
    UntouchedFiles();
    RenameAndDelete();
    Patches();
    std::puts("test_mod_plan: ok");
}
