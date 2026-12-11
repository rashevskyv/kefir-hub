// Game Details → Mods tab: the game's LayeredFS mods, switched on and off by renaming
// (mod_store.hpp), and its cheats. Also the read-only ticket list of the header.
#include "ui/menus/game/game_details_internal.hpp"

#include "ui/menus/cheats_menu.hpp"
#include "ui/menus/cheats/cheat_files_menu.hpp"
#include "ui/menus/cheats/cheats_lookup.hpp"
#ifdef __SWITCH2__
#include "ui/menus/loader_mod_actions.hpp"
#endif
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "swkbd.hpp"
#include "utils/utils.hpp"
#include "yati/nx/ncm.hpp"

#include <algorithm>
#include <cstdio>

namespace sphaira::ui::menu::game {
namespace {

auto ModLabel(const std::string& name) -> std::string {
    return name.empty() ? "Unnamed mod"_i18n : name;
}

auto BlockedText() -> std::string {
    return "This mod and the game folder hold the same part. Remove one of them in the mods folder."_i18n;
}

} // namespace

void DbiDetailsMenu::LoadMods() {
    const auto app_id = CurrentEntry().app_id;
    m_mods_locked = mods::IsLocked(app_id);
    m_mods = mods::Load(app_id);
#ifdef __SWITCH2__
    m_loader_mods = mods::LoadLoaderMods(app_id);
    for (const auto& mod : m_loader_mods) {
        m_mods.push_back({mods::LoaderModLabel(mod), mod.on ? mods::State::On : mods::State::Off});
    }
#else // no cheats and no hand-made patch folders on kaiHEN
    m_cheat_files = mods::CountCheatFiles(app_id);
    // the build id comes out of the game's files: read once, and only when the tab is open.
    if (m_tab == Tab::Mods && m_module_id_game != app_id && mods::HasLoosePatchFolders()) {
        m_module_id = hats::GetBuildIdFromInstalledNcaDetailed(app_id).module_id;
        m_module_id_game = app_id;
    }
    if (m_module_id_game == app_id) {
        for (auto& patch : mods::LoadLoosePatches(m_module_id)) {
            m_mods.push_back(std::move(patch));
        }
    }
#endif
    if (m_tab == Tab::Mods) {
        m_row_index = std::clamp<s64>(m_row_index, 0, std::max<s64>(CurrentCount(), 1) - 1);
    }
}

void DbiDetailsMenu::DrawModRow(NVGcontext* vg, Theme* theme, const Vec4& v, s64 index, bool selected) {
    const auto primary = theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT);
    const auto secondary = theme->GetColour(ThemeEntryID_TEXT_INFO);
    const auto mid = v.y + v.h * 0.5f;
    const auto draw = [&](float x, float size, const NVGcolor& colour, const std::string& text) {
        gfx::drawText(vg, v.x + x, mid, size, colour, text.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    };

    if (index >= static_cast<s64>(m_mods.size())) {
        draw(15, 20.f, primary, "Cheats"_i18n); // no [ON] tag, so no room kept for one
        draw(760, 17.f, secondary, std::to_string(m_cheat_files) + " " + "files"_i18n);
        return;
    }

    const auto& mod = m_mods[index];
    const auto on = mod.state == mods::State::On;
    const auto off = mod.state == mods::State::Off;
    // on: bold green; off: plain grey; an interrupted switch: bold in the error colour
    if (off) {
        draw(15, 18.f, nvgRGB(130, 130, 130), "[OFF]");
    } else {
        gfx::drawTextBold(vg, v.x + 15, mid, 18.f, on ? nvgRGB(60, 190, 80) : theme->GetColour(ThemeEntryID_ERROR),
            on ? "[ON]" : "[FIX]", NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    }
    draw(105, 20.f, primary, ModLabel(mod.name));
#ifdef __SWITCH2__ // who reads the mod: kaiHEN itself or a game loader
    const auto* loader = LoaderModAt(index);
    const auto kind = std::string{loader ? mods::LoaderName(loader->loader) : "kaiHEN"};
#else
    const auto kind = !mod.patch ? std::string{"LayeredFS"} : !mod.layered ? "Patch"_i18n : "LayeredFS + " + "Patch"_i18n;
#endif
    draw(760, 17.f, secondary, on || off ? kind : "Interrupted. Press A."_i18n);
}

void DbiDetailsMenu::SetMod(mods::Mod mod, bool enable) {
    std::vector<std::string> turned_off;
    const auto rc = mod.loose ? mods::SetLoosePatchEnabled(mod.name, m_module_id, enable)
        : mods::SetEnabled(CurrentEntry().app_id, mod.name, enable, &turned_off);
    ProbeModsFolder(CurrentEntry()); // the badge turns grey when nothing is left on
    LoadMods();
    if (R_FAILED(rc)) {
        App::PushErrorBox(rc, rc == FsError_PathAlreadyExists ? BlockedText()
            : rc == FsError_TargetLocked ? mods::LockedText() : "A file is in use. Close the game, then finish the action."_i18n);
        return;
    }
    for (const auto& other : turned_off) {
        App::Notify("Turned off: "_i18n + ModLabel(other));
    }
    App::Notify("Applies at the next start of the game"_i18n);
}

void DbiDetailsMenu::ToggleMod() {
#ifdef __SWITCH2__
    if (const auto* loader = LoaderModAt(m_row_index)) {
        const auto mod = *loader; // the reload replaces the list
        SwitchLoaderMod(mod, !mod.on, [this](){ LoadMods(); });
        return;
    }
#endif
    if (m_row_index < static_cast<s64>(m_mods.size())) {
        const auto& mod = m_mods[m_row_index];
        SetMod(mod, mod.state == mods::State::Off);
    }
}

void DbiDetailsMenu::RenameMod(const std::string& name) {
    std::string out;
    if (R_FAILED(swkbd::ShowText(out, "Mod name"_i18n.c_str(), name.c_str(), 1, mods::MAX_NAME)) || out.empty()) {
        return;
    }
    out = mods::SafeName(out);
    for (size_t i = 0; i < m_mods.size() - m_loader_mods.size(); i++) {
        const auto& mod = m_mods[i];
        if (!mods::Same(mod.name, name) && mods::Same(mod.name, out)) {
            App::Push<OptionBox>("A mod with this name is already installed."_i18n, "OK"_i18n);
            return;
        }
    }
    App::PushErrorBox(mods::Rename(CurrentEntry().app_id, name, out), "Rename failed!"_i18n);
    LoadMods();
}

void DbiDetailsMenu::ConfirmDeleteMod(const std::string& name) {
    App::Push<OptionBox>("Delete this mod?"_i18n + "\n" + ModLabel(name),
        "Back"_i18n, "Delete"_i18n, 0, [this, name](auto op_index){
            if (!op_index || !*op_index) {
                return;
            }
            const auto app_id = CurrentEntry().app_id;
            App::Push<ProgressBox>(0, "Deleting"_i18n, ModLabel(name), [app_id, name](auto) -> Result {
                return mods::Delete(app_id, name);
            }, [this](Result rc){
                App::PushErrorBox(rc, "Delete failed!"_i18n);
                auto& entry = CurrentEntry();
                ProbeModsFolder(entry);
                m_mods_size = entry.layeredfs ? ModsFolderSize(entry.app_id) : 0;
                LoadMods();
            });
        });
}

void DbiDetailsMenu::ShowModActions() {
    if (m_row_index >= static_cast<s64>(m_mods.size())) {
        if (!CHEAT_ROWS) {
            return; // an empty list
        }
        const auto& entry = CurrentEntry();
        hats::GameCheatInfo game{};
        game.title_id = entry.app_id;
        game.name = entry.GetName();
        game.image = entry.image;
        App::Push<hats::CheatFilesMenu>(game);
        return;
    }

#ifdef __SWITCH2__
    if (const auto* loader = LoaderModAt(m_row_index)) {
        ShowLoaderModActions(*loader, [this](){ LoadMods(); });
        return;
    }
#endif

    const auto mod = m_mods[m_row_index];
    if (mod.state == mods::State::Blocked) {
        App::Push<OptionBox>(BlockedText(), "Back"_i18n, "Open mods folder"_i18n, 1, [this](auto op_index){
            if (op_index && *op_index) {
                OpenModsFolder();
            }
        });
        return;
    }

    auto options = std::make_unique<Sidebar>("Mod Actions"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    const auto add_switch = [&](const std::string& label, bool enable) {
        options->Add<SidebarEntryCallback>(label, [this, mod, enable](){ SetMod(mod, enable); }, true)->SetIcon(ActionIcon::Toggle);
    };
    if (mod.state == mods::State::Fix) {
        add_switch("Finish enabling"_i18n, true);
        add_switch("Finish disabling"_i18n, false);
    } else {
        add_switch(mod.state == mods::State::On ? "Disable"_i18n : "Enable"_i18n, mod.state == mods::State::Off);
    }
    if (mod.loose) {
        return; // somebody else's folder: switched, never renamed or deleted
    }
    if (mod.state != mods::State::Fix) {
        options->Add<SidebarEntryCallback>("Rename"_i18n, [this, name = mod.name](){ RenameMod(name); }, true)->SetIcon(ActionIcon::Edit);
    }
    options->Add<SidebarEntryCallback>("Delete"_i18n, [this, name = mod.name](){
        ConfirmDeleteMod(name);
    }, true)->SetIcon(ActionIcon::Delete);
    options->Add<SidebarEntryCallback>("Open mods folder"_i18n, [this](){ OpenModsFolder(); }, true)->SetIcon(ActionIcon::Folder);
}

// Y says what it will do to the row under the cursor. Synced from Update(), like the A
// hint: an action must not replace itself while it runs.
void DbiDetailsMenu::SyncModHint() {
    if (m_tab != Tab::Mods) {
        return;
    }
    u8 want = 0;
    if (!m_header_focus && m_row_index < static_cast<s64>(m_mods.size())) {
        const auto state = m_mods[m_row_index].state;
        want = state == mods::State::Off ? 1 : state == mods::State::On ? 2 : 0;
    }
    if (want == m_mod_hint) {
        return;
    }
    m_mod_hint = want;
    if (want) {
        SetAction(Button::Y, Action{want == 1 ? "Enable"_i18n : "Disable"_i18n, [this](){ ToggleMod(); }});
    } else {
        RemoveAction(Button::Y);
    }
}

void DbiDetailsMenu::ShowTickets() {
#ifndef __SWITCH2__ // not readable there: that header row shows memory sizes
    if (m_tickets.empty()) {
        App::Notify("No rights IDs or tickets"_i18n);
        return;
    }
    PopupList::Items items;
    for (const auto& t : m_tickets) {
        char line[160];
        std::snprintf(line, sizeof(line), "%s  %s · key generation %u · %s",
            utils::hexIdToStr(t.id).str, ncm::GetMetaTypeStr(t.meta_type), t.key_generation,
            t.ticket_size ? "Common" : (t.personalized ? "Personalized" : "Missing"));
        items.emplace_back(line);
    }
    App::Push<PopupList>("Tickets"_i18n, items, [](auto){});
#endif
}

} // namespace sphaira::ui::menu::game
