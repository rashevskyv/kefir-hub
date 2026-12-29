#include "ui/menus/filebrowser.hpp"
#include "text_helper.hpp"
#include "path_util.hpp"
#include "ui/menus/filebrowser_assoc.hpp"
#include "ui/menus/filebrowser_forwarder.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/error_box.hpp"
#include "ui/pages.hpp"
#include "ui/menus/file_viewer.hpp"
#include "ui/menus/theme_creator.hpp"
#include "ui/menus/appstore.hpp"
#include "ui/menus/settings_menu.hpp"
#include "ui/menus/uninstaller_menu.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "title_info.hpp"
#include "utils/devoptab_smb2.hpp"
#include "utils/devoptab_curl_device.hpp"
#include "utils/nfs_url.hpp"
#include "utils/utils.hpp"
#include "app_paths.hpp"

#include "log.hpp"
#include "app.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "frame_pacing.hpp"
#include "fs.hpp"
#include "fs_zip.hpp"
#include "fs_archive.hpp"
#include "fs_ncm.hpp"
#include "haze_helper.hpp"
#include "ftpsrv_helper.hpp"
#include "nacp_util.hpp"
#include "nro.hpp"
#include "defines.hpp"
#include "image.hpp"
#include "download.hpp"
#include "owo.hpp"
#include "swkbd.hpp"
#include "i18n.hpp"
#include "hasher.hpp"
#include "location.hpp"
#include "evman.hpp"
#include "threaded_file_transfer.hpp"
#include "minizip_helper.hpp"
#include "web.hpp"

#include "yati/yati.hpp"
#include "yati/source/file.hpp"

#include <minIni.h>
#include <usbhsfs.h>
#include <minizip/zip.h>
#include <minizip/unzip.h>
#include <dirent.h>
#include <cstring>
#include <cstdlib>
#include <cassert>
#include <string>
#include <string_view>
#include <ctime>
#include <span>
#include <utility>
#include <ranges>
#include <expected>
#include <memory>
#include <optional>
#include <unordered_map>
#include <limits>
#include <algorithm>
#include "ui/menus/filebrowser/filebrowser_internal.hpp"

