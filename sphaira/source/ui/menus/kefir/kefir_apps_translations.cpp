// The rows of the Apps tab for the installed game translations that have a newer build.
// The catalogs do not hold up the app rows; the games are read on a worker, then the rows join the list.
#include "ui/menus/kefir/kefir_apps.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "mod_update.hpp"
#include "title_info.hpp"
#include "utils/thread.hpp"

#include <algorithm>
#include <atomic>

namespace sphaira::ui::menu::kefir {

// one scan of the installed translations, on a worker
struct TranslationScan {
    std::vector<AppRow> rows{}; // written by the worker, read after done
    std::atomic_bool done{};
    std::stop_source stop{};
    std::unique_ptr<utils::Async> worker{}; // last: joined before the fields it writes go away
    ~TranslationScan() { stop.request_stop(); } // the join then waits for one game at most
};

namespace {

auto TranslationRows(const mods::Catalogs& catalogs, std::stop_token stop) -> std::vector<AppRow> {
    std::vector<AppRow> out;
    if (R_FAILED(title::Init())) {
        return out;
    }
    ON_SCOPE_EXIT(title::Exit()); // one title thread for the whole scan
    for (auto& u : mods::FindUpdates(catalogs, stop)) {
        AppRow row{.name = u.passport.name, .installed = u.was, .latest = u.passport.version,
            .source = AppSource::Translation, .state = AppState::Update};
        row.translation = std::make_shared<const mods::PendingUpdate>(std::move(u));
        out.push_back(std::move(row));
    }
    return out;
}

// the names of the games, on the ui thread: title::Get gives a pointer that the ui thread can free
void NameRows(std::vector<AppRow>& rows) {
    if (rows.empty() || R_FAILED(title::Init())) {
        return;
    }
    ON_SCOPE_EXIT(title::Exit());
    for (auto& row : rows) {
        const auto* data = title::Get(row.translation->game);
        if (data && data->lang.name[0]) {
            row.name = data->lang.name;
        }
    }
}

} // namespace

void AppsTab::ReadTranslations() {
    mods::ReadCatalogsInBackground(this->GetToken(), [this](const mods::Catalogs& catalogs) {
        m_catalogs = std::make_shared<const mods::Catalogs>(catalogs);
        ScanTranslations();
    });
}

void AppsTab::ScanTranslations() {
    if (!m_catalogs) {
        return;
    }
    m_scan = std::make_shared<TranslationScan>(); // stops the scan before this one
    m_scan->worker = std::make_unique<utils::Async>([scan = m_scan.get(), catalogs = m_catalogs]() {
        scan->rows = TranslationRows(*catalogs, scan->stop.get_token());
        scan->done = true;
    });
    if (!m_scan->worker->Started()) {
        m_scan.reset();
    }
}

// the worker is done: its rows join the list, and the cursor stays on its app
void AppsTab::ShowTranslations() {
    if (!m_scan || !m_scan->done) {
        return;
    }
    const auto scan = std::move(m_scan);
    // by the rows on screen: after a cancelled "Update all" they are old, and m_translations is empty already
    const bool changed = !scan->rows.empty() ||
        std::ranges::any_of(m_rows, [](const auto& r) { return r.translation != nullptr; });
    m_translations = std::move(scan->rows);
    NameRows(m_translations);
    if (!changed || m_loading) { // loading: Build takes them when the last answer is in
        return;
    }
    const auto selected = m_index < std::ssize(m_rows) ? m_rows[m_index].name : std::string{};
    Build();
    if (const auto it = std::ranges::find(m_rows, selected, &AppRow::name); it != m_rows.end()) {
        m_index = it - m_rows.begin();
    }
    m_list->EnsureVisible(m_index, m_rows.size()); // the new rows can push the cursor off the screen
}

void AppsTab::ReadTranslationsAgain() {
    m_translations.clear(); // the updated ones must not show UPDATE until the worker is done
    ScanTranslations();
}

void AppsTab::UpdateGameTranslation(const AppRow& row) {
    if (!row.translation) {
        return;
    }
    // this box can be minimized, so the tab may be gone when it closes
    mods::UpdateTranslations({*row.translation}, [this, token = this->GetToken()]() {
        if (!token.stop_requested()) {
            ReadTranslationsAgain();
            Build();
        }
    });
}

} // namespace sphaira::ui::menu::kefir
