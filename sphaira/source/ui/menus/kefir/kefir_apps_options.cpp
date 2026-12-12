// The + menu of the Apps tab: only what applies to the selected row.
#include "ui/menus/kefir/kefir_apps.hpp"
#include "ui/menus/kefir/kefir_sync.hpp"
#include "ui/sidebar.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"

namespace sphaira::ui::menu::kefir {

void AppsTab::DisplayOptions() {
    // the "add" row has no menu: A adds
    if (m_loading || m_rows.empty() || m_rows[m_index].add) {
        App::PlaySoundEffect(SoundEffect_Limit);
        return;
    }
    const auto& row = m_rows[m_index];
    auto options = std::make_unique<Sidebar>(row.name, Sidebar::Side::RIGHT);
    ON_SCOPE_EXIT(App::Push(std::move(options)));

    options->Add<SidebarEntryCallback>("Update"_i18n, [this](){
        App::PopToMenu();
        Activate();
    })->SetIcon(ActionIcon::Refresh);
    if (!row.sync) {
        return;
    }
    options->Add<SidebarEntryCallback>("Rename"_i18n, [this, entry = *row.sync](){
        App::PopToMenu();
        SyncRename(entry, [this]() { Refresh(); });
    })->SetIcon(ActionIcon::Edit);
    options->Add<SidebarEntryCallback>("Edit"_i18n, [this, entry = *row.sync](){
        App::PopToMenu();
        SyncEdit(entry, [this]() { Refresh(); });
    })->SetIcon(ActionIcon::Edit);
    options->Add<SidebarEntryCallback>("Delete"_i18n, [this, entry = *row.sync](){
        App::PopToMenu();
        SyncRemove(entry, [this]() { Refresh(); });
    })->SetIcon(ActionIcon::Delete);
}

} // namespace sphaira::ui::menu::kefir
