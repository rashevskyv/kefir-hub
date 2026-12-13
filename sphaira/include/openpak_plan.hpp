#pragma once

// OpenPak: what to change on the SD card so it matches the settings, as a list of steps (pure, no I/O).
// openpak_apply.cpp runs the steps. Host test tests/test_openpak_plan.cpp.
//
// Where the Hub runs decides what it may touch:
//  - EmuMMC:    manages emummc.txt, blank_prodinfo_emummc and dns_mitm. It also takes its block out of sysmmc.txt:
//               the sysNAND option lives in Semi-stock only, so leaving Semi-stock switches it off.
//  - SemiStock: manages the optional block in sysmmc.txt. Semi-stock itself owns blank_prodinfo_sysmmc (it sets 0
//               when it is switched on and restores the backup when it is switched off), so only 0 is written.
//  - Other:     plain sysNAND without Semi-stock. Nothing is changed.
// "Patches" = the openpak_* folders in exefs_patches and nro_patches and the browser CA bundles in
// contents/0100000000000803. They change certificate checks, so they are live only while OpenPak is active.

#include <vector>

namespace sphaira::openpak {

enum class Mode { EmuMMC, SemiStock, Other };

enum class FileState {
    Off,     // no OpenPak block in the file
    Current, // block present and the same as we would write now
    Stale,   // block present, but openpak.org has other rules now
};

enum class Step {
    WriteEmuHosts,
    RemoveEmuHosts,
    WriteSysHosts,
    RemoveSysHosts,
    BlankProdinfoEmu0, // exosphere.ini blank_prodinfo_emummc=0: the console signs in with its own PRODINFO
    BlankProdinfoEmu1,
    BlankProdinfoSys0, // only ever 0; Semi-stock owns the way back
    DnsMitmOn,         // system_settings.ini enable_dns_mitm=1
    InstallPatches,    // write the patch files from the Hub romfs; other openpak_* folders go
    RemovePatches,
};

struct Inputs {
    Mode mode = Mode::Other;
    bool firmware_ok = false;
    bool have_rules = false;  // the rules were read from openpak.org at least once
    bool emu_enabled = false; // user setting
    bool sys_enabled = false; // user setting, only meaningful in Semi-stock
    FileState emu_file = FileState::Off;
    FileState sys_file = FileState::Off;
    bool patches_present = false;
    bool patches_current = false; // exactly the files of this Hub
};

inline auto MakePlan(const Inputs& in) -> std::vector<Step> {
    std::vector<Step> out;
    if (in.mode == Mode::Other) {
        return out;
    }
    const bool emu = in.mode == Mode::EmuMMC;
    const bool wanted = (emu ? in.emu_enabled : in.sys_enabled) && in.firmware_ok;
    const auto file = emu ? in.emu_file : in.sys_file;
    if (wanted) {
        // without rules there is nothing to write yet; what is on the card stays
        if (file != FileState::Current && !in.have_rules) {
            return out;
        }
        if (file != FileState::Current) {
            out.push_back(emu ? Step::WriteEmuHosts : Step::WriteSysHosts);
        }
        out.push_back(emu ? Step::BlankProdinfoEmu0 : Step::BlankProdinfoSys0);
        out.push_back(Step::DnsMitmOn);
        if (!in.patches_current) {
            out.push_back(Step::InstallPatches);
        }
    } else {
        if (file != FileState::Off) {
            out.push_back(emu ? Step::RemoveEmuHosts : Step::RemoveSysHosts);
            if (emu) {
                out.push_back(Step::BlankProdinfoEmu1);
            }
        }
        if (in.patches_present) {
            out.push_back(Step::RemovePatches);
        }
    }
    if (emu && in.sys_file != FileState::Off) {
        out.push_back(Step::RemoveSysHosts);
    }
    return out;
}

} // namespace sphaira::openpak
