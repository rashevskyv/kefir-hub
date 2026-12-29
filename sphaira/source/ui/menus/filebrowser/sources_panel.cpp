#include "ui/menus/filebrowser/sources_panel.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "location.hpp"
#include "source_label.hpp"
#include "swkbd.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/menus/filebrowser/filebrowser_internal.hpp"
#include "ui/menus/settings_menu.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "utils/utils.hpp"

#include <algorithm>
#include <optional>
#include <ranges>
#include <sys/statvfs.h>

namespace sphaira::ui::menu::filebrowser {

namespace {

auto SameSource(const FsEntry& a, const FsEntry& b) -> bool {
    if (a.type == FsType::Network) {
        return IsSameNetworkLocation(a, b);
    }
    return a.IsSame(b);
}

// a drive's root ("ums0:") goes to the next drive that is plugged in, its name does not.
auto SpaceKey(const FsEntry& e) -> std::string {
    return e.type == FsType::Network ? e.url.toString() : e.root.toString() + e.name.toString();
}

auto ReadSpace(const FsEntry& e) -> SourceSpace {
    struct statvfs st{};
    const TimeStamp ts;
    const int rc = statvfs(e.root, &st);
    log_write("[SOURCES] free space of %s: %d, %zu ms\n", e.root.s, rc, (size_t)ts.GetMs());
    if (rc) {
        return {};
    }
    return {static_cast<s64>(st.f_bavail * st.f_frsize), static_cast<s64>(st.f_blocks * st.f_frsize)};
}

void DrawConnectionBadge(NVGcontext* vg, Theme* theme, float x, float y, ConnectionStatus status) {
    nvgBeginPath(vg);
    nvgCircle(vg, x, y, 8.f);
    if (status == ConnectionStatus::Connected) {
        nvgFillColor(vg, nvgRGBA(46, 204, 113, 255));
    } else if (status == ConnectionStatus::Failed) {
        nvgFillColor(vg, nvgRGBA(231, 76, 60, 255));
    } else {
        nvgFillColor(vg, nvgRGBA(149, 165, 166, 255));
    }
    nvgFill(vg);
    nvgStrokeColor(vg, theme->GetColour(ThemeEntryID_BACKGROUND));
    nvgStrokeWidth(vg, 1.5f);
    nvgStroke(vg);
}

} // namespace

SourcesPanel::SourcesPanel(Menu* menu) : m_menu{menu} {
    SetActions(
        std::make_pair(Button::A, Action{"Open"_i18n, [this](){ Open(); }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){ m_menu->BackFromSources(); }})
    );
}

void SourcesPanel::SetPlace(float x) {
    if (m_list && x == GetX()) {
        return;
    }
    const auto pos = m_menu->GetPos();
    SetPos(Vec4{x, pos.y, WIDTH, pos.h});
    // a gap between the rows: the cursor ring of one must not cover its neighbours.
    m_list = std::make_unique<List>(1, 7, m_pos, Vec4{x + 10.f, pos.y + 43.f, WIDTH - 25.f, 60.f}, Vec2{0.f, 10.f});
    m_list->SetScrollBarPos(x + WIDTH - 8.f, pos.y + 43.f, pos.h - 60.f);
    m_list->SetPageJump(false); // RIGHT goes to the files
    SetIndex(m_index);
}

void SourcesPanel::SetShrink(float px) {
    if (!m_list) {
        return;
    }
    SetW(WIDTH - px);
    m_list->SetStretch(0.f, -px);
    m_list->SetScrollBarPos(GetX() + GetW() - 8.f, GetY() + 43.f, GetH() - 60.f);
}

void SourcesPanel::SetIndex(s64 index) {
    m_index = index;
    if (m_list) {
        m_list->EnsureVisible(m_index, m_entries.size());
    }
}

auto SourcesPanel::OpenEntry() const -> const FsEntry& {
    return m_menu->view->GetSource();
}

auto SourcesPanel::Find(const FsEntry& entry) const -> s64 {
    const auto it = std::ranges::find_if(m_entries, [&entry](const auto& e){ return SameSource(e, entry); });
    return it == m_entries.end() ? -1 : std::distance(m_entries.begin(), it);
}

