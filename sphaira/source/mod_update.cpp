#include "mod_update.hpp"

#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "app.hpp"
#include "content_changes.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "fresh_cache.hpp"
#include "hasher.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "title_info.hpp"
#include "web_favorites.hpp"
#include "ui/install_queue.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/console_files_transfer.hpp"

#include <yyjson.h>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <span>
#include <sstream>
#include <vector>

namespace sphaira::mods {
namespace {

constexpr const char* ARCHIVE = "/config/kefir/tmp/translation.zip";
constexpr const char* UPDATES = "/config/kefir/translation_updates.txt";

// The lists of the sites, kept while the Hub runs, until something is installed or comes from a computer: a page
// opened again shows them at once. A site that did not answer is not kept: the next look asks it again.
FreshCache g_catalogs;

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
            .game_version = WithUpdate(Str(build, "game_version"), Str(build, "version_label")),
            .game_label = Str(build, "version_label"),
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
Result Fetch(ui::ProgressBox* pbox, Job& job, const Copies& copies, const Passport& passport, const Build& build, const std::string& installed) {
    fs::FsNativeSd fs;
    R_TRY(fs.CreateDirectoryRecursivelyWithPath(job.source));
    fs.DeleteFile(job.source); // of a run that was cut off
    s64 free{};
    R_TRY(fs.GetFreeSpace("/", &free));
    R_UNLESS(free / 2 > build.size, FsError_UsableSpaceNotEnoughSdCard); // and about as much again for the files in it
    // the address and the sum come from a kept list, and the site may have replaced the archive since
    bool got{};
    ON_SCOPE_EXIT(if (!got) { g_catalogs.Clear(); });
    pbox->NewTransfer(passport.name);
    R_TRY(ui::menu::console_files::DownloadSized(pbox, fs, build.url, job.source, build.size));

    pbox->NewTransfer("Checking the download"_i18n);
    std::string hash;
    R_TRY(hash::Hash(pbox, hash::Type::Sha256, &fs, job.source, hash));
    if (!Same(hash, build.archive_sha256)) {
        log_write("[MODS] SHA-256 %s, the catalog says %s\n", hash.c_str(), build.archive_sha256.c_str());
        R_THROW(Result_AppstoreFailedMd5); // "the download differs"; the log has both hashes
    }
    got = true;

    R_TRY(Scan(pbox, job));
    auto it = std::ranges::find_if(job.variants, [&copies](const auto& v) { return Has(copies, v.passport.id); });
    if (it == job.variants.end() && job.variants.size() == 1) { // most archives have no passport
        it = job.variants.begin();
    }
    if (it == job.variants.end()) {
        log_write("[MODS] %zu mods in %s, none is %s\n", job.variants.size(), build.url.c_str(), passport.id.c_str());
        R_THROW(FsError_PathNotFound);
    }
    job.variant = *it;
    auto stamp = passport;
    if (stamp.language.empty()) { // the catalog does not say, the archive's own translation.json may
        stamp.language = job.variant.passport.language;
    }
    job.variant.passport = stamp;
    char title_id[17];
    std::snprintf(title_id, sizeof(title_id), "%016lX", job.game);
    job.passport_file = WritePassport(stamp, title_id);
    // only now it is known. A program file made for another version can stop the game from starting.
    if (!job.keep_off && ChangesProgram(job.variant) && Misfit(installed, build.game_version) == 2) {
        job.keep_off = true;
        job.note = "It changes the program of the game: with another game version the game may not start."_i18n;
    }
    R_SUCCEED();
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

void RememberUpdates(std::set<std::string> found, bool keep) {
    if (keep) {
        found.insert(Updates().begin(), Updates().end());
    }
    if (found == Updates()) {
        return;
    }
    std::vector<u8> data;
    for (const auto& sha : found) {
        data.insert(data.end(), sha.begin(), sha.end());
        data.push_back('\n');
    }
    Updates() = std::move(found);
    fs::FsNativeSd().write_entire_file(UPDATES, data); // a failed write: the marks last until the Hub closes
}

auto HasUpdate(const Passport& passport) -> bool {
    return !passport.sha256.empty() && Updates().contains(passport.sha256);
}

namespace {

auto Sites() -> std::vector<std::pair<std::string, Source>> {
    return {
        {EMURADAR_URL, {.id = "emuradar", .name = "EmuRadar"}},
        {SWUK_URL, {.id = "swuk", .name = "SWUK"}},
    };
}

// `site`: the one a translation comes from when its entry does not say
Result ParseCatalog(const std::vector<u8>& data, const std::string& url, const Source& site, Catalogs& out) {
    auto* doc = yyjson_read(reinterpret_cast<const char*>(data.data()), data.size(), 0);
    R_UNLESS(doc, Result_FsInvalidType);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    auto* const root = yyjson_doc_get_root(doc);
    R_UNLESS(yyjson_get_int(yyjson_obj_get(root, "schema")) == 1, Result_FsInvalidType);

    size_t i, j, k, max, jmax, kmax;
    yyjson_val *key, *title, *translation, *other;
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
                .port = Str(translation, "port_author"),
                .kind = Str(translation, "translation_type"),
                .status = Str(translation, "status"),
                .voice = yyjson_get_bool(yyjson_obj_get(translation, "has_voice")),
                .cover = Str(title, "cover_url"),
                .source = site,
                .builds = ReadBuilds(translation),
            };
            if (t.passport.id.empty() || t.passport.id.size() > 64 || t.builds.empty()) { // 64: what a passport keeps
                continue;
            }
            if (t.port == t.author) {
                t.port.clear();
            }
            if (auto* const source = yyjson_obj_get(translation, "source")) {
                t.source = {Str(source, "id"), Str(source, "name"), Str(source, "url")};
            } else {
                t.source.url = Str(title, "page_url");
            }
            yyjson_arr_foreach(yyjson_obj_get(translation, "same_as"), k, kmax, other) {
                if (const auto* id = yyjson_get_str(other)) {
                    t.same_as.emplace_back(id);
                }
            }
            out.games[game].push_back(std::move(t));
        }
    }
    R_SUCCEED();
}

Result ReadCatalog(ui::ProgressBox* pbox, const std::string& url, const Source& site, Catalogs& out) {
    const std::uint32_t version = g_content_changes;
    if (const auto kept = g_catalogs.Get(url, version)) {
        return ParseCatalog(*kept, url, site, out);
    }
    curl::Api api;
    api.SetOption(curl::Url{url});
    api.SetOption(curl::Timeout{10, 40}); // seconds: a site that is down must not hold up the other ones
    api.SetOption(curl::OnProgress{[pbox](s64, s64, s64, s64) { return !pbox->ShouldExit(); }});
    const auto res = curl::ToMemory(api);
    R_TRY(pbox->ShouldExitResult());
    if (!res.success || res.code != 200) {
        log_write("[MODS] %s: HTTP %ld\n", url.c_str(), res.code);
        return curl::FailureResult(res, Result_FsInvalidType);
    }
    R_TRY(ParseCatalog(res.data, url, site, out));
    g_catalogs.Put(url, res.data, version);
    R_SUCCEED();
}

// one site after the other; `done` gets what the sites that answered have
void ReadSitesInBackground(size_t i, std::shared_ptr<Catalogs> out, std::stop_token token, std::function<void(const Catalogs&)> done) {
    const auto sites = Sites();
    if (i >= sites.size()) {
        done(*out);
        return;
    }
    const auto& [url, site] = sites[i];
    const std::uint32_t version = g_content_changes;
    if (const auto kept = g_catalogs.Get(url, version); kept && R_SUCCEEDED(ParseCatalog(*kept, url, site, *out))) {
        ReadSitesInBackground(i + 1, out, token, done);
        return;
    }
    curl::Api().ToMemoryAsync(curl::Url{url}, curl::Timeout{10, 40}, curl::StopToken{token},
        curl::OnComplete{[i, out, token, done, url, site, version](auto& res) {
            if (!res.success || res.code != 200 || R_FAILED(ParseCatalog(res.data, url, site, *out))) {
                log_write("[MODS] %s: HTTP %ld, no catalog\n", url.c_str(), res.code);
                out->silent += (out->silent.empty() ? "" : ", ") + site.name;
            } else {
                g_catalogs.Put(url, res.data, version);
            }
            ReadSitesInBackground(i + 1, out, token, done);
        }});
}

} // namespace

