#ifdef __SWITCH2__

// NUP hash cache and the .nup the MTP Games drive serves from it.
// A NUP keeps every file's SHA-256 in its table before the data, so a streamed .nup
// needs all hashes first. The collector (a corner badge like the save auto backup)
// reads each part the system opens without a license once and stores its tree with the
// hashes; a NUP dump stores the same as it goes, and it does ask for the license.
// The collector runs only while the MTP Games drive is on.

#include "sw2_dump.hpp"
#include "sw2_dump_internal.hpp"
#include "nup_cache.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>

namespace sphaira::sw2dump {
namespace {

constexpr const char* CacheDir = "/config/kefir/nup";

std::atomic<bool> g_running{false};
ui::ProgressBox* g_box{}; // UI thread only: set on start, cleared when the badge closes

FsFileSystem* Sd() {
    return fsdevGetDeviceFileSystem("sdmc:");
}

bool InNup(u8 meta_type) {
    return meta_type == NcmContentMetaType_Application || meta_type == NcmContentMetaType_Patch || meta_type == NcmContentMetaType_AddOnContent;
}

// false when the cache file is missing or broken. An empty file = a part with nothing readable (left out).
bool LoadCache(const NsApplicationContentMetaStatus& st, nup::Node& root) {
    std::vector<u8> data;
    if (R_FAILED(fs::read_entire_file(Sd(), fs::FsPath{CachePath(st)}, data))) {
        return false;
    }
    return nup::ParseTree(std::string_view{reinterpret_cast<const char*>(data.data()), data.size()}, root);
}

bool HasRomfs(const nup::Node& root) {
    return std::ranges::any_of(root.children, [](const auto& c) { return c.name == "romfs"; });
}

nup::Kind KindOf(u8 meta_type) {
    return meta_type == NcmContentMetaType_Application ? nup::Kind_Base
        : meta_type == NcmContentMetaType_Patch ? nup::Kind_Update : nup::Kind_Addon;
}

// the collector reads a part once; also a refusal is final, not tried again on every start.
// Only a game card and the game the Hub runs inside open without a license from es: a refusal there
// (the card was out, another game was running) is tried again.
bool NeedsHash(const NsApplicationContentMetaStatus& st, u64 app_id) {
    FsDirEntryType type;
    if (R_FAILED(fsFsGetEntryType(Sd(), CachePath(st).c_str(), &type))) {
        return true;
    }
    if (st.storageID != NcmStorageId_GameCard && !title::IsHostGame(app_id)) {
        return false;
    }
    nup::Node root{"", true};
    return !LoadCache(st, root) || nup::Refused(root, KindOf(st.meta_type));
}

// the packages of every NUP part of the game, from the cache only. False if any part has none yet.
bool LoadPackages(u64 app_id, std::vector<nup::Package>& pkgs, title::MetaEntries& metas) {
    if (R_FAILED(title::GetMetaEntries(app_id, metas, title::ContentFlag_All))) {
        return false;
    }
    for (const auto& m : metas) {
        if (!InNup(m.meta_type)) {
            continue;
        }
        nup::Package pkg;
        if (!LoadCache(m, pkg.root)) {
            return false;
        }
        if (m.meta_type == NcmContentMetaType_Application && (!HasRomfs(pkg.root) || nup::Refused(pkg.root, nup::Kind_Base))) {
            return false; // no game data or no code (older builds cached such a base): not offered as a dump
        }
        // an update's RomFS opens only in the place of its game: elsewhere a copy would stop halfway.
        if (m.meta_type == NcmContentMetaType_Patch && HasRomfs(pkg.root) && !title::IsHostGame(app_id)) {
            return false;
        }
        if (pkg.root.children.empty() || (m.meta_type == NcmContentMetaType_AddOnContent && !HasRomfs(pkg.root))) {
            continue;
        }
        pkg.title_id = m.application_id;
        pkg.version = m.version;
        pkg.kind = KindOf(m.meta_type);
        pkgs.emplace_back(std::move(pkg));
    }
    return !pkgs.empty();
}

// hashes the parts of one game that have no cache yet.
Result HashGame(u64 app_id, ui::ProgressBox* pbox) {
    title::MetaEntries metas;
    R_TRY(title::GetMetaEntries(app_id, metas, title::ContentFlag_All));
    std::vector<u64> ids;
    for (const auto& m : metas) {
        if (InNup(m.meta_type) && NeedsHash(m, app_id)) {
            ids.push_back(m.application_id);
        }
    }
    if (ids.empty()) {
        R_SUCCEED();
    }

    std::vector<std::unique_ptr<Part>> parts;
    Progress pr{pbox};
    const Result open_rc = OpenParts(app_id, ids, true, false, parts, pr); // no license: the user did not ask for a copy
    if (R_FAILED(open_rc) && open_rc != FsError_NotImplemented) {
        return open_rc;
    }
    std::vector<u8> buf(1 << 20);
    for (auto& p : parts) {
        nup::Node old{"", true};
        if (!p->has_exefs && p->kind != nup::Kind_Addon && LoadCache(p->status, old)) {
            continue; // still no code: do not read gigabytes again on every start for the same result
        }
        std::vector<Src> files;
        size_t exefs_count = 0;
        if (p->has_exefs) Walk(p->exefs_tree, p->Exefs(), "/", files);
        exefs_count = files.size();
        if (p->has_romfs) Walk(p->romfs_tree, p->Romfs(), "/", files);

        // a stop (Hub closed, card out) keeps the finished files in "<cache>.part": the next run goes on from there.
        const auto part_path = CachePath(p->status) + ".part";
        std::vector<u8> part_data;
        nup::DoneFiles done;
        if (R_SUCCEEDED(fs::read_entire_file(Sd(), fs::FsPath{part_path}, part_data))) {
            done = nup::ParseDone(std::string_view{reinterpret_cast<const char*>(part_data.data()), part_data.size()});
        }
        std::string done_text;
        u64 last_save = armGetSystemTick();
        const auto save_part = [&] {
            fs::write_entire_file(Sd(), fs::FsPath{part_path}, std::vector<u8>(done_text.begin(), done_text.end()));
            last_save = armGetSystemTick();
        };
        bool finished = false;
        ON_SCOPE_EXIT(if (!finished && !done_text.empty()) save_part());

        size_t reused = 0;
        for (size_t i = 0; i < files.size(); i++) {
            auto& f = files[i];
            const auto key = (i < exefs_count ? "exefs" : "romfs") + f.path;
            if (const auto it = done.find(key); it != done.end() && it->second.size == f.node->size) {
                f.node->sha = it->second.sha;
                pr.done += f.node->size;
                reused++;
            } else {
                pbox->NewTransfer(f.node->name);
                R_TRY(CopyData(f.src, f.path, *f.node, nullptr, 0, buf, pr));
            }
            nup::FormatDone(key, {f.node->size, f.node->sha}, done_text);
            if (armTicksToNs(armGetSystemTick() - last_save) >= 10'000'000'000ULL) {
                save_part();
            }
        }
        finished = true;
        SaveCache(p->status, ToPackage(*p).root);
        fsFsDeleteFile(Sd(), part_path.c_str());
        log_write("[nupcache] %016lX v%u: %zu files hashed, %zu from .part\n", p->status.application_id, p->status.version, files.size(), reused);
    }
    // a part with nothing readable gets an empty cache, so it is not tried again on every start.
    // An older result stays as it is.
    for (const auto& m : metas) {
        const bool needed = std::ranges::find(ids, m.application_id) != ids.end();
        const bool done = std::ranges::any_of(parts, [&m](const auto& p) { return p->status.application_id == m.application_id; });
        nup::Node old{"", true};
        if (needed && !done && InNup(m.meta_type) && !LoadCache(m, old)) {
            SaveCache(m, nup::Node{"", true});
        }
    }
    R_SUCCEED();
}

Result HashAll(ui::ProgressBox* pbox) {
    pbox->NewTransfer("Looking for games"_i18n);
    // it starts with the Hub, before any menu opens ns and ncm: without them the list is empty ("0 games")
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());
    std::vector<std::pair<u64, std::string>> games;
    std::vector<NsApplicationRecord> records(1000);
    for (s32 offset = 0;;) {
        s32 count{};
        if (R_FAILED(nsListApplicationRecord(records.data(), records.size(), offset, &count)) || !count) {
            break;
        }
        for (s32 i = 0; i < count; i++) {
            title::MetaEntries metas;
            const auto id = records[i].application_id;
            if (R_FAILED(title::GetMetaEntries(id, metas, title::ContentFlag_All))) {
                continue;
            }
            if (std::ranges::any_of(metas, [id](const auto& m) { return InNup(m.meta_type) && NeedsHash(m, id); })) {
                const auto data = title::Get(id);
                games.emplace_back(id, data && data->status == title::NacpLoadStatus::Loaded ? std::string{data->lang.name} : std::string{});
            }
        }
        offset += count;
    }
    log_write("[nupcache] %zu games to hash\n", games.size());

