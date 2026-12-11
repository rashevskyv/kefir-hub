#include "mod_loaders.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::mods;

namespace {

const std::vector<std::string> NAMES{"", "UKR", "HD"};

// switches `name` and returns the new file; the loader must then see it that way.
auto Switch(Loader l, const std::string& file, const char* name, bool on) -> std::string {
    const auto out = SelectLoaderMod(l, file, NAMES, name, on);
    assert(out);
    assert(LoaderModOn(l, *out, name) == on);
    return *out;
}

void Flow() {
    // no file: mods/ is on
    assert(LoaderModOn(Loader::Flow, "", ""));
    assert(!LoaderModOn(Loader::Flow, "", "UKR"));
    auto f = Switch(Loader::Flow, "hooks=off\r\n", "UKR", true);
    assert(f == "hooks=off\nmodset=UKR\n"); // other keys stay
    assert(!LoaderModOn(Loader::Flow, f, ""));
    f = Switch(Loader::Flow, f, "UKR", false);
    assert(f == "hooks=off\nmodset=UKR\nmods=off\n");
    f = Switch(Loader::Flow, f, "", true);
    assert(f == "hooks=off\n");
    // several sets: a new one joins them
    assert(Switch(Loader::Flow, "modson=UKR\nmods=off\n", "HD", true) == "modson=UKR|HD\n");
    assert(Switch(Loader::Flow, "modson=UKR|HD\n", "", true).empty()); // mods/ is not one of them
    // only the one switched leaves
    f = Switch(Loader::Flow, "modson=UKR|HD\n", "HD", false);
    assert(f == "modson=UKR\n" && LoaderModOn(Loader::Flow, f, "UKR"));
    f = Switch(Loader::Flow, f, "UKR", false);
    assert(f == "mods=off\n");
}

void NLauncher() {
    auto f = Switch(Loader::NLauncher, "", "UKR", true);
    assert(f == "modset=UKR\n");
    f = Switch(Loader::NLauncher, f, "UKR", false);
    assert(LoaderModOn(Loader::NLauncher, f, "")); // back to mods/
    assert(!SelectLoaderMod(Loader::NLauncher, f, NAMES, "", false)); // only moving the folder can
}

void NLauncherSwitch1() {
    const std::vector<std::string> packs{"UKR", "HD"};
    assert(LoaderModOn(Loader::NLauncherSw1, "", "UKR")); // no key: all on
    assert(!LoaderModOn(Loader::NLauncherSw1, "mods=0\n", "UKR"));
    auto f = *SelectLoaderMod(Loader::NLauncherSw1, "", packs, "HD", false);
    assert(f == "mods_enabled=UKR\n");
    f = *SelectLoaderMod(Loader::NLauncherSw1, f, packs, "UKR", false);
    assert(f == "mods_enabled=NONE\n" && !LoaderModOn(Loader::NLauncherSw1, f, "HD"));
    f = *SelectLoaderMod(Loader::NLauncherSw1, "mods=0\n", packs, "HD", true);
    assert(f == "mods_enabled=HD\n");
}

void BreRun() {
    assert(LoaderModOn(Loader::BreRun, "", ""));
    assert(!LoaderModOn(Loader::BreRun, "", "UKR"));
    auto f = Switch(Loader::BreRun, "", "UKR", true);
    f = Switch(Loader::BreRun, f, "HD", true);
    assert(f == "UKR\nHD\n" && !LoaderModOn(Loader::BreRun, f, ""));
    f = Switch(Loader::BreRun, f, "UKR", false);
    assert(f == "HD\n");
    assert(Switch(Loader::BreRun, f, "", true).empty()); // nothing chosen: mods/
    assert(!SelectLoaderMod(Loader::BreRun, "", NAMES, "", false));
}

void BreRunPacks() {
    assert(!LoaderModOn(Loader::BreRunPacks, "", "UKR"));
    auto f = Switch(Loader::BreRunPacks, "/slot=2\r\nHD\r\n", "UKR", true);
    assert(f == "/slot=2\nHD\nUKR\n");
    f = Switch(Loader::BreRunPacks, f, "HD", false);
    f = Switch(Loader::BreRunPacks, f, "UKR", false);
    assert(f == "/slot=2\n");
}

void Folders() {
    assert(SetFolder(Loader::Flow, "") == "mods");
    assert(SetFolder(Loader::BreRun, "UKR") == "modsets/UKR");
    assert(SetFolder(Loader::BreRunPacks, "UKR") == "mods/UKR");
    assert(SetFolder(Loader::NLauncherSw1, ".") == "mods");
}

} // namespace

int main() {
    Flow();
    NLauncher();
    NLauncherSwitch1();
    BreRun();
    BreRunPacks();
    Folders();
    // several mods switched on at once
    assert(OneAtATime(Loader::Flow) && OneAtATime(Loader::NLauncher) && !OneAtATime(Loader::BreRunPacks));
    assert(!ExclusiveClash({}) && !ExclusiveClash({"", "", "a"}) && !ExclusiveClash({"a", "b"}));
    assert(ExclusiveClash({"b", "", "a", "b"}));
    std::puts("test_mod_loaders: ok");
}
