#pragma once

// The Apps tab of the Updater: every app the Homebrew menu shows, with the newest version its source knows.
// A updates the selected app: Kefir Hub from its GitHub release, DBI from DBIPatcher with the language
// the card has, the apps of GITHUB_APPS from their GitHub release, every other app from the App Store sources.

#include "ui/widget.hpp"
#include "ui/list.hpp"
#include "ui/file_icon.hpp"
#include "ui/menus/kefir/kefir_apps_state.hpp"
#include "folder_sync.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui::menu::appstore {
struct Entry;
}

namespace sphaira::mods {
struct Catalogs;
struct PendingUpdate;
}

namespace sphaira::ui::menu::kefir {

struct TranslationScan; // kefir_apps_translations.cpp

struct AppRow {
    std::string name;
    std::string path;      // the nro on the card
    std::string installed; // its version
    std::string latest;    // the newest version its source knows; empty: none
    AppSource source{AppSource::Store};
    AppState state{AppState::NoInfo};
    std::string url;       // Hub: the release asset
    std::shared_ptr<appstore::Entry> store; // Store: the matched entry
    std::shared_ptr<folder_sync::Entry> sync; // Sync: the folder
    std::string commit;    // Sync: the newest commit of the folder (latest is its short form)
    std::shared_ptr<const mods::PendingUpdate> translation; // Translation: the new build of it
    bool add{};            // the top row: "Add folder sync", not an app
};

class AppsTab final : public Widget {
public:
    // translations: the rows of the installed game translations too (not for the background check)
    explicit AppsTab(const Vec4& pos, bool translations = true);
    ~AppsTab();

    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

    void Activate(); // A: update the selected app
    void Refresh();  // X: ask every source again
    void UpdateAll(bool honour_skips = false); // Y: update every app that has an update
    // the background check (kefir_apps_auto.cpp): the callback runs when Refresh has built the rows
    void OnChecked(std::function<void()> cb) { m_on_checked = std::move(cb); }
    // the rows UpdateAll would update; not the Hub and not a DBI that needs its language chosen
    auto UpdatableRows(bool honour_skips) const -> std::vector<AppRow>;
    void SkipRows(const std::vector<AppRow>& rows) const; // "Skip this update": offered again only for a newer version
    void DisplayOptions(); // +: the menu of the selected row

private:
    void UpdateSync(const AppRow& row);
    void DrawRowIcon(NVGcontext* vg, Theme* theme, const Vec4& dest, const AppRow& row, bool& may_load);
    void Build(); // the rows, from the answers saved on the card
    void UpdateHub(const AppRow& row);
    void UpdateDbi(const AppRow& row);
    void UpdateStoreApp(const AppRow& row);
    void UpdateGithubApp(const AppRow& row);
    void Installed(Result rc, const std::string& name); // after an update: tell, then read the card again
    auto StatusText(const AppRow& row) const -> std::string;
    // kefir_apps_translations.cpp: the installed game translations, Ukrainian interface only
    void ReadTranslations();      // the catalogs, then the scan
    void ScanTranslations();      // the installed translations with a newer build, on a worker
    void ShowTranslations();      // each frame: the rows of a finished scan join the list
    void ReadTranslationsAgain(); // after an update
    void UpdateGameTranslation(const AppRow& row);

    std::vector<AppRow> m_rows;
    std::vector<folder_sync::Entry> m_syncs; // the folders of the last Refresh; their answers are apps_sync_<index>.json
    std::shared_ptr<const mods::Catalogs> m_catalogs; // of translations, as the last Refresh read them
    std::vector<AppRow> m_translations; // the rows of the last scan
    bool m_translate{};
    std::unique_ptr<List> m_list;
    file_icon::Mosaic m_icons; // the nro icons read so far, by path
    s64 m_index{1}; // the first app: row 0 is "Add folder sync"
    std::string m_retroarch_built; // the Last-Modified of the buildbot's RetroArch nightly; empty: no answer
    std::function<void()> m_on_checked;
    u32 m_pending{}; // answers still running (the callbacks run on the ui thread)
    bool m_loading{};
    bool m_offline{}; // Refresh found no network: no request is sent; the tab waits and offers the Wi-Fi menu
    std::shared_ptr<TranslationScan> m_scan; // its end stops the worker and waits for it
};

} // namespace sphaira::ui::menu::kefir
