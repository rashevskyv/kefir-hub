#include "ui/menus/filebrowser.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "fs_time.hpp"
#include "i18n.hpp"
#include "media_info.hpp"
#include "path_util.hpp"
#include "ui/menus/filebrowser_assoc.hpp"

#include <string>

namespace sphaira::ui::menu::filebrowser {

// "Properties" for the selected file or folder: created, modified and last used time.
// The row in the list has no room for more than the modified time.
void FsView::AddPropertiesOption(Sidebar* options) {
    if (m_entries_current.empty() || m_selected_count || IsParentEntry(m_index)) {
        return;
    }

    options->Add<SidebarEntryCallback>("Properties"_i18n, [this](){
        const auto& entry = GetEntry();
        FsTimeStampRaw ts{};
        std::string text = entry.GetName() + "\n\n";

        if (R_SUCCEEDED(m_fs->GetFileTimeStampRaw(GetNewPath(entry), &ts)) && ts.is_valid) {
            char when[24];
            const auto line = [&](const char* label, u64 value) {
                fstime::FormatLocal(value, when, sizeof(when), true);
                text += std::string(label) + ": " + when + "\n";
            };
            line("Created"_i18n.c_str(), ts.created);
            line("Modified"_i18n.c_str(), ts.modified);
            fstime::FormatAccessed(ts.accessed, when, sizeof(when)); // FAT keeps only the date
            text += std::string("Accessed"_i18n.c_str()) + ": " + when + "\n";
        } else {
            text += "Date and time are not available."_i18n;
        }

#ifdef __SWITCH2__ // FFmpeg is linked only here
        if (IsSd() && entry.IsFile() && (path::IsAnyOfIC(entry.GetExtension(), detail::VIDEO_EXTENSIONS) || path::IsAnyOfIC(entry.GetExtension(), detail::AUDIO_EXTENSIONS))) {
            const auto mi = media::Probe(GetNewPath(entry).s);
            if (!mi.container.empty()) {
                text += "\n" + std::string("Container"_i18n) + ": " + mi.container + "\n";
                if (!mi.duration.empty()) text += std::string("Duration"_i18n) + ": " + mi.duration + "\n";
                if (!mi.bitrate.empty()) text += std::string("Bitrate"_i18n) + ": " + mi.bitrate + "\n";
                for (const auto& v : mi.video) text += std::string("Video"_i18n) + ": " + v + "\n";
                for (const auto& a : mi.audio) text += std::string("Audio"_i18n) + ": " + a + "\n";
                if (mi.subtitles) text += std::string("Subtitles"_i18n) + ": " + std::to_string(mi.subtitles) + "\n";
            }
        }
#endif

        App::Push<OptionBox>(text, "OK"_i18n);
    }, "Show the created, modified and last used time of the selected item."_i18n)->SetIcon(ThemeEntryID_ICON_FILE);
}

} // namespace sphaira::ui::menu::filebrowser
