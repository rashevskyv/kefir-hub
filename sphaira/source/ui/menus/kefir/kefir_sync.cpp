// Folder sync: see kefir_sync.hpp. The check is one commits request per entry (the newest commit of the folder);
// the copy asks for the tree of that commit and downloads what the last sync did not write.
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
#include "i18n.hpp"

#include <yyjson.h>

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
        if (yyjson_get_str(key) && yyjson_get_str(val)) {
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

void Save(const std::vector<Entry>& list) {
    WriteText(fs::FsPath{std::string(folder_sync::LIST_PATH)}, folder_sync::EntriesToJson(list));
}

} // namespace

auto SyncLoad() -> std::vector<Entry> {
    std::vector<Entry> out;
    auto doc = yyjson_read_file(std::string(folder_sync::LIST_PATH).c_str(), YYJSON_READ_NOFLAG, nullptr, nullptr);
    if (!doc) {
        return out;
    }
    size_t idx, max;
    yyjson_val* item;
    yyjson_arr_foreach(yyjson_doc_get_root(doc), idx, max, item) {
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
        const bool repo_ok = std::count(e.repo.begin(), e.repo.end(), '/') == 1 && e.repo.find_first_of(" :\\?#") == std::string::npos;
        if (repo_ok && !e.local_dir.empty() && (e.remote_dir.empty() || folder_sync::SafeRelPath(e.remote_dir))) {
            out.push_back(std::move(e));
        }
    }
    yyjson_doc_free(doc);
    return out;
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

auto SyncRun(ProgressBox* pbox, const Entry& e, const std::string& commit) -> Result {
    pbox->NewTransfer(e.name);
    const auto answer = curl::Api().ToMemory(curl::Url{folder_sync::TreeUrl(e, commit)},
        curl::Header{{"Accept", "application/vnd.github+json"}}, curl::OnProgress{pbox->OnDownloadProgressCallback()});
    R_UNLESS(answer.success && !answer.data.empty(), Result_CurlFailedEasyInit);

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
            tree.push_back({Str(item, "path"), Str(item, "sha")});
        }
    }
    yyjson_doc_free(doc);
    R_UNLESS(!truncated && !tree.empty(), Result_CurlFailedEasyInit);

    std::string old_commit;
    const auto old = ReadManifest(e, old_commit);
    fs::FsNativeSd sd;
    const auto local = [&e](const std::string& rel) { return fs::FsPath{e.local_dir + "/" + rel}; };
    const auto plan = folder_sync::MakePlan(tree, e.remote_dir, old, [&](const std::string& rel) { return sd.FileExists(local(rel)); });

    for (const auto& f : plan.fetch) {
        R_TRY(pbox->ShouldExitResult());
        const auto repo_path = e.remote_dir.empty() ? f.path : e.remote_dir + "/" + f.path;
        R_TRY(settings::detail::DownloadFile(pbox, f.path, folder_sync::RawUrl(e, commit, repo_path), local(f.path)));
    }
    for (const auto& rel : plan.remove) { // only what the last sync wrote
        sd.DeleteFile(local(rel));
    }
    // the manifest is written last: a cancelled sync is redone from the old one
    return WriteText(StatePath(e), folder_sync::ManifestToJson(commit, plan.next));
}

namespace {

void SyncStore(Entry entry, const std::string& dir, const std::function<void()>& done) {
    entry.local_dir = folder_sync::CleanLocalDir(dir);
    if (entry.local_dir.empty()) {
        App::Notify("This is not a folder on the card."_i18n);
        return;
    }
    auto list = SyncLoad();
    for (const auto& e : list) {
        if (e.repo == entry.repo && e.remote_dir == entry.remote_dir && e.local_dir == entry.local_dir) {
            App::Notify("Already in the list."_i18n);
            return;
        }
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
void SyncAskFolder(const Entry& entry, const std::function<void()>& done) {
    App::Push<OptionBox>("Folder on the card"_i18n, "Back"_i18n, "Type the path"_i18n, "Browse"_i18n, 2,
        [entry, done](auto op) {
            if (!op || *op == 0) {
                return;
            }
            if (*op == 1) {
                remote_input::Options opts;
                opts.title = opts.guide = "Folder on the card"_i18n;
                opts.default_text = entry.local_dir;
                opts.max_length = 200;
                remote_input::PromptTextInput(opts, [entry, done](const std::string& dir) {
                    SyncStore(entry, dir, done);
                });
                return;
            }
            auto browser = std::make_unique<filebrowser::Menu>(MenuFlag_None);
            browser->SetFolderPicker([entry, done](const fs::FsPath& folder) {
                SyncStore(entry, folder.toString(), done);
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
        SyncAskFolder(*entry, done);
    });
}

void SyncRename(const std::function<void()>& done) {
    auto list = std::make_shared<std::vector<Entry>>(SyncLoad());
    if (list->empty()) {
        App::Notify("No folder syncs."_i18n);
        return;
    }
    PopupList::Items names;
    for (const auto& e : *list) {
        names.push_back(e.name + "  " + e.local_dir);
    }
    App::Push<PopupList>("Rename a folder sync"_i18n, std::move(names), [list, done](std::optional<s64> op) {
        if (!op || *op < 0 || *op >= static_cast<s64>(list->size())) {
            return;
        }
        remote_input::Options opts;
        opts.title = opts.guide = "Name shown in the Updater"_i18n;
        opts.default_text = (*list)[*op].name;
        opts.max_length = 64;
        remote_input::PromptTextInput(opts, [list, done, index = *op](const std::string& name) {
            auto& e = (*list)[index];
            // the manifest's file name holds the entry's name: move it, or the next sync forgets what it wrote
            const auto old_state = StatePath(e);
            e.name = name;
            const auto new_state = StatePath(e);
            fs::FsNativeSd sd;
            if (std::string_view{old_state.s} != new_state.s && sd.FileExists(old_state)) {
                sd.DeleteFile(new_state);
                sd.RenameFile(old_state, new_state);
            }
            Save(*list);
            done();
        });
    });
}

void SyncRemove(const std::function<void()>& done) {
    auto list = std::make_shared<std::vector<Entry>>(SyncLoad());
    if (list->empty()) {
        App::Notify("No folder syncs."_i18n);
        return;
    }
    PopupList::Items names;
    for (const auto& e : *list) {
        names.push_back(e.name + "  " + e.local_dir);
    }
    App::Push<PopupList>("Remove a folder sync"_i18n, std::move(names), [list, done](std::optional<s64> op) {
        if (!op || *op < 0 || *op >= static_cast<s64>(list->size())) {
            return;
        }
        fs::FsNativeSd().DeleteFile(StatePath((*list)[*op])); // the files stay on the card
        list->erase(list->begin() + *op);
        Save(*list);
        done();
    });
}

} // namespace sphaira::ui::menu::kefir
