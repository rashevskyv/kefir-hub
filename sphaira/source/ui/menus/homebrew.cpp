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

    OnLayoutChange();
    ueventCreate(&g_change_uevent, true);
}

Menu::~Menu() {
    *m_alive = false;
    g_menu = {};
    for (auto& row : m_root_rows) if (row.image) nvgDeleteImage(App::GetVg(), row.image);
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
            if (!m_entries.empty() && FingerprintInstalledNros() != m_scan_fp) {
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

    if (m_folder == hb_folders::ROOT && m_layout.Get() == grid::LayoutType_HbMenu && !m_entries_current.empty()) {
        auto& e = GetEntry();
        bool has_star = false;
        if (IsStarEnabled()) {
            if (!e.has_star.has_value()) {
                e.has_star = fs::FsNativeSd().FileExists(GenerateStarPath(e.path));
            }
            has_star = e.has_star.value();
        }
        std::string title_text = e.is_tile ? std::string{e.GetName()} : GetNroFilename(e);
        if (has_star) {
            title_text = std::string("\u2605 ") + title_text;
        }
        std::string version = e.is_tile ? m_tiles.Caption(e) : std::string{e.GetDisplayVersion()};
        if (e.is_32bit) version = "32-bit"_i18n + "  " + version;
        const auto icon = DrawHbMenuHeader(vg, theme, m_tiles.Image(vg, e), title_text.c_str(), e.is_tile ? nullptr : e.GetAuthor(), version.c_str(), e.GetName());
        m_tiles.DrawFill(vg, e, icon, icon, 10.f);
    }

    if (m_folder_enter_tick == 1) m_folder_enter_tick = armGetSystemTick();
    const float folder_time = m_folder_enter_tick
        ? static_cast<float>(armTicksToNs(armGetSystemTick() - m_folder_enter_tick)) / 1e9f : 1.f;
    const bool folder_open = m_root_list && m_folder != hb_folders::ROOT;
    // The background and foreground share the same per-frame icon budget.
    const int image_load_max = 2;
    int image_load_count = 0;
    if (folder_open) {
        m_root_list->Draw(vg, theme, m_root_rows.size(), m_root_index, [this, &image_load_count](auto* vg, auto* theme, auto v, auto pos) {
            auto& row = m_root_rows[pos];
            if (row.folder && row.icon_pending && !row.image && image_load_count < image_load_max) {
                NroEntry icon{};
                icon.folder_id = row.folder_id;
                LoadFolderIcon(vg, icon);
                row.image = icon.image;
                row.icon_pending = false;
                ++image_load_count;
            }
            int image = row.image;
            if (!row.folder) {
                for (const auto& entry : m_entries) {
                    if (row.path == entry.path.s) { image = entry.image; break; }
                }
            }
            const auto rect = DrawEntry(vg, theme, m_layout.Get(), v, pos == m_root_index, image,
                                        row.name.c_str(), "", "");
            if (row.folder && !row.image) {
                std::vector<int> images;
                for (const auto& path : row.preview) {
                    for (auto& entry : m_entries) {
                        if (path == entry.path.s) {
                            if (image_load_count < image_load_max && LoadAppIcon(vg, entry)) ++image_load_count;
                            images.push_back(m_tiles.Image(vg, entry));
                            break;
                        }
                    }
                    if (images.size() >= hb_folders::PREVIEW_MAX) break;
                }
                const auto shape = m_layout.Get() == grid::LayoutType_HbMenu
                    ? Vec4{rect.x, rect.y + 28.f, rect.w, rect.h - 28.f} : rect;
                if (images.empty()) file_icon::DrawFolderShape(vg, theme, shape);
                else DrawAppGrid(vg, theme, shape, images, false);
            }
        });
        gfx::drawRect(vg, Vec4{0.f, 87.f, 1280.f, 559.f}, nvgRGBA(0, 0, 0, 105));
        DrawFolderPanel(vg, theme, folder_time);
    }

    m_flight.BeginFrame();
    if (folder_open && folder_time < 0.21f) frame_pacing::MarkActive();
    const List::Moving moving{[this, folder_time, folder_open](s64 pos, const Vec4& rest) {
        auto pose = m_flight.PoseOf(pos, RowKey(pos), rest);
        if (folder_open && folder_time < 0.21f) {
            const float t = std::clamp(folder_time / 0.21f, 0.f, 1.f);
            const float ease = 1.f - (1.f - t) * (1.f - t);
            pose.v.x += 35.f * (1.f - ease);
            pose.alpha *= ease;
        }
        return pose;
    }, m_flight.Leaving()};
    m_list->Draw(vg, theme, m_entries_current.size(), m_index, [this, &image_load_count](auto* vg, auto* theme, auto v, auto pos) {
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
                        image_load_count++;
                    }
                }
            } else if (!e.is_dir && LoadAppIcon(vg, e)) {
                image_load_count++;
            }
        }


        if (m_folder != hb_folders::ROOT) {
            DrawFolderCard(vg, theme, v, pos, e);
            return;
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
        if (m_folder == hb_folders::ROOT && m_layout.Get() == grid::LayoutType_HbMenu) {
            std::string nro_fn = GetNroFilename(e);
            if (has_star) {
                card_name = std::string("\u2605 ") + nro_fn;
            } else {
                card_name = nro_fn;
            }
            card_version = e.GetName();
        } else {
            if (has_star) {
                card_name = std::string("\u2605 ") + e.GetName();
            } else {
                card_name = e.GetName();
            }
            card_version = e.GetDisplayVersion();
            if (m_folder != hb_folders::ROOT || m_layout.Get() == grid::LayoutType_List) {
                // right column, DBI-style: version in brackets, then the nro size.
                card_version = (card_version.empty() ? "" : "[" + card_version + "]  ") + grid::FormatBytes(e.size);
            }
        }

        const auto layout = m_folder == hb_folders::ROOT ? m_layout.Get() : static_cast<s64>(grid::LayoutType_List);
        const auto selected = pos == m_index;
        if (e.is_32bit) card_version = "32-bit"_i18n + "  " + card_version;
        // the file name takes the author's line: builds of one app share the title and the author, only the file differs
        auto subtitle = layout != grid::LayoutType_HbMenu ? GetNroFilename(e) : std::string{e.GetAuthor()};
        if (e.is_dir) {
            card_name = e.GetName();
            card_version = "Apps"_i18n + ": " + std::to_string(e.size - m_flight.CountComing(e.folder_id));
            subtitle = layout != grid::LayoutType_HbMenu ? "Folder"_i18n : std::string{};
            if (layout == grid::LayoutType_List) {
                card_version = "[" + card_version + "]";
            }
        }

        if (e.is_tile) {
            // no file and no version: say what the tile does instead
            if (layout == grid::LayoutType_HbMenu) {
                card_name = e.GetName();
                card_version = m_tiles.Caption(e);
            } else {
                subtitle = m_tiles.Caption(e);
                card_version.clear();
            }
        }

        // the flight of the sort starts and ends at the icon of a row
        const auto record = [this, &v, pos, layout](const Vec4& r) {
            m_flight.Record(RowKey(pos), v, layout == grid::LayoutType_HbMenu ? Vec4{r.x, r.y + 28.f, r.w, r.h - 28.f} : r);
        };

        if (e.is_dir && !e.image) {
            // no picture chosen: the icons of its apps, or the folder shape when it is empty
            const auto r = DrawEntryNoImage(vg, theme, layout, v, selected, card_name.c_str(), subtitle.c_str(), card_version.c_str(), e.selected);
            record(r);
            const auto shape = layout == grid::LayoutType_HbMenu ? Vec4{r.x, r.y + 28.f, r.w, r.h - 28.f} : r;
            if (apps.empty()) {
                file_icon::DrawFolderShape(vg, theme, shape);
            } else {
                std::vector<int> images; // none while the first app is on its way
                bool landed{};
                for (const auto i : apps) {
                    if (images.size() < hb_folders::PREVIEW_MAX && !m_flight.IsComing(i, e.folder_id)) {
                        images.push_back(m_tiles.Image(vg, m_entries[i]));
                        landed |= m_flight.IsMoving(i);
                    }
                }
                DrawAppGrid(vg, theme, shape, images, landed && apps.size() > 1);
            }
        } else {
            const bool wrap_hint = e.is_tile && layout == grid::LayoutType_GridDetail;
            const auto r = DrawEntry(vg, theme, layout, v, selected, m_tiles.Image(vg, e), card_name.c_str(), wrap_hint ? "" : subtitle.c_str(), card_version.c_str(), e.selected);
            record(r);
            // the hbmenu card draws its picture under the title banner: fill the same picture, not the banner
            const bool hb = layout == grid::LayoutType_HbMenu;
            const float radius = layout == grid::LayoutType_List ? (theme->onyx ? 8.f : 4.f) : gfx::cardRadius(theme, 5.f);
            m_tiles.DrawFill(vg, e, hb ? Vec4{r.x, r.y + 23.f, r.w, r.h - 23.f} : r,
                hb ? Vec4{r.x, r.y + 28.f, r.w, r.h - 28.f} : r, radius);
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
    if (folder_open) nvgRestore(vg);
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
    if (m_folder != hb_folders::ROOT && m_root_list) {
        // The layout setting changes the background only. Keep the folder list,
        // its focus and its scroll position intact while the sidebar is open.
        grid::Menu::OnLayoutChange(m_root_list, m_layout.Get());
        m_root_list->EnsureVisible(m_root_index, m_root_rows.size());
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
