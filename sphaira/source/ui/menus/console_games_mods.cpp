// Console Transfer, installed games: the receiver's side of the mods. The files come over HTTP or the USB cable
// straight into the places "Install as mod" (mod_install.cpp) would write them to; no copy is kept in between.
#include "console_games_transfer_internal.hpp"

#include "download.hpp"
#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "title_info.hpp"
#include "ui/menus/console_files_transfer.hpp"
#if ENABLE_NETWORK_INSTALL
#include "usb/base.hpp"
#endif
#ifdef __SWITCH2__
#include "mod_loader_store.hpp"
#include "mod_loaders.hpp"
#endif

#include <cstdlib>
#include <cstring>
#include <map>

namespace sphaira::ui::menu::games_transfer {
namespace {

using Files = std::map<std::string, WireFile>; // by place

// false: a name that leads out of the mod folders.
auto ParseFiles(yyjson_val* files, Files& out) -> bool {
    size_t i, max;
    yyjson_val* file;
    yyjson_arr_foreach(files, i, max, file) {
        const char* path = yyjson_get_str(yyjson_obj_get(file, "path"));
        const char* rel = yyjson_get_str(yyjson_obj_get(file, "rel"));
        if (!path || !rel || !sphaira::games_transfer::IsWireRel(rel)) {
            return false;
        }
        out[rel] = {path, static_cast<s64>(yyjson_get_sint(yyjson_obj_get(file, "size")))};
    }
    return true;
}

Result FetchModFiles(ProgressBox* pbox, const std::string& url, Files& out) {
    curl::Api api;
    api.SetOption(curl::Url{url});
    api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
    const auto res = curl::ToMemory(api);
    R_TRY(pbox->ShouldExitResult());
    R_UNLESS(res.success && res.code == 200 && !res.data.empty(), Result_FsInvalidType);

    yyjson_doc* doc = yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0);
    R_UNLESS(doc, Result_FsInvalidType);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));

    R_UNLESS(ParseFiles(yyjson_obj_get(yyjson_doc_get_root(doc), "files"), out), Result_FsInvalidType);
    R_SUCCEED();
}

// one mod, into one target (the game's title folder, or a loader's folder).
Result InstallOne(ProgressBox* pbox, const Fetch& fetch, const Files& files, mods::Job& job) {
    job.fetch = [&](ProgressBox* box, const std::map<std::string, std::string>& places) -> Result {
        fs::FsNativeSd fs;
        for (const auto& [rel, to] : places) {
            R_TRY(box->ShouldExitResult());
            box->NewTransfer(sphaira::release::detail::Basename(to));
            const fs::FsPath path{to};
            R_TRY(fs.CreateDirectoryRecursivelyWithPath(path));
            fs.DeleteFile(path);
            R_TRY(fetch(box, fs, files.at(rel), path));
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

void ParseExtras(yyjson_val* json, RemoteGame& game) {
    size_t i, max;
    yyjson_val* v;
    yyjson_val* mods = yyjson_obj_get(json, "mods");
    yyjson_arr_foreach(mods, i, max, v) {
        const char* name = yyjson_get_str(yyjson_obj_get(v, "name"));
        RemoteMod mod{static_cast<u32>(i), name ? name : "", yyjson_get_bool(yyjson_obj_get(v, "on"))};
        if (!ParseFiles(yyjson_obj_get(v, "files"), mod.files)) {
            mod.files.clear(); // reported as a mod that did not install
        }
        game.mods.push_back(std::move(mod));
    }
    yyjson_val* saves = yyjson_obj_get(json, "saves");
    yyjson_arr_foreach(saves, i, max, v) {
        const char* name = yyjson_get_str(yyjson_obj_get(v, "name"));
        const char* path = yyjson_get_str(yyjson_obj_get(v, "path"));
        const char* rel = yyjson_get_str(yyjson_obj_get(v, "rel"));
        if (path && rel && sphaira::games_transfer::IsSaveRel(rel)) {
            game.saves.push_back({0, name ? name : "", path, rel, yyjson_get_sint(yyjson_obj_get(v, "size"))});
        }
    }
}

auto HttpFetch(const std::string& base_url) -> Fetch {
    return [base_url](ProgressBox* pbox, fs::FsNativeSd& fs, const WireFile& file, const fs::FsPath& to) -> Result {
        return console_files::DownloadSized(pbox, fs, base_url + "/download?path=" + curl::EscapeString(file.path), to, file.size);
    };
}

auto IsCableLost(Result rc) -> bool {
#if ENABLE_NETWORK_INSTALL
    return usb::IsLinkError(rc);
#else
    return false;
#endif
}

Result ReceiveMods(ProgressBox* pbox, const std::string& base_url, const Fetch& fetch, const RemoteGame& game, std::vector<std::string>& report) {
    const auto id = std::strtoull(game.id.c_str(), nullptr, 16);
    for (const auto& mod : game.mods) {
        R_TRY(pbox->ShouldExitResult());
        const auto name = mods::SafeName(mod.name.empty() ? "Mod" : mod.name);
        pbox->SetTitle(game.name + ": " + name);

        auto files = mod.files;
        Result rc{};
        if (!base_url.empty()) {
            rc = FetchModFiles(pbox, base_url + "/games/mods?id=" + game.id + "&m=" + std::to_string(mod.m), files);
        }
        size_t skipped{};
        for (auto& job : Targets(id)) {
            if (R_FAILED(rc)) {
                break;
            }
            job.game = id;
            job.name = name;
            job.keep_off = !mod.on;
            rc = InstallOne(pbox, fetch, files, job);
            skipped = job.skipped;
        }
        R_TRY(pbox->ShouldExitResult()); // a cancel stops everything
        if (IsCableLost(rc)) {
            return rc;
        }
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
