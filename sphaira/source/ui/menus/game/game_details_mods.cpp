// Game Details → Mods tab: the game's LayeredFS mods, switched on and off by renaming
// (mod_store.hpp), and its cheats. Also the read-only ticket list of the header.
#include "ui/menus/game/game_details_internal.hpp"

#include "ui/menus/cheats_menu.hpp"
#include "ui/menus/cheats/cheat_files_menu.hpp"
#include "ui/menus/cheats/cheats_lookup.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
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
#include <optional>

namespace sphaira::ui::menu::game {
namespace {

auto ModLabel(const std::string& name) -> std::string {
    return name.empty() ? "Unnamed mod"_i18n : name;
}

auto BlockedText() -> std::string {
    return "This mod and the game folder hold the same part. Remove one of them in the mods folder."_i18n;
}

#ifndef __SWITCH2__
// "low memory · 0.8 sec": how Kefir built the mods at the game's last start, and how long it took.
auto BuildInfoText(const mods::BuildInfo& info) -> std::string {
    if (info.builder == mods::Builder::None) {
        return "not loaded"_i18n;
    }
    char time[32];
    std::snprintf(time, sizeof(time), "%.1f ", info.ms / 1000.0);
    auto text = (info.builder == mods::Builder::LowMemory ? "low memory"_i18n + " · " : std::string{}) + time + "sec"_i18n;
    if (info.hidden) { // two mods that are on hold the same file: one of them wins it
        text += " · " + std::to_string(info.hidden) + " " + "files overlap"_i18n;
    }
    return text;
}
#endif

} // namespace

auto DbiDetailsMenu::ModKey(size_t row) const -> std::string {
    if (const auto* loader = LoaderModAt(row)) {
        return loader->home + "/" + loader->name;
    }
    return (m_mods[row].loose ? "p:" : "m:") + m_mods[row].name;
}

void DbiDetailsMenu::LoadMods() {
    // switching renames folders, so a reload may reorder the list: ticks are kept by mod.
    std::vector<std::string> ticked;
    if (m_tab == Tab::Mods) {
        for (size_t i = 0; i < m_row_marks.size() && i < m_mods.size(); i++) {
            if (m_row_marks[i]) {
                ticked.push_back(ModKey(i));
            }
        }
    }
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
    // Kefir writes the file only while the setting is on: with it off the file is an old one.
    m_build_info.reset();
    std::vector<u8> info;
    if (settings::detail::IniValueEquals("/atmosphere/config/system_settings.ini", "atmosphere", mods::LOW_MEMORY_KEY, "u8!0x1") &&
        R_SUCCEEDED(fs::FsNativeSd().read_entire_file(fs::AppendPath(title::GetContentsPath(app_id), mods::BUILD_INFO_FILE), info))) {
        m_build_info = mods::ParseBuildInfo({reinterpret_cast<const char*>(info.data()), info.size()});
    }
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
        m_row_marks.assign(m_mods.size(), 0);
        for (size_t i = 0; i < m_mods.size(); i++) {
            m_row_marks[i] = CanMark(i) && std::ranges::find(ticked, ModKey(i)) != ticked.end();
        }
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
    auto kind = !mod.patch ? std::string{"LayeredFS"} : !mod.layered ? "Patch"_i18n : "LayeredFS + " + "Patch"_i18n;
    if (on && mod.layered && m_build_info) {
        kind += " · " + BuildInfoText(*m_build_info);
    }
#endif
    draw(760, 17.f, secondary, on || off ? kind : "Interrupted. Press A."_i18n);
}

// switches every chosen mod that is not there yet, then reloads and says so once.
void DbiDetailsMenu::SwitchMods(const std::vector<size_t>& rows, bool enable) {
    struct Wanted {
        mods::Mod mod;
        std::optional<mods::LoaderMod> loader;
    };
    std::vector<Wanted> work; // copies: switching reloads the lists
    std::vector<std::string> groups;
    for (const auto row : rows) {
        if (row >= m_mods.size()) {
            continue; // the cheats row
        }
        const auto& mod = m_mods[row];
        if (mod.state == mods::State::Blocked) {
            App::Push<OptionBox>(BlockedText(), "OK"_i18n);
            return;
        }
        const auto* loader = LoaderModAt(row);
        // ponytail: every LayeredFS mod that does not stack is one group; two that touch
        // different titles (game and DLC) could be on together, switch those one by one.
        groups.push_back(loader ? (mods::OneAtATime(loader->loader) ? loader->home : std::string{})
            : std::string{mod.layered && !mod.stacks ? "LayeredFS" : ""});
        if (mod.state != (enable ? mods::State::On : mods::State::Off)) {
            work.push_back({mod, loader ? std::optional{*loader} : std::nullopt});
        }
    }
    if (enable && mods::ExclusiveClash(groups)) {
        App::Notify("Only one of these mods can be on at a time."_i18n);
        return;
    }
    if (work.empty()) {
        return;
    }

    Result failed{};
    std::vector<std::string> turned_off;
    for (const auto& [mod, loader] : work) {
        Result rc{};
#ifdef __SWITCH2__
        if (loader) {
            rc = mods::SetLoaderMod(*loader, enable);
        } else
#endif
        rc = mod.loose ? mods::SetLoosePatchEnabled(mod.name, m_module_id, enable)
            : mods::SetEnabled(CurrentEntry().app_id, mod.name, enable, &turned_off);
        if (R_FAILED(rc)) {
            failed = rc;
        }
    }
    ProbeModsFolder(CurrentEntry()); // the badge turns grey when nothing is left on
    LoadMods();
    if (R_FAILED(failed)) {
        App::PushErrorBox(failed, failed == FsError_PathAlreadyExists ? BlockedText()
            : failed == FsError_TargetLocked ? mods::LockedText() : "A file is in use. Close the game, then finish the action."_i18n);
        return;
    }
    for (const auto& other : turned_off) {
        App::Notify("Turned off: "_i18n + ModLabel(other));
    }
    App::Notify("Applies at the next start of the game"_i18n);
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

void DbiDetailsMenu::ConfirmDeleteModRows(const std::vector<size_t>& rows) {
    std::vector<std::string> names;          // the game's own mods
    std::vector<mods::LoaderMod> of_loaders; // Switch 2
    std::string list;
    for (const auto row : rows) {
        const auto* loader = LoaderModAt(row);
        // a hand-made patch folder and "all of mods/" are never deleted from here.
        if (loader ? loader->name == "." : m_mods[row].loose) {
            continue;
        }
        if (loader) {
            of_loaders.push_back(*loader);
        } else {
            names.push_back(m_mods[row].name);
        }
        list += (list.empty() ? "" : ", ") + ModLabel(m_mods[row].name);
    }
    if (list.empty()) {
        return;
    }
    const auto question = names.size() + of_loaders.size() > 1 ? "Delete these mods?"_i18n : "Delete this mod?"_i18n;
    App::Push<OptionBox>(question + "\n" + list,
        "Back"_i18n, "Delete"_i18n, 0, [this, names, of_loaders, list](auto op_index){
            if (!op_index || !*op_index) {
                return;
            }
            const auto app_id = CurrentEntry().app_id;
            App::Push<ProgressBox>(0, "Deleting"_i18n, list, [app_id, names, of_loaders](auto) -> Result {
                for (const auto& name : names) {
                    R_TRY(mods::Delete(app_id, name));
                }
#ifdef __SWITCH2__
                for (const auto& mod : of_loaders) {
                    R_TRY(mods::DeleteLoaderMod(mod));
                }
#endif
                R_SUCCEED();
            }, [this](Result rc){
                App::PushErrorBox(rc, "Delete failed!"_i18n);
                auto& entry = CurrentEntry();
                ProbeModsFolder(entry);
                m_mods_size = entry.layeredfs ? ModsFolderSize(entry.app_id) : 0;
                m_row_marks.clear();
                LoadMods();
            });
        });
}

// A and +: the menu of the ticked mods, or of the row under the cursor.
void DbiDetailsMenu::ShowModActions() {
    const auto targets = RowTargets();
    if (targets.size() > 1) {
        auto options = std::make_unique<Sidebar>("Mod Actions"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        const auto count = " (" + std::to_string(targets.size()) + ")";
        options->Add<SidebarEntryCallback>("Enable"_i18n + count, [this, targets](){ SwitchMods(targets, true); }, true)->SetIcon(ActionIcon::Toggle);
        options->Add<SidebarEntryCallback>("Disable"_i18n + count, [this, targets](){ SwitchMods(targets, false); }, true)->SetIcon(ActionIcon::Toggle);
        options->Add<SidebarEntryCallback>("Delete"_i18n + count, [this, targets](){ ConfirmDeleteModRows(targets); }, true)->SetIcon(ActionIcon::Delete);
        options->Add<SidebarEntryCallback>("Open mods folder"_i18n, [this](){ OpenModsFolder(); }, true)->SetIcon(ActionIcon::Folder);
        return;
    }

    const auto row = targets.empty() ? static_cast<size_t>(m_row_index) : targets.front();
    if (row >= m_mods.size()) {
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
    if (const auto* loader = LoaderModAt(row)) {
        ShowLoaderModActions({*loader}, [this](){ LoadMods(); });
        return;
    }
#endif

    const auto mod = m_mods[row];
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
        options->Add<SidebarEntryCallback>(label, [this, row, enable](){ SwitchMods({row}, enable); }, true)->SetIcon(ActionIcon::Toggle);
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
    options->Add<SidebarEntryCallback>("Delete"_i18n, [this, row](){
        ConfirmDeleteModRows({row});
    }, true)->SetIcon(ActionIcon::Delete);
    options->Add<SidebarEntryCallback>("Open mods folder"_i18n, [this](){ OpenModsFolder(); }, true)->SetIcon(ActionIcon::Folder);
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
