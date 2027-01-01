#include "pack_extras.hpp"

#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "orphan_content.hpp"
#include "path_util.hpp"
#include "title_info.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/error_box.hpp"
#include "ui/install_queue.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "yati/container/nsp.hpp"
#include "yati/source/file.hpp"
#if ENABLE_NETWORK_INSTALL
#include "ui/menus/install_stream_menu_base.hpp"
#endif

#include <algorithm>
#include <atomic>
#include <memory>
#include <vector>

namespace sphaira::pack_extras {
namespace {

// between two files of one MTP or FTP batch (see orphan_content.cpp).
constexpr u64 QUIET_NS = 5'000'000'000ULL;
constexpr const char* TMP_DIR = "/config/kefir/tmp/pack";
constexpr s64 MAX_MOD_FILE = 0xFFFFFFFF; // one FAT32 file
constexpr s64 CHUNK = 1024 * 1024;

// a mod that is installed but left off: Poll asks whether to switch it on.
struct Pending {
    u64 game{};
    std::string name;
    mods::Passport passport;
    std::string why; // what conflicts, one line each
};

Mutex g_mutex{};
std::vector<Pending> g_pending{};
std::string g_newer{};   // the Hub version a package asked for; "?" when it did not say
bool g_tmp_cleaned{};
u32 g_next_file{};
// tick of the last package with extras; 0 = nothing to ask.
std::atomic<u64> g_last_tick{};
std::atomic<bool> g_mod_failed{};

auto TempFile() -> fs::FsPath {
    SCOPED_MUTEX(&g_mutex);
    fs::FsNativeSd fs;
    if (!g_tmp_cleaned) { // what an earlier run left behind
        g_tmp_cleaned = true;
        fs.DeleteDirectoryRecursively(TMP_DIR);
    }
    fs.CreateDirectoryRecursively(TMP_DIR);
    fs::FsPath path;
    std::snprintf(path, sizeof(path), "%s/%u.zip", TMP_DIR, g_next_file++);
    return path;
}

auto TitleName(u64 app_id) -> std::string {
    if (const auto* data = title::Get(app_id); data && data->lang.name[0]) {
        return data->lang.name;
    }
    char id[17];
    std::snprintf(id, sizeof(id), "%016lX", app_id);
    return id;
}

// part of the package's install, no questions: a mod of that name is replaced, and stays off when it was off.
// On a conflict (another game version, another mod that is on) it stays off and Poll asks.
Result InstallMod(ui::ProgressBox* pbox, u64 game, const ModItem& item, const fs::FsPath& archive) {
    mods::Job job;
    job.source = archive;
    job.archive = true;
    job.game = game;
    job.name = mods::SafeName(item.name);
    R_TRY(mods::Scan(pbox, job));
    R_UNLESS(!job.variants.empty(), FsError_PathNotFound);
    job.variant = job.variants.front();
    // the passport of the translation comes in the archive. Older packages have only the manifest's words.
    auto& passport = job.variant.passport;
    const bool own = static_cast<bool>(passport);
    const auto json = TranslationJson(game, item);
    if (!own) {
        passport = mods::ReadPassport(json);
    }
    if (passport.language.empty()) {
        passport.language = item.game_language;
    }
    const auto old = mods::FindTranslation(game, passport);
    if (old && !old->name.empty()) {
        job.name = old->name;
    }
    bool was_off{};
    if (const auto off = mods::Existing(job)) {
        job.replace = true;
        was_off = *off;
    }
    job.keep_off = true; // written off first: what it collides with is known only when it is on the card
    R_TRY(mods::WriteMod(pbox, job));

    // the title and the version for the Mods tab. A mod of patches only has no folder here.
    fs::FsNativeSd fs;
    const auto dir = fs::AppendPath(title::GetContentsPath(game), mods::FolderName(job.name, false));
    if (!own && fs.DirExists(dir)) {
        fs.write_entire_file(fs::AppendPath(dir, std::string{mods::TRANSLATION_FILE}), {json.begin(), json.end()});
    }
    if (was_off) {
        log_write("[PACK] the mod %s was off before, it stays off\n", job.name.c_str());
        R_SUCCEED(); // the user had it off
    }

    const auto version = mods::DescribeVersion(
        passport.game_version.empty() ? item.game_version : passport.game_version, mods::InstalledVersion(game));
    auto others = mods::TurnsOff(game, passport, old);
    for (const auto& name : mods::WouldTurnOff(game, job.name)) {
        others.push_back(name.empty() ? "Unnamed mod"_i18n : name);
    }
    if (!version.warning && others.empty()) {
        return mods::SwitchOn(job);
    }

    auto why = version.warning ? version.text : std::string{};
    for (const auto& name : others) {
        why += "Will be turned off"_i18n + ": " + name + "\n";
    }
    SCOPED_MUTEX(&g_mutex);
    g_pending.push_back({game, job.name, passport, why});
    g_last_tick = armGetSystemTick();
    R_SUCCEED();
}

void Ask(const std::vector<Pending>& items, const std::string& newer) {
    if (!newer.empty()) {
        App::Push<ui::OptionBox>("The package also holds data for a newer Kefir Hub."_i18n + (newer == "?" ? "" : " (" + newer + ")"), "OK"_i18n);
    }

    // ns and the title cache, for the names.
    const bool named = R_SUCCEEDED(title::Init());
    ON_SCOPE_EXIT(if (named) title::Exit());
    for (const auto& p : items) {
        const auto message = "The mod from this package may conflict. Turn it on?"_i18n + "\n\n" +
            TitleName(p.game) + "\n" + p.name + "\n" + p.why;
        App::Push<ui::OptionBox>(message, "Leave off"_i18n, "Turn on"_i18n, 0, [p](auto op) {
            if (!op || !*op) {
                return;
            }
            mods::Job job;
            job.game = p.game;
            job.name = p.name;
            job.variant.passport = p.passport;
            if (const auto rc = mods::SwitchOn(job); R_FAILED(rc)) {
                App::PushErrorBox(rc, "Failed to turn the mod on!"_i18n);
            }
        });
    }
}

} // namespace

Collector::~Collector() {
    fs::FsNativeSd fs;
    for (const auto& [name, path] : m_files) {
        fs.DeleteFile(path);
    }
}

auto Collector::IsExtra(std::string_view name) -> bool {
    return mods::Same(name, forced_language::PACK_FILE) || mods::Same(name, PACK_FILE) || IsModFile(name);
}

Result Collector::Take(ui::InstallProgress* progress, yati::source::Base* source, const yati::container::CollectionEntry& entry) {
    if (IsModFile(entry.name)) {
        return CopyMod(progress, source, entry);
    }
    const bool language = mods::Same(entry.name, forced_language::PACK_FILE);
    std::string json(std::clamp<s64>(entry.size, 0, language ? 4096 : MAX_PACK_FILE + 1), '\0');
    u64 bytes_read{};
    R_TRY(source->Read(json.data(), entry.offset, json.size(), &bytes_read));
    json.resize(bytes_read);
    if (forced_language::PackInfo pack; language && forced_language::ParsePack(json, pack)) {
        m_language = pack;
    } else if (Manifest m; !language && ParseManifest(json, m)) {
        manifest = m;
    } else {
        log_write("[PACK] ignoring %s\n", entry.name.c_str());
    }
    R_SUCCEED();
}

Result Collector::CopyMod(ui::InstallProgress* progress, yati::source::Base* source, const yati::container::CollectionEntry& entry) {
    fs::FsNativeSd fs;
    s64 free{};
    // the copy, and about as much again for the unpacked mod
    if (entry.size <= 0 || entry.size > MAX_MOD_FILE || R_FAILED(fs.GetFreeSpace("/", &free)) || free < entry.size * 2) {
        log_write("[PACK] no room for %s: %ld bytes, %ld free\n", entry.name.c_str(), entry.size, free);
        m_lost = true;
        R_SUCCEED();
    }

    const auto path = TempFile();
    bool complete{};
    fs::File file;
    ON_SCOPE_EXIT(
        file.Close();
        if (!complete) fs.DeleteFile(path);
    );
    if (R_FAILED(fs.CreateFile(path, entry.size)) || R_FAILED(fs.OpenFile(path, FsOpenMode_Write, &file))) {
        log_write("[PACK] cannot create %s\n", path.s);
        m_lost = true;
        R_SUCCEED();
    }

    progress->SetInstallTransfer(entry.name);
    std::vector<u8> buf(CHUNK);
    for (s64 off = 0; off < entry.size;) {
        R_TRY(progress->CheckCancelled());
        u64 bytes_read{};
        R_TRY(source->Read(buf.data(), entry.offset + off, std::min<s64>(CHUNK, entry.size - off), &bytes_read));
        R_UNLESS(bytes_read, Result_StreamUnexpectedEof);
        if (const auto rc = file.Write(off, buf.data(), bytes_read, FsWriteOption_None); R_FAILED(rc)) {
            log_write("[PACK] writing %s failed: 0x%X\n", path.s, rc);
            m_lost = true;
            R_SUCCEED();
        }
        off += bytes_read;
        progress->UpdateInstallTransfer(off, entry.size);
    }
    complete = true;
    m_files.emplace(release::detail::Lower(entry.name), path);
    R_SUCCEED();
}

Result Collector::Finish(ui::InstallProgress* progress, std::span<const u64> app_ids) {
    const auto installed = [app_ids](u64 id) { return std::ranges::find(app_ids, id) != app_ids.end(); };
    if (m_language) {
        if (installed(m_language->title_id)) {
            forced_language::Set(m_language->title_id, m_language->language);
        } else {
            log_write("[LANG] pack title %016lX matches no installed meta\n", m_language->title_id);
        }
    }
    if (!manifest) {
        R_SUCCEED();
    }
    if (!installed(manifest->title_id)) {
        log_write("[PACK] manifest title %016lX matches no installed meta\n", manifest->title_id);
        R_SUCCEED();
    }
    if (manifest->newer) {
        SCOPED_MUTEX(&g_mutex);
        g_newer = manifest->min_hub.empty() ? "?" : manifest->min_hub;
        g_last_tick = armGetSystemTick();
    }

    // the package is installed only when its mods are: a mod that fails fails the package.
    for (const auto& item : manifest->mods) {
        const auto it = m_files.find(release::detail::Lower(item.file));
        if (it == m_files.end()) {
            g_mod_failed = true; // a full card or a bad package, not the source
            R_UNLESS(!m_lost, FsError_UsableSpaceNotEnoughSdCard);
            R_THROW(FsError_PathNotFound);
        }
        progress->SetInstallTransfer(item.name);
        ui::ProgressBox relay{*progress};
        if (const auto rc = InstallMod(&relay, manifest->title_id, item, it->second); R_FAILED(rc)) {
            log_write("[PACK] mod %s for %016lX failed: 0x%X\n", item.file.c_str(), manifest->title_id, rc);
            g_mod_failed = true;
            R_THROW(rc);
        }
    }
    R_SUCCEED();
}

auto TakeModFailed() -> bool {
    return g_mod_failed.exchange(false);
}

void Poll() {
    const auto last = g_last_tick.load();
    if (!last) {
        return;
    }
    // a package is installing now: count the quiet time again after it.
    bool busy = orphan_content::InstallRunning() || App::HasActiveTransfer() || ui::InstallQueue::Get().IsBusy();
#if ENABLE_NETWORK_INSTALL
    busy |= ui::menu::stream::BackgroundInstaller::IsInstalling();
#endif
    if (busy) {
        g_last_tick = armGetSystemTick();
        return;
    }
    if (App::GetProgressActive() || armTicksToNs(armGetSystemTick() - last) < QUIET_NS) {
        return;
    }

    std::vector<Pending> items;
    std::string newer;
    {
        SCOPED_MUTEX(&g_mutex);
        items.swap(g_pending);
        newer.swap(g_newer);
        g_last_tick = 0;
    }
    Ask(items, newer);
}

auto HasMods(const fs::FsPath& path) -> bool {
    if (!path::EndsWithIC(path.s, ".nsp") && !path::EndsWithIC(path.s, ".nsz")) {
        return false;
    }
    fs::FsNativeSd fs;
    yati::source::File source{&fs, path};
    yati::container::Collections entries;
    return R_SUCCEEDED(source.GetOpenResult()) && R_SUCCEEDED(yati::container::Nsp{&source}.GetCollections(entries)) &&
        std::ranges::any_of(entries, [](const auto& e) { return mods::Same(e.name, PACK_FILE); });
}

void StartInstall(const fs::FsPath& path) {
    App::Push<ui::ProgressBox>(0, "Loading"_i18n, release::detail::Basename(path.s), [path](auto pbox) -> Result {
        fs::FsNativeSd fs;
        yati::source::File source{&fs, path};
        R_TRY(source.GetOpenResult());
        yati::container::Collections entries;
        R_TRY(yati::container::Nsp{&source}.GetCollections(entries));
        Collector extras;
        for (const auto& e : entries) {
            if (Collector::IsExtra(e.name) && !mods::Same(e.name, forced_language::PACK_FILE)) {
                R_TRY(extras.Take(pbox, &source, e));
            }
        }
        R_UNLESS(extras.manifest.has_value(), FsError_PathNotFound);
        const u64 game = extras.manifest->title_id;
        R_TRY(extras.Finish(pbox, {&game, 1}));
        if (g_last_tick) {
            g_last_tick = 1; // the user waits for this question: no quiet time
        }
        R_SUCCEED();
    }, [](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
        }
    });
}

} // namespace sphaira::pack_extras
