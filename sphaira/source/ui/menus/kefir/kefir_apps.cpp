// The Apps tab of the Updater: what is on the card, what is newer, and A to get it.
#include "ui/menus/kefir/kefir_apps.hpp"
#include "ui/menus/kefir/kefir_sync.hpp"
#include "ui/menus/appstore.hpp"
#include "ui/menus/appstore/appstore_internal.hpp"
#include "ui/menus/appstore_util.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/wifi_menu.hpp"
#include "net.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "auto_update.hpp"
#include "launcher_apps.hpp"
#include "mod_update.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nro.hpp"
#include "version_compare.hpp"

#include <algorithm>
#include <strings.h>
#include <unordered_map>

namespace sphaira::ui::menu::kefir {
namespace {

constexpr const char* HUB_RELEASE_URL = "https://api.github.com/repos/rashevskyv/kefir-hub/releases/latest";
constexpr const char* DBI_RELEASE_URL = "https://api.github.com/repos/rashevskyv/DBIPatcher/releases/latest";
constexpr const char* HUB_RELEASE_CACHE = "/switch/sphaira/cache/apps_hub_latest.json";
constexpr const char* DBI_RELEASE_CACHE = "/switch/sphaira/cache/apps_dbi_latest.json";
constexpr float ROW_H = 74.f;
constexpr float ROW_GAP = 8.f;

auto Lower(std::string s) -> std::string {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

// the store entries of every source, keyed by their nro path
auto LoadStoreEntries([[maybe_unused]] const std::vector<NroEntry>& nros) -> std::unordered_map<std::string, appstore::Entry> {
    std::vector<appstore::Entry> all;
    const auto sources = appstore::LoadSources();
    for (u32 s = 0; s < sources.size(); s++) {
        std::vector<appstore::Entry> part;
        appstore::from_json(appstore::BuildRepoCachePath(s), part);
        for (auto& e : part) {
            e.base_url = sources[s];
            all.push_back(std::move(e));
        }
    }
    appstore::AppendBuiltinApps(all);
#ifdef __SWITCH2__
    appstore::DropDuplicateApps(all); // as in the App Store: its two catalogs list many of the same apps
#endif
    std::unordered_map<std::string, appstore::Entry> out;
    for (auto& e : all) {
#ifdef __SWITCH2__
        appstore::FindDirectBinary(e, nros);
#endif
        if (e.binary.empty() || e.binary == "none") {
            continue;
        }
        // two sources can list the same app with different versions: the newest wins, so the Updater offers the update
        // the App Store shows (the Store lists every source's entry and marks an Update for any newer one)
        const auto [it, inserted] = out.try_emplace(Lower(e.binary), e);
        if (!inserted && version::IsNewer(it->second.version, e.version)) {
            it->second = std::move(e);
        }
    }
    return out;
}

auto StoreState(const appstore::Entry& e) -> AppState {
    switch (e.status) {
        case appstore::EntryStatus::Update: return AppState::Update;
        case appstore::EntryStatus::Installed:
        case appstore::EntryStatus::Local: return AppState::Latest;
        case appstore::EntryStatus::Get: break; // filtered (hbmenu replaced by the Hub, a single RetroArch core)
    }
    return AppState::NoInfo;
}

auto RowOrder(const AppRow& a, const AppRow& b) -> bool {
    // the apps with an update first (Hub, DBI, then the rest), then the others in the same order
    const auto rank = [](const AppRow& r) {
        const int kind = r.source == AppSource::Hub ? 0 : r.source == AppSource::Dbi ? 1 : 2;
        return (r.state == AppState::Update ? 0 : 3) + kind;
    };
    if (rank(a) != rank(b)) {
        return rank(a) < rank(b);
    }
    return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
}

// the saved answer of an app's GitHub release: "/switch/sphaira/cache/apps_gh_UAPlay.nro.json"
auto GithubReleaseCache(const GithubApp& app) -> std::string {
    return "/switch/sphaira/cache/apps_gh_" + std::string(app.asset) + ".json";
}

// only the apps on the card: a release nobody has installed is not worth a request
auto InstalledGithubApps() -> std::vector<const GithubApp*> {
    std::vector<const GithubApp*> out;
    fs::FsNativeSd sd;
    for (const auto& app : GITHUB_APPS) {
        if (sd.FileExists(fs::FsPath{std::string(app.nro_path)})) {
            out.push_back(&app);
        }
    }
    return out;
}

auto ReadTextFile(const char* path) -> std::string {
    std::vector<u8> data;
    if (R_FAILED(fs::read_entire_file(fs::FsPath{path}, data))) {
        return {};
    }
    return std::string(data.begin(), data.end());
}

// the "Internet settings" button of the offline message, under its centre
auto OfflineButton(const Vec4& pos) -> Vec4 {
    return {pos.x + pos.w / 2.f - 190.f, pos.y + pos.h / 2.f + 20.f, 380.f, 64.f};
}

} // namespace

AppsTab::AppsTab(const Vec4& pos, bool translations) {
    m_pos = pos;
    m_translate = translations && i18n::IsUkrainian(); // the catalogs have Ukrainian translations only
    const Vec4 v{pos.x + 35.f, pos.y, pos.w - 70.f, ROW_H};
    const auto rows = std::max<s64>(1, static_cast<s64>((pos.h + ROW_GAP) / (ROW_H + ROW_GAP)));
    m_list = std::make_unique<List>(1, rows, pos, v, Vec2{0.f, ROW_GAP});
    m_list->SetScrollBarPos(pos.x + pos.w - 10.f, pos.y, pos.h);
    Refresh();
}

void AppsTab::Refresh() {
    if (m_loading) {
        return;
    }
    // no network: say so and wait, instead of "Checking" for requests that cannot go out (Update starts again when it is up)
    m_offline = !net::IsConnectedCached();
    if (m_offline) {
        return;
    }
    fs::FsNativeSd().CreateDirectoryRecursively(appstore::CACHE_PATH);
    m_loading = true;

    // the rows are built when the last answer is in; a failed answer keeps the file saved last time
    const auto sources = appstore::LoadSources();
    const auto github_apps = InstalledGithubApps();
    SyncImport();
    m_syncs = SyncLoad();
    m_pending = sources.size() + 3 + github_apps.size() + m_syncs.size();
    const auto done = [this](auto&) {
        if (!--m_pending) {
            m_loading = false;
            Build();
            if (m_on_checked) {
                m_on_checked();
            }
        }
        return true;
    };
    if (m_translate) {
        ReadTranslations(); // not counted: a slow translation site must not hold up the apps
    }
    for (u32 i = 0; i < sources.size(); i++) {
        curl::Api().ToFileAsync(curl::Url{appstore::RepoUrl(sources[i])}, curl::Path{appstore::BuildRepoCachePath(i)},
            curl::Flags{curl::Flag_Cache}, curl::StopToken{this->GetToken()}, curl::OnComplete{done});
    }
    for (const auto& [url, path] : {std::pair{HUB_RELEASE_URL, HUB_RELEASE_CACHE}, std::pair{DBI_RELEASE_URL, DBI_RELEASE_CACHE}}) {
        curl::Api().ToFileAsync(curl::Url{url}, curl::Path{path}, curl::Flags{curl::Flag_Cache},
            curl::StopToken{this->GetToken()}, curl::Header{{"Accept", "application/vnd.github+json"}}, curl::OnComplete{done});
    }
    // the RetroArch nightly: a HEAD request gives its Last-Modified, the 350 MB archive stays on the server
    curl::Api().ToMemoryAsync(curl::Url{appstore::RETROARCH_NIGHTLY_URL}, curl::Flags{curl::Flag_NoBody},
        curl::StopToken{this->GetToken()}, curl::OnComplete{[this, done](auto& result) {
            m_retroarch_built.clear();
            if (const auto it = result.header.Find("Last-Modified"); result.success && it != result.header.m_map.cend()) {
                m_retroarch_built = it->second;
            }
            done(result);
        }});
    for (size_t i = 0; i < m_syncs.size(); i++) { // the newest commit of each folder
        curl::Api().ToFileAsync(curl::Url{folder_sync::CommitsUrl(m_syncs[i])}, curl::Path{SyncCachePath(i)}, curl::Flags{curl::Flag_Cache},
            curl::StopToken{this->GetToken()}, curl::Header{{"Accept", "application/vnd.github+json"}}, curl::OnComplete{done});
    }
    for (const auto* app : github_apps) {
        curl::Api().ToFileAsync(curl::Url{GithubReleaseApiUrl(*app)}, curl::Path{GithubReleaseCache(*app)}, curl::Flags{curl::Flag_Cache},
            curl::StopToken{this->GetToken()}, curl::Header{{"Accept", "application/vnd.github+json"}}, curl::OnComplete{done});
    }
}

void AppsTab::Build() {
    App::SetBoostMode(true);
    ON_SCOPE_EXIT(App::SetBoostMode(false));

    const auto hub_path = auto_update::ResolveInstallDestination(App::GetExePath());
    m_rows.clear();
    file_icon::FreeMosaic(m_icons); // an update may bring a new icon

    // the Hub row is there even when the Hub runs from a path the scan does not cover (/hbmenu.nro)
    {
        AppRow row{.name = "Kefir Hub", .path = hub_path.s, .installed = APP_VERSION, .source = AppSource::Hub};
        auto_update::Release release;
        if (auto_update::ReadRelease(HUB_RELEASE_CACHE, release)) {
            const int best = auto_update::SelectBestAsset(release.assets, App::GetExePath().s);
            if (best >= 0) {
                row.latest = release.tag;
                row.url = release.assets[best].browser_download_url;
            }
        }
        row.state = AppStateOf(row.installed, row.latest);
        m_rows.push_back(std::move(row));
    }

    const auto nros = homebrew::ScanInstalledNros();
    auto store = LoadStoreEntries(nros);
    auto_update::Release dbi_release;
    const bool has_dbi_release = auto_update::ReadRelease(DBI_RELEASE_CACHE, dbi_release);

    for (const auto& nro : nros) {
        AppRow row{.name = nro.GetName(), .path = nro.path.s, .installed = nro.GetDisplayVersion()};
        row.source = SourceOf(row.path, hub_path.s);
        // a second Hub copy under /switch is not a second row: the Hub row above is the one that updates
        if (row.source == AppSource::Hub || row.name == "Kefir Hub") {
            continue;
        }
        if (row.name.empty()) {
            row.name = row.path;
        }
        if (row.source == AppSource::Dbi) {
            row.latest = has_dbi_release ? dbi_release.tag : std::string{};
            row.state = AppStateOf(row.installed, row.latest);
        } else if (row.source == AppSource::Github) {
            auto_update::Release release;
            if (auto_update::ReadRelease(GithubReleaseCache(*FindGithubApp(row.path)).c_str(), release)) {
                row.latest = ReleaseVersion(release.tag);
            }
            row.state = AppStateOf(row.installed, row.latest);
        } else if (auto it = store.find(Lower(row.path)); it != store.end()) {
            row.store = std::make_shared<appstore::Entry>(std::move(it->second));
            store.erase(it); // one row per store entry
            appstore::ClassifyInstalledBinary(*row.store);
            if (!row.store->installed_version.empty()) {
                row.installed = row.store->installed_version;
            }
            row.latest = row.store->version;
            row.state = StoreState(*row.store);
            if (appstore::IsForkOnCard(*row.store)) { // the store knows the original Onyx Shell only
                row.latest.clear();
                row.state = AppState::NoInfo;
            }
            // RetroArch installs the buildbot nightly: the build date is its version, not the store's number
            if (appstore::IsRetroArchPackage(*row.store)) {
                auto record = ReadTextFile(appstore::RETROARCH_NIGHTLY_RECORD);
                while (!record.empty() && (record.back() == '\n' || record.back() == '\r' || record.back() == ' ')) {
                    record.pop_back();
                }
                if (!record.empty()) {
                    row.installed = HttpDateDay(record);
                }
                row.latest = HttpDateDay(m_retroarch_built);
                row.state = NightlyState(record, m_retroarch_built);
            }
        }
        m_rows.push_back(std::move(row));
    }

    for (size_t i = 0; i < m_syncs.size(); i++) { // the folders the user added
        AppRow row{.name = m_syncs[i].name, .path = m_syncs[i].local_dir, .source = AppSource::Sync};
        row.sync = std::make_shared<folder_sync::Entry>(m_syncs[i]);
        row.commit = SyncLatestCommit(SyncCachePath(i));
        const auto done = SyncInstalledCommit(m_syncs[i]);
        row.installed = done.empty() ? "-" : folder_sync::ShortSha(done);
        row.latest = folder_sync::ShortSha(row.commit);
        row.state = row.commit.empty() ? AppState::NoInfo : row.commit == done ? AppState::Latest : AppState::Update;
        m_rows.push_back(std::move(row));
    }

    m_rows.insert(m_rows.end(), m_translations.begin(), m_translations.end());

    std::stable_sort(m_rows.begin(), m_rows.end(), RowOrder);
    m_rows.insert(m_rows.begin(), AppRow{.name = "Add folder sync"_i18n, .add = true});
    m_index = std::clamp<s64>(m_index, 0, std::max<s64>(0, static_cast<s64>(m_rows.size()) - 1));
}

void AppsTab::Activate() {
    if (m_offline) {
        App::Push<wifi::Menu>(); // the Hub's own Wi-Fi list
        return;
    }
    if (m_loading || m_rows.empty()) {
        App::PlaySoundEffect(SoundEffect_Limit);
        return;
    }
    const auto row = m_rows[m_index]; // a copy: an update rebuilds the rows
    if (row.add) {
        SyncAdd([this]() { Refresh(); });
        return;
    }
    if (row.source == AppSource::Hub) {
        UpdateHub(row);
        return;
    }
    if (row.state == AppState::NoInfo) {
        App::Notify("No source knows this app."_i18n);
        return;
    }
    if (row.state == AppState::Latest) {
        App::Notify("Already the newest version."_i18n);
        return;
    }
    if (row.source == AppSource::Dbi) {
        UpdateDbi(row);
    } else if (row.source == AppSource::Github) {
        UpdateGithubApp(row);
    } else if (row.source == AppSource::Sync) {
        UpdateSync(row);
    } else if (row.source == AppSource::Translation) {
        UpdateGameTranslation(row);
    } else {
        UpdateStoreApp(row);
    }
}

void AppsTab::UpdateHub(const AppRow& row) {
    const auto job = auto_update::GetJob();
    switch (job.state) {
        case auto_update::JobState::Ready:
            App::ExitRestart();
            return;
        case auto_update::JobState::Downloading:
        case auto_update::JobState::Installing:
            App::Notify("Updating"_i18n + " Kefir Hub...");
            return;
        default:
            break;
    }
    if (row.state != AppState::Update || row.url.empty()) {
        App::Notify(row.state == AppState::Latest ? "Already the newest version."_i18n : "No source knows this app."_i18n);
        return;
    }
    // the job may already hold this release (the start-up check found it); a new one only from Idle or Failed
    if (job.state != auto_update::JobState::Available) {
        auto_update::SetAvailable(row.latest, row.url);
    }
    auto_update::StartDownload(true);
}

void AppsTab::UpdateDbi(const AppRow& row) {
    using namespace settings::detail;
    using settings::DbiTranslationEntry;
    const auto name = row.name;
    const bool translated = fs::FsNativeSd().FileExists("/switch/DBI/translation.bin");
    const auto asset = DbiLanguageAsset(ReadTextFile(std::string(DBI_LANGUAGE_RECORD).c_str()));

    const auto install = [this, name](DbiTranslationEntry entry) {
        App::Push<ProgressBox>(0, "Updating"_i18n, name, [entry](auto pbox) -> Result {
            if (entry.translation_url.empty()) { // DBI without a translation: only the nro
                R_TRY(DownloadFile(pbox, "Downloading DBI..."_i18n, std::string(DBI_RELEASE_DOWNLOAD) + "DBI.nro", "/switch/DBI/DBI_new.nro"));
                R_TRY(MovePath("/switch/DBI/DBI_new.nro", "/switch/DBI/DBI.nro"));
                R_SUCCEED();
            }
            return InstallDbiTranslation(pbox, entry); // the nro and its translation, as a pair
        }, [this, name](Result rc) {
            Installed(rc, name);
        });
    };

    if (!translated) {
        install({});
        return;
    }
    if (!asset.empty()) {
        install({.name = asset, .translation_url = std::string(DBI_RELEASE_DOWNLOAD) + asset});
        return;
    }

    // a translation from before the Hub kept a record: ask once, the answer is the record from now on
    auto entries = std::make_shared<std::vector<DbiTranslationEntry>>(ParseDbiTranslations(DBI_TRANSLATIONS_PACKAGE));
    if (entries->empty()) {
        App::Notify("Choose the DBI language in Additional programs → DBI."_i18n);
        return;
    }
    PopupList::Items names;
    s64 preselect = 0;
    for (const auto& e : *entries) {
        if (const auto lang = HubLanguageFor(e.name); lang && lang->code == i18n::GetCurrentLanguageCode()) {
            preselect = static_cast<s64>(names.size());
        }
        names.push_back(e.name);
    }
    App::Push<PopupList>("Which language does your DBI use?"_i18n, std::move(names), [entries, install](std::optional<s64> op) {
        if (op && *op >= 0 && *op < static_cast<s64>(entries->size())) {
            install((*entries)[*op]);
        }
    }, preselect);
}

void AppsTab::UpdateStoreApp(const AppRow& row) {
    if (!row.store) {
        return;
    }
    auto entry = row.store;
    App::Push<ProgressBox>(0, "Updating"_i18n, row.name, [entry](auto pbox) -> Result {
        return appstore::InstallApp(pbox, *entry);
    }, [this, name = row.name](Result rc) {
        Installed(rc, name);
    });
}

namespace {
auto GithubJob(ProgressBox* pbox, const GithubApp& app) -> Result {
    using namespace settings::detail;
    if (IsLauncher(app)) { // a zip
        return launcher_apps::Install(pbox, app);
    }
    R_TRY(DownloadFile(pbox, i18n::get(app.downloading), GithubDownloadUrl(app), GithubTempPath(app)));
    R_TRY(MovePath(GithubTempPath(app), std::string(app.nro_path)));
    R_SUCCEED();
}
} // namespace

void AppsTab::UpdateGithubApp(const AppRow& row) {
    const auto* app = FindGithubApp(row.path);
    if (!app) {
        return;
    }
    if (app->built_on_pc) {
        App::Push<OptionBox>("This game is built on a computer from your own copy of the game. Kefir Hub cannot download it. Build the new version on the computer and copy it to the card over the old one:"_i18n +
            "\n\ngithub.com/" + std::string(app->repo) + "/releases", "OK"_i18n);
        return;
    }
    if (app->updates_itself) {
        App::Push<OptionBox>("Kefir Shell installs its updates itself. On the HOME screen, open the Kefir Shell settings and choose Shell → Check for updates."_i18n, "OK"_i18n);
        return;
    }
    App::Push<ProgressBox>(0, "Updating"_i18n, row.name, [app](auto pbox) -> Result {
        return GithubJob(pbox, *app);
    }, [this, name = row.name](Result rc) {
        Installed(rc, name);
    });
}

void AppsTab::UpdateSync(const AppRow& row) {
    auto entry = row.sync;
    const auto commit = row.commit;
    App::Push<ProgressBox>(0, "Updating"_i18n, row.name, [entry, commit](auto pbox) -> Result {
        return SyncRun(pbox, *entry, commit);
    }, [this, name = row.name](Result rc) {
        Installed(rc, name);
    });
}

// Y: every app with an update, one after the other, in one box. Not the Hub (it restarts the Hub: press A on it)
// and not a DBI that still needs its language chosen (press A on it).
// the version a skip is about: a folder's commit, an app's newest version
static auto SkipVersion(const AppRow& row) -> const std::string& {
    return row.source == AppSource::Sync ? row.commit : row.latest;
}

auto AppsTab::UpdatableRows(bool honour_skips) const -> std::vector<AppRow> {
    std::vector<AppRow> out;
    const auto skips = honour_skips ? ReadTextFile(APPS_SKIP_FILE.data()) : std::string{};
    for (const auto& row : m_rows) {
        if (row.state != AppState::Update || row.source == AppSource::Hub) {
            continue;
        }
        if (honour_skips && row.source == AppSource::Translation) {
            continue; // the background check does not install them: the start message tells about translations
        }
        if (row.store && appstore::IsProtectedPackage(*row.store)) {
            continue; // Onyx Shell updates itself
        }
        if (IsTellOnly(row.path)) {
            continue; // nothing to download
        }
        if (row.source == AppSource::Dbi && fs::FsNativeSd().FileExists("/switch/DBI/translation.bin") &&
            DbiLanguageAsset(ReadTextFile(std::string(DBI_LANGUAGE_RECORD).c_str())).empty()) {
            continue;
        }
        if (honour_skips && IsSkipped(skips, row.path, SkipVersion(row))) {
            continue;
        }
        out.push_back(row);
    }
    return out;
}

void AppsTab::SkipRows(const std::vector<AppRow>& rows) const {
    auto text = ReadTextFile(APPS_SKIP_FILE.data());
    for (const auto& row : rows) {
        text = AddSkip(std::move(text), row.path, SkipVersion(row));
    }
    const auto path = fs::FsPath{std::string(APPS_SKIP_FILE)};
    fs::CreateDirectoryRecursivelyWithPath(path);
    fs::write_entire_file(path, std::vector<u8>(text.begin(), text.end()));
}

void AppsTab::UpdateAll(bool honour_skips) {
    if (m_loading) {
        App::PlaySoundEffect(SoundEffect_Limit);
        return;
    }
    auto rows = std::make_shared<std::vector<AppRow>>(UpdatableRows(honour_skips));
    if (rows->empty()) {
        App::Notify("Already the newest version."_i18n);
        return;
    }
    const bool translations = std::ranges::any_of(*rows, [](const auto& r) { return r.translation != nullptr; });
    // a translation update has one download file: a minimized box with another one must end first
    if (translations && (App::HasActiveTransfer() || App::GetProgressActive())) {
        App::Notify("Another transfer is in progress."_i18n);
        return;
    }
    auto failed = std::make_shared<std::string>();
    App::Push<ProgressBox>(0, "Updating"_i18n, "", [rows, failed](auto pbox) -> Result {
        using settings::DbiTranslationEntry;
        Result first_error = 0;
        for (auto& row : *rows) {
            pbox->NewTransfer(row.name);
            Result rc = 0;
            if (row.source == AppSource::Github) {
                if (const auto* app = FindGithubApp(row.path)) {
                    rc = GithubJob(pbox, *app);
                }
            } else if (row.source == AppSource::Dbi) {
                const auto asset = DbiLanguageAsset(ReadTextFile(std::string(DBI_LANGUAGE_RECORD).c_str()));
                if (asset.empty()) { // no translation: only the nro
                    rc = settings::detail::DownloadFile(pbox, "Downloading DBI..."_i18n, std::string(DBI_RELEASE_DOWNLOAD) + "DBI.nro", "/switch/DBI/DBI_new.nro");
                    if (R_SUCCEEDED(rc)) {
                        rc = settings::detail::MovePath("/switch/DBI/DBI_new.nro", "/switch/DBI/DBI.nro");
                    }
                } else {
                    rc = settings::detail::InstallDbiTranslation(pbox, {.name = asset, .translation_url = std::string(DBI_RELEASE_DOWNLOAD) + asset});
                }
            } else if (row.source == AppSource::Sync && row.sync) {
                rc = SyncRun(pbox, *row.sync, row.commit);
            } else if (row.translation) {
                std::string note;
                rc = mods::UpdateTranslation(pbox, *row.translation, note);
                if (!note.empty()) { // "the mod is off", "it may be half updated"
                    App::Notify(row.name + ": " + note);
                }
            } else if (row.store) {
                rc = appstore::InstallApp(pbox, *row.store);
            }
            if (rc == Result_TransferCancelled) {
                return rc;
            }
            if (R_FAILED(rc)) { // one failed app does not stop the others
                log_write_error("[APPS] update of %s failed: 0x%X", row.name.c_str(), rc);
                failed->append(failed->empty() ? "" : ", ").append(row.name);
                first_error = R_FAILED(first_error) ? first_error : rc;
            }
        }
        return first_error;
    }, [this, failed, translations](Result rc) {
        if (translations) {
            ReadTranslationsAgain();
        }
        Installed(rc, failed->empty() ? "Updating"_i18n : *failed);
        if (R_FAILED(rc)) { // the other apps are new on the card
            homebrew::SignalChange();
            Build();
        }
    });
}

void AppsTab::Installed(Result rc, const std::string& name) {
    if (rc == Result_TransferCancelled) {
        return;
    }
    if (R_FAILED(rc)) {
        log_write_error("[APPS] update failed 0x%X: %s", rc, name.c_str());
        App::PushErrorBox(rc, "Failed"_i18n + "\n" + name);
        return;
    }
    homebrew::SignalChange();
    App::Notify(name + ": " + "updated"_i18n);
    Build(); // the new version is on the card; the answers saved before still hold
}

void AppsTab::Update(Controller* controller, TouchInfo* touch) {
    ShowTranslations();
    if (m_offline) {
        if (net::IsConnectedCached()) {
            Refresh(); // the network is back: the button goes, the check starts
        } else if (touch && touch->is_clicked && touch->in_range(OfflineButton(m_pos))) {
            Activate();
        }
        return;
    }
    if (m_loading || m_rows.empty()) {
        return;
    }
    m_list->OnUpdate(controller, touch, m_index, m_rows.size(), [this](bool touch, auto i) {
        if (touch && m_index == i) {
            Activate();
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            m_index = i;
        }
    }, this);
}

auto AppsTab::StatusText(const AppRow& row) const -> std::string {
    if (row.source == AppSource::Hub) {
        const auto job = auto_update::GetJob();
        switch (job.state) {
            case auto_update::JobState::Downloading:
                return "Downloading"_i18n + " " + std::to_string(static_cast<int>(job.progress * 100.f)) + "%";
            case auto_update::JobState::Installing: return "Installing"_i18n;
            case auto_update::JobState::Ready: return "Press A to restart"_i18n;
            case auto_update::JobState::Failed:
                if (row.state == AppState::Update) {
                    return "Failed, press A to try again"_i18n;
                }
                break;
            default: break;
        }
    }
    switch (row.state) {
        case AppState::Update: return IsTellOnly(row.path) ? "New version"_i18n : "UPDATE"_i18n;
        case AppState::Latest: return "Up to date"_i18n;
        case AppState::NoInfo: break;
    }
    return "No update info"_i18n;
}

void AppsTab::Draw(NVGcontext* vg, Theme* theme) {
    if (m_offline) {
        const auto b = OfflineButton(m_pos);
        gfx::drawText(vg, m_pos.x + m_pos.w / 2.f, b.y - 40.f, 22.f, theme->GetColour(ThemeEntryID_TEXT_INFO),
            net::OfflineLine("No internet. Waiting for a connection..."_i18n).c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        gfx::drawRectOutline(vg, theme, 4.f, b);
        gfx::drawText(vg, b.x + b.w / 2.f, b.y + b.h / 2.f, 22.f, theme->GetColour(ThemeEntryID_TEXT),
            "Internet settings"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        return;
    }
    if (m_loading || m_rows.empty()) {
        const auto text = m_loading ? "Checking for updates..."_i18n : "No apps found."_i18n;
        gfx::drawText(vg, m_pos.x + m_pos.w / 2.f, m_pos.y + m_pos.h / 2.f, 22.f,
            theme->GetColour(ThemeEntryID_TEXT_INFO), text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        return;
    }

    bool may_load = true;
    m_list->Draw(vg, theme, m_rows.size(), m_index, [this, &may_load](auto* vg, auto* theme, Vec4 v, auto i) {
        const auto& row = m_rows[i];
        const bool selected = m_index == i;
        if (selected) {
            gfx::drawRectOutline(vg, theme, 4.f, v);
        } else if (i != static_cast<s64>(m_rows.size()) - 1) {
            gfx::drawRect(vg, v.x, v.y + v.h, v.w, 1.f, theme->GetColour(ThemeEntryID_LINE_SEPARATOR));
        }

        if (row.add) {
            gfx::drawActionIcon(vg, theme, v.x + 28.f, v.y + v.h / 2.f - 12.f, 24.f, ActionIcon::FolderNew);
            gfx::drawTextArgs(vg, v.x + 80.f, v.y + v.h / 2.f, 23.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE,
                theme->GetColour(ThemeEntryID_TEXT), "%s", row.name.c_str());
            return;
        }

        const bool update = row.state == AppState::Update;
        // only an app with an update has the accent colour; the selection is the outline
        const auto name_id = update ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT;
        DrawRowIcon(vg, theme, {v.x + 12.f, v.y + 9.f, 56.f, 56.f}, row, may_load);
        gfx::drawTextBox(vg, v.x + 80.f, v.y + 11.f, 23.f, v.w - 420.f, theme->GetColour(name_id), row.name.c_str());

        auto versions = "Installed:"_i18n + " " + (row.installed.empty() ? std::string{"?"} : row.installed);
        if (!row.latest.empty()) {
            versions += "   " + "Newest:"_i18n + " " + row.latest;
        }
        if (row.translation) { // the row is named after the game: say which translation
            versions = row.translation->passport.name + "   " + versions;
        }
        gfx::drawTextBox(vg, v.x + 80.f, v.y + 44.f, 16.f, v.w - 420.f, theme->GetColour(ThemeEntryID_TEXT_INFO), versions.c_str());

        const auto status = StatusText(row);
        gfx::drawTextArgs(vg, v.x + v.w - 15.f, v.y + v.h / 2.f, 17.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE,
            theme->GetColour(update ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT_INFO), "%s", status.c_str());
    });
}

} // namespace sphaira::ui::menu::kefir
