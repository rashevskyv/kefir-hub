#include "ui/menus/loader_mod_actions.hpp"

#include "ui/menus/filebrowser.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "mod_store.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"

namespace sphaira::ui::menu {
namespace {

auto FailText(Result rc) -> std::string {
    return rc == FsError_TargetLocked ? mods::LockedText() : "A file is in use. Close the game, then finish the action."_i18n;
}

void ConfirmDelete(const mods::LoaderMod& mod, std::function<void()> done) {
    const auto label = mods::LoaderModLabel(mod);
    App::Push<OptionBox>("Delete this mod?"_i18n + "\n" + label, "Back"_i18n, "Delete"_i18n, 0, [mod, label, done](auto op_index) {
        if (!op_index || !*op_index) {
            return;
        }
        App::Push<ProgressBox>(0, "Deleting"_i18n, label, [mod](auto) -> Result {
            return mods::DeleteLoaderMod(mod);
        }, [done](Result rc) {
            done();
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, FailText(rc));
            }
        });
    });
}

} // namespace

void SwitchLoaderMod(const mods::LoaderMod& mod, bool enable, const std::function<void()>& done) {
    const auto rc = mods::SetLoaderMod(mod, enable);
    done();
    if (R_FAILED(rc)) {
        App::PushErrorBox(rc, FailText(rc));
        return;
    }
    App::Notify("Applies at the next start of the game"_i18n);
}

void ShowLoaderModActions(const mods::LoaderMod& mod, std::function<void()> done) {
    auto options = std::make_unique<Sidebar>("Mod Actions"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    options->Add<SidebarEntryCallback>(mod.on ? "Disable"_i18n : "Enable"_i18n, [mod, done]() {
        SwitchLoaderMod(mod, !mod.on, done);
    }, true)->SetIcon(ActionIcon::Toggle);
    if (mod.name != ".") { // that one is all of mods/, the other mods too
        options->Add<SidebarEntryCallback>("Delete"_i18n, [mod, done]() {
            ConfirmDelete(mod, done);
        }, true)->SetIcon(ActionIcon::Delete);
    }
    options->Add<SidebarEntryCallback>("Open mods folder"_i18n, [path = mods::LoaderModPath(mod)]() {
        constexpr filebrowser::FsEntry sd{"microSD card", "/", filebrowser::FsType::Sd};
        App::Push<filebrowser::Menu>(MenuFlag_None, sd, fs::FsPath{path});
    }, true)->SetIcon(ActionIcon::Folder);
}

} // namespace sphaira::ui::menu