auto SourcesPanel::HasExtra() const -> bool {
    return std::ranges::any_of(m_entries, [](const auto& e){
        const auto image = e.type == FsType::ImageNand || e.type == FsType::ImageSd;
        return e.type != FsType::Sd && (!image || App::GetGodModeEnabled());
    });
}

void SourcesPanel::Load(bool take_port, bool images) {
    const auto current = m_entries.empty() ? FsEntry{} : m_entries[m_index];
    m_images = images || App::GetGodModeEnabled();
    m_entries = LoadSources(take_port, m_images);
    const auto found = Find(current);
    SetIndex(found >= 0 ? found : std::min<s64>(m_index, std::ssize(m_entries) - 1));
    MeasureSpace();
}

void SourcesPanel::Poll() {
    if (m_space_done.exchange(false)) {
        m_space_thread.reset();
        for (const auto& [entry, space] : m_measured) {
            m_space[SpaceKey(entry)] = space;
        }
        if (m_measure_again) {
            MeasureSpace();
        }
    }

    // a drive that was opened from somewhere else, or that is open while a PC has the USB port.
    const auto& open = OpenEntry();
    if (!m_entries.empty() && (open.type == FsType::Stdio || open.type == FsType::ImageNand || open.type == FsType::ImageSd) && Find(open) < 0) {
        m_entries.insert(m_entries.begin() + 1, open);
        MeasureSpace();
    }
}

void SourcesPanel::MeasureSpace() {
    SourceSpace sd{};
    fs::GetStorageSpaces(nullptr, nullptr, &sd.free, &sd.total);
    m_space[SpaceKey(FS_ENTRY_DEFAULT)] = sd;

    m_measure_again = m_space_thread != nullptr;
    if (m_measure_again) {
        return;
    }

    m_measured.clear();
    for (const auto& e : m_entries) {
        if (e.type == FsType::Stdio) {
            m_measured.emplace_back(e, SourceSpace{});
        }
    }
    if (m_measured.empty()) {
        return;
    }

    m_space_thread = std::make_unique<utils::Async>([this](){
        for (auto& [entry, space] : m_measured) {
            space = ReadSpace(entry);
        }
        m_space_done = true;
    });
    if (!m_space_thread->Started()) {
        m_space_thread.reset();
    }
}

void SourcesPanel::MeasureNetworkSpace(const FsEntry& entry) {
    m_space[SpaceKey(entry)] = ReadSpace(entry);
}

void SourcesPanel::SelectOpen() {
    if (const auto i = Find(OpenEntry()); i >= 0) {
        SetIndex(i);
    }
}

void SourcesPanel::Open() {
    if (m_entries.empty()) {
        return;
    }
    const auto entry = m_entries[m_index]; // a copy: opening it can read the list again
    m_menu->FocusSources(false);
    m_menu->view->OpenSource(entry);
}

void SourcesPanel::Update(Controller* controller, TouchInfo* touch) {
    m_list->OnUpdate(controller, touch, m_index, m_entries.size(), [this](bool touch, auto i) {
        SetIndex(i);
        if (touch) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
        }
    }, this);
}

