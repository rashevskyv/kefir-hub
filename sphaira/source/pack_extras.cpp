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

struct Pending {
    u64 game{};
    ModItem item;
    fs::FsPath archive;
};

Mutex g_mutex{};
std::vector<Pending> g_pending{};
std::string g_newer{};   // the Hub version a package asked for; "?" when it did not say
bool g_lost_mod{};       // a mod could not be copied to the card
bool g_tmp_cleaned{};
u32 g_next_file{};
// tick of the last package with extras; 0 = nothing to ask.
std::atomic<u64> g_last_tick{};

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

void DeleteCopies(const std::vector<Pending>& items) {
    fs::FsNativeSd fs;
    for (const auto& p : items) {
        fs.DeleteFile(p.archive);
    }
}

auto TitleName(u64 app_id) -> std::string {
    if (const auto* data = title::Get(app_id); data && data->lang.name[0]) {
        return data->lang.name;
    }
    char id[17];
    std::snprintf(id, sizeof(id), "%016lX", app_id);
    return id;
}

// no questions: a mod of that name is replaced, and stays off when it was off.
Result InstallMod(ui::ProgressBox* pbox, const Pending& p, mods::Job& job) {
    job.source = p.archive;
    job.archive = true;
    job.game = p.game;
    job.name = mods::SafeName(p.item.name);
    R_TRY(mods::Scan(pbox, job));
    R_UNLESS(!job.variants.empty(), FsError_PathNotFound);
    job.variant = job.variants.front();
    // the passport of the translation comes in the archive. Older packages have only the manifest's words.
    auto& passport = job.variant.passport;
    const bool own = static_cast<bool>(passport);
    const auto json = TranslationJson(p.game, p.item);
    if (!own) {
        passport = mods::ReadPassport(json);
    }
    if (passport.language.empty()) {
        passport.language = p.item.game_language;
    }
    if (const auto old = mods::FindTranslation(p.game, passport); old && !old->name.empty()) {
        job.name = old->name;
    }
    if (const auto off = mods::Existing(job)) {
        job.replace = true;
        job.keep_off = *off;
    }
    R_TRY(mods::WriteMod(pbox, job));

    // the title and the version for the Mods tab. A mod of patches only has no folder here.
    fs::FsNativeSd fs;
    for (const bool on : {true, false}) {
        const auto dir = fs::AppendPath(title::GetContentsPath(p.game), mods::FolderName(job.name, on));
        if (!own && fs.DirExists(dir)) {
            fs.write_entire_file(fs::AppendPath(dir, std::string{mods::TRANSLATION_FILE}), {json.begin(), json.end()});
        }
    }
    R_SUCCEED();
}

void Install(std::vector<Pending> items) {
    if (App::HasActiveTransfer() || App::GetProgressActive()) { // a new install began: ask again after it
        SCOPED_MUTEX(&g_mutex);
        g_pending.insert(g_pending.end(), items.begin(), items.end());
        g_last_tick = armGetSystemTick();
        return;
    }
    auto report = std::make_shared<std::string>();
    auto box = std::make_unique<ui::ProgressBox>(0, "Installing"_i18n, items.front().item.name, [items, report](auto pbox) -> Result {
        ON_SCOPE_EXIT(DeleteCopies(items));
        Result failed{};
        for (const auto& p : items) {
            mods::Job job;
            if (const auto rc = InstallMod(pbox, p, job); R_FAILED(rc)) {
                log_write("[PACK] mod %s for %016lX failed: 0x%X\n", p.item.file.c_str(), p.game, rc);
                failed = R_SUCCEEDED(failed) ? rc : failed;
                continue;
            }
            *report += "Mod installed"_i18n + ": " + p.item.name + "\n";
            for (const auto& other : job.turned_off) {
                *report += "Turned off: "_i18n + (other.empty() ? "Unnamed mod"_i18n : other) + "\n";
            }
            *report += (job.keep_off || job.left_off ? "The mod is off. Turn it on in the game's Mods tab."_i18n : "Applies at the next start of the game"_i18n) + "\n";
        }
        return failed;
    }, [report](Result rc) {
        if (!report->empty()) {
            App::Push<ui::OptionBox>(*report, "OK"_i18n);
        }
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
        }
    });
    App::PushTransfer(std::move(box));
}

