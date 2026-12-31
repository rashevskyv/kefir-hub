// Switch 2: take the console's modules for Switch 1 games for NX2 Flow, so the user has nothing to prepare.
// Ported from NX2 Flow (GPL-2.0-or-later): menu/source/compat_extract.cpp.

#include "ui/menus/nup_games.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nup_launch.hpp"
#include "nx2_compat.hpp"

#include <memory>

namespace sphaira::ui::menu::nup_games {
namespace {

// this process's code, piece by piece, as the kernel's map has it
auto CodePieces() -> std::vector<nx2_compat::Piece> {
    std::vector<nx2_compat::Piece> out;
    u64 at{};
    for (;;) {
        MemoryInfo mi{};
        u32 page{};
        if (R_FAILED(svcQueryMemory(&mi, &page, at))) {
            break;
        }
        const auto type = mi.type & 0xFF;
        if (type == MemType_CodeStatic || type == MemType_CodeMutable) {
            out.push_back({reinterpret_cast<const u8*>(mi.addr), mi.addr, mi.size, mi.perm & 7u});
        }
        const u64 next = mi.addr + mi.size;
        if (next <= at) {
            break;
        }
        at = next;
    }
    return out;
}

// through a .tmp file, read back before it takes its name: the loader must not find half a module
Result WriteModule(const nx2_compat::Module& m, const char* path) {
    auto nso = nx2_compat::MakeNso(m);
    sha256CalculateHash(nso.data() + 0x40, nso.data() + 0x100, nso.size() - 0x100);

    const auto packed = nx2_compat::ZstdStore(nso);

    fs::FsNativeSd sd;
    const fs::FsPath tmp{std::string{path} + ".tmp"};
    R_TRY(sd.write_entire_file(tmp, packed));
    std::vector<u8> back;
    R_TRY(sd.read_entire_file(tmp, back));
    R_UNLESS(back == packed, Result_CompressFailed);
    sd.DeleteFile(fs::FsPath{path}); // fails when there is none
    return sd.RenameFile(tmp, fs::FsPath{path});
}

} // namespace

bool TakeSwitch1Modules(std::function<void()> done) {
    u64 program{};
    svcGetInfo(&program, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0);
    log_write("[NUP] running over %016lx\n", program);
    if (HasSwitch1Modules()) {
        return false;
    }

    // the console maps the modules only into a Switch 1 title's process
    const bool over_switch1 = (program >> 56) == 0x01;
    auto modules = std::make_shared<std::array<nx2_compat::Module, 3>>();
    std::string why;
    if (!over_switch1 || !nx2_compat::FindModules(CodePieces(), *modules, why)) {
        if (over_switch1 || done) { // errors.txt: log.txt keeps only the last three starts
            log_write_error("[NUP] no Switch 1 modules over %016lx: %s", program, over_switch1 ? why.c_str() : "not a Switch 1 title");
        }
        if (done) {
            App::Push<OptionBox>("Switch 1 games cannot start yet. Restart Kefir Hub from a Switch 1 game, once: close this game (HOME, then X) and start a Switch 1 game while you hold R. If this message comes again, use another Switch 1 game."_i18n, "OK"_i18n);
        }
        return false;
    }

    App::Push<ProgressBox>(0, "Games"_i18n, "Preparing files..."_i18n, [modules](auto) -> Result {
        fs::FsNativeSd sd;
        sd.CreateDirectoryRecursively(fs::FsPath{"/nx2-flow/compat"}); // may exist already
        for (std::size_t k = 0; k < modules->size(); k++) {
            R_TRY(WriteModule((*modules)[k], nup_launch::FLOW_MODULES[k]));
        }
        R_SUCCEED();
    }, [done](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Failed to write temporary file"_i18n);
        } else if (done) {
            done();
        } else {
            App::Notify("Switch 1 games can now be started."_i18n);
        }
    });
    return true;
}

bool HasSwitch1Modules() {
    fs::FsNativeSd sd;
    for (const auto* path : nup_launch::FLOW_MODULES) {
        if (!sd.FileExists(fs::FsPath{path})) {
            return false;
        }
    }
    return true;
}

} // namespace sphaira::ui::menu::nup_games
