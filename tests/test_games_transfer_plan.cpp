#include "games_transfer_plan.hpp"
#include "mod_install_plan.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira;

int main() {
    games_transfer::Pick pick{0x0100000000010000ULL};
    assert(pick.HasPart(1) && pick.HasMod("any"));
    pick.whole = false;
    pick.parts = {0x0100000000010800ULL};
    pick.mods = {""};
    assert(pick.HasPart(0x0100000000010800ULL) && !pick.HasPart(pick.app_id));
    assert(pick.HasMod("") && !pick.HasMod("HD"));

    const auto romfs = games_transfer::PayloadRel(pick.app_id, "romfs/a.bin");
    assert(romfs == "contents/0100000000010000/romfs/a.bin");
    const auto patch = games_transfer::PatchRel("0100000000010000 HD", "ABCD.ips.off");
    assert(patch == "exefs_patches/0100000000010000 HD/ABCD.ips");
    assert(games_transfer::IsWireRel(romfs) && games_transfer::IsWireRel(patch));
    assert(!games_transfer::IsWireRel("contents/../x") && !games_transfer::IsWireRel("switch/x.nro"));

    // the receiver's installer reads both names back: one variant, both kinds
    const auto variants = mods::Variants({romfs, patch});
    assert(variants.size() == 1 && variants[0].root.empty() && variants[0].entries.size() == 2);
    const auto writes = mods::Resolve(variants[0], pick.app_id);
    assert(writes.size() == 2);
    for (const auto& w : writes) {
        assert(w.tid == pick.app_id);
        assert(w.dest == (w.kind == mods::Kind::Patch ? "ABCD.ips.off" : "romfs/a.bin"));
    }

    std::puts("ok");
}