void Ask(std::vector<Pending> items, const std::string& newer, bool lost) {
    std::string notes;
    if (lost) {
        notes += "\n" + "A mod from the package could not be copied to the memory card. Check the free space."_i18n + "\n";
    }
    if (!newer.empty()) {
        notes += "\n" + "The package also holds data for a newer Kefir Hub."_i18n + (newer == "?" ? "" : " (" + newer + ")") + "\n";
    }
    if (items.empty()) {
        if (!notes.empty()) {
            App::Push<ui::OptionBox>(notes.substr(1), "OK"_i18n);
        }
        return;
    }

    // ns and the title cache, for the names.
    const bool named = R_SUCCEEDED(title::Init());
    ON_SCOPE_EXIT(if (named) title::Exit());
    std::string message = "This package also holds a mod. Install it?"_i18n + "\n";
    bool warning{};
    for (const auto& p : items) {
        message += "\n" + TitleName(p.game) + "\n" + p.item.name + (p.item.version.empty() ? "" : " " + p.item.version) + "\n";
        const auto version = mods::DescribeVersion(p.item.game_version, mods::InstalledVersion(p.game));
        message += version.text;
        warning |= version.warning;
        mods::Job job;
        job.game = p.game;
        job.name = mods::SafeName(p.item.name);
        if (mods::Existing(job)) {
            message += "Replaces the installed mod of the same name."_i18n + "\n";
        }
    }
    message += notes + "\n" + "The game files stay clean: you can turn the mod off in the game's Mods tab."_i18n;

    App::Push<ui::OptionBox>(message, "Skip"_i18n, "Install"_i18n, warning ? 0 : 1, [items](auto op) {
        if (op && *op) {
            Install(items);
        } else {
            DeleteCopies(items);
        }
    });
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
            R_SUCCEED();
        }
        off += bytes_read;
        progress->UpdateInstallTransfer(off, entry.size);
    }
    complete = true;
    m_files.emplace(release::detail::Lower(entry.name), path);
    R_SUCCEED();
}

void Collector::Finish(std::span<const u64> app_ids) {
    const auto installed = [app_ids](u64 id) { return std::ranges::find(app_ids, id) != app_ids.end(); };
    if (m_language) {
        if (installed(m_language->title_id)) {
            forced_language::Set(m_language->title_id, m_language->language);
        } else {
            log_write("[LANG] pack title %016lX matches no installed meta\n", m_language->title_id);
        }
    }
    if (!manifest) {
        return;
    }
    if (!installed(manifest->title_id)) {
        log_write("[PACK] manifest title %016lX matches no installed meta\n", manifest->title_id);
        return;
    }

    SCOPED_MUTEX(&g_mutex);
    for (const auto& item : manifest->mods) {
        if (const auto it = m_files.find(release::detail::Lower(item.file)); it != m_files.end()) {
            g_pending.push_back({manifest->title_id, item, it->second});
            m_files.erase(it); // Poll owns the copy now
        } else {
            g_lost_mod = true;
        }
    }
    if (manifest->newer) {
        g_newer = manifest->min_hub.empty() ? "?" : manifest->min_hub;
    }
    g_last_tick = armGetSystemTick();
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
    bool lost{};
    {
        SCOPED_MUTEX(&g_mutex);
        items.swap(g_pending);
        newer.swap(g_newer);
        std::swap(lost, g_lost_mod);
        g_last_tick = 0;
    }
    Ask(std::move(items), newer, lost);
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
        extras.Finish({&game, 1});
        g_last_tick = 1; // the user waits for this question: no quiet time
        R_SUCCEED();
    }, [](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
        }
    });
}

} // namespace sphaira::pack_extras
