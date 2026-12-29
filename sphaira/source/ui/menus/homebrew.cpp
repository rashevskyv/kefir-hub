#include "app.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "frame_pacing.hpp"
#include "path_util.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/homebrew_internal.hpp"
#include "ui/menus/install_share.hpp"
#include "ui/menus/wifi_menu.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/marks.hpp"
#include "ui/folder_panel.hpp"
#include "ui/sidebar.hpp"
#include "ui/error_box.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/file_icon.hpp"
#include "ui/forwarder_editor.hpp"
#include "nacp_util.hpp"
#include "owo.hpp"
#include "net.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "image.hpp"

#include <minIni.h>
#include <cstdio>
#include <optional>
#include <utility>
#include <algorithm>
#include <functional>
#include <ranges>

namespace sphaira::ui::menu::homebrew {

Menu* g_menu{};
constinit UEvent g_change_uevent;

void SignalChange() {
    ueventSignal(&g_change_uevent);
}

namespace {

// Loads an app icon; every attempted read counts against the per-frame budget.
auto LoadAppIcon(NVGcontext* vg, NroEntry& e) -> bool {
    // the Kefir Updater tile has no file: its icon is the one kefir-updater.nro had, kept in the romfs
    if (IsKefirUpdaterStub(e)) {
        if (e.image || !e.icon_size) {
            return false;
        }
        e.icon_size = 0; // one try only
        // the same loader as the theme icons (app_theme.cpp); romfs is mounted only around reads
        if (R_SUCCEEDED(romfsInit())) {
            e.image = nvgCreateImage(vg, "romfs:/theme/kefir_updater.jpg", 0);
            romfsExit();
        }
        if (!e.image) {
            log_write("[homebrew] Kefir Updater icon failed to load from romfs\n");
        }
        return true;
    }
    // a download tile has no file either: m_tiles holds its picture
    if (e.image || !e.icon_size || !e.icon_offset) {
        return false;
    }
    // NOTE: it seems that images can be any size. SuperTux uses a 1024x1024
    // ~300Kb image, which takes a few frames to completely load.
    // really, switch-tools should handle this by resizing the image before
    // adding it to the nro, as well as validate its a valid jpeg.
    const auto icon = nro_get_icon(e.path, e.icon_size, e.icon_offset);
    TimeStamp ts;
    if (!icon.empty()) {
        const auto image = ImageLoadIcon(icon);
        if (!image.data.empty() && image.w == 256 && image.h == 256) {
            e.image = nvgCreateImageRGBA(vg, image.w, image.h, 0, image.data.data());
            log_write("\t[image load] time taken: %.2fs %zums\n", ts.GetSecondsD(), ts.GetMs());
            return true;
        }
    }
    // prevent loading of this icon again as it's already failed.
    e.icon_offset = e.icon_size = 0;
    return true;
}

// a folder without its own picture: its app icons, 1 nearly full size, up to 4 in 2x2, up to 9 in 3x3.
// more: the other icons are on their way, so the first one is small too
void DrawAppGrid(NVGcontext* vg, Theme* theme, const Vec4& dest, const std::vector<int>& images, bool more) {
    auto tint = theme->GetColour(ThemeEntryID_TEXT);
    tint.a *= 0.12f;
    gfx::drawRect(vg, dest, tint, 6.f);

    const int n = static_cast<int>(images.size());
    const int cols = n == 1 && !more ? 1 : n <= 4 ? 2 : 3;
    const float side = std::min(dest.w, dest.h);
    const float pad = side * 0.06f;
    const float gap = side * 0.05f;
    const float cell = (side - pad * 2.f - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const float x0 = dest.x + (dest.w - side) / 2.f + pad;
    const float y0 = dest.y + (dest.h - side) / 2.f + pad;
    for (int i = 0; i < n && i < cols * cols; i++) {
        const Vec4 r{x0 + static_cast<float>(i % cols) * (cell + gap), y0 + static_cast<float>(i / cols) * (cell + gap), cell, cell};
        gfx::drawImage(vg, r, images[i] ?: App::GetDefaultImage(), cols == 1 ? 5.f : 3.f);
    }
}

} // namespace

auto GetNroEntries() -> std::span<const NroEntry> {
    if (!g_menu) {
        return {};
    }

    return g_menu->GetHomebrewList();
}
Menu::Menu() : grid::Menu{"Homebrew"_i18n, MenuFlag_Tab} {
    g_menu = this;

    this->UpdateActions(); // A and B: they change with the folder
    this->SetActions(
        std::make_pair(Button::X, Action{"Select"_i18n, [this](){
            ToggleCurrentSelection();
        }}),
        std::make_pair(Button::Y, Action{"Invert"_i18n, [this](){
            InvertSelection();
        }}),
        std::make_pair(Button::START, Action{"Options"_i18n, [this](){
            DisplayOptions();
        }})
    );

    m_tiles.on_change = [this](){
        m_next_check = 0; // scans only if the card changed: a cancelled download must not load every icon again
        SetIndex(m_index); // the A label and the header
    };

    grid::FixStoredLayout(m_layout);
    OnLayoutChange();
    ueventCreate(&g_change_uevent, true);
}

Menu::~Menu() {
    *m_alive = false;
    g_menu = {};
    FreeEntries();
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    if (R_SUCCEEDED(waitSingle(waiterForUEvent(&g_change_uevent), 0))) {
        m_dirty = true;
    }

    // the file manager, MTP, FTP, HTTP or a launched app may change the folders without a signal
    // ponytail: listing on the UI thread every 5 s; move to a worker thread if it shows as a stutter
    // the rows stay until the icon of a finished download is full and the icons of the sort have landed
    if (!m_tiles.Finishing() && !m_flight.Busy()) {
        if (armGetSystemTick() >= m_next_check) {
            m_next_check = armGetSystemTick() + armNsToTicks(5'000'000'000ULL);
            if (!m_entries.empty() && (FingerprintInstalledNros() != m_scan_fp || ArrangementChanged())) {
                m_dirty = true;
            }
        }

        if (m_dirty) {
            SortAndFindLastFile(true);
        }
    }

    // after the scans above: they may be slow, and a long time between two ticks means that the user was away
    if (const auto app = m_tiles.Tick()) {
        Launch(fs::FsPath{std::string(app->nro_path)});
        return;
    }

    if (m_layout.Get() == grid::LayoutType_Grid && !m_entries_current.empty()) {
        if (const auto app = Tiles::AppOf(GetEntry()); app && m_tiles.IsActive(*app)) {
            SetTitleSubHeading(m_tiles.Caption(GetEntry()), true);
        }
    }

    // the user does not wait for the flight: the rows are at their places before the button or the finger acts
    if (m_flight.Busy() && (controller->m_kdown || touch->is_touching || touch->is_clicked)) {
        m_flight.Stop();
    }

    MenuBase::Update(controller, touch);
    m_list->OnUpdate(controller, touch, m_index, m_entries_current.size(), [this](bool touch, auto i) {
        if (touch && m_selected_count) {
            // marks on: a tap flips the mark of the tapped row (X); the cursor stays on it
            SetIndex(i);
            FireAction(Button::X);
            SetIndex(i);
        } else if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);

    SortTick(); // last: the first tidy and new apps move rows
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);

    const bool folder_open = m_root_list && m_folder != hb_folders::ROOT;
    const int image_load_max = 2;
    int image_load_count = 0;
    std::optional<pages::Scope> panel;
    if (folder_open) {
        DrawOpenFolder(vg, theme, panel);
    }

    m_flight.BeginFrame();
    const List::Moving moving{[this](s64 pos, const Vec4& rest) {
        return m_flight.PoseOf(pos, RowKey(pos), rest);
    }, m_flight.Leaving()};
    m_list->Draw(vg, theme, m_entries_current.size(), m_index, [this, folder_open, &image_load_count](auto* vg, auto* theme, auto v, auto pos) {
        auto& e = GetEntry(pos);
        // a folder without its own icon shows the icons of its apps
        std::span<const u32> apps;
        if (e.is_dir) {
            apps = m_folder_previews[m_entries_current[pos] - m_entries.size()];
        }

        // lazy load image
        if (image_load_count < image_load_max) {
            if (e.is_dir && !e.image && e.icon_size) {
                LoadFolderIcon(vg, e);
                image_load_count++;
            } else if (e.is_dir && !e.image) {
                for (const auto i : apps.first(std::min(apps.size(), hb_folders::PREVIEW_MAX))) {
                    if (image_load_count < image_load_max && LoadAppIcon(vg, m_entries[i])) {
                        gfx::imageReady(m_entries[i].image); // the folder opens with it
                        image_load_count++;
                    }
                }
            } else if (!e.is_dir && LoadAppIcon(vg, e)) {
                image_load_count++;
            }
        }


        bool has_star = false;
        if (IsStarEnabled()) {
            if (!e.has_star.has_value()) {
                e.has_star = fs::FsNativeSd().FileExists(GenerateStarPath(e.path));
            }
            has_star = e.has_star.value();
        }

        std::string card_name;
        std::string card_version;
        if (has_star) {
            card_name = std::string("\u2605 ") + e.GetName();
        } else {
            card_name = e.GetName();
        }
        card_version = e.GetDisplayVersion();
        if (m_layout.Get() == grid::LayoutType_List) {
            // right column, DBI-style: version in brackets, then the nro size.
            card_version = (card_version.empty() ? "" : "[" + card_version + "]  ") + grid::FormatBytes(e.size);
        }

        const auto layout = m_layout.Get();
        const auto selected = pos == m_index;
        if (e.is_32bit) card_version = "32-bit"_i18n + "  " + card_version;
        // the file name takes the author's line: builds of one app share the title and the author, only the file differs
        auto subtitle = GetNroFilename(e);
        if (e.is_dir) {
            card_name = e.GetName();
            card_version = "Apps"_i18n + ": " + std::to_string(e.size - m_flight.CountComing(e.folder_id));
            subtitle = "Folder"_i18n;
            if (layout == grid::LayoutType_List) {
                card_version = "[" + card_version + "]";
            }
        }

        if (e.is_tile) {
            // no file and no version: say what the tile does instead
            subtitle = m_tiles.Caption(e);
            card_version.clear();
        }

        // a small tile of the panel has no room for the classic label: the panel's title row names it
        if (folder_open && layout == grid::LayoutType_Grid && !theme->onyx) {
            card_name.clear();
        }

        // the flight of the sort starts and ends at the icon of a row
        const auto record = [this, &v, pos](const Vec4& r) {
            m_flight.Record(RowKey(pos), v, r);
        };

        if (e.is_dir && !e.image) {
            // no picture chosen: the icons of its apps, or the folder shape when it is empty
            const auto r = DrawEntryNoImage(vg, theme, layout, v, selected, card_name.c_str(), subtitle.c_str(), card_version.c_str(), e.selected);
            record(r);
            if (apps.empty()) {
                file_icon::DrawFolderShape(vg, theme, r);
            } else {
                std::vector<int> images; // none while the first app is on its way
                bool landed{};
                for (const auto i : apps) {
                    if (images.size() < hb_folders::PREVIEW_MAX && !m_flight.IsComing(i, e.folder_id)) {
                        images.push_back(m_tiles.Image(vg, m_entries[i]));
                        landed |= m_flight.IsMoving(i);
                    }
                }
                DrawAppGrid(vg, theme, r, images, landed && apps.size() > 1);
            }
        } else {
            const bool wrap_hint = e.is_tile && layout == grid::LayoutType_GridDetail && !folder_open;
            const auto r = DrawEntry(vg, theme, layout, v, selected, m_tiles.Image(vg, e), card_name.c_str(), wrap_hint ? "" : subtitle.c_str(), card_version.c_str(), e.selected);
            record(r);
            const float radius = layout == grid::LayoutType_List ? (theme->onyx ? 8.f : 4.f) : gfx::cardRadius(theme, 5.f);
            m_tiles.DrawFill(vg, e, r, r, radius);
            if (wrap_hint) {
                // the hint is the whole point of this tile: wrap it over the author and version lines
                // instead of scrolling it. Offsets match DrawEntry's GridDetail text column.
                const auto colour = theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT);
                if (Tiles::AppOf(e)) {
                    // the megabytes get their own line: a wrap cuts "3.19 MB" in two
                    if (const auto gap = subtitle.find("  "); gap != std::string::npos) {
                        subtitle.replace(gap, 2, "\n");
                    }
                    // two sentences, up to 4 lines in the card (Onyx draws size 11 as 17 px)
                    gfx::drawTextBox(vg, v.x + 148.f, v.y + 72.f, theme->onyx ? 11.f : 15.f, v.w - 148.f - (theme->onyx ? 16.f : 30.f),
                        colour, subtitle.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE, nullptr, theme->onyx ? 1.f : 1.2f);
                } else {
                    gfx::drawTextBox(vg, v.x + 148.f, v.y + 80.f, 18.f, v.w - 30.f - 148.f, colour, subtitle.c_str(),
                        NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE, nullptr, 1.3f);
                }
            }
        }
        DrawSelectionMark(vg, theme, layout, v, v, e.selected, m_selected_count > 0);
    }, &moving);
    DrawFlight(vg, theme);
    panel.reset();
    DrawClosedFolder(vg, theme);
    if (!image_load_count && m_folder_shown >= 1.f && !m_closed.list) {
        PreloadIcons(vg);
    }
}

void Menu::PreloadIcons(NVGcontext* vg) {
    const auto load = [vg](NroEntry& e) {
        if (!LoadAppIcon(vg, e)) {
            return false;
        }
        gfx::imageReady(e.image);
        return true;
    };
    const auto load_row = [&](size_t i, std::vector<NroEntry>& folders, const std::vector<std::vector<u32>>& previews) {
        if (i < m_entries.size()) {
            return load(m_entries[i]);
        }
        i -= m_entries.size();
        if (i >= folders.size()) {
            return false;
        }
        if (auto& e = folders[i]; !e.image && e.icon_size) {
            LoadFolderIcon(vg, e);
            gfx::imageReady(e.image);
            return true;
        }
        // what the folder shows first when it opens
        const size_t page = folder_panel::Make(static_cast<int>(m_layout.Get()), gfx::isOnyx()).page;
        return std::ranges::any_of(previews[i] | std::views::take(page), [&](u32 app) {
            return app < m_entries.size() && load(m_entries[app]);
        });
    };
    if (m_list->Preload(m_entries_current.size(), [&](s64 i) { return load_row(m_entries_current[i], m_folders, m_folder_previews); })) {
        return;
    }
    if (m_root_list) {
        m_root_list->Preload(m_behind.rows.size(), [&](s64 i) { return load_row(m_behind.rows[i], m_behind.folders, m_behind.previews); });
    }
}

void Menu::DrawStill(NVGcontext* vg, Theme* theme, const List& list, const Behind& level) {
    list.Draw(vg, theme, level.rows.size(), -1, [this, &level](auto* vg, auto* theme, auto v, auto pos) {
        const size_t i = level.rows[pos];
        const bool folder = i >= m_entries.size();
        if (folder && i - m_entries.size() >= level.folders.size()) {
            return;
        }
        const auto& e = folder ? level.folders[i - m_entries.size()] : m_entries[i];
        const auto layout = m_layout.Get();
        if (folder && !e.image) {
            const auto r = DrawEntryNoImage(vg, theme, layout, v, false, e.GetName(), "", "", false);
            std::vector<int> images;
            for (const auto app : level.previews[i - m_entries.size()]) {
                if (images.size() < hb_folders::PREVIEW_MAX && app < m_entries.size()) {
                    images.push_back(m_tiles.Image(vg, m_entries[app]));
                }
            }
            if (images.empty()) {
                file_icon::DrawFolderShape(vg, theme, r);
            } else {
                DrawAppGrid(vg, theme, r, images, false);
            }
        } else {
            DrawEntry(vg, theme, layout, v, false, m_tiles.Image(vg, e), e.GetName(), "", "", false);
        }
    });
}

void Menu::OnFocusGained() {
    MenuBase::OnFocusGained();
    if (m_entries.empty()) {
        ScanHomebrew();

        // first scan after an app started from this tab returned: the same folder and row
        char path[FS_MAX_PATH]{};
        if (ini_gets(INI_SECTION, "return_path", "", path, sizeof(path), App::CONFIG_PATH) > 0) {
            const auto folder = static_cast<u32>(ini_getl(INI_SECTION, "return_folder", hb_folders::ROOT, App::CONFIG_PATH));
            ini_puts(INI_SECTION, "return_path", nullptr, App::CONFIG_PATH);
            ini_puts(INI_SECTION, "return_folder", nullptr, App::CONFIG_PATH);
            Enter(folder); // a deleted folder falls back to the top level
            for (s64 i = 0; i < static_cast<s64>(m_entries_current.size()); i++) {
                if (!GetEntry(i).is_dir && !std::strcmp(GetEntry(i).path.s, path)) {
                    SetIndex(i);
                    m_list->EnsureVisible(i, m_entries_current.size());
                    break;
                }
            }
        }
    }
    m_next_check = 0; // back from another tab or menu: check the folders at the next frame
}


void Menu::SetIndex(s64 index) {
    if (m_entries_current.empty()) {
        UpdateActions();
        m_index = 0;
        m_list->SetYoff(0);
        RemoveAction(Button::L3);
        SetTitleSubHeading("");
        this->SetSubHeading("0 / 0");
        return;
    }

    m_index = std::clamp<s64>(index, 0, m_entries_current.size() - 1);
    if (!m_index) {
        m_list->SetYoff(0);
    }

    UpdateActions();

    if (IsStarEnabled() && !GetEntry().is_dir && !GetEntry().is_tile) {
        const auto star_path = GenerateStarPath(GetEntry().path);
        if (fs::FsNativeSd().FileExists(star_path)) {
            SetAction(Button::L3, Action{"Unstar"_i18n, [this](){
                fs::FsNativeSd().DeleteFile(GenerateStarPath(GetEntry().path));
                App::Notify("Unstarred "_i18n + GetEntry().GetName());
                SortAndFindLastFile();
            }});
        } else {
            SetAction(Button::L3, Action{"Star"_i18n, [this](){
                fs::FsNativeSd().CreateFile(GenerateStarPath(GetEntry().path));
                App::Notify("Starred "_i18n + GetEntry().GetName());
                SortAndFindLastFile();
            }});
        }
    } else {
        RemoveAction(Button::L3);
    }

    // TimeCalendarTime caltime;
    // timeToCalendarTimeWithMyRule()
    // todo: fix GetFileTimeStampRaw being different to timeGetCurrentTime
    // log_write("name: %s hbini.ts: %lu file.ts: %lu smaller: %s\n", e.GetName(), e.hbini.timestamp, e.timestamp.modified, e.hbini.timestamp < e.timestamp.modified ? "true" : "false");

    // the icon grid has no room for a caption: a tile says it in the header, in place of the path
    if (GetEntry().is_tile && m_layout.Get() == grid::LayoutType_Grid) {
        SetTitleSubHeading(m_tiles.Caption(GetEntry()), true);
    } else {
        SetTitleSubHeading(GetEntry().path, true);
    }
    this->SetSubHeading(std::to_string(m_index + 1) + " / " + std::to_string(m_entries_current.size()));
}


void Menu::OnLayoutChange() {
    m_flight.Clear();
    m_closed = {};
    if (m_folder != hb_folders::ROOT && m_root_list) {
        // an open folder uses the same layout: the focused app stays in view
        grid::Menu::OnLayoutChange(m_root_list, m_layout.Get());
        MakeFolderList();
        m_list->EnsureVisible(m_index, m_entries_current.size());
    } else {
        m_index = 0;
        grid::Menu::OnLayoutChange(m_list, m_layout.Get());
    }
}


// X / Y marks (ui/marks.hpp): only apps take a mark, folders and tiles do not.
auto Menu::IsMarkRow() -> bool {
    return m_selected_count && !m_entries_current.empty() && !GetEntry().is_dir && !GetEntry().is_tile;
}

void Menu::ToggleCurrentSelection() {
    const auto app = [this](size_t i) { const auto& e = GetEntry(i); return !e.is_dir && !e.is_tile; };
    const auto next = marks::Toggle(m_entries_current.size(), m_index, [this](size_t i) -> auto& { return GetEntry(i).selected; }, app);
    m_selected_count = marks::Count(m_entries.size(), marks::Selected(m_entries));
    if (next != m_index) {
        SetIndex(next);
        m_list->EnsureVisible(m_index, m_entries_current.size());
    }
}

void Menu::InvertSelection() {
    // only the apps of the folder on screen
    const auto& rows = m_entries_index[Filter_All];
    const auto app = [this, &rows](size_t i) {
        const auto& e = Entry(rows[i]);
        return !e.is_dir && !e.is_tile && !(e.hbini.hidden && !m_show_hidden.Get());
    };
    m_selected_count = marks::OnY(rows.size(), [this, &rows](size_t i) -> auto& { return Entry(rows[i]).selected; }, app);
}

void Menu::ClearSelection() {
    m_selected_count = marks::SetAll(m_entries.size(), false, marks::Selected(m_entries));
}

auto Menu::GetSelectedEntries() const -> std::vector<NroEntry> {
    std::vector<NroEntry> out;
    if (m_selected_count > 0) {
        for (const auto& e : m_entries) {
            if (e.selected && !e.is_tile) {
                out.emplace_back(e);
            }
        }
    }

    if (out.empty() && !m_entries_current.empty()) {
        const auto& focused = m_entries_current[m_index] < m_entries.size()
            ? m_entries[m_entries_current[m_index]] : m_folders[m_entries_current[m_index] - m_entries.size()];
        if (!focused.is_dir && !focused.is_tile) {
            out.emplace_back(focused);
        }
    }

    return out;
}

void Menu::Launch(const fs::FsPath& path) {
    // the loader starts the Hub again when the app returns: OnFocusGained puts the cursor back here
    ini_puts(INI_SECTION, "return_path", path.s, App::CONFIG_PATH);
    ini_putl(INI_SECTION, "return_folder", m_folder, App::CONFIG_PATH);
    nro_launch(path);
}

void Menu::PressTile(const kefir::GithubApp& app) {
    if (m_tiles.IsActive(app)) {
        if (m_tiles.Finishing()) {
            return;
        }
        // asked, so a second impatient press does not kill the download
        App::Push<OptionBox>("Cancel the download?"_i18n, "No"_i18n, "Yes"_i18n, 0, [this, &app](auto op_index){
            if (op_index && *op_index && m_tiles.IsActive(app)) {
                m_tiles.Cancel();
            }
        });
    } else if (m_tiles.Busy()) {
        App::Notify("Another transfer is in progress."_i18n);
    } else if (!net::IsConnectedCached()) {
        App::Push<wifi::Menu>(); // the Hub's own Wi-Fi list, as in the Updater's Apps tab
    } else {
        m_tiles.Start(app);
        SetIndex(m_index);
    }
}

void Menu::HideTile(const kefir::GithubApp& app) {
    m_tiles.Remove(app);
    SortAndFindLastFile(true);
}

} // namespace sphaira::ui::menu::homebrew
