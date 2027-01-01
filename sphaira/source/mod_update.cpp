#include "mod_update.hpp"

#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "hasher.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "net.hpp"
#include "web_favorites.hpp"
#include "utils/utils.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/console_files_transfer.hpp"

#include <yyjson.h>

#include <algorithm>
#include <memory>
#include <sstream>
#include <vector>

namespace sphaira::mods {
namespace {

constexpr const char* ARCHIVE = "/config/kefir/tmp/translation.zip";
constexpr const char* UPDATES = "/config/kefir/translation_updates.txt";

auto Str(yyjson_val* obj, const char* key) -> std::string {
    const auto* s = yyjson_get_str(yyjson_obj_get(obj, key));
    return s ? s : "";
}

auto ReadBuilds(yyjson_val* translation) -> std::vector<Build> {
    std::vector<Build> out;
    size_t i, max;
    yyjson_val* build;
    yyjson_arr_foreach(yyjson_obj_get(translation, "builds"), i, max, build) {
        Build b{
            .game_version = Str(build, "game_version"),
            .version = VersionLabel(Str(build, "translation_version")),
            .sha256 = Str(build, "content_sha256"),
            .url = Str(build, "url"),
            .archive_sha256 = Str(build, "archive_sha256"),
            .size = yyjson_get_sint(yyjson_obj_get(build, "size")),
            .updated_at = yyjson_get_sint(yyjson_obj_get(build, "updated_at")),
        };
        if (b.url.starts_with("https://") && b.size > 0 && b.archive_sha256.size() == 64) {
            out.push_back(std::move(b));
        }
    }
    return out;
}

// the archive, checked, and the translation in it.
Result Fetch(ui::ProgressBox* pbox, Job& job, const Build& build, const std::string& id, const std::string& installed) {
    fs::FsNativeSd fs;
    R_TRY(fs.CreateDirectoryRecursivelyWithPath(job.source));
    fs.DeleteFile(job.source); // of a run that was cut off
    s64 free{};
    R_TRY(fs.GetFreeSpace("/", &free));
    R_UNLESS(free / 2 > build.size, FsError_UsableSpaceNotEnoughSdCard); // and about as much again for the files in it
    pbox->NewTransfer(release::detail::Basename(build.url));
    R_TRY(ui::menu::console_files::DownloadSized(pbox, fs, build.url, job.source, build.size));

    pbox->NewTransfer("Checking the download"_i18n);
    std::string hash;
    R_TRY(hash::Hash(pbox, hash::Type::Sha256, &fs, job.source, hash));
    if (!Same(hash, build.archive_sha256)) {
        log_write("[MODS] SHA-256 %s, the catalog says %s\n", hash.c_str(), build.archive_sha256.c_str());
        R_THROW(Result_AppstoreFailedMd5); // "the download differs"; the log has both hashes
    }

    R_TRY(Scan(pbox, job));
    const auto it = std::ranges::find(job.variants, id, [](const auto& v) { return v.passport.id; });
    R_UNLESS(it != job.variants.end(), FsError_PathNotFound);
    job.variant = *it;
    // only now it is known. A program file made for another version can stop the game from starting.
    if (!job.keep_off && ChangesProgram(job.variant) && DescribeVersion(build.game_version, installed).warning) {
        job.keep_off = true;
        job.note = "It changes the program of the game: with another game version the game may not start."_i18n;
    }
    R_SUCCEED();
}

// the lines about who made it
auto Credits(const CatalogTranslation& t) -> std::string {
    std::string out;
    if (!t.author.empty()) {
        out += "Author"_i18n + ": " + t.author + "\n";
    }
    if (t.kind == "manual") {
        out += "Translated by a person"_i18n + "\n";
    } else if (t.kind == "ai") {
        out += "Translated by AI"_i18n + "\n";
    } else if (t.kind == "manual_ai") {
        out += "Translated by a person and AI"_i18n + "\n";
    }
    return out;
}

auto Updates() -> std::set<std::string>& {
    static auto found = [] {
        std::set<std::string> out;
        std::vector<u8> data;
        if (R_SUCCEEDED(fs::FsNativeSd().read_entire_file(UPDATES, data))) {
            std::istringstream lines{std::string{data.begin(), data.end()}};
            for (std::string line; std::getline(lines, line);) {
                out.insert(line);
            }
        }
        return out;
    }();
    return found;
}

} // namespace

void RememberUpdates(const std::set<std::string>& found) {
    if (found == Updates()) {
        return;
    }
    Updates() = found;
    std::vector<u8> data;
    for (const auto& sha : found) {
        data.insert(data.end(), sha.begin(), sha.end());
        data.push_back('\n');
    }
    fs::FsNativeSd().write_entire_file(UPDATES, data); // a failed write: the marks last until the Hub closes
}

auto HasUpdate(const Passport& passport) -> bool {
    return !passport.sha256.empty() && Updates().contains(passport.sha256);
}

Result ReadCatalog(ui::ProgressBox* pbox, const std::string& url, Catalog& out) {
    curl::Api api;
    api.SetOption(curl::Url{url});
    api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
    const auto res = curl::ToMemory(api);
    R_TRY(pbox->ShouldExitResult());
    if (!res.success || res.code != 200) {
        log_write("[MODS] %s: HTTP %ld\n", url.c_str(), res.code);
        return curl::FailureResult(res, Result_FsInvalidType);
    }

    auto* doc = yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0);
    R_UNLESS(doc, Result_FsInvalidType);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    auto* const root = yyjson_doc_get_root(doc);
    R_UNLESS(yyjson_get_int(yyjson_obj_get(root, "schema")) == 1, Result_FsInvalidType);

