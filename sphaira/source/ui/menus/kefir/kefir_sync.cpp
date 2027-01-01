// Folder sync: see kefir_sync.hpp. The check is one commits request per entry (the newest commit of the folder);
// the copy asks for the tree of that commit and downloads what the last sync did not write and the card does not have.
#include "ui/menus/kefir/kefir_sync.hpp"
#include "ui/menus/appstore/appstore_internal.hpp"
#include "ui/menus/settings/settings_translations.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/remote_input.hpp"
#include "app.hpp"
#include "download.hpp"
#include "hasher.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <yyjson.h>

#include <dirent.h>

#include <algorithm>
#include <memory>
#include <optional>

namespace sphaira::ui::menu::kefir {
namespace {

using folder_sync::Entry;

auto Str(yyjson_val* obj, const char* key) -> std::string {
    const auto v = obj ? yyjson_get_str(yyjson_obj_get(obj, key)) : nullptr;
    return v ? v : "";
}

auto StatePath(const Entry& e) -> fs::FsPath {
    return fs::FsPath{std::string(folder_sync::STATE_DIR) + "/" + folder_sync::StateName(e) + ".json"};
}

auto ReadManifest(const Entry& e, std::string& commit) -> folder_sync::Manifest {
    folder_sync::Manifest out;
    auto doc = yyjson_read_file(StatePath(e).s, YYJSON_READ_NOFLAG, nullptr, nullptr);
    if (!doc) {
        return out;
    }
    auto root = yyjson_doc_get_root(doc);
    commit = Str(root, "commit");
    size_t idx, max;
    yyjson_val *key, *val;
    yyjson_obj_foreach(yyjson_obj_get(root, "files"), idx, max, key, val) {
        // the file may be edited on a PC: a path that leaves the folder is not kept
        if (yyjson_get_str(key) && yyjson_get_str(val) && folder_sync::SafeRelPath(yyjson_get_str(key))) {
            out[yyjson_get_str(key)] = yyjson_get_str(val);
        }
    }
    yyjson_doc_free(doc);
    return out;
}

auto WriteText(const fs::FsPath& path, const std::string& text) -> Result {
    R_TRY(fs::CreateDirectoryRecursivelyWithPath(path));
    return fs::write_entire_file(path, std::vector<u8>(text.begin(), text.end()));
}

auto Save(const std::vector<Entry>& list) -> Result {
    return WriteText(fs::FsPath{std::string(folder_sync::LIST_PATH)}, folder_sync::EntriesToJson(list));
}

// an array of entries or one entry; a broken entry is skipped
auto ReadList(const std::string& path) -> std::vector<Entry> {
    std::vector<Entry> out;
    auto doc = yyjson_read_file(path.c_str(), YYJSON_READ_NOFLAG, nullptr, nullptr);
    if (!doc) {
        return out;
    }
    auto root = yyjson_doc_get_root(doc);
    const auto count = yyjson_is_obj(root) ? 1 : yyjson_arr_size(root);
    for (size_t i = 0; i < count; i++) {
        auto item = yyjson_is_obj(root) ? root : yyjson_arr_get(root, i);
        Entry e{Str(item, "name"), Str(item, "repo"), Str(item, "branch"), Str(item, "remote_dir"), Str(item, "local_dir")};
        // the list file may be edited on a PC: only a repo, a safe folder on both sides, "sdmc:" allowed
        while (!e.remote_dir.empty() && e.remote_dir.back() == '/') {
            e.remote_dir.pop_back();
        }
        e.local_dir = folder_sync::CleanLocalDir(e.local_dir);
        if (e.branch.empty()) {
            e.branch = "main";
        }
        if (e.name.empty()) {
            e.name = e.repo.substr(e.repo.find('/') + 1);
        }
        if (e.local_dir.empty()) {
            log_write("[sync] entry %s dropped: its local folder is not allowed\n", e.name.c_str());
        }
        const bool repo_ok = std::count(e.repo.begin(), e.repo.end(), '/') == 1 && e.repo.find_first_of(" :\\?#") == std::string::npos;
        if (repo_ok && !e.local_dir.empty() && (e.remote_dir.empty() || folder_sync::SafeRelPath(e.remote_dir))) {
            out.push_back(std::move(e));
        }
    }
    yyjson_doc_free(doc);
    return out;
}

} // namespace

namespace {

// Before v0.14.604 a manifest was named without the local folder. One entry of the list that maps to such a file
// takes it over; entries that share it cannot tell whose it is, so it goes: their next sync writes everything
// again and removes nothing it did not write.
void MigrateLegacyManifests(const std::vector<Entry>& list) {
    fs::FsNativeSd sd;
    for (const auto& e : list) {
        const fs::FsPath legacy{std::string(folder_sync::STATE_DIR) + "/" + folder_sync::LegacyStateName(e) + ".json"};
        if (!sd.FileExists(legacy)) {
            continue;
        }
        const auto sharing = std::ranges::count_if(list, [&e](const Entry& o) {
            return folder_sync::LegacyStateName(o) == folder_sync::LegacyStateName(e);
        });
        const auto current = StatePath(e);
        if (sharing == 1 && !sd.FileExists(current)) {
            sd.RenameFile(legacy, current);
        } else {
            sd.DeleteFile(legacy);
        }
    }
}

} // namespace

auto SyncRead(const std::string& path) -> std::vector<Entry> {
    return ReadList(path);
}

auto SyncLoad() -> std::vector<Entry> {
    auto list = ReadList(std::string(folder_sync::LIST_PATH));
    MigrateLegacyManifests(list);
    return list;
}

auto SyncAdd(const std::vector<Entry>& added) -> bool {
    auto list = SyncLoad();
    bool changed = false;
    for (const auto& e : added) {
        changed |= folder_sync::AddNew(list, e);
    }
    return !changed || R_SUCCEEDED(Save(list));
}

void SyncImport() {
    const std::string dir{folder_sync::DROP_DIR};
    std::vector<std::string> files;
    if (auto handle = opendir(dir.c_str())) {
        while (const auto item = readdir(handle)) {
            if (std::string_view{item->d_name}.ends_with(".json")) {
                files.push_back(dir + "/" + item->d_name);
            }
        }
        closedir(handle);
    }
    for (const auto& file : files) {
        const auto added = ReadList(file);
        if (added.empty()) {
            continue; // not ours to delete: the author can see it was not taken
        }
        // taken once: what the user deletes later does not come back
        if (SyncAdd(added)) {
            fs::FsNativeSd().DeleteFile(fs::FsPath{file});
        }
    }
}

auto SyncInstalledCommit(const Entry& e) -> std::string {
    std::string commit;
    ReadManifest(e, commit);
    return commit;
}

auto SyncCachePath(size_t index) -> std::string {
    return std::string(appstore::CACHE_PATH.s) + "/apps_sync_" + std::to_string(index) + ".json";
}

auto SyncLatestCommit(const std::string& cache_path) -> std::string {
    auto doc = yyjson_read_file(cache_path.c_str(), YYJSON_READ_NOFLAG, nullptr, nullptr);
    if (!doc) {
        return {};
    }
    auto sha = Str(yyjson_arr_get_first(yyjson_doc_get_root(doc)), "sha");
    yyjson_doc_free(doc);
    return sha;
}

// -1: no such file, or it cannot be read
static auto CardSize(fs::Fs& sd, const fs::FsPath& path) -> s64 {
    fs::File file;
    s64 size = -1;
    return R_SUCCEEDED(sd.OpenFile(path, FsOpenMode_Read, &file)) && R_SUCCEEDED(file.GetSize(&size)) ? size : -1;
}

auto SyncRun(ProgressBox* pbox, const Entry& e, const std::string& commit) -> Result {
    pbox->NewTransfer(e.name);
    const auto answer = curl::Api().ToMemory(curl::Url{folder_sync::TreeUrl(e, commit)},
        curl::Header{{"Accept", "application/vnd.github+json"}}, curl::OnProgress{pbox->OnDownloadProgressCallback()});
    R_TRY(pbox->ShouldExitResult()); // a cancel is not a failed download
    if (!answer.success || answer.data.empty()) {
        log_write_error("[SYNC] file list of %s failed, http %ld", e.name.c_str(), static_cast<long>(answer.code));
        R_THROW(Result_CurlFailedEasyInit);
    }

    auto doc = yyjson_read(reinterpret_cast<const char*>(answer.data.data()), answer.data.size(), YYJSON_READ_NOFLAG);
    R_UNLESS(doc, Result_CurlFailedEasyInit);
    auto root = yyjson_doc_get_root(doc);
    // a tree GitHub cut short would delete files that are only missing from the answer
    const bool truncated = yyjson_get_bool(yyjson_obj_get(root, "truncated"));
    std::vector<folder_sync::TreeFile> tree;
    size_t idx, max;
    yyjson_val* item;
    yyjson_arr_foreach(yyjson_obj_get(root, "tree"), idx, max, item) {
        if (Str(item, "type") == "blob") {
            const auto size = yyjson_obj_get(item, "size");
            tree.push_back({Str(item, "path"), Str(item, "sha"), yyjson_is_int(size) ? yyjson_get_sint(size) : -1});
        }
    }
    yyjson_doc_free(doc);
    R_UNLESS(!truncated && !tree.empty(), Result_CurlFailedEasyInit);

    std::string old_commit;
    const auto old = ReadManifest(e, old_commit);
    fs::FsNativeSd sd;
    const auto local = [&e](const std::string& rel) { return fs::FsPath{e.local_dir + "/" + rel}; };
    const auto plan = folder_sync::MakePlan(tree, e.remote_dir, old, [&](const std::string& rel) { return sd.FileExists(local(rel)); });

    size_t done = 0;
    const auto fetch = [&]() -> Result {
        for (; done < plan.fetch.size(); done++) {
            R_TRY(pbox->ShouldExitResult());
            const auto& f = plan.fetch[done];
            // the user may have unpacked the same files from an archive: they are only read
            const bool same = folder_sync::SameBlob(f, CardSize(sd, local(f.path)), [&] {
                std::string sha;
                pbox->NewTransfer("Checking..."_i18n + " " + f.path);
                const auto rc = hash::Hash(pbox, hash::Type::Sha1, &sd, local(f.path), sha, folder_sync::BlobHeader(f.size));
                return R_SUCCEEDED(rc) ? sha : std::string{};
            });
            R_TRY(pbox->ShouldExitResult()); // a cancel while hashing
            if (!same) {
                const auto repo_path = e.remote_dir.empty() ? f.path : e.remote_dir + "/" + f.path;
                R_TRY(settings::detail::DownloadFile(pbox, f.path, folder_sync::RawUrl(e, commit, repo_path), local(f.path)));
            }
        }
        R_SUCCEED();
    };
    if (const auto rc = fetch(); R_FAILED(rc)) {
        // Without the commit the row still offers the update, and the next run fetches only the rest. After a crash or a
        // power loss this is not written: then the next run finds the finished files by their hash.
        if (done && R_FAILED(WriteText(StatePath(e), folder_sync::ManifestToJson("", folder_sync::StoppedManifest(old, plan, done))))) {
            log_write_error("[SYNC] the finished files of %s were not saved", e.name.c_str());
        }
        return rc;
    }
    for (const auto& rel : plan.remove) { // only what an earlier sync wrote or found equal
        sd.DeleteFile(local(rel));
    }
    return WriteText(StatePath(e), folder_sync::ManifestToJson(commit, plan.next));
}

namespace {

void SyncStore(Entry entry, const std::string& dir, const std::function<void()>& done) {
    entry.local_dir = folder_sync::CleanLocalDir(dir);
    if (entry.local_dir.empty()) {
        App::Notify("This is not a folder on the card, or it belongs to the console (Nintendo, emuMMC, bootloader)."_i18n);
        return;
    }
    auto list = SyncLoad();
    if (!folder_sync::AddNew(list, entry)) {
        App::Notify("Already in the list."_i18n);
        return;
    }
    // the name is what the Apps tab shows; the repository's own is offered
    remote_input::Options opts;
    opts.title = opts.guide = "Name shown in the Updater"_i18n;
    opts.default_text = entry.name;
    opts.max_length = 64;
    remote_input::PromptTextInput(opts, [entry, done](const std::string& name) {
        auto named = entry;
        named.name = name;
        auto list = SyncLoad();
        list.push_back(named);
        Save(list);
        done();
    });
}

// browse the card (that also has "Create folder with Title ID"), or type the path here or on a phone / PC
void SyncAskFolder(const Entry& entry, const std::function<void(const std::string&)>& picked) {
    App::Push<OptionBox>("Folder on the card"_i18n, "Back"_i18n, "Type the path"_i18n, "Browse"_i18n, 2,
        [entry, picked](auto op) {
            if (!op || *op == 0) {
                return;
            }
            if (*op == 1) {
                remote_input::Options opts;
                opts.title = opts.guide = "Folder on the card"_i18n;
                opts.default_text = entry.local_dir;
                opts.max_length = 200;
                remote_input::PromptTextInput(opts, picked);
                return;
            }
            auto browser = std::make_unique<filebrowser::Menu>(MenuFlag_None);
            browser->SetFolderPicker([picked](const fs::FsPath& folder) {
                picked(folder.toString());
            }, "Select folder"_i18n, "Keep the GitHub folder in this folder?"_i18n);
            App::Push(std::move(browser));
        });
}

} // namespace

void SyncAdd(const std::function<void()>& done) {
    remote_input::Options opts;
    opts.title = opts.guide = "GitHub folder link"_i18n;
    opts.default_text = "https://github.com/";
    opts.max_length = 300;
    remote_input::PromptTextInput(opts, [done](const std::string& link) {
        const auto entry = folder_sync::ParseLink(link);
        if (!entry) {
            App::Notify("This is not a link to a GitHub folder."_i18n);
            return;
        }
        SyncAskFolder(*entry, [entry = *entry, done](const std::string& dir) {
            SyncStore(entry, dir, done);
        });
    });
}

namespace {

// the entry of the list that is `entry`; end() when the file was edited under us
auto Find(std::vector<Entry>& list, const Entry& entry) {
    return std::ranges::find_if(list, [&entry](const Entry& e) {
        return e.name == entry.name && e.repo == entry.repo && e.remote_dir == entry.remote_dir && e.local_dir == entry.local_dir;
    });
}

// saves `next` in the place of `old`
void SyncReplace(const Entry& old, const Entry& next, const std::function<void()>& done) {
    auto list = SyncLoad();
    const auto it = Find(list, old);
    if (it == list.end()) {
        return;
    }
    auto others = list;
    others.erase(others.begin() + (it - list.begin()));
    if (!folder_sync::AddNew(others, next)) {
        App::Notify("Already in the list."_i18n);
        return;
    }
    std::string commit;
    const auto files = ReadManifest(old, commit);
    fs::FsNativeSd().DeleteFile(StatePath(old));
    // same card folder: keep what was written, without the commit, so the row offers the update.
    // Another folder: the old files stay where they are, and the new folder gets everything.
    if (old.local_dir == next.local_dir && !files.empty()) {
        WriteText(StatePath(next), folder_sync::ManifestToJson("", files));
    }
    *it = next;
    Save(list);
    done();
}

void SyncEditLink(const Entry& entry, const std::function<void()>& done) {
    remote_input::Options opts;
    opts.title = opts.guide = "GitHub folder link"_i18n;
    opts.default_text = folder_sync::EntryLink(entry);
    opts.max_length = 300;
    remote_input::PromptTextInput(opts, [entry, done](const std::string& link) {
        const auto parsed = folder_sync::ParseLink(link);
        if (!parsed) {
            App::Notify("This is not a link to a GitHub folder."_i18n);
            return;
        }
        auto next = entry;
        next.repo = parsed->repo;
        next.branch = parsed->branch;
        next.remote_dir = parsed->remote_dir;
        if (folder_sync::EntryLink(next) != folder_sync::EntryLink(entry)) {
            SyncReplace(entry, next, done);
        }
    });
}

} // namespace

void SyncEdit(const folder_sync::Entry& entry, const std::function<void()>& done) {
    App::Push<OptionBox>(entry.name + "\n\n" + folder_sync::EntryLink(entry) + "\n" + entry.local_dir,
        "Back"_i18n, "Link"_i18n, "Folder"_i18n, 1, [entry, done](auto op) {
            if (!op || *op == 0) {
                return;
            }
            if (*op == 1) {
                SyncEditLink(entry, done);
                return;
            }
            SyncAskFolder(entry, [entry, done](const std::string& dir) {
                auto next = entry;
                next.local_dir = folder_sync::CleanLocalDir(dir);
                if (next.local_dir.empty()) {
                    App::Notify("This is not a folder on the card, or it belongs to the console (Nintendo, emuMMC, bootloader)."_i18n);
                } else if (!folder_sync::SameText(next.local_dir, entry.local_dir)) {
                    SyncReplace(entry, next, done);
                }
            });
        });
}

void SyncRename(const folder_sync::Entry& entry, const std::function<void()>& done) {
    remote_input::Options opts;
    opts.title = opts.guide = "Name shown in the Updater"_i18n;
    opts.default_text = entry.name;
    opts.max_length = 64;
    remote_input::PromptTextInput(opts, [entry, done](const std::string& name) {
        auto list = SyncLoad();
        const auto it = Find(list, entry);
        if (it == list.end()) {
            return;
        }
        // the manifest's file name holds the entry's name: move it, or the next sync forgets what it wrote
        const auto old_state = StatePath(*it);
        it->name = name;
        const auto new_state = StatePath(*it);
        fs::FsNativeSd sd;
        if (std::string_view{old_state.s} != new_state.s && sd.FileExists(old_state)) {
            sd.DeleteFile(new_state);
            sd.RenameFile(old_state, new_state);
        }
        Save(list);
        done();
    });
}

void SyncRemove(const folder_sync::Entry& entry, const std::function<void()>& done) {
    App::Push<OptionBox>(entry.name + "\n\n" + "Stop updating this folder? Its files stay on the card."_i18n,
        "Back"_i18n, "Delete"_i18n, 0, [entry, done](auto op) {
            if (!op || *op != 1) {
                return;
            }
            auto list = SyncLoad();
            const auto it = Find(list, entry);
            if (it == list.end()) {
                return;
            }
            fs::FsNativeSd().DeleteFile(StatePath(*it)); // the files stay on the card
            list.erase(it);
            Save(list);
            done();
        });
}

} // namespace sphaira::ui::menu::kefir