void ReadCatalogsInBackground(std::stop_token token, std::function<void(const Catalogs&)> done) {
    ReadSitesInBackground(0, std::make_shared<Catalogs>(), std::move(token), std::move(done));
}

void ForgetCatalogs() {
    g_catalogs.Clear();
}

Result ReadCatalogs(ui::ProgressBox* pbox, Catalogs& out, const std::string& also) {
    auto sites = Sites();
    if (!also.empty() && std::ranges::find(sites, also, [](const auto& s) { return s.first; }) == sites.end()) {
        const auto host = web::HostOf(also);
        sites.emplace_back(also, Source{.id = host, .name = host});
    }
    Result last{};
    size_t read{};
    for (const auto& [url, site] : sites) {
        pbox->NewTransfer(site.name);
        const auto rc = ReadCatalog(pbox, url, site, out);
        R_TRY(pbox->ShouldExitResult());
        if (R_SUCCEEDED(rc)) {
            read++;
        } else {
            out.silent += (out.silent.empty() ? "" : ", ") + site.name;
            last = rc;
        }
    }
    return read ? Result{0} : last;
}

auto ReadDetails(u64 game, std::stop_token token) -> std::optional<Details> {
    char url[96];
    std::snprintf(url, sizeof(url), "https://files.swuk.com.ua/catalog/titles/%016lX.json", game);
    const auto res = curl::Api().ToMemory(curl::Url{url}, curl::Timeout{10, 30}, curl::StopToken{token});
    auto* doc = res.success && res.code == 200 ? yyjson_read(reinterpret_cast<const char*>(res.data.data()), res.data.size(), 0) : nullptr;
    if (!doc) {
        log_write("[MODS] %s: HTTP %ld\n", url, res.code);
        return std::nullopt;
    }
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    auto* const root = yyjson_doc_get_root(doc);

    Details out{
        .text = PlainText(Str(root, "short_description")),
        .developer = Str(root, "developer"),
        .publisher = Str(root, "publisher"),
        .released = Str(root, "release_date"),
        .genres = Str(root, "genres"),
    };
    size_t i, j, max, jmax;
    yyjson_val *translation, *item;
    yyjson_arr_foreach(yyjson_obj_get(root, "screenshots"), i, max, item) {
        if (const auto* s = yyjson_get_str(item)) {
            out.pictures.emplace_back(s);
        }
    }
    yyjson_arr_foreach(yyjson_obj_get(root, "translations"), i, max, translation) {
        auto& t = out.translations[Str(translation, "translation_id")];
        t.about = PlainText(Str(translation, "replaces_language") + "\n\n" + Str(translation, "extra_notes"));
        yyjson_arr_foreach(yyjson_obj_get(translation, "sources"), j, jmax, item) {
            t.links.push_back({Str(item, "label"), Str(item, "url")});
        }
        yyjson_arr_foreach(yyjson_obj_get(translation, "builds"), j, jmax, item) {
            auto text = PlainText(Str(item, "changelog"));
            // the site writes this by itself when the author wrote nothing
            if (!text.empty() && text != "Версія перекладу: " + Str(item, "translation_version")) {
                t.changes[Str(item, "archive_sha256")] = std::move(text);
            }
        }
    }
    return out;
}

