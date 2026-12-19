#include "rom_target.hpp"
#include "rom_unpack.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/popup_list.hpp"
#include "ui/menus/filebrowser.hpp"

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
    const std::string text = std::string{TargetWord(t)} + "\n" + (t == Target::Custom ? CustomBase() + "\n" : std::string{});
    sd.write_entire_file(TARGET_PATH, std::vector<u8>{text.begin(), text.end()});
}

} // namespace

bool LoadTarget() {
    std::vector<u8> data;
    fs::FsNativeSd sd;
    if (R_FAILED(sd.GetFsOpenResult()) || R_FAILED(sd.read_entire_file(TARGET_PATH, data)) || data.empty()) return false;
    Target t{};
    const std::string_view text{reinterpret_cast<const char*>(data.data()), data.size()};
    if (!ParseTarget(text, t)) return false;
    if (t == Target::Custom) {
        const auto base = ParseCustomBase(text);
        if (base.empty()) return false;
        SetCustomBase(base);
    }
    SetCurrentTarget(t);
    return true;
}

void ChooseTarget(std::function<void()> done) {
    // the emulators that stand on the card first; the user's own folder is always the last row
    fs::FsNativeSd sd;
    std::vector<Target> targets;
    if (sd.DirExists(fs::FsPath{"/tico"})) targets.push_back(Target::Tico);
    if (sd.DirExists(fs::FsPath{"/roms"}) || sd.DirExists(fs::FsPath{"/retroarch"}) || targets.empty()) targets.push_back(Target::RetroArch);
    targets.push_back(Target::Custom);

    ui::PopupList::Items names;
    for (const auto t : targets) {
        names.push_back(t == Target::Tico ? "Tico  (/tico/roms/<console>/)"
            : t == Target::RetroArch ? "RetroArch  (/roms/<console>/)"
            : "Own folder...");
    }
    const bool chosen = LoadTarget();
    s64 now = 0;
    for (size_t i = 0; chosen && i < targets.size(); i++) {
        if (targets[i] == CurrentTarget()) now = static_cast<s64>(i);
    }
    auto menu = std::make_unique<ui::PopupList>("Where should the games go?"_i18n, names, [done, targets](auto op) {
        if (!op || *op < 0 || *op >= static_cast<s64>(targets.size())) return; // cancel: nothing is downloaded
        const auto target = targets[*op];
        if (target != Target::Custom) {
            SetCurrentTarget(target);
            Save(target);
            log_write("[roms] the games go to %s\n", TargetWord(target));
            if (done) done();
            return;
        }
        auto browser = std::make_unique<ui::menu::filebrowser::Menu>(ui::menu::MenuFlag_None);
        browser->SetFolderPicker([done](const fs::FsPath& folder) {
            SetCustomBase(folder.toString());
            SetCurrentTarget(Target::Custom);
            Save(Target::Custom);
            log_write("[roms] the games go to %s/<console>/\n", CustomBase().c_str());
            if (done) done();
        }, "Select the folder for the games"_i18n, "The games go to a subfolder of this folder, one per system. Use it?"_i18n);
        App::Push(std::move(browser));
    }, now);
    menu->SetMenuStyle(true);
    App::Push(std::move(menu));
}

// asked every time a collection opens (a cancel stops it); the last answer is the one selected
void EnsureTarget(std::function<void()> next) {
    ChooseTarget(std::move(next));
}

} // namespace sphaira::rom
