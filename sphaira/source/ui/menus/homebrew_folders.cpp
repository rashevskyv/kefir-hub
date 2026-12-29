// Homebrew menu folders. They are virtual: a folder is a tag kept in homebrew_folders.txt (see
// homebrew_vfolders.hpp), an app can be in several, and nothing on the SD card moves, because many apps
// look for their files at a fixed place under /switch.

#include "app.hpp"
#include "app_paths.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "safe_swap.hpp"
#include "swkbd.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/homebrew_internal.hpp"
#include "ui/menus/kefir_menu.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/backdrop_blur.hpp"
#include "ui/folder_panel.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/sidebar.hpp"
#include "ui/nvg_util.hpp"
#include "ui/marks.hpp"
#include "ui/popup_list.hpp"
#include "ui/error_box.hpp"
#include "ui/option_box.hpp"
#include "ui/forwarder_editor.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "image.hpp"

#include <minIni.h>
#include <cstdio>
#include <algorithm>

namespace sphaira::ui::menu::homebrew {

namespace {

const auto FOLDERS_FILE = paths::DATA_ROOT + "/homebrew_folders.txt";

auto FolderName(const hb_folders::Store& s, u32 id) -> std::string {
    if (id == hb_folders::ROOT) {
        return "Homebrew"_i18n;
    }
    const auto f = hb_folders::FindFolder(s, id);
    return f ? f->name : std::string{};
}

// the top level under the panel of a folder
void DimLevel(NVGcontext* vg, float shown) {
    gfx::drawRect(vg, Vec4{0.f, 87.f, 1280.f, 559.f}, nvgRGBAf(0.f, 0.f, 0.f, 0.25f * shown));
}

// a name for a new or renamed folder; says why when it cannot be used
auto CheckName(const hb_folders::Store& s, const std::string& name, u32 self) -> bool {
    if (!hb_folders::IsValidName(name)) {
        App::Notify("This name cannot be used."_i18n);
        return false;
    }
    if (const auto f = hb_folders::FindFolderByName(s, name); f && f->id != self) {
        App::Notify("A folder with this name already exists."_i18n);
        return false;
    }
    return true;
}

} // namespace

auto FolderIconPath(u32 id) -> fs::FsPath {
    fs::FsPath out{};
    std::snprintf(out, sizeof(out), "%s/homebrew_folders/%u.jpg", paths::DATA_ROOT.c_str(), id);
    return out;
}

void LoadFolderIcon(NVGcontext* vg, NroEntry& e) {
    e.icon_size = 0; // one try only
    std::vector<u8> data;
    if (R_FAILED(fs::FsNativeSd().read_entire_file(FolderIconPath(e.folder_id), data))) {
        return;
    }
    const auto image = ImageLoadIcon(data);
    if (!image.data.empty() && image.w == 256 && image.h == 256) {
        e.image = nvgCreateImageRGBA(vg, image.w, image.h, 0, image.data.data());
    }
}

auto LoadText(const std::string& path) -> std::optional<std::string> {
    fs::FsNativeSd fs;
    // a cut inside a save can leave only the old copy, and the sweep of the start may not have run yet
    for (const auto& p : {path, path + safe_swap::OLD_SUFFIX}) {
        FsDirEntryType type;
        auto rc = fs.GetEntryType(fs::FsPath{p}, &type);
        if (rc == FsError_PathNotFound) { // any other error is not "missing": the file must not be replaced
            continue;
        }
        std::vector<u8> data;
        if (R_SUCCEEDED(rc)) {
            rc = fs.read_entire_file(fs::FsPath{p}, data);
        }
        if (R_FAILED(rc)) {
            log_write("[homebrew] cannot read %s: 0x%X\n", p.c_str(), rc);
            return std::nullopt;
        }
        return std::string(data.begin(), data.end());
    }
    return std::string{};
}

auto Menu::LoadFolders() -> bool {
    const auto text = LoadText(FOLDERS_FILE);
    m_store = hb_folders::Parse(text.value_or(""));
    m_folders_unread = !text.has_value();
    return text.has_value();
}

auto Menu::ArrangementChanged() -> bool {
    if constexpr (DOCS_DEMO) {
        return false; // its screens show folders that are not on the card
    }
    const auto changed = [](option::OptionLong& option, const char* key) {
        char value[16]{};
        const auto was = option.Get();
        return ini_gets(INI_SECTION, key, "", value, sizeof(value), App::CONFIG_PATH) > 0 && option.LoadFrom(key, value) && option.Get() != was;
    };
    const bool sort = changed(m_sort, "sort"), order = changed(m_order, "order");
    const auto text = LoadText(FOLDERS_FILE);
    return sort || order || (text && hb_folders::Format(hb_folders::Parse(*text)) != hb_folders::Format(m_store));
}

auto Menu::SaveFolders(hb_folders::Store store) -> bool {
    // the store on screen is empty then: a save would replace the user's folders with it
    const auto rc = m_folders_unread ? Result_FsUnknownStdioError
        : settings::detail::WriteTextFile(FOLDERS_FILE, hb_folders::Format(store));
    if (R_FAILED(rc)) {
        App::PushErrorBox(rc, "Failed to save the folders"_i18n);
        return false;
    }
    m_store = std::move(store);
    return true;
}

void Menu::BuildView() {
    const auto vg = App::GetVg();
    for (auto& f : m_folders) {
        FreeEntry(vg, f);
    }
    m_folders.clear();
    m_folder_previews.clear();
    for (auto& index : m_entries_index) {
        index.clear();
    }

    // the folder was deleted: back to the top level
    if (m_folder != hb_folders::ROOT && !hb_folders::FindFolder(m_store, m_folder)) {
        m_folder = hb_folders::ROOT;
        if (m_root_list) m_list = std::move(m_root_list);
        DropBehind();
    }

    std::vector<std::string> paths;
    paths.reserve(m_entries.size());
    for (const auto& e : m_entries) {
        paths.emplace_back(e.path.s);
    }
    const auto view = hb_folders::BuildView(m_store, paths, m_folder);

    fs::FsNativeSd fs;
    for (size_t j = 0; j < view.folders.size(); j++) {
        NroEntry e{};
        e.is_dir = true;
        e.folder_id = view.folders[j];
        std::snprintf(e.nacp.lang.name, sizeof(e.nacp.lang.name), "%s", FolderName(m_store, e.folder_id).c_str());
        e.size = static_cast<s64>(view.counts[j]);
        e.has_star = false;
        e.icon_size = fs.FileExists(FolderIconPath(e.folder_id)) ? 1 : 0; // loaded when the row is drawn
        m_folders.emplace_back(std::move(e));
        m_folder_previews.emplace_back(view.previews[j].begin(), view.previews[j].end());
    }

    for (auto& index : m_entries_index) {
        index.reserve(view.apps.size() + m_folders.size());
    }
    for (const auto i : view.apps) {
        m_entries_index[Filter_All].emplace_back(i);
        if (!m_entries[i].hbini.hidden) {
            m_entries_index[Filter_HideHidden].emplace_back(i);
        }
    }
    for (u32 j = 0; j < m_folders.size(); j++) {
        const auto i = static_cast<u32>(m_entries.size()) + j;
        m_entries_index[Filter_All].emplace_back(i);
        m_entries_index[Filter_HideHidden].emplace_back(i);
    }
}


void Menu::MakeFolderList() {
    const auto g = folder_panel::Make(static_cast<int>(m_layout.Get()), gfx::isOnyx());
    m_list = std::make_unique<List>(g.columns, g.page, Vec4{g.view.x, g.view.y, g.view.w, g.view.h},
        Vec4{g.item.x, g.item.y, g.item.w, g.item.h}, Vec2{g.pad_x, g.pad_y});
    m_list->SetScrollBarPos(g.panel.x + g.panel.w - 14.f, g.view.y, g.view.h);
}

void Menu::DropBehind() {
    for (auto& f : m_behind.folders) {
        FreeEntry(App::GetVg(), f);
    }
    m_behind = {};
}

// An open folder: a tinted panel over the dimmed top level. The apps in it use the layout of the menu;
// this draws the frame and the title, the caller draws the list while panel holds the transform.
void Menu::DrawOpenFolder(NVGcontext* vg, Theme* theme, std::optional<pages::Scope>& panel) {
    if (m_folder_shown < 1.f) {
        m_folder_shown = pages::Step(m_folder_shown, 1.f);
    }
    DrawStill(vg, theme, *m_root_list, m_behind);
    DimLevel(vg, m_folder_shown);
    panel.emplace(vg, pages::OutOf(m_folder_from.x, m_folder_from.y, m_folder_shown));
    // the classic icon grid draws no names (see Draw)
    const bool names = m_layout.Get() == grid::LayoutType_Grid && !theme->onyx && !m_entries_current.empty();
    DrawFolderPanel(vg, theme, FolderName(m_store, m_folder).c_str(), m_entries_current.size(), names ? GetEntry().GetName() : nullptr);
}

void Menu::DrawClosedFolder(NVGcontext* vg, Theme* theme) {
    if (!m_closed.list) {
        return;
    }
    m_closed.shown = pages::Step(m_closed.shown, 0.f);
    if (m_closed.shown <= 0.f) {
        m_closed = {};
        return;
    }
    DimLevel(vg, m_closed.shown);
    const pages::Scope panel{vg, pages::OutOf(m_folder_from.x, m_folder_from.y, m_closed.shown)};
    DrawFolderPanel(vg, theme, m_closed.name.c_str(), m_closed.level.rows.size(), nullptr);
    DrawStill(vg, theme, *m_closed.list, m_closed.level);
}

void Menu::DrawFolderPanel(NVGcontext* vg, const Theme* theme, const char* name, size_t apps, const char* focused) {
    const auto g = folder_panel::Make(static_cast<int>(m_layout.Get()), theme->onyx);
    const Vec4 panel{g.panel.x, g.panel.y, g.panel.w, g.panel.h};
    gfx::dropShadow(vg, panel, folder_panel::RADIUS);
    auto tint = theme->GetColour(ThemeEntryID_POPUP);
    // The GPU blur is disabled after a folder-open hang. Keep sharp background icons
    // subdued, while giving the panel the cool tint of the approved design.
    const auto foreground = theme->GetColour(ThemeEntryID_TEXT);
    const bool dark = foreground.r + foreground.g + foreground.b > 1.5f;
    const auto ice = dark ? nvgRGB(20, 34, 47) : nvgRGB(220, 232, 241);
    tint.r = tint.r * 0.65f + ice.r * 0.35f;
    tint.g = tint.g * 0.65f + ice.g * 0.35f;
    tint.b = tint.b * 0.65f + ice.b * 0.35f;
    tint.a *= 0.94f;
    gfx::drawRect(vg, panel, tint, folder_panel::RADIUS);

    const auto text = theme->GetColour(ThemeEntryID_TEXT);
    auto edge = text;
    edge.a = 0.14f;
    nvgBeginPath(vg);
    nvgRoundedRect(vg, panel.x + 0.5f, panel.y + 0.5f, panel.w - 1.f, panel.h - 1.f, folder_panel::RADIUS);
    nvgStrokeColor(vg, edge);
    nvgStrokeWidth(vg, 1.f);
    nvgStroke(vg);

    const float title_y = panel.y + 30.f;
    gfx::drawText(vg, panel.x + 26.f, title_y, 22.f, text, name, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    if (focused) {
        gfx::drawText(vg, panel.x + panel.w / 2.f, title_y, 18.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED),
                      focused, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
    const auto count_text = "Apps"_i18n + ": " + std::to_string(apps);
    gfx::drawText(vg, panel.x + panel.w - 26.f, title_y, 15.f, theme->GetColour(ThemeEntryID_TEXT_INFO),
                  count_text.c_str(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
}

void Menu::Enter(u32 folder, u32 focus) {
    // the same folder again (after a change): keep the place in the list
    const auto keep = folder == m_folder ? m_index : 0;
    std::vector<NroEntry> old_folders;
    if (folder != m_folder) {
        m_closed = {};
    }
    if (folder != m_folder && m_folder == hb_folders::ROOT) {
        const auto tile = m_list->GetRect(m_index, m_entries_current.size());
        m_folder_from = {tile.x + tile.w / 2.f, std::clamp(tile.y + tile.h / 2.f, 87.f, 646.f)};
        m_folder_shown = 0.f;
        m_root_list = std::move(m_list);
        DropBehind();
        m_behind.rows.assign(m_entries_current.begin(), m_entries_current.end());
        m_behind.folders = std::exchange(m_folders, {});
        m_behind.previews = std::exchange(m_folder_previews, {});
    } else if (folder == hb_folders::ROOT && m_folder != hb_folders::ROOT && m_root_list) {
        m_closed.level.rows.assign(m_entries_current.begin(), m_entries_current.end());
        m_closed.name = FolderName(m_store, m_folder);
        m_closed.shown = std::exchange(m_folder_shown, 1.f);
        m_closed.list = std::move(m_list);
        m_list = std::move(m_root_list);
        old_folders = std::exchange(m_behind.folders, {});
        DropBehind();
    }
    if (folder != m_folder) {
        m_flight.Stop();
        ClearSelection();
    }
    m_folder = folder;
    BuildView();
    KeepPictures(old_folders, m_folders); // the top level is on screen now: its pictures must not blink
    Sort(false);
    if (m_folder != hb_folders::ROOT) {
        const float scroll = keep && m_list ? m_list->GetYoff() : 0.f;
        MakeFolderList();
        m_list->SetYoff(scroll);
    }
    SetIndex(keep);
    if (m_folder != hb_folders::ROOT) m_list->EnsureVisible(m_index, m_entries_current.size());

    if (focus != hb_folders::ROOT) {
        for (s64 i = 0; i < static_cast<s64>(m_entries_current.size()); i++) {
            const auto& e = GetEntry(i);
            if (e.is_dir && e.folder_id == focus) {
                SetIndex(i);
                m_list->EnsureVisible(i, m_entries_current.size());
                break;
            }
        }
    }
}

// A opens a folder and starts an app; B goes back to the top level before it leaves the Hub.
void Menu::UpdateActions() {
    const bool folder = IsFolderFocused();
    const bool at_root = m_folder == hb_folders::ROOT;
    const auto tile = m_entries_current.empty() ? nullptr : Tiles::AppOf(GetEntry());
    const auto label = folder ? "Open"_i18n : !tile ? "Launch"_i18n
        : m_tiles.IsActive(*tile) ? "Cancel"_i18n : "Download"_i18n;

    SetAction(Button::A, Action{label, [this](){
        if (m_entries_current.empty()) {
            return;
        }
        auto& e = GetEntry();
        if (e.is_dir) {
            Enter(e.folder_id);
        } else if (IsKefirUpdaterEntry(e)) {
#ifndef __SWITCH2__ // the tile is not there (homebrew_scan.cpp)
            if (on_open_updater) {
                on_open_updater();
            } else {
                App::Push<menu::kefir::Menu>();
            }
#endif
        } else if (const auto app = Tiles::AppOf(e)) {
            PressTile(*app);
        } else if (OfferDeleteHubCopy(e)) {
            // asked instead of starting a second Kefir Hub
        } else {
            Launch(e.path);
        }
    }});

    SetAction(Button::B, Action{at_root ? "Exit"_i18n : "Back"_i18n, [this](){
        if (m_selected_count) {
            ClearSelection();
        } else if (m_folder != hb_folders::ROOT) {
            Enter(hb_folders::ROOT, m_folder);
        } else {
            App::ConfirmExit();
        }
    }});
}

void Menu::AddFolderOptions(Sidebar* options) {
    const auto id = GetEntry().folder_id;
    const bool has_icon = GetEntry().icon_size || GetEntry().image;

    options->Add<SidebarEntryHeader>("THIS FOLDER"_i18n);

    options->Add<SidebarEntryCallback>("Open"_i18n, [this, id](){
        Enter(id);
    }, true, "Show the apps in this folder."_i18n)->SetIcon(ActionIcon::Folder);

    options->Add<SidebarEntryCallback>("Edit name and icon"_i18n, [this, id](){
        EditFolder(id);
    }, true, "Change the name and the picture of this folder."_i18n)->SetIcon(ActionIcon::Edit);

    if (has_icon) {
        options->Add<SidebarEntryCallback>("Remove icon"_i18n, [this, id](){
            fs::FsNativeSd().DeleteFile(FolderIconPath(id));
            Enter(m_folder);
        }, true, "Show the standard folder picture again."_i18n)->SetIcon(ActionIcon::Undo);
    }

    AddNewFolderOption(options);

    options->Add<SidebarEntryCallback>("Delete"_i18n, [this, id](){
        DeleteFolder(id);
    }, true, "Delete this folder. The apps in it stay in Homebrew."_i18n)->SetIcon(ActionIcon::Delete);
}

void Menu::AddNewFolderOption(Sidebar* options) {
    if (m_folder == hb_folders::ROOT) {
        options->Add<SidebarEntryCallback>("New folder"_i18n, [this](){
            NewFolder();
        }, true, "Make a folder in Homebrew. It only groups apps here; files on the SD card do not move."_i18n)->SetIcon(ActionIcon::FolderNew);
    }
}

void Menu::AddAppFolderOptions(Sidebar* options) {
    options->Add<SidebarEntryHeader>("FOLDERS"_i18n);

    options->Add<SidebarEntryCallback>("Copy to folder"_i18n, [this](){
        PickFolder("Copy to folder"_i18n, m_folder, [this](u32 to){ PutInFolder(to, false); });
    }, true, "Also show the selected apps in another folder. They stay here too."_i18n)->SetIcon(ActionIcon::FolderCopy);

    options->Add<SidebarEntryCallback>("Move to folder"_i18n, [this](){
        PickFolder("Move to folder"_i18n, m_folder, [this](u32 to){ PutInFolder(to, true); });
    }, true, "Show the selected apps in another folder instead of this one."_i18n)->SetIcon(ActionIcon::FolderMove);

    if (m_folder != hb_folders::ROOT) {
        options->Add<SidebarEntryCallback>("Remove from this folder"_i18n, [this](){
            LoadFolders();
            auto store = m_store;
            for (const auto& e : GetSelectedEntries()) {
                hb_folders::Remove(store, e.path.s, m_folder);
            }
            if (!SaveFolders(std::move(store))) {
                return;
            }
            ClearSelection();
            Enter(m_folder);
        }, true, "The app stays in its other folders. An app in no folder goes back to Homebrew."_i18n)->SetIcon(ActionIcon::FolderOut);
    }
    AddNewFolderOption(options);
}

void Menu::PickFolder(const std::string& title, u32 skip, std::function<void(u32)> on_pick) {
    std::vector<u32> ids;
    PopupList::Items items;
    if (skip != hb_folders::ROOT) {
        ids.push_back(hb_folders::ROOT);
        items.push_back("Homebrew"_i18n);
    }
    for (const auto& f : m_store.folders) {
        if (f.id != skip) {
            ids.push_back(f.id);
            items.push_back(f.name);
        }
    }
    items.push_back("New folder"_i18n);

    auto popup = std::make_unique<PopupList>(title, items, [this, ids, on_pick](auto op_index){
        if (!op_index) {
            return;
        }
        const auto i = static_cast<size_t>(*op_index);
        if (i < ids.size()) {
            on_pick(ids[i]);
        } else {
            NewFolder(on_pick);
        }
    });
    popup->SetMenuStyle(true); // a choice of where to put the apps, not a current value
    App::Push(std::move(popup));
}

void Menu::NewFolder(std::function<void(u32)> on_created) {
    std::string name;
    if (R_FAILED(swkbd::ShowText(name, "New folder"_i18n.c_str(), "")) || name.empty()) {
        return;
    }
    LoadFolders();
    if (!CheckName(m_store, name, hb_folders::ROOT)) {
        return;
    }
    auto store = m_store;
    const auto id = hb_folders::CreateFolder(store, name);
    if (!SaveFolders(std::move(store))) {
        return;
    }
    if (on_created) {
        on_created(id);
    } else {
        Enter(m_folder);
    }
}

void Menu::EditFolder(u32 id) {
    forwarder::Config editor{};
    editor.values.title = FolderName(m_store, id);
    fs::FsNativeSd().read_entire_file(FolderIconPath(id), editor.values.icon);
    editor.steam_query = editor.values.title;
    editor.screen_title = "Edit name and icon"_i18n;
    editor.title_label = "Name"_i18n;
    editor.submit_label = "Save Changes"_i18n;
    editor.show_forwarder_options = false;
    editor.on_create = [weak_alive = std::weak_ptr<bool>(m_alive), this, id](const forwarder::Values& values) {
        const auto alive = weak_alive.lock();
        if (!alive || !*alive) {
            return false;
        }
        if (values.title != FolderName(m_store, id)) {
            LoadFolders();
            auto store = m_store;
            if (!CheckName(store, values.title, id) || !hb_folders::RenameFolder(store, id, values.title) ||
                !SaveFolders(std::move(store))) {
                return false;
            }
        }
        if (!values.icon.empty()) {
            fs::FsNativeSd fs;
            fs.CreateDirectory(fs::FsPath{paths::DATA_ROOT + "/homebrew_folders"});
            const auto rc = fs.write_entire_file(FolderIconPath(id), values.icon);
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Failed to save the icon"_i18n);
                return false;
            }
        }
        Enter(m_folder);
        return true;
    };

    forwarder::Show(std::move(editor));
}

void Menu::DeleteFolder(u32 id) {
    const auto text = "Delete this folder? The apps in it stay in Homebrew."_i18n + "\n\n" + FolderName(m_store, id);
    App::Push<OptionBox>(text, "Back"_i18n, "Delete"_i18n, 0, [this, id](auto op_index){
        if (!op_index || !*op_index) {
            return;
        }
        LoadFolders();
        auto store = m_store;
        hb_folders::DeleteFolder(store, id);
        if (!SaveFolders(std::move(store))) {
            return;
        }
        ForgetSortFolder(id); // its id is used again by the next folder
        fs::FsNativeSd().DeleteFile(FolderIconPath(id));
        Enter(hb_folders::ROOT);
    });
}

void Menu::PutInFolder(u32 to, bool move) {
    const auto targets = GetSelectedEntries();
    if (targets.empty()) {
        return;
    }
    LoadFolders();
    if (to != hb_folders::ROOT && !hb_folders::FindFolder(m_store, to)) {
        Enter(hb_folders::ROOT); // Kefir Shell deleted it while its name was on the screen
        return;
    }
    auto store = m_store;
    for (const auto& e : targets) {
        if (move) {
            hb_folders::Move(store, e.path.s, m_folder, to);
        } else {
            hb_folders::Add(store, e.path.s, to);
        }
    }
    if (!SaveFolders(std::move(store))) {
        return;
    }
    App::Notify((move ? "Moved to "_i18n : "Copied to "_i18n) + FolderName(m_store, to));
    ClearSelection();
    Enter(m_folder);
}

} // namespace sphaira::ui::menu::homebrew