void InstallTranslation(u64 game, const Copies& copies, const Passport& passport, const Build& build, const std::string& installed,
    std::function<void()> queued) {
    if (IsLocked(game)) { // say it before the download
        App::Push<ui::OptionBox>(LockedText(), "OK"_i18n);
        return;
    }
    if (App::HasActiveTransfer() || App::GetProgressActive() || ui::InstallQueue::Get().IsBusy()) {
        UpdateTranslations({{game, copies, passport, build, installed, {}}}, std::move(queued), true);
        return;
    }
    auto job = std::make_shared<Job>();
    job->source = ARCHIVE;
    job->archive = true;
    job->game = game;
    if (const auto rc = SetPlace(*job, FindTranslation(game, copies), passport); R_FAILED(rc)) {
        App::PushErrorBox(rc, "Install failed!"_i18n);
        return;
    }
    job->prepare = [=](ui::ProgressBox* pbox, Job& j) { return Fetch(pbox, j, copies, passport, build, installed); };
    Install(job);
}

auto Passports(u64 game) -> std::vector<Passport> {
    std::vector<Passport> out;
    for (const auto& m : Load(game)) {
        out.push_back(m.passport);
    }
    return out;
}

Result InstalledGames(const Catalogs& catalogs, std::vector<u64>& out, std::stop_token stop) {
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());
    return title::ForEachApplicationRecord([&](std::span<const NsApplicationRecord> records) {
        for (const auto& r : records) {
            title::MetaEntries content;
            // an archived game has a record and no content
            if (!stop.stop_requested() && catalogs.games.contains(r.application_id) &&
                R_SUCCEEDED(title::GetMetaEntries(r.application_id, content)) && title::HasContent(content)) {
                out.push_back(r.application_id);
            }
        }
    });
}

