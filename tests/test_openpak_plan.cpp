// Host test for sphaira/include/openpak_plan.hpp

#include "openpak_plan.hpp"

#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace sphaira::openpak;

static bool Has(const std::vector<Step>& p, Step s) {
    return std::find(p.begin(), p.end(), s) != p.end();
}

int main() {
    Inputs in;
    in.mode = Mode::EmuMMC;
    in.firmware_ok = true;
    in.have_rules = true;
    assert(MakePlan(in).empty()); // off and nothing on the card

    in.emu_enabled = true;
    assert((MakePlan(in) == std::vector<Step>{Step::WriteEmuHosts, Step::BlankProdinfoEmu0, Step::DnsMitmOn, Step::InstallPatches}));

    // no rules from openpak.org yet: nothing is written, nothing is removed
    in.have_rules = false;
    assert(MakePlan(in).empty());
    in.emu_file = FileState::Current;
    in.patches_present = in.patches_current = true;
    assert(!Has(MakePlan(in), Step::WriteEmuHosts) && !Has(MakePlan(in), Step::RemovePatches));

    // switched off, or an unpatched firmware: everything goes
    for (const bool firmware : {true, false}) {
        in.emu_enabled = !firmware;
        in.firmware_ok = firmware;
        assert((MakePlan(in) == std::vector<Step>{Step::RemoveEmuHosts, Step::BlankProdinfoEmu1, Step::RemovePatches}));
    }

    // the certificate store: only on a Kefir that reads it, a stale one only goes, another mod's file is never touched
    in = {};
    in.mode = Mode::EmuMMC;
    in.firmware_ok = in.have_rules = in.emu_enabled = true;
    assert(!Has(MakePlan(in), Step::WriteCertStore));
    in.kefir_ready = true;
    assert(MakePlan(in).back() == Step::WriteCertStore);
    in.certs = CertState::Stale;
    assert(Has(MakePlan(in), Step::RemoveCertStore) && !Has(MakePlan(in), Step::WriteCertStore));
    for (const auto state : {CertState::Current, CertState::Foreign}) {
        in.certs = state;
        assert(!Has(MakePlan(in), Step::RemoveCertStore) && !Has(MakePlan(in), Step::WriteCertStore));
    }
    in.emu_enabled = false;
    assert(MakePlan(in).empty()); // Foreign stays
    in.certs = CertState::Current;
    assert((MakePlan(in) == std::vector<Step>{Step::RemoveCertStore}));

    // Semi-stock has its own setting and file; the patches are never left live when it is off
    in = {};
    in.mode = Mode::SemiStock;
    in.firmware_ok = in.have_rules = true;
    in.emu_enabled = true;
    in.patches_present = true;
    assert((MakePlan(in) == std::vector<Step>{Step::RemovePatches}));
    in.sys_enabled = true;
    in.patches_present = false;
    assert((MakePlan(in) == std::vector<Step>{Step::WriteSysHosts, Step::BlankProdinfoSys0, Step::DnsMitmOn, Step::InstallPatches}));

    // back on the emuMMC the sysNAND block goes
    in = {};
    in.mode = Mode::EmuMMC;
    in.sys_file = FileState::Current;
    assert((MakePlan(in) == std::vector<Step>{Step::RemoveSysHosts}));

    in.mode = Mode::Other;
    in.emu_enabled = in.sys_enabled = true;
    assert(MakePlan(in).empty());

    std::puts("test_openpak_plan: ok");
    return 0;
}
