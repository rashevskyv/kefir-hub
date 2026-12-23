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

void ConfirmDelete(const std::vector<mods::LoaderMod>& targets, std::function<void()> done) {
    std::string list;
    for (const auto& mod : targets) {
        list += (list.empty() ? "" : ", ") + mods::LoaderModLabel(mod);
    }
    const auto question = targets.size() > 1 ? "Delete these mods?"_i18n : "Delete this mod?"_i18n;
    App::Push<OptionBox>(question + "\n" + list, "Back"_i18n, "Delete"_i18n, 0, [targets, list, done](auto op_index) {
        if (!op_index || !*op_index) {
            return;
        }
        App::Push<ProgressBox>(0, "Deleting"_i18n, list, [targets](auto) -> Result {
            for (const auto& mod : targets) {
                R_TRY(mods::DeleteLoaderMod(mod));
            }
            R_SUCCEED();
        }, [done](Result rc) {
            done();
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, FailText(rc));
            }
        });
    });
}

} // namespace

void SwitchLoaderMods(std::vector<mods::LoaderMod> targets, bool enable, const std::function<void()>& done) {
    std::vector<std::string> groups;
    for (const auto& mod : targets) {
        groups.push_back(mods::OneAtATime(mod.loader) ? mod.home : std::string{});
    }
    if (enable && mods::ExclusiveClash(groups)) {
        App::Notify("Only one of these mods can be on at a time."_i18n);
        return;
    }
    std::erase_if(targets, [enable](const mods::LoaderMod& mod) { return mod.on == enable; });
    if (targets.empty()) {
        return;
    }
    Result failed{};
    for (const auto& mod : targets) {
        if (const auto rc = mods::SetLoaderMod(mod, enable); R_FAILED(rc)) {
            failed = rc;
        }
    }
    done();
    if (R_FAILED(failed)) {
        App::PushErrorBox(failed, FailText(failed));
        return;
    }
    App::Notify("Applies at the next start of the game"_i18n);
}

void ShowLoaderModActions(std::vector<mods::LoaderMod> targets, std::function<void()> done) {
    if (targets.empty()) {
        return;
    }
    const bool one = targets.size() == 1;
    auto options = std::make_unique<Sidebar>(one ? mods::LoaderModLabel(targets.front())
        : std::to_string(targets.size()) + " " + "selected"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    const auto count = one ? std::string{} : " (" + std::to_string(targets.size()) + ")";
    const auto add_switch = [&](const std::string& label, bool enable) {
        options->Add<SidebarEntryCallback>(label + count, [targets, enable, done]() {
            SwitchLoaderMods(targets, enable, done);
        }, true)->SetIcon(ActionIcon::Toggle);
    };
    if (!one || !targets.front().on) {
        add_switch("Enable"_i18n, true);
    }
    if (!one || targets.front().on) {
        add_switch("Disable"_i18n, false);
    }

    auto deletable = targets;
    std::erase_if(deletable, [](const mods::LoaderMod& mod) { return mod.name == "."; }); // that one is all of mods/, the other mods too
    if (!deletable.empty()) {
        options->Add<SidebarEntryCallback>("Delete"_i18n + count, [deletable, done]() {
            ConfirmDelete(deletable, done);
        }, true)->SetIcon(ActionIcon::Delete);
    }
    if (one) {
        options->Add<SidebarEntryCallback>("Open mods folder"_i18n, [path = mods::LoaderModPath(targets.front())]() {
            constexpr filebrowser::FsEntry sd{"microSD card", "/", filebrowser::FsType::Sd};
            App::Push<filebrowser::Menu>(MenuFlag_None, sd, fs::FsPath{path});
        }, true)->SetIcon(ActionIcon::Folder);
    }
}

} // namespace sphaira::ui::menu
