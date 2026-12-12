#include "ui/menus/filebrowser.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "fs_time.hpp"
#include "i18n.hpp"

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

        App::Push<OptionBox>(text, "OK"_i18n);
    }, "Show the created, modified and last used time of the selected item."_i18n);
}

} // namespace sphaira::ui::menu::filebrowser
