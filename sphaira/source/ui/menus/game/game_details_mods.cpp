// Game Details → Mods tab: the game's LayeredFS mods, switched on and off by renaming
// (mod_store.hpp), and its cheats. Also the read-only ticket list of the header.
#include "ui/menus/game/game_details_internal.hpp"

#include "ui/menus/cheats_menu.hpp"
#include "ui/menus/cheats/cheat_files_menu.hpp"
#include "ui/menus/cheats/cheats_lookup.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/translation_page.hpp"
#ifdef __SWITCH2__
#include "ui/menus/loader_mod_actions.hpp"
#endif
#include "ui/badge_capsule.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "forced_language.hpp"
#include "i18n.hpp"
#include "mod_update.hpp"
#include "swkbd.hpp"
#include "utils/utils.hpp"
#include "yati/nx/ncm.hpp"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <set>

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

// the game and the mods that are on together, as one text.
auto MergeKey(u64 app_id) -> std::string {
    auto key = std::to_string(app_id);
    for (const auto& root : mods::StackedRoots(app_id)) {
        key += "/" + root;
    }
    return key;
}

// what AfterModsChanged looked at in this run of Kefir Hub: a game with nothing to merge is
// walked once, and a merge that failed is not tried in a loop. Only the UI thread uses it.
std::set<std::string> g_merge_checked;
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
    m_forced_language = forced_language::Get(app_id); // a translation switched on sets it
#ifdef __SWITCH2__
    m_loader_mods = mods::LoadLoaderMods(app_id);
    for (const auto& mod : m_loader_mods) {
        m_mods.push_back({mods::LoaderModLabel(mod), mod.on ? mods::State::On : mods::State::Off});
    }
#else // no cheats and no hand-made patch folders on kaiHEN
    m_cheat_files = mods::CountCheatFiles(app_id);
    m_merge = mods::merge::Refresh(app_id, !m_mods.empty());
    if (m_merge.kind != mods::merge::Kind::None) { // not a mod: the row that switches the merged files
        mods::Mod row{std::string{mods::merge::MERGED_NAME}, mods::merge::StateOf(m_merge.kind)};
        row.generated = true;
        m_mods.push_back(std::move(row));
    }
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
    draw(105, 20.f, primary, mod.generated ? "Merged files of mods"_i18n
        : !mod.passport.name.empty() ? mod.passport.name : ModLabel(mod.name));
    if (mods::HasUpdate(mod.passport)) { // found on the "Game translations" page
        const auto label = "Updates"_i18n;
        const auto h = gfx::listCapsuleHeight(), font = gfx::listCapsuleFont();
        const auto w = gfx::capsuleTextWidth(vg, font, label.c_str()) + gfx::CAPSULE_DOT_W;
        gfx::drawCapsule(vg, v.x + 745 - w, mid - h / 2, w, h, font, GameBadgeInk("Update"), label.c_str(), true);
    }
    const auto version = mod.passport.version.empty() ? std::string{} : " · " + mod.passport.version;
#ifdef __SWITCH2__ // who reads the mod: kaiHEN itself or a game loader
    const auto* loader = LoaderModAt(index);
    const auto kind = std::string{loader ? mods::LoaderName(loader->loader) : "kaiHEN"} + version;
#else
    auto kind = !mod.patch ? std::string{"LayeredFS"} : !mod.layered ? "Patch"_i18n : "LayeredFS + " + "Patch"_i18n;
    kind += version;
    if (mod.generated) {
        const auto merged = m_merge.manifest.Merged();
        const auto rest = m_merge.manifest.files.size() - merged;
        kind = !on ? std::string{} : std::to_string(merged) + " " + "merged"_i18n + (rest ? " · " + std::to_string(rest) + " " + "first mod wins"_i18n : std::string{});
        if (!on && !off) {
            draw(760, 17.f, secondary, "Out of date. Press A."_i18n);
            return;
        }
    } else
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
#ifndef __SWITCH2__
    if (rows.size() == 1 && rows[0] < m_mods.size() && m_mods[rows[0]].generated) {
        if (m_merge.kind != (enable ? mods::merge::Kind::On : mods::merge::Kind::Off)) {
            SetMerge(enable);
        }
        return;
    }
#endif
    for (const auto row : rows) {
        if (row >= m_mods.size()) {
            continue; // the cheats row
        }
        const auto& mod = m_mods[row];
        if (mod.generated) {
            continue; // switched from its own menu
        }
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
    LoadMods();
    ProbeModsFolder(CurrentEntry()); // the badge turns grey when nothing is left on
    if (R_FAILED(failed)) {
        App::PushErrorBox(failed, failed == FsError_PathAlreadyExists ? BlockedText()
            : failed == FsError_TargetLocked ? mods::LockedText() : "A file is in use. Close the game, then finish the action."_i18n);
        return;
    }
    for (const auto& other : turned_off) {
        App::Notify("Turned off: "_i18n + ModLabel(other));
    }
    App::Notify("Applies at the next start of the game"_i18n);
#ifndef __SWITCH2__
    AfterModsChanged();
#endif
}