namespace sphaira::ui::menu::filebrowser {
using namespace detail;

void SignalChange() {
    ueventSignal(&g_change_uevent);
}

void Menu::OnUsbMountRemoved(std::string_view mount) {
    auto matches = [&](FsView* v) {
        if (!v) {
            return false;
        }
        const auto& e = v->GetFsEntry();
        if (e.type != FsType::Stdio) {
            return false;
        }
        const auto root = e.root.toString();
        return root == mount || root.starts_with(std::string(mount));
    };
    if (matches(view) || matches(view_left.get()) || matches(view_right.get())) {
        SetPop();
    }
}

Menu::Menu(u32 flags, const ::sphaira::location::Entry* launch_location) : MenuBase{"FileBrowser"_i18n, flags} {
    SetAction(Button::START, Action{"Options"_i18n, [this](){
        if (m_sources_focus) {
            m_sources->DisplayOptions();
        } else if (App::GetApp()->m_controller.GotHeld(Button::R2) && !IsFolderPicker()) {
            view->DisplayAdvancedOptions();
        } else {
            view->DisplayOptions();
        }
    }});

    SetAction(Button::L3, Action{"Split"_i18n, [this](){
        SetSplitScreen(IsSplitScreen() ^ 1);
    }});

    if (!IsTab()) {
        SetAction(Button::SELECT, Action{"Back"_i18n, [this](){ PromptIfShouldExit(); }});
    }

    m_sources = std::make_unique<SourcesPanel>(this);
    view_left = std::make_unique<FsView>(this, ViewSide::Left);
    view = view_left.get();
    ueventCreate(&g_change_uevent, true);

    if (launch_location) {
        const auto loc = *launch_location;
        m_pending_launch_connect = [this, loc]() {
            ConnectToLocation(loc);
        };
    }
}

Menu::Menu(u32 flags, const FsEntry& initial_entry, const fs::FsPath& initial_path)
: Menu{flags, nullptr} {
    // replace the default SD mount with the requested one (e.g. a component's
    // content). Scan runs on focus, so this is safe during construction.
    view->SetFs(initial_path, initial_entry);
    // SetFs is a no-op when the requested mount is the one already open (the
    // default sd card), which would leave this overload sitting at the root -
    // it always means "start at initial_path", so set it unconditionally.
    view->m_path = initial_path;
}

Menu::~Menu() {
    // the views (and a copied archive) own their filesystems. A zip opened
    // from a network share closes its file in its destructor, which needs the
    // device still mounted: members would only be destroyed after the unmount
    // below, so the closing seek hit an empty devoptab slot (data abort).
    view = nullptr;
    view_left.reset();
    view_right.reset();
    m_selected.Reset();

#ifdef BUILD_SMB2
    if (g_smb2fs) {
        delete g_smb2fs;
        g_smb2fs = nullptr;
    }
#endif
    devoptab::UmountAllNeworkDevices();
}

void Menu::SetFolderPicker(FolderPickCallback cb, std::string title, std::string confirm, std::string create_name) {
    m_on_folder_picked = std::move(cb);
    m_folder_pick_confirm = confirm.empty() ? "Install firmware from this folder?"_i18n : std::move(confirm);
    m_picker_create_name = std::move(create_name);
    SetTitle(title.empty() ? "Select firmware folder"_i18n : std::move(title));
    view->RemoveAction(Button::X);
    view->RemoveAction(Button::Y);
}

void Menu::ConfirmFolderPick(const fs::FsPath& folder) {
    if (!m_on_folder_picked) {
        return;
    }

    const std::string path_str = folder.s[0] ? folder.s : "/";
    std::string prompt = m_folder_pick_confirm;
    if (m_folder_pick_confirm == "Install firmware from this folder?"_i18n && path::EqualsIC(text_helper::GetExtension(folder.s), "zip")) {
        prompt = "Install firmware from this archive?"_i18n;
    }
    App::Push<OptionBox>(
        prompt + "\n\n" + path_str,
        "Cancel"_i18n, "Select"_i18n, 1,
        [this, folder](auto op_index) {
            if (op_index && *op_index == 1 && m_on_folder_picked) {
                // hand the folder back to the caller, then close the picker.
                // the caller acts on regaining focus (nothing is pushed over
                // this soon-to-be-popped browser).
                m_on_folder_picked(folder);
                SetPop();
            }
        });
}

auto Menu::IsMarkRow() -> bool {
    return !IsFolderPicker() && !m_sources_focus && view->m_selected_count && !view->IsParentEntry(view->m_index);
}

void Menu::AddSelectedEntries(SelectedType type) {
    auto entries = view->GetSelectedEntries();
    if (entries.empty()) {
        return;
    }

    m_selected.Reset();
    auto fs = OpenFs(view->GetFsEntry(), m_ignore_read_only.Get());
    if (!fs) {
        App::Notify("Failed to open archive!"_i18n);
        return;
    }

    m_selected.m_entry = view->GetFsEntry();
    m_selected.m_source = view->GetSource();
    m_selected.m_files = std::move(entries);
    m_selected.m_path = view->m_path;
    m_selected.m_type = type;
    m_selected.m_share = HoldSmbShare(view->GetSource());
    m_selected.m_fs = std::move(fs);
}

void Menu::FocusSources(bool focus, bool images) {
    if (focus) {
        m_sources->Load(true, images);
        m_sources->SelectOpen();
    }
    m_sources_focus = focus;
    m_sources_exit = false;
}

void Menu::LeaveSource() {
    if (view->GetSource().type != FsType::Content) { // opened to look into that one thing
        FocusSources(true);
        if (m_sources->HasExtra()) {
            m_sources_exit = true;
            return;
        }
        FocusSources(false);
    }
    PromptIfShouldExit();
}

void Menu::BackFromSources() {
    if (!IsTab() && (m_docked || m_sources_exit)) {
        PromptIfShouldExit();
    } else {
        FocusSources(false);
    }
}

void Menu::UpdateLayout() {
    m_sources->Poll();
    if (const auto docked = !m_split_screen && m_sources->HasExtra(); m_docked != docked) {
        m_docked = docked;
        view->SetSide(view->m_side);
        view->SetIndex(view->m_index); // keeps the row on screen
    }
    m_sources->SetPlace(m_docked ? GetX() : view->GetX());
}

auto Menu::MoveFocus(Controller* controller, TouchInfo* touch) -> bool {
    const auto touch_began = touch->is_touching && !m_touching;
    m_touching = touch->is_touching;

    if (m_sources_focus && !m_docked) {
        // they lie over the files: a tap beside them closes them and does nothing else.
        if (touch->is_clicked && touch->in_range(GetPos()) && !touch->in_range(m_sources->GetPos())) {
            FocusSources(false);
            return true;
        }
    } else if (touch_began) {
        if (m_docked && touch->in_range(m_sources->GetPos())) {
            if (!m_sources_focus) {
                FocusSources(true);
            }
        } else {
            for (auto* v : {view_left.get(), view_right.get()}) {
                if (v && touch->in_range(v->GetPos())) {
                    FocusSources(false);
                    SetView(v);
                }
            }
        }
    }

    const auto left = controller->GotDown(Button::LEFT);
    const auto right = controller->GotDown(Button::RIGHT);
    if (m_sources_focus) {
        if (!right) {
            return false;
        }
        FocusSources(false);
    } else if (left && view->AtEdge(false) && m_docked) {
        FocusSources(true);
    } else if (left && view->AtEdge(false) && view == view_right.get()) {
        SetView(view_left.get());
    } else if (right && view->AtEdge(true) && view_right && view != view_right.get()) {
        SetView(view_right.get());
    } else {
        // LEFT goes to the sources, so RIGHT alone does not turn the pages of the list: L and R do.
        return right && m_docked && !IsIconLayout();
    }
    App::PlaySoundEffect(SoundEffect_Focus);
    return true;
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    if (auto* usb_evt = usbHsFsGetStatusChangeUserEvent(); usb_evt && R_SUCCEEDED(waitSingle(waiterForUEvent(usb_evt), 0))) {
        ueventSignal(&g_change_uevent);
    }

    if (R_SUCCEEDED(waitSingle(waiterForUEvent(&g_change_uevent), 0))) {
        m_sources->Load(m_sources_focus);
        if (IsSplitScreen()) {
            view_left->SortAndFindLastFile(true);
            view_right->SortAndFindLastFile(true);
        } else {
            view->SortAndFindLastFile(true);
        }
    }

    UpdateLayout();
    const auto moved = MoveFocus(controller, touch);

    // workaround the buttons not being display properly.
    // basically, inherit all actions from the view (or the sources), draw them,
    // then restore state after.
    // ponytail: the restore erases them again, so the hint row is re-measured
    // twice a frame here while every other menu caches it. Hoist the inherit to
    // when the view's action set actually changes if it ever shows up in a
    // profile.
    auto* const active = GetActive();
    const auto actions = active->GetActions();
    SetActions(actions);
    ON_SCOPE_EXIT(RemoveActions(actions));

    MenuBase::Update(controller, touch);
    if (!moved && active == GetActive()) { // else this press has done its work
        active->Update(controller, touch);
    }
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    // see Menu::Update(). A picture of the page has no button hints, and it is taken while a press opens a folder:
    // the restore would erase the action that runs.
    const auto actions = pages::InPicture() ? Actions{} : GetActive()->GetActions();
    SetActions(actions);
    ON_SCOPE_EXIT(RemoveActions(actions));

    MenuBase::Draw(vg, theme);

    // the sources get narrow and shaded while the files are used. Not docked: at rest, so docking does not slide.
    const float target = m_sources_focus ? 0.f : 1.f;
    m_files_focus = m_docked ? motion::Approach(m_files_focus, target, motion::FrameDelta(), 14.f, 0.005f) : target;
    if (m_files_focus != target) {
        frame_pacing::MarkActive();
    }
    const float shrink = m_docked ? SourcesPanel::SHRINK * m_files_focus : 0.f;
    m_sources->SetShrink(shrink);
    view->SetShrink(shrink);

    // the part that is not used fades back. No sheet over it: the background stays whole.
    const auto faded = [](float amount) { return 1.f - 0.55f * amount; };

    if (IsSplitScreen()) {
        for (auto* v : {view_left.get(), view_right.get()}) {
            const motion::Fade fade{vg, faded(v != view || m_sources_focus ? 1.f : 0.f)};
            v->Draw(vg, theme);
        }
        gfx::drawRect(vg, SCREEN_WIDTH/2, GetY(), 1, GetH(), theme->GetColour(ThemeEntryID_LINE));
    } else {
        const motion::Fade fade{vg, faded(m_docked ? 1.f - m_files_focus : m_sources_focus ? 1.f : 0.f)};
        view->Draw(vg, theme);
    }

    if (m_sources_focus || m_docked) {
        const motion::Fade fade{vg, faded(m_docked ? m_files_focus : 0.f)};
        m_sources->Draw(vg, theme);
    }
}

void Menu::OnFocusGained() {
    MenuBase::OnFocusGained();
    m_sources->Load(m_sources_focus); // a source may have been added, renamed or removed

    if (m_pending_launch_connect) {
        auto action = std::move(m_pending_launch_connect);
        m_pending_launch_connect = nullptr;
        action();
        return;
    }

    if (IsSplitScreen()) {
        view_left->OnFocusGained();
        view_right->OnFocusGained();
    } else {
        view->OnFocusGained();
    }

    if (!m_loaded_assoc_entries) {
        m_loaded_assoc_entries = true;
        log_write("loading assoc entries\n");
        LoadAssocEntries();
    }
}

void Menu::UpdateSubheading() {
    const auto index = view->m_entries_current.empty() ? 0 : view->m_index + 1;
    std::string text = std::to_string(index) + " / " + std::to_string(view->m_entries_current.size());

    if (view->m_selected_count) {
        u64 selected_size{};
        size_t selected_files{};
        size_t pending_files{};
        for (const auto& entry : view->m_entries) {
            if (!entry.selected || !entry.IsFile()) {
                continue;
            }
            selected_files++;
            if (!entry.metadata_loaded) {
                pending_files++;
                continue;
            }
            const auto size = entry.file_size > 0 ? static_cast<u64>(entry.file_size) : 0;
            selected_size = size > UINT64_MAX - selected_size ? UINT64_MAX : selected_size + size;
        }

        // shown at the top next to the title: count above, size below. The
        // bottom sub heading is left with just the position, as the size was
        // hidden behind the button hints there.
        std::string size_text;
        if (selected_files) {
            size_text = utils::formatSizeStorage(selected_size);
            if (pending_files) {
                size_text += " + ...";
            }
        }
        this->SetTitleStats("Selected"_i18n + ": " + std::to_string(view->m_selected_count), std::move(size_text));
    } else {
        this->SetTitleStats({}, {});
    }

    this->SetSubHeading(std::move(text));
}

void Menu::SetView(FsView* new_view) {
    if (view != new_view) {
        view->OnFocusLost();
        view = new_view;
        view->OnFocusGained();
        SetTitleSubHeading(DisplayPath(view->GetFsEntry(), view->m_path.toString()), true);
        UpdateSubheading();
    }
}

void Menu::SetSplitScreen(bool enable) {
    if (m_split_screen != enable) {
        m_split_screen = enable;
        pages::DropFolders(*this); // two folders side by side have no level under them
        FocusSources(false);

        if (m_split_screen) {
            m_docked = false;

            // load second screen as a copy of the left side.
            view->SetSide(ViewSide::Left);
            view_right = std::make_unique<FsView>(this, ViewSide::Right);
            view_right->OpenSameAs(*view);
            SetView(view_right.get());

            SetAction(Button::L, Action{"Sources"_i18n, [this](){
                FocusSources(!m_sources_focus, true);
            }});
            SetAction(Button::R, Action{"Same folder"_i18n, [this](){
                OtherView(view)->OpenSameAs(*view);
            }});
        } else {
            if (view == view_right.get()) {
                view_left = std::move(view_right);
            }

            view_right = {};
            view = view_left.get();
            view->SetSide(ViewSide::Left);

            RemoveAction(Button::L);
            RemoveAction(Button::R);
            ResetSelection();
        }
    }
}

void Menu::RefreshViews() {
    ResetSelection();
    m_sources->MeasureSpace();

    if (IsSplitScreen()) {
        view_left->SortAndFindLastFile(true);
        view_right->SortAndFindLastFile(true);
    } else {
        view->SortAndFindLastFile(true);
    }
}

void Menu::PromptIfShouldExit() {
    if (IsTab()) {
        return;
    }

    SetPop();
}

} // namespace sphaira::ui::menu::filebrowser
