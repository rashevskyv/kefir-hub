#include "title_info.hpp"
#include "title_internal.hpp"
#include "defines.hpp"
#include "ui/types.hpp"
#include "i18n.hpp"
#include "app.hpp"
#include "log.hpp"

#include "yati/nx/nca.hpp"
#include "yati/nx/ncm.hpp"
#include "yati/nx/ns.hpp"
#include "ui/progress_box.hpp"
#include "utils/utils.hpp"
#include "title_export_name.hpp"
#if DOCS_DEMO
#include "demo/demo_data.hpp"
#endif

#include <cstring>
#include <cstdio>
#include <atomic>
#include <ranges>
#include <algorithm>

#include <nxtc.h>
#include <minIni.h>
#include <zlib.h>

namespace sphaira::title {
namespace {

constexpr int THREAD_PRIO = PRIO_PREEMPTIVE;
constexpr int THREAD_CORE = 1;

struct ThreadData {
    ThreadData(bool title_cache);

    void Run();
    void Close();
    void Clear();
    void Forget(u64 app_id, bool fresh);

    void PushAsync(u64 id);
    auto GetAsync(u64 app_id) -> ThreadResultData*;
    auto Get(u64 app_id, bool* cached = nullptr) -> ThreadResultData*;

    auto IsRunning() const -> bool {
        return m_running;
    }

    auto IsTitleCacheEnabled() const {
        return m_title_cache;
    }

private:
    fs::FsNativeSd m_fs{};
    UEvent m_uevent{};
    Mutex m_mutex_id{};
    Mutex m_mutex_result{};
    bool m_title_cache{};

    // app_ids pushed to the queue, signal uevent when pushed.
    std::vector<u64> m_ids{};
    // control data pushed to the queue.
    std::vector<std::unique_ptr<ThreadResultData>> m_result{};
    // ids whose control data changed: the next load skips the title cache and refills it.
    std::vector<u64> m_fresh{};

    std::atomic_bool m_running{};
};

Mutex g_mutex{};
Thread g_thread{};
u32 g_ref_count{}; // guarded by g_mutex (Init/Exit)
std::unique_ptr<ThreadData> g_thread_data{};

// games installed since their control data was read. Not in ThreadData: an install does not need it running.
// ponytail: the list ends with the Hub, so a game that was updated and never looked at keeps its old cache entry.
Mutex g_stale_mutex{};
std::vector<u64> g_stale{};

struct NcmEntry {
    const NcmStorageId storage_id;
    NcmContentStorage cs{};
    NcmContentMetaDatabase db{};

    void Open() {
        if (R_FAILED(ncmOpenContentMetaDatabase(std::addressof(db), storage_id))) {
            log_write("\tncmOpenContentMetaDatabase() failed. storage_id: %u\n", storage_id);
        } else {
            log_write("\tncmOpenContentMetaDatabase() success. storage_id: %u\n", storage_id);
        }

        if (R_FAILED(ncmOpenContentStorage(std::addressof(cs), storage_id))) {
            log_write("\tncmOpenContentStorage() failed. storage_id: %u\n", storage_id);
        } else {
            log_write("\tncmOpenContentStorage() success. storage_id: %u\n", storage_id);
        }
    }

