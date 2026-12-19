#include "rom_target.hpp"
#include "rom_unpack.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/popup_list.hpp"

#include <memory>
#include <string>
#include <vector>

namespace sphaira::rom {
namespace {

constexpr const char* TARGET_PATH = "/config/kefir/roms_target.txt";

void Save(Target t) {
    fs::FsNativeSd sd;
    if (R_FAILED(sd.GetFsOpenResult())) return;
    sd.CreateDirectoryRecursively(fs::FsPath{"/config/kefir"});
    const std::string text = std::string{TargetWord(t)} + "\n";
    sd.write_entire_file(TARGET_PATH, std::vector<u8>{text.begin(), text.end()});
}

} // namespace

bool LoadTarget() {
    std::vector<u8> data;
    fs::FsNativeSd sd;
    if (R_FAILED(sd.GetFsOpenResult()) || R_FAILED(sd.read_entire_file(TARGET_PATH, data)) || data.empty()) return false;
    Target t{};
    if (!ParseTarget(std::string_view{reinterpret_cast<const char*>(data.data()), data.size()}, t)) return false;
    SetCurrentTarget(t);
    return true;
}

void ChooseTarget(std::function<void()> done) {
    // Tico first when it is on the card: the games go where its list looks
    fs::FsNativeSd sd;
    const bool has_tico = sd.DirExists(fs::FsPath{"/tico"});
    ui::PopupList::Items names{"Tico  (/tico/roms/<console>/)", "RetroArch  (/roms/<console>/)"};
    const bool chosen = LoadTarget();
    const s64 now = chosen ? (CurrentTarget() == Target::Tico ? 0 : 1) : (has_tico ? 0 : 1);
    auto menu = std::make_unique<ui::PopupList>("Which emulator are the games for?"_i18n, names, [done](auto op) {
        if (!op || *op < 0 || *op > 1) return;
        const auto target = *op == 0 ? Target::Tico : Target::RetroArch;
        SetCurrentTarget(target);
        Save(target);
        log_write("[roms] the games go to %s\n", TargetWord(target));
        if (done) done();
    }, now);
    menu->SetMenuStyle(true);
    App::Push(std::move(menu));
}

void EnsureTarget(std::function<void()> next) {
    if (LoadTarget()) {
        if (next) next();
        return;
    }
    ChooseTarget(std::move(next));
}

} // namespace sphaira::rom