void SourcesPanel::Draw(NVGcontext* vg, Theme* theme) {
    const auto focus = m_menu->m_sources_focus;
    if (!m_menu->m_docked) { // over the files
        gfx::drawRect(vg, m_pos, theme->GetColour(ThemeEntryID_POPUP), gfx::cardRadius(theme, 5.f));
    }
    if (!theme->onyx) {
        gfx::drawRect(vg, GetX() + GetW() - 1.f, GetY(), 1.f, GetH(), theme->GetColour(ThemeEntryID_LINE));
    }

    const auto open = Find(OpenEntry());
    // a long name moves in the row under the cursor, or in the open source while the cursor is with the files.
    const auto moving = focus ? m_index : open;

    nvgSave(vg);
    nvgScissor(vg, GetX(), GetY() + 43.f - gfx::SELECTION_OUTLINE_PAD, GetW(), GetH() - 43.f + gfx::SELECTION_OUTLINE_PAD);
    m_list->Draw(vg, theme, m_entries.size(), focus ? m_index : List::NO_FOCUS, [&](auto* vg, auto* theme, auto v, auto i) {
        const auto& [x, y, w, h] = v;
        const auto& e = m_entries[i];
        const auto selected = focus && m_index == i;

        if (i == open) {
            gfx::drawMarkedRow(vg, theme, v);
        }
        if (selected) {
            gfx::drawRectOutline(vg, theme, 4.f, v);
        }

        DrawElement(x + 13.f, y + 10.f, 40.f, 40.f, ThemeEntryID_ICON_FOLDER);
        if (e.type == FsType::Network) {
            DrawConnectionBadge(vg, theme, x + 47.f, y + 42.f, GetSourceConnectionStatus(e.url.toString()));
        }

        auto [name, info] = source_label::Split(e.name.toString());
        if (e.type == FsType::Sd || e.type == FsType::ImageNand || e.type == FsType::ImageSd) {
            name = i18n::get(name);
        } else if (e.type == FsType::Network) {
            info = source_label::Protocol(e.protocol.toString(), e.url.toString());
        }

        const auto space = m_space.find(SpaceKey(e));
        const auto known = space != m_space.end() && space->second.total > 0;
        if (known) {
            info = utils::formatSizeStorage(space->second.free) + " / " + utils::formatSizeStorage(space->second.total);
        }

        const auto text_x = x + (theme->onyx ? 58.f : 63.f);
        const auto text_w = x + w - 12.f - text_x;
        const auto colour = theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT);
        const auto middle = y + h / 2.f;

        const auto fits = [vg, text_w](float size, const std::string& text) {
            float bounds[4]{};
            gfx::fontSize(vg, size);
            gfx::textBounds(vg, 0.f, 0.f, bounds, text.c_str());
            return bounds[2] - bounds[0] <= text_w - 2.f;
        };
        // in the narrow panel a long name gets a smaller text before it is cut
        float name_size = 20.f;
        while (name_size > 15.f && !fits(name_size, name)) {
            name_size -= 0.5f;
        }
        m_scroll_name.Draw(vg, moving == i, text_x, info.empty() ? middle : middle - 3.f, text_w, name_size,
            NVG_ALIGN_LEFT | (info.empty() ? NVG_ALIGN_MIDDLE : NVG_ALIGN_BOTTOM), colour, name);
        if (!info.empty()) {
            // two large sizes get a slightly smaller text; where they still do not fit, the free size alone
            float info_size = theme->onyx ? 13.f : 16.f;
            while (info_size > 11.f && !fits(info_size, info)) {
                info_size -= 1.f;
            }
            if (known && !fits(info_size, info)) {
                info = utils::formatSizeStorage(space->second.free);
                info_size = theme->onyx ? 13.f : 16.f;
            }
            m_scroll_info.Draw(vg, moving == i, text_x, middle + 1.f, text_w, info_size,
                NVG_ALIGN_LEFT | NVG_ALIGN_TOP, theme->GetColour(ThemeEntryID_TEXT_INFO), info);
        }

        if (known) {
            const auto used = text_w * source_label::UsedPart(space->second.free, space->second.total);
            gfx::drawRect(vg, text_x, y + h - 8.f, text_w, 3.f, theme->GetColour(ThemeEntryID_LINE), 1.5f);
            gfx::drawRect(vg, text_x, y + h - 8.f, used, 3.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), 1.5f);
        }
    });
    nvgRestore(vg);
}

