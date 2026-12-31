#include "rom_download.hpp"
#include "rom_folders.hpp"
#include "rom_library.hpp"
#include "rom_thumbs.hpp"
#include "rom_target.hpp"
#include "download_jobs.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/remote_input.hpp"
#include "ui/sidebar.hpp"
#include "ui/menus/tools_menu.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/settings/settings_internal.hpp"

#include <yyjson.h>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <set>

namespace sphaira::rom {
namespace {

using ui::menu::settings::SettingsItem;
using ui::menu::tools::SystemToolsMenu;

auto Load() -> std::vector<Collection> {
    std::vector<u8> data;
    fs::FsNativeSd().read_entire_file(COLLECTIONS_PATH, data);
    return Parse(std::string_view{reinterpret_cast<const char*>(data.data()), data.size()});
}

void Save(const std::vector<Collection>& list) {
    const auto text = Format(list);
    fs::FsNativeSd fs;
    fs.CreateDirectoryRecursivelyWithPath(COLLECTIONS_PATH);
    fs.write_entire_file(COLLECTIONS_PATH, std::vector<u8>(text.begin(), text.end()));
}

struct Item {
    std::string title;
    std::vector<RemoteFile> files;
    bool restricted{}; // archive.org lets only signed-in users download it
};

auto IsTrue(yyjson_val* v) -> bool {
    const auto s = yyjson_get_str(v);
    return yyjson_is_true(v) || (s && std::string_view{s} == "true");
}

// the Hub cannot sign in to archive.org: such an item (or one file) is not offered, and the user is told why
void WarnRestricted(const std::string& id) {
    App::Push<ui::OptionBox>(id + "\n" + "This item is restricted: archive.org lets only signed-in users download it, and the Hub cannot sign in. Its files are not offered."_i18n, "OK"_i18n);
}

// GET archive.org/metadata/<id>: the item's title and its content files
auto FetchItem(ui::ProgressBox* pbox, const std::string& id, Item& out) -> Result {
    pbox->NewTransfer("Reading the item on archive.org"_i18n);
    const auto result = curl::Api().ToMemory(
        curl::Url{MetadataUrl(id)},
        curl::OnProgress{pbox->OnDownloadProgressCallback()}
    );
    R_TRY(pbox->ShouldExitResult());
    R_UNLESS(result.success && !result.data.empty(), Result_GhdlFailedToDownloadAssetJson);
    auto doc = yyjson_read(reinterpret_cast<const char*>(result.data.data()), result.data.size(), 0);
    R_UNLESS(doc, Result_GhdlFailedToDownloadAssetJson);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    const auto root = yyjson_doc_get_root(doc);

    if (const auto meta = yyjson_obj_get(root, "metadata")) {
        if (const auto t = yyjson_get_str(yyjson_obj_get(meta, "title"))) {
            out.title = t;
        }
        out.restricted = IsTrue(yyjson_obj_get(meta, "access-restricted-item"));
    }
    size_t idx, max;
    yyjson_val* f;
    yyjson_arr_foreach(yyjson_obj_get(root, "files"), idx, max, f) {
        const auto name = yyjson_get_str(yyjson_obj_get(f, "name"));
        const auto source = yyjson_get_str(yyjson_obj_get(f, "source"));
        const auto format = yyjson_get_str(yyjson_obj_get(f, "format"));
        const auto md5 = yyjson_get_str(yyjson_obj_get(f, "md5"));
        const auto size_v = yyjson_obj_get(f, "size"); // a string in this api
        const u64 size = yyjson_is_str(size_v) ? std::strtoull(yyjson_get_str(size_v), nullptr, 10) : yyjson_get_uint(size_v);
        const auto mtime_v = yyjson_obj_get(f, "mtime"); // seconds, a string in this api
        const u64 mtime = yyjson_is_str(mtime_v) ? std::strtoull(yyjson_get_str(mtime_v), nullptr, 10) : yyjson_get_uint(mtime_v);
        if (!name || !IsContent(source ? source : "", format ? format : "", size) || IsTrue(yyjson_obj_get(f, "private"))) {
            continue;
        }
        out.files.push_back({name, md5 ? md5 : "", size, mtime});
    }
    if (out.restricted) {
        out.files.clear();
    }
    log_write("[roms] %s: \"%s\", %zu content files%s\n", id.c_str(), out.title.c_str(), out.files.size(), out.restricted ? ", restricted" : "");
    R_SUCCEED();
}

auto ToJobs(const Collection& c, const std::vector<RemoteFile>& files) -> std::vector<jobs::Job> {
    std::vector<jobs::Job> out;
    for (const auto& f : files) {
        out.push_back({DownloadUrl(c.item, f.name), DestPath(c.console, f.name), f.md5, hash::Type::Md5, f.size, IsUnpackable(f.name)});
    }
    return out;
}

// ---- inside a whole-set archive: archive.org lists and serves its files one by one ----

constexpr size_t ARCHIVE_PAGE_ROWS = 1000;

auto InnerJobs(const Collection& c, const std::vector<ArchiveEntry>& entries) -> std::vector<jobs::Job> {
    std::vector<jobs::Job> out;
    std::set<std::string> seen;
    for (const auto& e : entries) {
        auto dest = DestPath(c.console, e.name);
        if (!seen.insert(dest).second) continue; // the same file name in two folders of the set: the first one only
        out.push_back({e.url, std::move(dest), "", hash::Type::Md5, e.size}); // archive.org gives no checksum here: the size is checked
    }
    return out;
}

// the first row of a file list: A types words, the list is drawn again with only the names that hold them
auto SearchRow(const std::string& words, std::function<void(std::string)> redraw) -> SettingsItem {
    // one cell: the file lists give the name column most of the width, so a split label and hint would be cut
    SettingsItem row{"Filter by words"_i18n + ": " + (words.empty() ? "type words from the name to narrow the list"_i18n : "[" + words + "]"), ""};
    row.action = [redraw]() {
        ui::remote_input::Options opts;
        opts.title = "Filter by words"_i18n;
        opts.guide = "Words from the file name, for example a game; empty shows every file"_i18n;
        ui::remote_input::PromptTextInput(opts, [redraw](const std::string& text) { redraw(text); });
    };
    return row;
}

// rows of a file list: 0 is the header, then the search row when the list has more than one file, then the files
auto FirstFileRow(size_t files, const std::string& words) -> size_t {
    return files > 1 || !words.empty() ? 2 : 1;
}
// the name column of a file list: a size is short, a name is long
constexpr float FILE_NAME_SHARE = 0.8f;

// the pane of a file row: the screenshot of the game (when its system has a thumbnail repository) and the facts
template<typename Hit>
auto RowPreview(const Collection& c, const std::vector<Hit>& hits, size_t shown, size_t first, size_t row) -> std::optional<ui::menu::tools::PreviewInfo> {
    if (row < first || row - first >= shown) return std::nullopt;
    const auto& h = hits[row - first];
    return GamePreview(c.console, h.name, h.size);
}

// the files of the marked rows
template<typename Hit>
auto MarkedHits(const std::vector<Hit>& hits, size_t shown, size_t first, const std::vector<size_t>& marked) -> std::vector<Hit> {
    std::vector<Hit> out;
    for (auto i : marked) {
        if (i >= first && i - first < shown) out.push_back(hits[i - first]);
    }
    return out;
}

// START: keep the item in the ROMS list, or remove it from there
void AddKeepEntry(ui::Sidebar& options, const Collection& c, std::function<void()> changed) {
    const auto saved = Load();
    if (std::any_of(saved.begin(), saved.end(), [&](const Collection& e) { return e.console == c.console && e.item == c.item; })) {
        options.Add<ui::SidebarEntryCallback>("Remove the collection"_i18n, [c, changed]() { RemoveCollection(c, changed); }, true)->SetIcon(ActionIcon::Delete);
    } else {
        options.Add<ui::SidebarEntryCallback>("Keep the collection"_i18n, [c, changed]() {
            auto list = Load();
            list.push_back(c);
            Save(list);
            changed();
        }, true, "Adds this item to your ROMS list so you can open it again. Downloads nothing."_i18n)->SetIcon(ActionIcon::Save);
    }
}

// Options: the order of the list; the page is drawn again in the order chosen. `dated`: the files carry the day they were added
void AddSortEntries(ui::Sidebar& options, SortMode now, bool dated, const std::function<void(SortMode)>& resort, const std::string& listed = "Keep archive.org's order"_i18n) {
    const std::pair<SortMode, std::string> ways[] = {
        {SortMode::Listed, listed}, {SortMode::Name, "Sort by name"_i18n},
        {SortMode::Biggest, "Sort by size: biggest first"_i18n}, {SortMode::Smallest, "Sort by size: smallest first"_i18n},
        {SortMode::Newest, "Sort by date added: newest first"_i18n}, {SortMode::Oldest, "Sort by date added: oldest first"_i18n},
    };
    for (const auto& [mode, label] : ways) {
        if (!dated && (mode == SortMode::Newest || mode == SortMode::Oldest)) continue;
        options.Add<ui::SidebarEntryCallback>(label, [resort, mode]() { resort(mode); }, true, mode == now ? "The order now"_i18n : "")->SetIcon(ActionIcon::Sort);
    }
}

// the files of the archive that match `words`: A downloads one, X/Y mark several, START downloads the marked ones or all
void ShowArchive(const Collection& c, const RemoteFile& archive, std::shared_ptr<const std::vector<ArchiveEntry>> all, const std::string& words, std::function<void()> changed, SortMode sort = SortMode::Listed) {
    std::vector<ArchiveEntry> hits;
    for (const auto& e : *all) {
        if (MatchesWords(e.name, words)) hits.push_back(e);
    }
    SortFiles(hits, sort);
    const size_t shown = std::min(hits.size(), ARCHIVE_PAGE_ROWS);
    const size_t first = FirstFileRow(all->size(), words);

    auto self = std::make_shared<SystemToolsMenu*>(nullptr);
    const std::function<void(std::string)> redraw = [self, c, archive, all, changed, sort](std::string w) {
        if (*self) (*self)->SetPop();
        ShowArchive(c, archive, all, w, changed, sort);
    };
    const std::function<void()> refresh = [redraw, words, changed]() {
        changed();
        redraw(words);
    };
    const std::function<void(SortMode)> resort = [self, c, archive, all, words, changed](SortMode m) {
        if (*self) (*self)->SetPop();
        ShowArchive(c, archive, all, words, changed, m);
    };

    const std::string folder = RomsDir(c.console);
    std::vector<SettingsItem> rows;
    rows.push_back(ui::menu::settings::MakeHeader(archive.name + (words.empty() ? "" : " · " + words) + " → " + folder + " (" + jobs::Describe(InnerJobs(c, hits)) + ")"));
    if (first == 2) rows.push_back(SearchRow(words, redraw));
    if (hits.empty()) {
        SettingsItem row{"Nothing found"_i18n, ""};
        row.disabled = true;
        rows.push_back(std::move(row));
    }
    fs::FsNativeSd fs;
    for (size_t i = 0; i < shown; i++) {
        const auto& e = hits[i];
        // the folder inside the set only crowds the name out; the filter still matches the whole path
        const auto slash = e.name.rfind('/');
        SettingsItem row{slash == std::string::npos ? e.name : e.name.substr(slash + 1),
            ui::menu::grid::FormatBytes(e.size) + (fs.FileExists(DestPath(c.console, e.name)) ? " · " + "on the card"_i18n : "")};
        row.selectable = true;
        row.action = [c, archive, e, refresh]() { jobs::Run(archive.name, InnerJobs(c, {e}), refresh); };
        rows.push_back(std::move(row));
    }
    if (shown < hits.size()) {
        SettingsItem row{std::to_string(shown) + " " + "shown. Narrow the list with the filter above."_i18n, ""};
        row.disabled = true;
        rows.push_back(std::move(row));
    }

    auto menu = std::make_unique<SystemToolsMenu>(archive.name, std::move(rows));
    *self = menu.get();
    menu->SetNameShare(FILE_NAME_SHARE);
    menu->SetPreview([c, hits, shown, first](size_t row) { return RowPreview(c, hits, shown, first, row); });
    menu->SetOptions([c, archive, hits, shown, first, refresh, changed, resort, sort](const std::vector<size_t>& marked) {
        auto options = std::make_unique<ui::Sidebar>("Options"_i18n, ui::Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        const auto picked_entries = MarkedHits(hits, shown, first, marked);
        if (!picked_entries.empty()) {
            const auto picked = InnerJobs(c, picked_entries);
            options->Add<ui::SidebarEntryCallback>("Download the marked files"_i18n,
                [c, archive, picked, refresh]() { jobs::Run(archive.name, picked, refresh); }, true, jobs::Describe(picked))->SetIcon(ActionIcon::Download);
        }
        // the files of the list come one by one, ready to run; the archive comes as one packed file, as it lies on archive.org
        const auto all_hits = InnerJobs(c, hits);
        options->Add<ui::SidebarEntryCallback>("Download the listed files one by one"_i18n,
            [c, archive, all_hits, refresh]() { jobs::Run(archive.name, all_hits, refresh); }, true, jobs::Describe(all_hits))->SetIcon(ActionIcon::Download);
        const std::vector<jobs::Job> whole{{DownloadUrl(c.item, archive.name), DestPath(c.console, archive.name), "", hash::Type::Md5, archive.size}};
        options->Add<ui::SidebarEntryCallback>("Download the archive as one packed file"_i18n,
            [archive, whole, refresh]() { jobs::Run(archive.name, whole, refresh); }, true, archive.name + ", " + ui::menu::grid::FormatBytes(archive.size))->SetIcon(ActionIcon::Download);
        AddSortEntries(*options, sort, false, resort);
        AddKeepEntry(*options, c, changed);
    });
    App::Push(std::move(menu));
}

struct Listing {
    std::vector<ArchiveEntry> entries;
    long code{};
};

// GET <archive url>/: archive.org's "View Archive" page, one row per file inside
auto FetchListing(ui::ProgressBox* pbox, const std::string& url, Listing& out) -> Result {
    pbox->NewTransfer("Reading the archive on archive.org"_i18n);
    const auto result = curl::Api().ToMemory(
        curl::Url{url},
        curl::OnProgress{pbox->OnDownloadProgressCallback()}
    );
    R_TRY(pbox->ShouldExitResult());
    out.code = result.code;
    R_UNLESS(result.success && !result.data.empty(), Result_GhdlFailedToDownloadAssetJson);
    out.entries = ParseArchiveListing({reinterpret_cast<const char*>(result.data.data()), result.data.size()});
    log_write("[roms] %s: %zu files inside\n", url.c_str(), out.entries.size());
    R_SUCCEED();
}

void OpenArchive(const Collection& c, const RemoteFile& archive, std::function<void()> changed) {
    auto listing = std::make_shared<Listing>();
    App::Push<ui::ProgressBox>(0, archive.name, "", [listing, c, archive](auto pbox) -> Result {
        return FetchListing(pbox, ArchiveListUrl(c.item, archive.name), *listing);
    }, [listing, c, archive, changed](Result rc) {
        if (rc == Result_TransferCancelled) return;
        if (R_FAILED(rc)) {
            if (listing->code == 401 || listing->code == 403) {
                WarnRestricted(c.item);
            } else {
                App::PushErrorBox(rc, "Could not read the archive on archive.org"_i18n);
            }
            return;
        }
        ShowArchive(c, archive, std::make_shared<const std::vector<ArchiveEntry>>(std::move(listing->entries)), "", changed);
    });
}

// one folder of the item as a page (`dir` is "" or ends with '/'): the first row filters by words, A opens a folder or downloads
// a file (a zip, 7z or rar set opens instead: its games are picked inside), X/Y mark several, START downloads the marked or all
void ShowCollection(const Collection& c, std::shared_ptr<const Item> item, const std::string& words, std::function<void()> changed, SortMode sort = SortMode::Listed, const std::string& dir = {}) {
    std::vector<RemoteFile> below; // every match under this folder
    size_t archives = 0;
    for (const auto& f : item->files) {
        archives += IsArchiveName(f.name) ? 1 : 0;
        if (f.name.starts_with(dir) && MatchesWords(f.name, words)) below.push_back(f);
    }
    SortFiles(below, sort);
    // the item is one set and nothing more: its files open at once (B goes back past the item)
    if (item->files.size() == 1 && words.empty() && LookInside(item->files[0].name, item->files[0].size, archives)) {
        OpenArchive(c, item->files[0], changed);
        return;
    }
    // without words: the folders, then the files that lie here. With words: every match, wherever it lies
    const auto level = words.empty() ? SplitFolder(below, dir) : FolderLevel<RemoteFile>{{}, below};
    const auto& hits = level.files;
    const size_t shown = std::min(hits.size(), ARCHIVE_PAGE_ROWS);
    const size_t first = FirstFileRow(item->files.size(), words) + level.folders.size();

    // after a download or a new filter the page is rebuilt, so "on the card" is current and no second read of the item is needed
    auto self = std::make_shared<SystemToolsMenu*>(nullptr);
    const std::function<void(std::string)> redraw = [self, c, item, changed, sort, dir](std::string w) {
        if (*self) (*self)->SetPop();
        ShowCollection(c, item, w, changed, sort, dir);
    };
    const std::function<void()> refresh = [redraw, words, changed]() {
        changed();
        redraw(words);
    };
    const std::function<void(SortMode)> resort = [self, c, item, words, changed, dir](SortMode m) {
        if (*self) (*self)->SetPop();
        ShowCollection(c, item, words, changed, m, dir);
    };

    const std::string title = dir.empty() ? c.label : BaseName(std::string_view{dir}.substr(0, dir.size() - 1));
    const std::string folder = RomsDir(c.console);
    std::vector<SettingsItem> rows;
    rows.push_back(ui::menu::settings::MakeHeader(title + (words.empty() ? "" : " · " + words) + " → " + folder + " (" + jobs::Describe(ToJobs(c, below)) + ")"));
    if (first > level.folders.size() + 1) rows.push_back(SearchRow(words, redraw));
    for (const auto& [name, files] : level.folders) {
        std::uint64_t bytes = 0;
        for (const auto& f : files) bytes += f.size;
        SettingsItem row{name, ui::menu::grid::FormatBytes(bytes)};
        row.kind = ui::menu::settings::SettingsItemKind::Folder;
        row.action = [c, item, changed, sort, sub = dir + name + "/"]() { ShowCollection(c, item, "", changed, sort, sub); };
        rows.push_back(std::move(row));
    }
    if (below.empty()) {
        SettingsItem row{item->files.empty() ? "The item has no files to download"_i18n : "Nothing found"_i18n, ""};
        row.disabled = true;
        rows.push_back(std::move(row));
    }
    fs::FsNativeSd fs;
    for (size_t i = 0; i < shown; i++) {
        const auto& f = hits[i];
        const bool inside = LookInside(f.name, f.size, archives);
        // a search lists the files of every folder below: the folder, after the name, tells two copies of a game apart
        std::string label = BaseName(f.name);
        if (const auto slash = f.name.rfind('/'); !words.empty() && slash != std::string::npos && slash >= dir.size()) {
            label += " · " + f.name.substr(dir.size(), slash - dir.size());
        }
        SettingsItem row{label, ui::menu::grid::FormatBytes(f.size) + (inside ? " · " + "a set: A picks files inside"_i18n : fs.FileExists(DestPath(c.console, f.name)) ? " · " + "on the card"_i18n : "")};
        row.selectable = true;
        if (inside) {
            row.action = [c, f, changed]() { OpenArchive(c, f, changed); };
        } else {
            row.action = [c, f, refresh]() { jobs::Run(c.label, ToJobs(c, {f}), refresh); };
        }
        rows.push_back(std::move(row));
    }
    if (shown < hits.size()) {
        SettingsItem row{std::to_string(shown) + " " + "shown. Narrow the list with the filter above."_i18n, ""};
        row.disabled = true;
        rows.push_back(std::move(row));
    }

    auto menu = std::make_unique<SystemToolsMenu>(title, std::move(rows));
    *self = menu.get();
    menu->SetNameShare(FILE_NAME_SHARE);
    menu->SetPreview([c, hits = hits, shown, first](size_t row) { return RowPreview(c, hits, shown, first, row); });
    menu->SetOptions([c, hits = hits, below, shown, first, changed, refresh, resort, sort](const std::vector<size_t>& marked) {
        auto options = std::make_unique<ui::Sidebar>("Options"_i18n, ui::Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        const auto files = MarkedHits(hits, shown, first, marked);
        if (!files.empty()) {
            const auto picked = ToJobs(c, files);
            options->Add<ui::SidebarEntryCallback>("Download the marked files"_i18n,
                [c, picked, refresh]() { jobs::Run(c.label, picked, refresh); }, true, jobs::Describe(picked))->SetIcon(ActionIcon::Download);
        }
        const auto all = ToJobs(c, below);
        options->Add<ui::SidebarEntryCallback>("Download all"_i18n,
            [c, all, refresh]() { jobs::Run(c.label, all, refresh); }, true, jobs::Describe(all))->SetIcon(ActionIcon::Download);
        AddSortEntries(*options, sort, true, resort);
        AddKeepEntry(*options, c, changed);
    });
    App::Push(std::move(menu));
}

void OpenCollectionNow(const Collection& c, std::function<void()> changed) {
    auto item = std::make_shared<Item>();
    App::Push<ui::ProgressBox>(0, c.label, "", [item, c](auto pbox) -> Result {
        return FetchItem(pbox, c.item, *item);
    }, [item, c, changed](Result rc) {
        if (rc == Result_TransferCancelled) return;
        App::PushErrorBox(rc, "Could not read the item on archive.org"_i18n);
        if (R_FAILED(rc)) return;
        if (item->restricted) WarnRestricted(c.item);
        ShowCollection(c, item, "", changed);
    });
}

// the item is read; its title, file count and size are shown; "Keep and open" saves it as a collection and opens its files
void ConfirmItemNow(const std::string& console, const std::string& id, std::function<void()> changed) {
    auto item = std::make_shared<Item>();
    App::Push<ui::ProgressBox>(0, id, "", [item, id](auto pbox) -> Result {
        return FetchItem(pbox, id, *item);
    }, [item, id, console, changed](Result rc) {
        if (rc == Result_TransferCancelled) return;
        App::PushErrorBox(rc, "Could not read the item on archive.org"_i18n);
        if (R_FAILED(rc)) return;
        if (item->restricted) {
            WarnRestricted(id);
            return;
        }
        if (item->files.empty()) {
            App::Push<ui::OptionBox>("The item "_i18n + id + " has no files to download."_i18n, "OK"_i18n);
            return;
        }
        // the files open at once and nothing is saved: "Keep the collection" in the options does that
        ShowCollection(Collection{console, id, item->title.empty() ? id : item->title}, item, "", changed);
    });
}

// the games go to the folder of an emulator, asked each time. The answer can be another folder: other games lie there.
void ConfirmItem(const std::string& console, const std::string& id, std::function<void()> changed) {
    EnsureTarget([console, id, changed]() {
        changed();
        ConfirmItemNow(console, id, changed);
    });
}

// GET archive.org/advancedsearch.php: the items, most downloaded first
auto FetchSearch(ui::ProgressBox* pbox, const std::string& query, std::vector<SearchHit>& out) -> Result {
    pbox->NewTransfer("Searching archive.org"_i18n);
    const auto result = curl::Api().ToMemory(
        curl::Url{SearchUrl(query)},
        curl::OnProgress{pbox->OnDownloadProgressCallback()}
    );
    R_TRY(pbox->ShouldExitResult());
    R_UNLESS(result.success && !result.data.empty(), Result_GhdlFailedToDownloadAssetJson);
    auto doc = yyjson_read(reinterpret_cast<const char*>(result.data.data()), result.data.size(), 0);
    R_UNLESS(doc, Result_GhdlFailedToDownloadAssetJson);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    const auto docs = yyjson_obj_get(yyjson_obj_get(yyjson_doc_get_root(doc), "response"), "docs");
    size_t idx, max;
    yyjson_val* d;
    yyjson_arr_foreach(docs, idx, max, d) {
        const auto id = yyjson_get_str(yyjson_obj_get(d, "identifier"));
        if (!id) continue;
        const auto title = yyjson_get_str(yyjson_obj_get(d, "title"));
        const auto added = yyjson_get_str(yyjson_obj_get(d, "publicdate"));
        out.push_back({id, title ? title : id, yyjson_get_uint(yyjson_obj_get(d, "downloads")), yyjson_get_uint(yyjson_obj_get(d, "item_size")), added ? added : ""});
    }
    log_write("[roms] search \"%s\": %zu hits\n", query.c_str(), out.size());
    R_SUCCEED();
}

// the search results as a page in the order chosen; A on a row reads that item, Options sorts the page
void ShowHits(const std::string& console, const std::string& title, std::shared_ptr<std::vector<SearchHit>> hits, std::function<void()> changed, SortMode sort) {
    auto sorted = *hits;
    SortHits(sorted, sort);
    std::vector<SettingsItem> rows;
    rows.push_back(ui::menu::settings::MakeHeader(title + " \u2192 " + RomsDir(console)));
    if (sorted.empty()) {
        SettingsItem row{"Nothing found"_i18n, ""};
        row.disabled = true;
        rows.push_back(std::move(row));
    }
    for (const auto& h : sorted) {
        SettingsItem row{h.title, ui::menu::grid::FormatBytes(h.size) + " \u00b7 " + std::to_string(h.downloads) + " " + "downloads"_i18n + " \u00b7 " + h.identifier};
        row.action = [console, id = h.identifier, changed]() { ConfirmItem(console, id, changed); };
        rows.push_back(std::move(row));
    }
    auto self = std::make_shared<SystemToolsMenu*>(nullptr);
    auto menu = std::make_unique<SystemToolsMenu>(title, std::move(rows));
    *self = menu.get();
    menu->SetOptions([console, title, hits, changed, self, sort](const std::vector<size_t>&) {
        auto options = std::make_unique<ui::Sidebar>("Options"_i18n, ui::Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        AddSortEntries(*options, sort, true, [=](SortMode m) {
            if (*self) (*self)->SetPop();
            ShowHits(console, title, hits, changed, m);
        }, "Most downloaded first"_i18n);
    });
    App::Push(std::move(menu));
}

// the search for `words` (the popular items when empty), shown as a page
void OpenSearch(const std::string& console, const std::string& words, std::function<void()> changed) {
    auto hits = std::make_shared<std::vector<SearchHit>>();
    const auto query = SearchQuery(console, words);
    const std::string title = words.empty() ? "Popular for "_i18n + ConsoleName(console) : words;
    App::Push<ui::ProgressBox>(0, title, "", [hits, query](auto pbox) -> Result {
        return FetchSearch(pbox, query, *hits);
    }, [hits, title, console, changed](Result rc) {
        if (rc == Result_TransferCancelled) return;
        App::PushErrorBox(rc, "Could not search archive.org"_i18n);
        if (R_FAILED(rc)) return;
        ShowHits(console, title, hits, changed, SortMode::Listed);
    });
}

// popular items, a search, or an item id -> the item is read and its files open. on_cancel: B
void AskWay(const std::string& console, std::function<void()> changed, std::function<void()> on_cancel) {
    ui::PopupList::Items ways{"Popular on archive.org"_i18n, "Search archive.org"_i18n, "Enter an item id"_i18n};
    auto menu = std::make_unique<ui::PopupList>(std::string{ConsoleName(console)} + " → " + RomsDir(console), ways, [console, changed](auto way) {
        if (!way) return;
        if (*way == 0) {
            OpenSearch(console, "", changed);
            return;
        }
        ui::remote_input::Options opts;
        opts.title = *way == 1 ? "Search archive.org"_i18n : "archive.org item"_i18n;
        opts.guide = *way == 1 ? "Words from the title, for example a game or a set name"_i18n : "The item id, or its archive.org/details/... address"_i18n;
        opts.placeholder = *way == 1 ? "" : "archive.org/details/...";
        ui::remote_input::PromptTextInput(opts, [console, changed, search = *way == 1](const std::string& text) {
            if (search) {
                if (!text.empty()) OpenSearch(console, text, changed);
                return;
            }
            const auto id = ItemFromInput(text);
            if (!id.empty()) ConfirmItem(console, id, changed);
        });
    });
    // nothing is chosen yet, so no row carries a tick
    menu->SetMenuStyle(true);
    if (on_cancel) menu->SetOnCancel(std::move(on_cancel));
    App::Push(std::move(menu));
}

} // namespace

auto Collections() -> std::vector<Collection> {
    return Load();
}

void RemoveCollection(const Collection& c, std::function<void()> changed) {
    App::Push<ui::OptionBox>("Remove the collection "_i18n + c.label + "?\n" + "The downloaded files stay in "_i18n + RomsDir(c.console),
        "Back"_i18n, "Remove"_i18n, 0, [c, changed](auto op) {
            if (!op || *op != 1) return;
            auto list = Load();
            std::erase_if(list, [&](const Collection& e) { return e.console == c.console && e.item == c.item; });
            Save(list);
            changed();
        });
}

void OpenCollection(const Collection& c, std::function<void()> changed) {
    EnsureTarget([c, changed]() {
        changed();
        OpenCollectionNow(c, changed);
    });
}

void AddCollection(const std::string& console, std::function<void()> changed) {
    if (!console.empty()) {
        AskWay(console, changed, nullptr);
        return;
    }
    ui::PopupList::Items names;
    for (const auto& c : Consoles()) {
        names.push_back(std::string{c.name} + "  (" + RomsDir(c.folder) + ")");
    }
    auto consoles = std::make_unique<ui::PopupList>("Which console is the collection for?"_i18n, names, [changed](auto op) {
        if (!op || *op < 0 || static_cast<size_t>(*op) >= Consoles().size()) return;
        // B returns to the console list
        AskWay(Consoles()[*op].folder, changed, [changed]() { AddCollection({}, changed); });
    });
    consoles->SetMenuStyle(true);
    App::Push(std::move(consoles));
}

} // namespace sphaira::rom