    size_t i, j, max, jmax;
    yyjson_val *key, *title, *translation;
    yyjson_obj_foreach(yyjson_obj_get(root, "titles"), i, max, key, title) {
        const auto game = release::detail::ParseHex(yyjson_get_str(key));
        yyjson_arr_foreach(yyjson_obj_get(title, "translations"), j, jmax, translation) {
            CatalogTranslation t{
                .passport = {
                    .name = Str(translation, "display_name"),
                    .lang = "uk",
                    .language = Str(translation, "game_language"),
                    .id = Str(translation, "translation_id"),
                    .index_url = url,
                },
                .author = Str(translation, "author"),
                .kind = Str(translation, "translation_type"),
                .builds = ReadBuilds(translation),
            };
            if (const auto port = Str(translation, "port_author"); !port.empty() && port != t.author) {
                t.author += t.author.empty() ? port : ", " + port;
            }
            if (!t.passport.id.empty() && !t.builds.empty()) {
                out[game].push_back(std::move(t));
            }
        }
    }
    R_SUCCEED();
}

void OfferTranslation(u64 game, const CatalogTranslation& translation, const std::string& installed) {
    auto passport = translation.passport;
    const auto old = FindTranslation(game, passport);
    const auto& build = *PickBuild(translation.builds, installed, old ? old->passport.game_version : "");
    passport.version = build.version;
    passport.game_version = build.game_version;
    const auto mark = MarkOf(old ? &old->passport : nullptr, build, installed);
    if (mark == Mark::Update) {
        auto found = Updates();
        found.insert(old->passport.sha256);
        RememberUpdates(found);
    }

    // whether it changes the program is known only after the download: Fetch
    const auto about = DescribeInstall(game, passport, old, installed, false);
    const bool same = mark == Mark::Installed;
    auto message = (same ? "Up to date"_i18n : old ? "A new version of this translation is available. Install it?"_i18n
        : "Install this translation?"_i18n) + "\n\n";
    message += TranslationTitle(game, passport) + Credits(translation) + about.text;
    message += "Download size"_i18n + ": " + utils::formatSizeStorage(build.size) + "\n" + web::HostOf(build.url);

    App::Push<ui::OptionBox>(message, "Back"_i18n, same ? "Reinstall"_i18n : "Install"_i18n, same || about.warning ? 0 : 1,
        [=](auto op) {
        if (!op || !*op) {
            return;
        }
        if (IsLocked(game)) { // say it before the download
            App::Push<ui::OptionBox>(LockedText(), "OK"_i18n);
            return;
        }
        auto job = std::make_shared<Job>();
        job->source = ARCHIVE;
        job->archive = true;
        job->game = game;
        if (const auto rc = SetPlace(*job, old, passport); R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
            return;
        }
        job->prepare = [=](ui::ProgressBox* pbox, Job& j) { return Fetch(pbox, j, build, passport.id, installed); };
        Install(job);
    });
}

void CheckForUpdate(u64 game, const Passport& passport) {
    net::RequireConnection([game, passport] {
        auto catalog = std::make_shared<Catalog>();
        auto installed = std::make_shared<std::string>();
        App::Push<ui::ProgressBox>(0, "Checking..."_i18n, passport.name, [=](auto pbox) -> Result {
            *installed = InstalledVersion(game);
            return ReadCatalog(pbox, passport.index_url, *catalog);
        }, [=](Result rc) {
            if (rc == Result_TransferCancelled) {
                return;
            }
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "The catalog of translations cannot be read."_i18n);
                return;
            }
            for (const auto& [_, translations] : *catalog) {
                for (const auto& t : translations) {
                    if (t.passport.id == passport.id) {
                        OfferTranslation(game, t, *installed);
                        return;
                    }
                }
            }
            App::Push<ui::OptionBox>("The catalog does not have this translation any more."_i18n, "OK"_i18n);
        });
    });
}

} // namespace sphaira::mods