auto FindUpdates(const Catalogs& catalogs, std::stop_token stop) -> std::vector<PendingUpdate> {
    std::vector<PendingUpdate> out;
    std::vector<u64> ids;
    if (R_FAILED(InstalledGames(catalogs, ids, stop))) {
        return out;
    }
    for (const auto id : ids) {
        if (stop.stop_requested()) {
            break;
        }
        const auto mods = Passports(id);
        if (mods.empty()) {
            continue; // nothing to update: do not even read the game
        }
        const auto pending = PendingUpdates({.id = id, .version = InstalledVersion(id), .mods = mods, .tabs = Group(catalogs.games.at(id))});
        out.insert(out.end(), pending.begin(), pending.end());
    }
    return out;
}

Result UpdateTranslation(ui::ProgressBox* pbox, const PendingUpdate& u, std::string& note) {
    Job job;
    job.source = ARCHIVE;
    job.archive = true;
    job.game = u.game;
    ON_SCOPE_EXIT(fs::FsNativeSd().DeleteFile(job.source));
    const auto write = [&]() -> Result {
        R_UNLESS(!IsLocked(u.game), FsError_TargetLocked);
        R_TRY(SetPlace(job, FindTranslation(u.game, u.copies), u.passport));
        R_TRY(Fetch(pbox, job, u.copies, u.passport, u.build, u.installed));
        return WriteMod(pbox, job);
    };
    const auto rc = write();
    if (R_FAILED(rc)) {
        log_write("[MODS] update of %s for %016lX failed: 0x%X\n", u.passport.id.c_str(), u.game, rc);
        if (job.switched_off) {
            note = "The mod was turned off: it may be half updated."_i18n;
        }
        return rc;
    }
    if (job.left_off) {
        note = "The mod is off. Turn it on in the game's Mods tab."_i18n;
    }
    if (!job.note.empty()) {
        note += (note.empty() ? "" : " ") + job.note;
    }
    R_SUCCEED();
}

void UpdateTranslations(std::vector<PendingUpdate> list, std::function<void()> done, bool fresh) {
    auto& queue = ui::InstallQueue::Get();
    // one a game: a second translation of it would switch the first one off
    const auto key = [](const PendingUpdate& u) { return "translation " + std::to_string(u.game); };
    std::erase_if(list, [&](const auto& u) { return queue.IsPending(key(u)); });
    if (list.empty()) {
        App::Notify("Already in the install queue"_i18n);
        return;
    }
    std::vector<std::string> keys;
    for (const auto& u : list) {
        keys.push_back(key(u));
    }
    struct Outcome {
        std::string ok, failed; // one line for each translation
    };
    auto out = std::make_shared<Outcome>();
    const auto name = list.size() == 1 ? list[0].passport.name : "Game translations"_i18n;
    queue.Add(name, 0, [list, out](auto pbox) -> Result {
        Result first_error{};
        for (const auto& u : list) {
            R_TRY(pbox->ShouldExitResult());
            pbox->SetTitle(u.passport.name);
            std::string note;
            const auto rc = UpdateTranslation(pbox, u, note);
            const auto line = "\n" + u.passport.name + (note.empty() ? "" : " (" + note + ")");
            if (R_SUCCEEDED(rc)) {
                out->ok += line;
            } else if (!note.empty() || !pbox->ShouldExit()) { // a cancel that left the mod off is told too
                out->failed += line;
                first_error = R_FAILED(first_error) ? first_error : rc;
            }
            R_TRY(pbox->ShouldExitResult());
        }
        return first_error; // the queue shows the job as failed
    }, [out, done, fresh]() {
        if (done) {
            done();
        }
        std::string message;
        if (!out->ok.empty()) {
            message = (fresh ? "Installed"_i18n : "Updated"_i18n) + ":" + out->ok + "\n" + "Applies at the next start of the game"_i18n;
        }
        if (!out->failed.empty()) {
            message += (message.empty() ? "" : "\n\n") + "Install failed!"_i18n + out->failed;
        }
        if (!message.empty()) {
            App::Push<ui::OptionBox>(message, "OK"_i18n);
        }
    }, keys, true);
}

} // namespace sphaira::mods
