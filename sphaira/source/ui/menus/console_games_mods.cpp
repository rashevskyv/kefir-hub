// Console Transfer, installed games: the receiver's side of the mods. The files come over HTTP straight
// into the places "Install as mod" (mod_install.cpp) would write them to; no copy is kept in between.
#include "console_games_transfer_internal.hpp"

#include "download.hpp"
#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "title_info.hpp"
#include "ui/menus/console_files_transfer.hpp"
#ifdef __SWITCH2__
#include "mod_loader_store.hpp"
#include "mod_loaders.hpp"
#endif

#include <cstdlib>
#include <cstring>
#include <map>
#include <yyjson.h>

namespace sphaira::ui::menu::games_transfer {
namespace {

struct File {
    std::string path; // on the sender
    s64 size{};
};

Result FetchModFiles(ProgressBox* pbox, const std::string& url, std::map<std::string, File>& out) {
    curl::Api api;
    api.SetOption(curl::Url{url});
    api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
    const auto res = curl::ToMemory(api);
    R_TRY(pbox->ShouldExitResult());
    R_UNLESS(res.success && res.code == 200 && !res.data.empty(), Result_FsInvalidType);

    yyjson_doc* doc = yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0);
    R_UNLESS(doc, Result_FsInvalidType);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));

    size_t i, max;
    yyjson_val* file;
    yyjson_val* files = yyjson_obj_get(yyjson_doc_get_root(doc), "files");
    yyjson_arr_foreach(files, i, max, file) {
        const char* path = yyjson_get_str(yyjson_obj_get(file, "path"));
        const char* rel = yyjson_get_str(yyjson_obj_get(file, "rel"));
        R_UNLESS(path && rel && sphaira::games_transfer::IsWireRel(rel), Result_FsInvalidType);
        out[rel] = {path, static_cast<s64>(yyjson_get_sint(yyjson_obj_get(file, "size")))};
    }
    R_SUCCEED();
}

Result Download(ProgressBox* pbox, fs::FsNativeSd& fs, const std::string& base_url, const File& file, const std::string& to) {
    const fs::FsPath path{to};
    R_TRY(fs.CreateDirectoryRecursivelyWithPath(path));
    fs.DeleteFile(path);
    return console_files::DownloadSized(pbox, fs, base_url + "/download?path=" + curl::EscapeString(file.path), path, file.size);
}

// one mod, into one target (the game's title folder, or a loader's folder).
Result InstallOne(ProgressBox* pbox, const std::string& base_url, const std::map<std::string, File>& files,
        mods::Job& job) {
    job.fetch = [&](ProgressBox* box, const std::map<std::string, std::string>& places) -> Result {
        fs::FsNativeSd fs;
        for (const auto& [rel, to] : places) {
            R_TRY(box->ShouldExitResult());
            box->NewTransfer(sphaira::release::detail::Basename(to));
            R_TRY(Download(box, fs, base_url, files.at(rel), to));
        }
        R_SUCCEED();
    };
    std::vector<std::string> rels;
    for (const auto& [rel, _] : files) {
        rels.push_back(rel);
    }
    const auto variants = mods::Variants(rels);
    R_UNLESS(!variants.empty(), FsError_PathNotFound);
    job.variant = variants.front();
    if (const auto off = mods::Existing(job)) {
        job.replace = true;
    }
    return mods::WriteMod(pbox, job);
}

// the title shown in the Mods tab travels next to the mod's files: the installer does not read it.
void KeepTitle(ProgressBox* pbox, const std::string& base_url, const std::map<std::string, File>& files, u64 game, const std::string& name) {
    fs::FsNativeSd fs;
    for (const auto& [rel, file] : files) {
        if (!rel.ends_with("/" + std::string{mods::TRANSLATION_FILE})) {
            continue;
        }
        for (const bool on : {true, false}) {
            const auto dir = fs::AppendPath(title::GetContentsPath(game), mods::FolderName(name, on));
            if (fs.DirExists(dir)) {
                const auto to = fs::AppendPath(dir, std::string{mods::TRANSLATION_FILE});
                Download(pbox, fs, base_url, file, to.s);
                return;
            }
        }
    }
}

// the places the mod goes: the game's title folder; on Switch 2 the folder of every game loader on the card,
// which is where a Switch 1 game that runs from files reads its mods.
auto Targets(u64 game) -> std::vector<mods::Job> {
    std::vector<mods::Job> out;
#ifdef __SWITCH2__
    for (const auto& home : mods::LoaderHomes(game)) {
        mods::Job job;
        job.loader = home;
        out.push_back(std::move(job));
    }
#endif
    if (out.empty()) {
        out.emplace_back();
    }
    return out;
}

} // namespace

Result ReceiveMods(ProgressBox* pbox, const std::string& base_url, const RemoteGame& game, std::vector<std::string>& report) {
    const auto id = std::strtoull(game.id.c_str(), nullptr, 16);
    for (const auto& mod : game.mods) {
        R_TRY(pbox->ShouldExitResult());
        const auto name = mods::SafeName(mod.name.empty() ? "Mod" : mod.name);
        pbox->SetTitle(game.name + ": " + name);

        std::map<std::string, File> files;
        auto rc = FetchModFiles(pbox, base_url + "/games/mods?id=" + game.id + "&m=" + std::to_string(mod.m), files);
        size_t skipped{};
        for (auto& job : Targets(id)) {
            if (R_FAILED(rc)) {
                break;
            }
            job.game = id;
            job.name = name;
            job.keep_off = !mod.on;
            rc = InstallOne(pbox, base_url, files, job);
            skipped = job.skipped;
            if (R_SUCCEEDED(rc) && !job.loader) {
                KeepTitle(pbox, base_url, files, id, name);
            }
        }
        R_TRY(pbox->ShouldExitResult()); // a cancel stops everything
        if (R_FAILED(rc)) {
            log_write("[GAMES] mod %s of %s failed: 0x%X\n", name.c_str(), game.id.c_str(), rc);
            report.push_back(name + ": " + "Install failed!"_i18n);
        } else if (skipped) {
            report.push_back(name + ": " + "Skipped: "_i18n + std::to_string(skipped));
        }
    }
    R_SUCCEED();
}

} // namespace sphaira::ui::menu::games_transfer