    void Close() {
        ncmContentMetaDatabaseClose(std::addressof(db));
        ncmContentStorageClose(std::addressof(cs));

        db = {};
        cs = {};
    }
};

constinit NcmEntry ncm_entries[] = {
    // on memory, will become invalid on the gamecard being inserted / removed.
    { NcmStorageId_GameCard },
    // normal (save), will remain valid.
    { NcmStorageId_BuiltInUser },
    { NcmStorageId_SdCard },
};

auto& GetNcmEntry(u8 storage_id) {
    auto it = std::ranges::find_if(ncm_entries, [storage_id](auto& e){
        return storage_id == e.storage_id;
    });

    if (it == std::end(ncm_entries)) {
        log_write("unable to find valid ncm entry: %u\n", storage_id);
        return ncm_entries[0];
    }

    return *it;
}


ThreadData::ThreadData(bool title_cache) : m_title_cache{title_cache} {
    ueventCreate(&m_uevent, true);
    mutexInit(&m_mutex_id);
    mutexInit(&m_mutex_result);
    m_running = true;
}

void ThreadData::Run() {
    TimeStamp ts{};
    bool cached{true};
    const auto waiter = waiterForUEvent(&m_uevent);

    while (IsRunning()) {
        const auto rc = waitSingle(waiter, 3e+9);

        // if we timed out, flush the cache and poll again.
        if (R_FAILED(rc)) {
            nxtcFlushCacheFile();
            continue;
        }

        if (!IsRunning()) {
            return;
        }

        // a transfer has the card saturated. loading control data now would hold
        // g_mutex across those slow reads, and the menu drawing underneath the
        // progress box waits on the same mutex in GetAsync() - which is what
        // makes the ui judder for the length of a move. leave the ids queued and
        // come back once the transfer is done.
        if (App::GetProgressActive()) {
            ueventSignal(&m_uevent);
            svcSleepThread(1e+8);
            continue;
        }

        std::vector<u64> ids;
        {
            SCOPED_MUTEX(&m_mutex_id);
            std::swap(ids, m_ids);
        }

        for (u64 i = 0; i < std::size(ids); i++) {
            if (!IsRunning()) {
                return;
            }

            // sleep after every other entry loaded.
            const auto elapsed = (s64)2e+6 - (s64)ts.GetNs();
            if (!cached && elapsed > 0) {
                svcSleepThread(elapsed);
            }

            // loads new entry into cache.
            std::ignore = Get(ids[i], &cached);
            ts.Update();
        }
    }
}

void ThreadData::Close() {
    m_running = false;
    ueventSignal(&m_uevent);
}

void ThreadData::Clear() {
    SCOPED_MUTEX(&m_mutex_id);
    SCOPED_MUTEX(&m_mutex_result);
    m_result.clear();
    nxtcWipeCache();
}

void ThreadData::Forget(u64 app_id, bool fresh) {
    SCOPED_MUTEX(&m_mutex_result);
    std::erase_if(m_result, [app_id](const auto& e){ return e->id == app_id; });
    if (fresh) {
        m_fresh.emplace_back(app_id);
    }
}

void ThreadData::PushAsync(u64 id) {
    SCOPED_MUTEX(&m_mutex_id);
    SCOPED_MUTEX(&m_mutex_result);

    {
        SCOPED_MUTEX(&g_stale_mutex);
        if (std::ranges::find(g_stale, id) != g_stale.end()) {
            std::erase_if(m_result, [id](const auto& e){ return e->id == id; });
        }
    }

    const auto it_id = std::ranges::find(m_ids, id);
    const auto it_result = std::ranges::find_if(m_result, [id](auto& e){
        return id == e->id;
    });

    if (it_id == m_ids.end() && it_result == m_result.end()) {
        m_ids.emplace_back(id);
        ueventSignal(&m_uevent);
    }
}

auto ThreadData::GetAsync(u64 app_id) -> ThreadResultData* {
    SCOPED_MUTEX(&m_mutex_result);

    for (s64 i = 0; i < std::size(m_result); i++) {
        if (app_id == m_result[i]->id) {
            return m_result[i].get();
        }
    }

    return {};
}

auto ThreadData::Get(u64 app_id, bool* cached) -> ThreadResultData* {
    // try and fetch from results first, before manually loading.
    if (auto data = GetAsync(app_id)) {
        if (cached) {
            *cached = true;
        }
        return data;
    }

    TimeStamp ts;
    auto result = std::make_unique<ThreadResultData>(app_id);
    result->status = NacpLoadStatus::Error;

#if DOCS_DEMO
    // demo games: names follow the UI language, so neither the title cache nor ncm (they have no contents).
    const bool demo_title = demo::FindTitle(app_id) != nullptr;
#else
    constexpr bool demo_title = false;
#endif

    bool fresh{};
    {
        SCOPED_MUTEX(&m_mutex_result);
        fresh = std::erase(m_fresh, app_id) > 0;
    }
    // a new version may have a new name and icon: past the caches, straight from its Control NCA.
    bool stale{};
    {
        SCOPED_MUTEX(&g_stale_mutex);
        stale = std::erase(g_stale, app_id) > 0;
    }
    auto data = demo_title || fresh || stale ? nullptr : nxtcGetApplicationMetadataEntryById(app_id);
    // a NACP v2 entry cached raw (deflated bytes, "E" for Zelda BotW): load it again.
    if (data && IsRawNacpName(data->name)) {
        nxtcFreeApplicationMetadata(&data);
        data = nullptr;
    }
    if (data) {
        log_write("[NXTC] loaded from cache time taken: %.2fs %zums %zuns\n", ts.GetSecondsD(), ts.GetMs(), ts.GetNs());
        ON_SCOPE_EXIT(nxtcFreeApplicationMetadata(&data));

        if (cached) {
            *cached = true;
        }

        result->status = NacpLoadStatus::Loaded;
        std::snprintf(result->lang.name, sizeof(result->lang.name), "%s", data->name);
        std::snprintf(result->lang.author, sizeof(result->lang.author), "%s", data->publisher);
        result->icon.resize(data->icon_size);
        std::memcpy(result->icon.data(), data->icon_data, result->icon.size());
    } else {
        if (cached) {
            *cached = false;
        }

        // a game the Hub just changed (Forget) is read through ns: the manual read of the
        // rewritten Control NCA gave the old icon (v0.14.428 on the console), ns gives the new one.
        bool manual_load = !fresh;
        u64 actual_size{};
        auto control = std::make_unique<NsApplicationControlData>();

        if (!fresh && !stale && hosversionBefore(20,0,0)) {
            TimeStamp ts;
            if (R_SUCCEEDED(nsGetApplicationControlData(NsApplicationControlSource_CacheOnly, app_id, control.get(), sizeof(NsApplicationControlData), &actual_size))) {
                manual_load = false;
                log_write("\t\t[ns control cache] time taken: %.2fs %zums\n", ts.GetSecondsD(), ts.GetMs());
            }
        }

        if (manual_load) {
            manual_load = !demo_title && R_SUCCEEDED(LoadControlManual(app_id, control->nacp, result.get()));
        }

        Result rc{};
        if (!manual_load) {
            TimeStamp ts;
            if (R_SUCCEEDED(rc = nsGetApplicationControlData(NsApplicationControlSource_Storage, app_id, control.get(), sizeof(NsApplicationControlData), &actual_size))) {
                log_write("\t\t[ns control storage] time taken: %.2fs %zums\n", ts.GetSecondsD(), ts.GetMs());
            } else if (!demo_title && R_SUCCEEDED(nsGetApplicationControlData(NsApplicationControlSource_CacheOnly, app_id, control.get(), sizeof(NsApplicationControlData), &actual_size))) {
                // a game card game with its card out: ns keeps the name and icon the home menu shows
                log_write("\t\t[ns control cache] %016lX after storage rc 0x%X\n", app_id, rc);
                rc = 0;
            }
            // the icon is actual_size - NACP: keep the size inside the buffer.
            actual_size = std::clamp<u64>(actual_size, sizeof(NacpStruct), sizeof(NsApplicationControlData));
        }

        if (R_FAILED(rc)) {
            FakeNacpEntry(result.get());
        } else {
            bool valid = true;
            NacpLanguageEntry* lang{};
            // ns can pick English on a console set to another language (zh-CN): take the entry for the
            // system language first, as the other lists do, and ask ns only when that name is empty.
            const bool has_lang = (R_SUCCEEDED(nacpGetLanguageEntry(&control->nacp, &lang)) && lang && lang->name[0])
                || (R_SUCCEEDED(nsGetApplicationDesiredLanguage(&control->nacp, &lang)) && lang);
            if (has_lang) {
                result->lang = *lang;

                // NACP v2 fallback: a name that is not text means the new compressed format (FW 20.0+)
                if (IsRawNacpName({result->lang.name, strnlen(result->lang.name, sizeof(result->lang.name))})) {
                    const auto* raw = reinterpret_cast<const u8*>(&control->nacp);
                    bool decoded = TryParseNacpV2(raw, sizeof(NacpStruct), result->lang.name, result->lang.author);
                    if (decoded) {
                        log_write("\t\t[nacp v2] decoded name: %s\n", result->lang.name);
                    } else {
                        log_write("\t\t[nacp v2] fallback failed, trying full raw nacp block\n");
                        // Try on full control block (name section may be in the trailing bytes after nacp)
                        const auto* raw_full = reinterpret_cast<const u8*>(control.get());
                        decoded = TryParseNacpV2(raw_full, actual_size, result->lang.name, result->lang.author);
                    }
                    if (decoded) {
#ifdef __SWITCH2__
                        control->nacp.titles_data_format = 0; // plain entries now: else the cache reads them as deflate
#endif
                    } else { // not a name at all: show the title id and keep the junk out of the cache
                        std::snprintf(result->lang.name, sizeof(result->lang.name), "%016lX", app_id); valid = false;
                    }
                }
            } else {
                FakeNacpEntry(result.get());
                valid = false;
            }

            if (!manual_load) {
                const auto jpeg_size = actual_size - sizeof(NacpStruct);
                result->icon.resize(jpeg_size);
                std::memcpy(result->icon.data(), control->icon, result->icon.size());
            }

            // add new entry to cache, if valid.
            if (valid && !demo_title) {
                // the cache picks its own language from the NACP (in v2 the raw one is junk): give it the entry
                // shown now, else the next start shows another name and save backups go to another folder.
                for (auto& entry : control->nacp.lang_data.lang) entry = result->lang;
                if (!nxtcAddEntry(app_id, &control->nacp, result->icon.size(), result->icon.data(), true)) {
                    log_write("[NXTC] %016lX not cached, icon %zu\n", app_id, result->icon.size());
                }
            }

            result->status = NacpLoadStatus::Loaded;
        }
    }

    // load override from sys-tweak.
    if (result->status == NacpLoadStatus::Loaded) {
        const auto tweak_path = GetContentsPath(app_id);
        if (m_fs.DirExists(tweak_path)) {
            log_write("[TITLE] found contents path: %s\n", tweak_path.s);

            std::vector<u8> icon;
            m_fs.read_entire_file(fs::AppendPath(tweak_path, "icon.jpg"), icon);

            struct Overrides {
                std::string name;
                std::string author;
            } overrides;

            static const auto cb = [](const mTCHAR *Section, const mTCHAR *Key, const mTCHAR *Value, void *UserData) -> int {
                auto e = static_cast<Overrides*>(UserData);

                if (!std::strcmp(Section, "override_nacp")) {
                    if (!std::strcmp(Key, "name")) {
                        e->name = Value;
                    } else if (!std::strcmp(Key, "author")) {
                        e->author = Value;
                    }
                }

                return 1;
            };

            ini_browse(cb, &overrides, fs::AppendPath(tweak_path, "config.ini"));

            if (!icon.empty() && icon.size() < sizeof(NsApplicationControlData::icon)) {
                log_write("[TITLE] overriding icon: %zu -> %zu\n", result->icon.size(), icon.size());
                result->icon = icon;
            }

            if (!overrides.name.empty() && overrides.name.length() < sizeof(result->lang.name)) {
                log_write("[TITLE] overriding name: %s -> %s\n", result->lang.name, overrides.name.c_str());
                std::snprintf(result->lang.name, sizeof(result->lang.name), "%s", overrides.name.c_str());
            }

            if (!overrides.author.empty() && overrides.author.length() < sizeof(result->lang.author)) {
                log_write("[TITLE] overriding author: %s -> %s\n", result->lang.author, overrides.author.c_str());
                std::snprintf(result->lang.author, sizeof(result->lang.author), "%s", overrides.author.c_str());
            }
        }
    }

    SCOPED_MUTEX(&m_mutex_result);
    return m_result.emplace_back(std::move(result)).get();
}

void ThreadFunc(void* user) {
    auto data = static_cast<ThreadData*>(user);

    if (data->IsTitleCacheEnabled() && !nxtcInitialize()) {
        log_write("[NXTC] failed to init cache\n");
    }
    ON_SCOPE_EXIT(nxtcExit());

    while (data->IsRunning()) {
        data->Run();
    }
}

} // namespace

// starts background thread.
Result Init() {
    SCOPED_MUTEX(&g_mutex);

    if (!g_ref_count) {
        R_TRY(nsInitialize());
        R_TRY(ncmInitialize());

        for (auto& e : ncm_entries) {
            e.Open();
        }

        g_thread_data = std::make_unique<ThreadData>(true);
        R_TRY(threadCreate(&g_thread, ThreadFunc, g_thread_data.get(), nullptr, 1024*32, THREAD_PRIO, THREAD_CORE));
        svcSetThreadCoreMask(g_thread.handle, THREAD_CORE, THREAD_AFFINITY_DEFAULT(THREAD_CORE));
        if (const auto rc = threadStart(&g_thread); R_FAILED(rc)) {
            threadClose(&g_thread);
            return rc;
        }
    }

    g_ref_count++;
    R_SUCCEED();
}

void Exit() {
    SCOPED_MUTEX(&g_mutex);

    if (!g_ref_count) {
        return;
    }

    g_ref_count--;
    if (!g_ref_count) {
        g_thread_data->Close();

        threadWaitForExit(&g_thread);
        threadClose(&g_thread);
        g_thread_data.reset();

        for (auto& e : ncm_entries) {
            e.Close();
        }

        nsExit();
        ncmExit();
    }
}

void Clear() {
    SCOPED_MUTEX(&g_mutex);
    if (g_thread_data) {
        g_thread_data->Clear();
    }
}

void PushAsync(u64 app_id) {
    SCOPED_MUTEX(&g_mutex);
    if (g_thread_data) {
        g_thread_data->PushAsync(app_id);
    }
}

auto GetAsync(u64 app_id) -> ThreadResultData* {
    SCOPED_MUTEX(&g_mutex);
    if (g_thread_data) {
        return g_thread_data->GetAsync(app_id);
    }
    return {};
}

void Forget(u64 app_id, bool fresh) {
    SCOPED_MUTEX(&g_mutex);
    if (g_thread_data) {
        g_thread_data->Forget(app_id, fresh);
    }
}

void NoteInstalled(u64 app_id) {
    SCOPED_MUTEX(&g_stale_mutex);
    if (std::ranges::find(g_stale, app_id) == g_stale.end()) {
        g_stale.emplace_back(app_id);
    }
}

void ReopenGameCard() {
    SCOPED_MUTEX(&g_mutex); // the loader thread reads the card under this mutex
    if (g_ref_count) {
        auto& e = GetNcmEntry(NcmStorageId_GameCard);
        e.Close();
        e.Open();
    }
}

auto Get(u64 app_id, bool* cached) -> ThreadResultData* {
    SCOPED_MUTEX(&g_mutex);
    if (g_thread_data) {
        return g_thread_data->Get(app_id, cached);
    }
    return {};
}

auto GetNcmCs(u8 storage_id) -> NcmContentStorage& {
    return GetNcmEntry(storage_id).cs;
}

auto GetNcmDb(u8 storage_id) -> NcmContentMetaDatabase& {
    return GetNcmEntry(storage_id).db;
}

Result GetMetaEntries(u64 id, MetaEntries& out, u32 flags) {
#ifdef __SWITCH2__
    // ns refuses the content status on Switch 2 (InvalidArgument); ncm lists the same records:
    // every meta (base, update, DLC) whose application id is this game, on each storage.
    for (const u8 storage : {NcmStorageId_GameCard, NcmStorageId_BuiltInUser, NcmStorageId_SdCard}) {
        NcmContentMetaKey keys[64];
        s32 total{}, written{};
        if (R_FAILED(ncmContentMetaDatabaseList(&GetNcmDb(storage), &total, &written, keys, std::size(keys),
                NcmContentMetaType_Unknown, id, 0, UINT64_MAX, NcmContentInstallType_Full))) {
            continue; // no game card, or the storage is not there
        }
        for (s32 i = 0; i < written; i++) {
            NsApplicationContentMetaStatus status{};
            status.meta_type = keys[i].type;
            status.storageID = storage;
            status.version = keys[i].version;
            status.application_id = keys[i].id;
            if (flags & ContentMetaTypeToContentFlag(status.meta_type)) {
                out.emplace_back(status);
            }
        }
    }
    R_SUCCEED();
#endif
    for (s32 i = 0; ; i++) {
        s32 count;
        NsApplicationContentMetaStatus status;
        R_TRY(nsListApplicationContentMetaStatus(id, i, &status, 1, &count));

        if (!count) {
            break;
        }

        if (flags & ContentMetaTypeToContentFlag(status.meta_type)) {
            out.emplace_back(status);
        }
    }

    R_SUCCEED();
}

Result ForEachApplicationRecord(const std::function<void(std::span<const NsApplicationRecord>)>& callback) {
    constexpr s32 ENTRY_CHUNK_COUNT = 1000;
    std::vector<NsApplicationRecord> records(ENTRY_CHUNK_COUNT);
    s32 offset{};

    // only some menus hold an ns session open: without one the list fails with "invalid handle".
    R_TRY(nsInitialize());
    ON_SCOPE_EXIT(nsExit());

    while (true) {
        s32 count{};
        if (const auto rc = nsListApplicationRecord(records.data(), records.size(), offset, &count); R_FAILED(rc)) {
            log_write("failed to list application records at offset: %d\n", offset);
            return rc;
        }

        // finished parsing all entries.
        if (!count) {
            R_SUCCEED();
        }

        callback(std::span(records.data(), count));
        offset += count;
    }
}

Result GetControlPathFromStatus(const NsApplicationContentMetaStatus& status, u64* out_program_id, fs::FsPath* out_path) {
    const auto& ee = status;
    if (ee.storageID != NcmStorageId_SdCard && ee.storageID != NcmStorageId_BuiltInUser && ee.storageID != NcmStorageId_GameCard) {
        return 0x1;
    }

    return GetControlPath(&GetNcmDb(ee.storageID), &GetNcmCs(ee.storageID), ee.application_id, out_program_id, out_path);
}

Result GetControlPath(NcmContentMetaDatabase* db, NcmContentStorage* cs, u64 id, u64* out_program_id, fs::FsPath* out_path) {
    NcmContentMetaKey key;
    R_TRY(ncmContentMetaDatabaseGetLatestContentMetaKey(db, &key, id));

    // Switch 2 fs rejects the All mask: pass the content's own attributes.
    std::vector<NcmContentInfo> infos;
    R_TRY(ncm::GetContentInfos(db, &key, infos));
    const auto it = std::find_if(infos.begin(), infos.end(), [](const auto& e) { return e.content_type == NcmContentType_Control; });
    R_UNLESS(it != infos.end(), Result_YatiNcaNotFound);
    const auto content_id = it->content_id;

    R_TRY(ncmContentStorageGetProgramId(cs, out_program_id, &content_id, static_cast<FsContentAttributes>(it->attr & FsContentAttributes_All)));

    R_TRY(ncmContentStorageGetPath(cs, out_path->s, sizeof(*out_path), &content_id));
    R_SUCCEED();
}

// taken from nxdumptool.
void utilsReplaceIllegalCharacters(char *str, bool ascii_only)
{
    static const char g_illegalFileSystemChars[] = "\\/:*?\"<>|";

    size_t str_size = 0, cur_pos = 0;

    if (!str || !(str_size = strlen(str))) return;

    u8 *ptr1 = (u8*)str, *ptr2 = ptr1;
    ssize_t units = 0;
    u32 code = 0;
    bool repl = false;

    while(cur_pos < str_size)
    {
        units = decode_utf8(&code, ptr1);
        if (units < 0) break;

        if (code < 0x20 || (!ascii_only && code == 0x7F) || (ascii_only && code >= 0x7F) || \
            (units == 1 && memchr(g_illegalFileSystemChars, (int)code, std::size(g_illegalFileSystemChars))))
        {
            if (!repl)
            {
                *ptr2++ = '_';
                repl = true;
            }
        } else {
            if (ptr2 != ptr1) memmove(ptr2, ptr1, (size_t)units);
            ptr2 += units;
            repl = false;
        }

        ptr1 += units;
        cur_pos += (size_t)units;
    }

    *ptr2 = '\0';
}

auto GetContentsPath(u64 app_id) -> fs::FsPath {
    fs::FsPath path;
#ifdef __SWITCH2__
    std::snprintf(path, sizeof(path), "/kaihen/contents/%016lx", app_id); // kaiHEN LayeredFS root; it writes the id in lower case
#else
    std::snprintf(path, sizeof(path), "/atmosphere/contents/%016lX", app_id);
#endif
    return path;
}

} // namespace sphaira::title