    for (size_t i = 0; i < games.size(); i++) {
        R_TRY(pbox->ShouldExitResult());
        pbox->SetTitle(games[i].second);
        pbox->SetOverall(i, games.size());
        if (const Result rc = HashGame(games[i].first, pbox); R_FAILED(rc)) {
            R_TRY(pbox->ShouldExitResult());
            // a game card taken out, a part that will not open: the next start tries again.
            log_write("[nupcache] %016lX failed 0x%X\n", games[i].first, rc);
        }
    }
    pbox->SetOverall(games.size(), games.size());
    R_SUCCEED();
}

} // namespace

std::string CachePath(const NsApplicationContentMetaStatus& st) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s/%016lX_v%u.txt", CacheDir, st.application_id, st.version);
    return buf;
}

void SaveCache(const NsApplicationContentMetaStatus& st, const nup::Node& root) {
    const auto text = nup::FormatTree(root);
    const std::vector<u8> data(text.begin(), text.end());
    const auto path = CachePath(st);
    const auto tmp = path + ".tmp";
    // written aside and renamed: a stop half way never leaves a cache that looks whole.
    fs::CreateDirectoryRecursively(Sd(), fs::FsPath{CacheDir});
    fsFsDeleteFile(Sd(), tmp.c_str());
    if (R_FAILED(fs::write_entire_file(Sd(), fs::FsPath{tmp}, data))) {
        log_write("[nupcache] cannot write %s\n", tmp.c_str());
        return;
    }
    fsFsDeleteFile(Sd(), path.c_str());
    fsFsRenameFile(Sd(), tmp.c_str(), path.c_str());
}