void SourcesPanel::DisplayOptions() {
    auto options = std::make_unique<Sidebar>("Sources"_i18n, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    if (!m_entries.empty() && m_entries[m_index].type == FsType::Network) {
        AddNetworkLocationOptions(options.get(), m_entries[m_index].name.toString());
    }

    options->Add<SidebarEntryCallback>("Mount USB drive"_i18n, [this](){
        m_menu->view->MountUsbStorage();
    }, "Bring up a connected USB drive and open it."_i18n)->SetIcon(ActionIcon::Folder);

    options->Add<SidebarEntryCallback>("Add network location"_i18n, [this](){
        AddNetworkLocationInteractive([this](){
            Load(true, m_images);
        });
    }, true, "Configure a new network location (supported protocols: SMB, NFS, WebDAV, FTP, HTTP)."_i18n)->SetIcon(ActionIcon::Insert);
}

// a saved source is managed in place, with the same options as Settings -> Sources.
void SourcesPanel::AddNetworkLocationOptions(Sidebar* options, const std::string& loc_name) {
    const auto find_location = [loc_name]() -> std::optional<location::Entry> {
        const auto locations = location::Load();
        const auto it = std::ranges::find_if(locations, [&](const auto& e){ return e.name == loc_name; });
        if (it == locations.end()) {
            return std::nullopt;
        }
        return *it;
    };

    options->Add<SidebarEntryCallback>("Edit"_i18n, [loc_name](){
        App::Push<settings::SourceEditMenu>(loc_name);
    }, true, "Configure connection settings."_i18n)->SetIcon(ActionIcon::Edit);

    options->Add<SidebarEntryCallback>("Rename"_i18n, [this, find_location](){
        const auto loc = find_location();
        if (!loc) {
            return;
        }
        std::string out;
        if (R_SUCCEEDED(swkbd::ShowText(out, "Rename Network Location"_i18n.c_str(), loc->name.c_str())) && !out.empty() && out != loc->name) {
            location::Remove(loc->name);
            location::Entry new_loc = *loc;
            new_loc.name = out;
            location::Add(new_loc);
            App::Notify("Location renamed successfully!"_i18n);
            App::PopToMenu();
            Load(true, m_images);
        }
    }, true, "Rename this network location."_i18n)->SetIcon(ActionIcon::Edit);

    options->Add<SidebarEntryCallback>("Test Connection"_i18n, [find_location](){
        const auto loc = find_location();
        if (!loc) {
            return;
        }
        App::Push<ProgressBox>(0, "Testing Connection..."_i18n, loc->name, [loc](auto pbox) -> Result {
            return settings::TestLocationConnection(*loc);
        }, [loc](Result rc) {
            SetSourceConnectionStatus(loc->url, R_SUCCEEDED(rc));
            if (R_SUCCEEDED(rc)) {
                App::Notify("Connection test successful!"_i18n);
            } else {
                App::Push<OptionBox>("Connection test failed!"_i18n + "\n" + settings::ConnectionFailureText(rc), "OK"_i18n);
            }
        });
    }, true, "Test connection with current settings."_i18n)->SetIcon(ActionIcon::Refresh);

    options->Add<SidebarEntryCallback>("Properties"_i18n, [find_location](){
        const auto loc = find_location();
        if (!loc) {
            return;
        }
        std::string props = "Name: "_i18n + loc->name + "\n";
        std::string proto = loc->protocol;
        if (proto.empty()) {
            if (loc->IsSmb()) proto = "smb";
            else if (loc->IsNfs()) proto = "nfs";
            else if (loc->url.starts_with("ftp://")) proto = "ftp";
            else if (loc->url.starts_with("http://") || loc->url.starts_with("https://")) proto = "webdav"; // fallback
            else if (loc->url.starts_with("webdav://") || loc->url.starts_with("webdavs://")) proto = "webdav";
        }
        props += "Protocol: "_i18n + proto + "\n";
        props += "URL: "_i18n + loc->url + "\n";
        if (!loc->user.empty()) {
            props += "Username: "_i18n + loc->user + "\n";
        }
        if (loc->port) {
            props += "Port: "_i18n + std::to_string(loc->port) + "\n";
        }
        App::Push<OptionBox>(props, "OK"_i18n);
    }, true, "View network location properties."_i18n)->SetIcon(ThemeEntryID_ICON_FILE);

    options->Add<SidebarEntryCallback>("Delete"_i18n, [this, find_location, loc_name](){
        App::Push<OptionBox>(
            "Delete this network location?"_i18n + "\n" + loc_name,
            "No"_i18n, "Yes"_i18n, 0, [this, find_location](auto op_delete_idx) {
                if (op_delete_idx && *op_delete_idx) {
                    const auto loc = find_location();
                    if (!loc) {
                        return;
                    }
                    if (loc->name == App::GetWebdavUrlName()) {
                        App::SetWebdavUrl("");
                    }
                    location::Remove(loc->name);
                    App::Notify("Location deleted successfully!"_i18n);
                    App::PopToMenu();
                    Load(true, m_images);
                }
            }
        );
    }, true, "Delete this network location."_i18n)->SetIcon(ActionIcon::Delete);
}

} // namespace sphaira::ui::menu::filebrowser