#ifndef __SWITCH2__
// the mods of the game changed. Files that several mods changed are merged for the game
// (mod_merge_store.hpp): the user is asked once, then it is done after every change.
void DbiDetailsMenu::AfterModsChanged() {
    using mods::merge::Kind;
    if (m_merge.kind == Kind::On || m_merge.kind == Kind::Off || m_merge.stopped) {
        return; // a merge that did not end waits for A on its row
    }
    const auto app_id = CurrentEntry().app_id;
    if (mods::StackedRoots(app_id).size() < 2 || !g_merge_checked.insert(MergeKey(app_id)).second) {
        return;
    }
    if (m_merge.kind == Kind::Pending) {
        StartMerge(); // agreed before
        return;
    }
    const auto found = std::make_shared<u32>();
    App::Push<ProgressBox>(0, "Checking..."_i18n, CurrentEntry().GetName(), [app_id, found](auto pbox) -> Result {
        return mods::merge::Check(pbox, app_id, *found);
    }, [this, app_id, found](Result rc){
        if (R_FAILED(rc) || !*found) {
            return; // nothing to merge: asked at the next change
        }
        App::Push<OptionBox>("Several of the mods that are on change the same files. Kefir Hub can merge these files so that the mods work together. Your mods are not changed. You can switch this off in the list of mods. Merge?"_i18n,
            "Not now"_i18n, "Yes"_i18n, 1, [this, app_id](auto op_index){
                if (op_index && *op_index) {
                    StartMerge();
                    return;
                }
                mods::merge::SetOff(app_id); // the row in the list keeps the answer and switches it back on
                LoadMods();
            });
    });
}

// the row of the merged files, switched like a mod.
void DbiDetailsMenu::SetMerge(bool on) {
    if (on) {
        StartMerge();
        return;
    }
    const auto rc = mods::merge::SetOff(CurrentEntry().app_id);
    App::PushErrorBox(rc, "A file is in use. Close the game, then finish the action."_i18n);
    LoadMods();
    if (R_SUCCEEDED(rc)) {
        App::Notify("Applies at the next start of the game"_i18n);
    }
}

void DbiDetailsMenu::StartMerge() {
    struct Out {
        mods::merge::Manifest manifest;
        bool no_game{};
    };
    const auto out = std::make_shared<Out>();
    const auto app_id = CurrentEntry().app_id;
    App::Push<ProgressBox>(0, "Merging"_i18n, CurrentEntry().GetName(), [app_id, out](auto pbox) -> Result {
        return mods::merge::Run(pbox, app_id, out->manifest, out->no_game);
    }, [this, app_id, out](Result rc){
        LoadMods();
        if (rc == Result_TransferCancelled) {
            return; // the row says it is out of date
        }
        if (R_SUCCEEDED(rc) && !out->no_game) {
            g_merge_checked.erase(MergeKey(app_id)); // the next change of these mods merges again
        }
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Merge failed!"_i18n);
        } else if (out->no_game) {
            App::Push<OptionBox>("The console keys (prod.keys) are missing, outdated or do not fit this console. Kefir Hub needs them to read and rebuild the game."_i18n, "OK"_i18n);
        } else if (!out->manifest.files.empty()) {
            App::Notify("Merged files of mods"_i18n + ": " + std::to_string(out->manifest.Merged()));
        }
    });
}

// A on the row of the merged files.
void DbiDetailsMenu::ShowMergeActions() {
    using mods::merge::Kind;
    auto options = std::make_unique<Sidebar>("Merged files of mods"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));
    if (m_merge.kind != Kind::On) {
        options->Add<SidebarEntryCallback>("Enable"_i18n, [this](){ SetMerge(true); }, true)->SetIcon(ActionIcon::Toggle);
    }
    if (m_merge.kind != Kind::Off) {
        options->Add<SidebarEntryCallback>("Disable"_i18n, [this](){ SetMerge(false); }, true)->SetIcon(ActionIcon::Toggle);
    }
    if (m_merge.kind == Kind::On && !m_merge.manifest.files.empty()) {
        options->Add<SidebarEntryCallback>("Shared files"_i18n, [this](){
            const auto& manifest = m_merge.manifest;
            PopupList::Items items;
            for (const auto& f : manifest.files) {
                std::string names;
                for (const auto root : f.roots) {
                    names += (names.empty() ? "" : " + ") + ModLabel(manifest.roots[root]);
                }
                items.emplace_back("[" + (f.merged ? "merged"_i18n : "first mod wins"_i18n) + "] " + f.path + " · " + names);
            }
            App::Push<PopupList>("Shared files"_i18n + ": " + std::to_string(items.size()) + " · " + "merged"_i18n + ": " + std::to_string(manifest.Merged()), items, [](auto){});
        }, true)->SetIcon(ActionIcon::Folder);
    }
}
#endif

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
#ifndef __SWITCH2__
    AfterModsChanged();