void StartNupHasher() {
    if (g_running.load() || !App::GetMtpEnable() || !App::GetMtpShowGames() || App::HasActiveTransfer() || App::GetProgressActive()) {
        return;
    }
    const Result ldr_rc = fsldrInitialize();
    if (R_FAILED(ldr_rc)) {
        log_write("[nupcache] fsldr 0x%X, no hash collector\n", ldr_rc);
        return;
    }
    auto pbox = std::make_unique<ui::ProgressBox>(0, "Preparing games for MTP (NUP)"_i18n, "",
        [](ui::ProgressBox* pbox) -> Result {
            return HashAll(pbox);
        }, [](Result rc) {
            fsldrExit();
            g_running = false;
            g_box = nullptr;
            log_write("[nupcache] done 0x%X\n", rc);
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    pbox->SetMinimized(true);
    g_box = pbox.get();
    g_running = true;
    if (!App::PushTransfer(std::move(pbox))) {
        fsldrExit();
        g_running = false;
        g_box = nullptr;
    }
}

void StopNupHasher() {
    if (g_running.load() && g_box) {
        g_box->RequestExit();
    }
}

struct NupFile {
    u64 app_id{};
    std::vector<nup::Package> pkgs;
    nup::Layout layout;
    std::vector<u8> head; // header, TOC and the padding up to the data
    title::MetaEntries metas;
    // opened on the first read of the data, closed after the last byte: the game's license goes back then.
    // ponytail: a copy the PC cancels keeps them until MTP stops, an idle timer if that matters
    bool opened{}, ldr{};
    Result open_rc{}; // a failed open is final for this copy: each try asks for the license
    std::vector<std::unique_ptr<Part>> parts;
    std::vector<Src> data; // files with data, offset order
    std::vector<const nup::Node*> nodes; // the same, for nup::FindAt
    long cur{-1};
    FsFile file{};

    ~NupFile() { Close(); }

    void Close() {
        if (cur >= 0) fsFileClose(&file);
        cur = -1;
        data.clear();
        nodes.clear();
        parts.clear();
        if (ldr) fsldrExit();
        opened = ldr = false;
    }

    Result Open() {
        ON_SCOPE_EXIT(if (!opened) Close());
        R_TRY(fsldrInitialize());
        ldr = true;
        Progress pr{};
        R_TRY(OpenParts(app_id, {}, false, true, parts, pr));
        std::vector<Src> all;
        for (auto& pkg : pkgs) {
            const auto it = std::ranges::find_if(parts, [&pkg](const auto& p) { return p->status.application_id == pkg.title_id; });
            R_UNLESS(it != parts.end(), FsError_PathNotFound);
            for (auto& top : pkg.root.children) {
                Walk(top, top.name == "exefs" ? (*it)->Exefs() : (*it)->Romfs(), "/", all);
            }
        }
        for (auto& s : all) {
            if (s.node->size) {
                nodes.push_back(s.node);
                data.push_back(std::move(s));
            }
        }
        opened = true;
        R_SUCCEED();
    }
};

auto NupSize(u64 app_id) -> s64 {
    std::vector<nup::Package> pkgs;
    title::MetaEntries metas;
    if (!LoadPackages(app_id, pkgs, metas)) {
        return 0;
    }
    return nup::Plan(pkgs).file_size;
}

auto OpenNup(u64 app_id) -> std::shared_ptr<NupFile> {
    auto f = std::make_shared<NupFile>();
    f->app_id = app_id;
    if (!LoadPackages(app_id, f->pkgs, f->metas)) {
        return {};
    }
    f->layout = nup::Plan(f->pkgs);
    const auto toc = nup::BuildToc(f->pkgs, f->layout);
    f->head = nup::BuildHeader(f->pkgs, f->layout, toc, Sha);
    f->head.insert(f->head.end(), toc.begin(), toc.end());
    f->head.resize(f->layout.blob_offset, 0);
    return f;
}

Result NupRead(NupFile& f, s64 off, void* buf, u64 size, u64* out_read) {
    *out_read = 0;
    const u64 end = std::min<u64>(off + size, f.layout.file_size);
    if (static_cast<u64>(off) >= end) {
        R_SUCCEED();
    }
    if (static_cast<u64>(off) < f.head.size()) {
        f.open_rc = 0; // a new copy
        const u64 n = std::min<u64>(end, f.head.size()) - off;
        std::memcpy(buf, f.head.data() + off, n);
        *out_read = n;
        R_SUCCEED();
    }
    if (!f.opened) {
        R_TRY(f.open_rc);
        R_TRY(f.open_rc = f.Open());
    }
    ON_SCOPE_EXIT(if (off + *out_read == f.layout.file_size) f.Close());
    // the file at off, or the padding up to the next file. One source file stays open.
    const auto hit = nup::FindAt(f.nodes, off, f.layout.file_size);
    const u64 n = std::min<u64>(end - off, hit.len);
    if (hit.index < 0) {
        std::memset(buf, 0, n);
        *out_read = n;
        R_SUCCEED();
    }
    const auto& s = f.data[hit.index];
    if (s.src.rom) {
        R_TRY(RomRead(*s.src.rom, s.path, off - s.node->offset, buf, n));
        *out_read = n;
        R_SUCCEED();
    }
    if (f.cur != hit.index) {
        if (f.cur >= 0) fsFileClose(&f.file);
        f.cur = -1;
        R_TRY(fsFsOpenFile(s.src.fs, s.path.c_str(), FsOpenMode_Read, &f.file));
        f.cur = hit.index;
    }
    return fsFileRead(&f.file, off - s.node->offset, buf, n, FsReadOption_None, out_read);
}

} // namespace sphaira::sw2dump

#endif // __SWITCH2__