#endif
}

void DbiDetailsMenu::ConfirmDeleteModRows(const std::vector<size_t>& rows) {
    std::vector<std::string> names;          // the game's own mods
    std::vector<mods::LoaderMod> of_loaders; // Switch 2
    std::string list;
    for (const auto row : rows) {
        const auto* loader = LoaderModAt(row);
        // a hand-made patch folder and "all of mods/" are never deleted from here.
        if (loader ? loader->name == "." : m_mods[row].loose || m_mods[row].generated) {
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
            if (App::HasActiveTransfer() || App::GetProgressActive()) {
                App::Notify("Another transfer is in progress."_i18n);
                return;
            }
            const auto app_id = CurrentEntry().app_id;
            auto box = std::make_unique<ui::ProgressBox>(0, "Deleting"_i18n, list, [app_id, names, of_loaders](auto pbox) -> Result {
                for (const auto& name : names) {
                    R_TRY(mods::Delete(app_id, name, pbox));
                }
#ifdef __SWITCH2__
                for (const auto& mod : of_loaders) {
                    R_TRY(mods::DeleteLoaderMod(mod));
                }
#endif
                R_SUCCEED();
            }, [this, app_id, lifetime = std::weak_ptr<int>{m_lifetime}](Result rc){
                App::PushErrorBox(rc, "Delete failed!"_i18n);
                if (lifetime.expired() || CurrentEntry().app_id != app_id) {
                    return;
                }
                auto& entry = CurrentEntry();
                if (m_tab == Tab::Mods) m_row_marks.clear();
                LoadMods(); // first: it removes merged files that no mod is left for
                ProbeModsFolder(entry);
                m_mods_size = entry.layeredfs ? ModsFolderSize(entry.app_id) : 0;
#ifndef __SWITCH2__
                AfterModsChanged();
#endif
            });
            App::PushTransfer(std::move(box));
        });
}

// A and +: the menu of the ticked mods, or of the row under the cursor.
void DbiDetailsMenu::ShowModActions() {
    const auto targets = RowTargets();
    if (targets.size() > 1) {
        auto options = std::make_unique<Sidebar>(std::to_string(targets.size()) + " " + "selected"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        const auto count = " (" + std::to_string(targets.size()) + ")";
        options->Add<SidebarEntryCallback>("Enable"_i18n + count, [this, targets](){ SwitchMods(targets, true); }, true)->SetIcon(ActionIcon::Toggle);
        options->Add<SidebarEntryCallback>("Disable"_i18n + count, [this, targets](){ SwitchMods(targets, false); }, true)->SetIcon(ActionIcon::Toggle);
        options->Add<SidebarEntryCallback>("Open mods folder"_i18n, [this](){ OpenModsFolder(); }, true)->SetIcon(ActionIcon::Folder);
        options->Add<SidebarEntryCallback>("Delete"_i18n + count, [this, targets](){ ConfirmDeleteModRows(targets); }, true)->SetIcon(ActionIcon::Delete);
        AddGameActions(options.get());
        return;
    }

    const auto row = targets.empty() ? static_cast<size_t>(m_row_index) : targets.front();
    if (row >= m_mods.size()) {
        if (!CHEAT_ROWS) {
            ShowGameActions(); // an empty list
            return;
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
#ifndef __SWITCH2__
    if (mod.generated) {
        ShowMergeActions();
        return;
    }
#endif
    if (mod.state == mods::State::Blocked) {
        App::Push<OptionBox>(BlockedText(), "Back"_i18n, "Open mods folder"_i18n, 1, [this](auto op_index){
            if (op_index && *op_index) {
                OpenModsFolder();
            }
        });
        return;
    }

    auto options = std::make_unique<Sidebar>(ModLabel(mod.name), Sidebar::Side::RIGHT);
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
    if (!mod.passport.id.empty() && !mod.passport.index_url.empty() && mod.state != mods::State::Fix) {
        options->Add<SidebarEntryCallback>("Check for a new version"_i18n, [this, passport = mod.passport](){
            translations::OpenFor(CurrentEntry().app_id, CurrentEntry().GetName(), passport);
        }, true)->SetIcon(ActionIcon::Refresh);
    }
    if (!mod.loose) { // somebody else's folder: switched, never renamed or deleted
        if (mod.state != mods::State::Fix) {
            options->Add<SidebarEntryCallback>("Rename"_i18n, [this, name = mod.name](){ RenameMod(name); }, true)->SetIcon(ActionIcon::Edit);
        }
        options->Add<SidebarEntryCallback>("Open mods folder"_i18n, [this](){ OpenModsFolder(); }, true)->SetIcon(ActionIcon::Folder);
        options->Add<SidebarEntryCallback>("Delete"_i18n, [this, row](){
            ConfirmDeleteModRows({row});
        }, true)->SetIcon(ActionIcon::Delete);
    }
    AddGameActions(options.get());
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
