#include "download_parallel.hpp"
#include "download_internal.hpp"
#include "download_segments.hpp"
#include "net.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <memory>

namespace sphaira::curl {
namespace {

using namespace segments;

constexpr size_t WRITE_BUFFER = 256 * 1024; // gathered per connection, so the SD card gets few, big writes
constexpr size_t CURL_BUFFER = 128 * 1024;
constexpr int SEGMENT_ATTEMPTS = 6;
constexpr u64 WORKER_STACK = 256 * 1024;
constexpr u64 THROTTLE_COOLDOWN_NS = 5'000'000'000ull;
constexpr u64 STALL_NS = 300'000'000'000ull; // no byte for 5 minutes: the run is dropped and started again
constexpr u64 SLOW_WINDOW_NS = 10'000'000'000ull; // a connection is judged over this long ...
constexpr int SLOW_RESTARTS = 3;                  // per segment; after that it just runs on
constexpr int MAX_IDLE_ROUNDS = 3;           // runs in a row without a new finished segment, then the file is given up

struct Shared {
    std::string url;
    Plan plan;
    std::vector<bool> done; // finished before this run; read only while the workers run
    fs::File file;
    fs::File map;
    s64 map_off{};
    Mutex mutex{}; // guards the writes to `file` and `map`
    std::atomic<u32> next{0};
    std::atomic<u32> finished{0}; // segments complete, those of an earlier run included
    std::atomic<int> allowed{CONNECTIONS}; // workers with a higher index stop when the server pushes back
    std::atomic<int> running{0};
    std::atomic<s64> got{0};
    std::atomic<u64> throttled_at{0};
    std::atomic<u32> slow_restarts{0};
    std::atomic<s64> slow_rate{SlowRate(0)}; // bytes a second under which a connection is opened again; follows the run's own speed
    std::atomic<long> code{0};
    std::atomic_bool stop{false};
    std::atomic_bool failed{false};
    std::atomic_bool disk_error{false};
    std::atomic_bool unsupported{false};
    std::atomic_bool fatal{false}; // the server refuses the file (403, 404 ...): a new run would not help
};

struct Segment {
    Shared* sh;
    CURL* curl;
    u64 pos;  // the next byte of the file to write
    u64 end;  // exclusive
    std::vector<u8> buf;
    bool checked{};
    long bad_status{};
    u64 window_at{};        // start of the speed window, ns
    curl_off_t window_dl{}; // bytes of this transfer at its start
    bool slow{};            // the transfer was cut because it is slow
    int restarts{};
};

auto Flush(Segment& s) -> bool {
    if (s.buf.empty()) {
        return true;
    }
    // the last write of a segment is flushed: the map only says "finished" after that
    const bool last = s.pos + s.buf.size() >= s.end;
    mutexLock(&s.sh->mutex);
    const auto rc = s.sh->file.Write(s.pos, s.buf.data(), s.buf.size(), last ? FsWriteOption_Flush : FsWriteOption_None);
    mutexUnlock(&s.sh->mutex);
    if (R_FAILED(rc)) {
        log_write("[PARALLEL] write at %llu failed: 0x%X\n", static_cast<unsigned long long>(s.pos), rc);
        s.sh->disk_error = true;
        return false;
    }
    s.pos += s.buf.size();
    s.buf.clear();
    return true;
}

auto WriteCallback(void* data, size_t size, size_t count, void* user) -> size_t {
    auto& s = *static_cast<Segment*>(user);
    const size_t len = size * count;
    if (!g_running || s.sh->stop) {
        return 0;
    }

    // a server that ignores Range answers 200 with the whole file: it must not be written at this offset
    if (!s.checked) {
        s.checked = true;
        long code{};
        curl_easy_getinfo(s.curl, CURLINFO_RESPONSE_CODE, &code);
        s.sh->code = code;
        if (code != 206) {
            s.bad_status = code;
            return 0;
        }
    }

    const auto take = static_cast<size_t>(std::min<u64>(len, s.end - (s.pos + s.buf.size())));
    const auto bytes = static_cast<const u8*>(data);
    s.buf.insert(s.buf.end(), bytes, bytes + take);
    s.sh->got += take;
    if (s.buf.size() >= WRITE_BUFFER || s.pos + s.buf.size() >= s.end) {
        if (!Flush(s)) {
            return 0;
        }
    }
    return len;
}

auto XferCallback(void* user, curl_off_t, curl_off_t dlnow, curl_off_t, curl_off_t) -> int {
    auto& s = *static_cast<Segment*>(user);
    if (!g_running || s.sh->stop) {
        return 1;
    }
    const u64 now = armTicksToNs(armGetSystemTick());
    // the window starts with the first byte (connect, TLS and the redirect are not "slow"), and again when the byte count restarts
    if (dlnow <= 0 || dlnow < s.window_dl) {
        s.window_at = now;
        s.window_dl = dlnow;
        return 0;
    }
    if (now - s.window_at >= SLOW_WINDOW_NS) {
        if (s.restarts < SLOW_RESTARTS && (dlnow - s.window_dl) * 1'000'000'000ll / static_cast<curl_off_t>(now - s.window_at) < s.sh->slow_rate.load()) { // below its share of the link: another node may be faster
            s.slow = true;
            return 1;
        }
        s.window_at = now;
        s.window_dl = dlnow;
    }
    return 0;
}

// sleeps in short steps, so a cancel is not held up
void Pause(Shared& sh, u64 ns) {
    for (u64 slept = 0; slept < ns && !sh.stop && g_running; slept += 100'000'000ull) {
        svcSleepThread(100'000'000ull);
    }
}

// the server pushes back (429 / 503): fewer connections from now on, at most one step in a while
void Throttle(Shared& sh) {
    const u64 now = armTicksToNs(armGetSystemTick());
    auto last = sh.throttled_at.load();
    if (last && now - last < THROTTLE_COOLDOWN_NS) {
        return;
    }
    sh.throttled_at = now;
    const int cut = std::max(1, sh.allowed.load() / 2);
    sh.allowed = cut;
    log_write("[PARALLEL] server pushes back, %d connections now\n", cut);
}

auto MarkDone(Shared& sh, u32 i) -> bool {
    mutexLock(&sh.mutex);
    const auto rc = sh.map.Write(sh.map_off, &i, sizeof(i), FsWriteOption_Flush);
    if (R_SUCCEEDED(rc)) {
        sh.map_off += sizeof(i);
    }
    mutexUnlock(&sh.mutex);
    if (R_FAILED(rc)) {
        log_write("[PARALLEL] map write failed: 0x%X\n", rc);
        sh.disk_error = true;
        return false;
    }
    sh.finished++;
    return true;
}

// one segment, over the connection `curl` holds open; a failed try goes on from the last byte written.
// `target` is where the requests go: the address of the file first, then the node it redirected to (no
// redirect round trip for each segment); any failure sends it back to the address of the file.
auto FetchSegment(Shared& sh, CURL* curl, std::string& target, u32 i) -> bool {
    Segment s{&sh, curl, sh.plan.Begin(i), sh.plan.End(i)};
    s.buf.reserve(WRITE_BUFFER + CURL_BUFFER);

    for (int attempt = 1; attempt <= SEGMENT_ATTEMPTS; attempt++) {
        if (sh.stop || !g_running) {
            return false;
        }
        char range[48];
        std::snprintf(range, sizeof(range), "%llu-%llu", static_cast<unsigned long long>(s.pos), static_cast<unsigned long long>(s.end - 1));
        s.checked = false;
        s.bad_status = 0;
        s.slow = false;
        s.window_at = armTicksToNs(armGetSystemTick());
        s.window_dl = 0;
        curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &s);
        curl_easy_setopt(curl, CURLOPT_URL, target.c_str());
        curl_easy_setopt(curl, CURLOPT_RANGE, range);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &s);
        const auto res = curl_easy_perform(curl);
        long http = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http);

        if (!Flush(s)) { // what arrived before an error is kept; a disk error ends it all
            return false;
        }
        if (s.pos == s.end) { // all of it is here, whatever the transfer said at its end
            char* effective = nullptr;
            if (res == CURLE_OK && curl_easy_getinfo(curl, CURLINFO_EFFECTIVE_URL, &effective) == CURLE_OK && effective && *effective) {
                target = effective;
            }
            return MarkDone(sh, i);
        }
        target = sh.url;
        if (sh.stop || !g_running) {
            return false;
        }
        if (s.slow) { // not a failure: the same bytes are asked again, over a new connection and a new redirect
            s.restarts++;
            if (sh.slow_restarts++ < 10) {
                log_write("[PARALLEL] segment %u is slow, opened again (%d of %d), at %llu of %llu\n", i, s.restarts, SLOW_RESTARTS,
                    static_cast<unsigned long long>(s.pos), static_cast<unsigned long long>(s.end));
            }
            attempt--;
            continue;
        }
        if (s.bad_status >= 200 && s.bad_status < 300) { // 200: Range is ignored
            sh.unsupported = true;
            return false;
        }
        if (http) {
            sh.code = http;
        }
        log_write("[PARALLEL] segment %u attempt %d: %s, http %ld, at %llu of %llu\n", i, attempt, curl_easy_strerror(res), http,
            static_cast<unsigned long long>(s.pos), static_cast<unsigned long long>(s.end));

        if (http == 429 || http == 503) {
            Throttle(sh);
            Pause(sh, 2'000'000'000ull * attempt);
        } else if (http >= 400 && http < 500 && http != 408) { // gone, refused: trying again will not help
            sh.fatal = true;
            break;
        } else {
            Pause(sh, 1'000'000'000ull * attempt);
        }
    }
    sh.failed = true;
    return false;
}

struct Worker {
    Shared* sh;
    int index;
    Thread thread{};
};

void WorkerMain(void* arg) {
    auto& w = *static_cast<Worker*>(arg);
    auto& sh = *w.sh;

    if (const auto curl = curl_easy_init()) {
        std::string target = sh.url;
        curl_easy_setopt(curl, CURLOPT_USERAGENT, APP_USER_AGENT);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
        curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
        curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1); // one TCP connection per worker
        curl_easy_setopt(curl, CURLOPT_BUFFERSIZE, (long)CURL_BUFFER);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 20L);
        curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1024L); // a stalled connection is dropped and tried again
        curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, XferCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);

        while (!sh.stop && g_running && !sh.failed && !sh.unsupported && !sh.disk_error && w.index < sh.allowed) {
            const u32 i = sh.next.fetch_add(1);
            if (i >= sh.plan.Count()) {
                break;
            }
            if (!sh.done[i] && !FetchSegment(sh, curl, target, i)) {
                break;
            }
        }
        curl_easy_cleanup(curl);
    } else {
        sh.failed = true;
    }
    sh.running--;
}

auto ReadMap(fs::FsNativeSd& fs, const fs::FsPath& map_path, const Plan& plan) -> Map {
    fs::File f;
    s64 len = 0;
    if (R_FAILED(fs.OpenFile(map_path, FsOpenMode_Read, &f)) || R_FAILED(f.GetSize(&len)) || len < static_cast<s64>(MAP_HEADER) || len > 64LL * 1024 * 1024) {
        return {};
    }
    std::vector<u8> data(static_cast<size_t>(len));
    u64 got = 0;
    if (R_FAILED(f.Read(0, data.data(), data.size(), FsReadOption_None, &got)) || got != data.size()) {
        return {};
    }
    return ParseMap(data.data(), data.size(), plan);
}

// opens the part file and its map: an earlier run of the same file is taken up, anything else starts clean
auto Prepare(fs::FsNativeSd& fs, Shared& sh, const fs::FsPath& path, const fs::FsPath& map_path) -> bool {
    s64 have = -1;
    {
        fs::File f;
        if (R_SUCCEEDED(fs.OpenFile(path, FsOpenMode_Read, &f))) {
            f.GetSize(&have);
        }
    }
    Map m;
    if (have == static_cast<s64>(sh.plan.size)) {
        m = ReadMap(fs, map_path, sh.plan);
    }

    if (m.valid) {
        sh.done = std::move(m.done);
        sh.map_off = static_cast<s64>(m.bytes);
        sh.got = static_cast<s64>(DoneBytes(sh.done, sh.plan));
        for (const bool d : sh.done) {
            sh.finished += d ? 1 : 0;
        }
        log_write("[PARALLEL] goes on: %u of %u segments are there\n", sh.finished.load(), sh.plan.Count());
    } else {
        fs.DeleteFile(path);
        fs.DeleteFile(map_path);
        sh.done.assign(sh.plan.Count(), false);
        fs.CreateDirectoryRecursivelyWithPath(path);
        for (const auto& p : {path, map_path}) {
            if (const auto rc = fs.CreateFile(p, 0, 0); R_FAILED(rc) && rc != FsError_PathAlreadyExists) {
                log_write("[PARALLEL] cannot create %s: 0x%X\n", p.s, rc);
                return false;
            }
        }
    }

    constexpr u32 mode = FsOpenMode_Write | FsOpenMode_Append;
    if (R_FAILED(fs.OpenFile(path, mode, &sh.file)) || R_FAILED(fs.OpenFile(map_path, mode, &sh.map))) {
        return false;
    }
    if (!m.valid) {
        const auto head = MapHeader(sh.plan);
        if (R_FAILED(sh.file.SetSize(static_cast<s64>(sh.plan.size))) || R_FAILED(sh.map.Write(0, head.data(), head.size(), FsWriteOption_Flush))) {
            log_write("[PARALLEL] cannot reserve %llu bytes\n", static_cast<unsigned long long>(sh.plan.size));
            return false;
        }
        sh.map_off = static_cast<s64>(head.size());
    }
    return true;
}

// one run of the workers over what is left of the file. `retry` says a new run is worth it (the network failed or stalled,
// nothing is wrong with the file or the card); `finished` is how many segments are complete at the end.
auto RunRound(const std::string& url, const Path& path, s64 size, const OnProgress& on_progress, bool& retry, u32& finished) -> ParallelResult {
    if (!g_running || size <= 0) {
        return {};
    }
    App::SetAutoSleepDisabled(true);
    ON_SCOPE_EXIT(App::SetAutoSleepDisabled(false));

    fs::FsNativeSd fs;
    if (R_FAILED(fs.GetFsOpenResult())) {
        return {};
    }

    const fs::FsPath map_path{std::string{path.s} + ".map"};
    auto sh = std::make_unique<Shared>();
    sh->url = EncodeUrl(url);
    sh->plan = Plan{static_cast<u64>(size)};
    if (!Prepare(fs, *sh, path, map_path)) {
        return {};
    }

    const auto started = armGetSystemTick();
    const s64 resumed_bytes = sh->got.load();
    // the work left, spread over at most CONNECTIONS workers
    const auto left = static_cast<int>(sh->plan.Count() - sh->finished.load());
    const int count = std::clamp(left, 0, CONNECTIONS);
    std::vector<std::unique_ptr<Worker>> workers;
    for (int i = 0; i < count; i++) {
        auto w = std::make_unique<Worker>(Worker{sh.get(), i});
        sh->running++;
        if (R_FAILED(threadCreate(&w->thread, WorkerMain, w.get(), nullptr, WORKER_STACK, THREAD_PRIO, THREAD_CORE))) {
            sh->running--;
            break;
        }
        threadStart(&w->thread);
        workers.push_back(std::move(w));
    }
    if (workers.empty() && left > 0) {
        return {};
    }
    log_write("[PARALLEL] %s: %d connections, %d segments to fetch\n", path.s, static_cast<int>(workers.size()), left);

    bool cancelled = false;
    s64 last_got = sh->got.load();
    auto last_move = armGetSystemTick();
    auto last_note = last_move;
    s64 note_got = last_got;
    auto last_rate = last_move;
    s64 rate_got = last_got;
    while (sh->running.load() > 0) {
        svcSleepThread(100'000'000ull);
        const auto now = armGetSystemTick();
        // the normal speed of a connection is what this run's connections reach on average; below half of it one is slow
        if (const u64 span = armTicksToNs(now - last_rate); span >= SLOW_WINDOW_NS) {
            const s64 got = sh->got.load();
            if (const int live = sh->running.load(); live > 0) {
                const auto each = static_cast<u64>(static_cast<double>(got - rate_got) / (static_cast<double>(span) / 1e9)) / static_cast<u64>(live);
                sh->slow_rate = SlowRate(each);
            }
            last_rate = now;
            rate_got = got;
        }
        // every 30 s: how many workers live and how fast, so a slow run leaves its cause in the log
        if (const u64 span = armTicksToNs(now - last_note); span >= 30'000'000'000ull) {
            const s64 got = sh->got.load();
            const auto link = net::GetLinkStatus();
            log_write("[PARALLEL] %.2f MiB/s, %d workers alive of %d allowed, %d of %d segments, %u slow restarts, %s signal %u of 3, slow limit %lld KiB/s\n",
                static_cast<double>(got - note_got) / 1048576.0 / (static_cast<double>(span) / 1e9),
                sh->running.load(), sh->allowed.load(), static_cast<int>(sh->finished.load()), static_cast<int>(sh->plan.Count()), sh->slow_restarts.load(),
                link.type == NifmInternetConnectionType_WiFi ? "wifi" : "wired", link.strength, static_cast<long long>(sh->slow_rate.load() / 1024));
            last_note = now;
            note_got = got;
        }
        if (const auto got = sh->got.load(); got != last_got) {
            last_got = got;
            last_move = now;
        } else if (!sh->stop && armTicksToNs(now - last_move) >= STALL_NS) {
            log_write("[PARALLEL] no byte for %llu s: the run is stopped and starts again\n", static_cast<unsigned long long>(STALL_NS / 1'000'000'000ull));
            sh->stop = true;
        }
        if (!sh->stop && (!g_running || (on_progress && !on_progress(size, sh->got.load(), sh->running.load(), 0)))) { // 3rd value: connections alive, for the box
            cancelled = true;
            sh->stop = true;
        }
    }
    for (auto& w : workers) {
        threadWaitForExit(&w->thread);
        threadClose(&w->thread);
    }
    sh->file.Close();
    sh->map.Close();

    ParallelResult result{ParallelStatus::Failed, sh->code.load()};
    if (sh->finished.load() == sh->plan.Count() && !sh->disk_error) {
        result.status = ParallelStatus::Done; // the map stays: the caller deletes it once the file is in place
    } else if (sh->unsupported) {
        result.status = ParallelStatus::Unsupported;
    } else if (cancelled && !sh->failed && !sh->disk_error) {
        result.status = ParallelStatus::Cancelled;
    }
    // with no finished segment there is nothing to go on from: no full-size empty file is left on the card
    if (result.status != ParallelStatus::Done && (result.status == ParallelStatus::Unsupported || sh->finished.load() == 0)) {
        fs.DeleteFile(path);
        fs.DeleteFile(map_path);
    }
    finished = sh->finished.load();
    retry = result.status == ParallelStatus::Failed && g_running && !sh->disk_error && !sh->fatal;
    const double secs = std::max(0.001, static_cast<double>(armTicksToNs(armGetSystemTick() - started)) / 1e9);
    log_write("[PARALLEL] %s: status %d, %u of %u segments, http %ld, %.1f MiB in %.0f s = %.2f MiB/s\n", path.s, static_cast<int>(result.status),
        sh->finished.load(), sh->plan.Count(), result.code, (sh->got.load() - resumed_bytes) / 1048576.0, secs, (sh->got.load() - resumed_bytes) / 1048576.0 / secs);
    return result;
}

} // namespace

auto ToFileParallel(const std::string& url, const Path& path, s64 size, const OnProgress& on_progress) -> ParallelResult {
    u32 before = 0;
    int idle = 0; // runs in a row that finished no new segment
    for (;;) {
        bool retry = false;
        u32 finished = 0;
        const auto result = RunRound(url, path, size, on_progress, retry, finished);
        idle = finished > before ? 0 : idle + 1;
        before = finished;
        if (!retry || idle >= MAX_IDLE_ROUNDS) {
            if (result.status == ParallelStatus::Failed) {
                net::NotifyIfWifiOff();
            }
            return result;
        }
        // a run that failed or stalled starts again; the finished segments are on the card, so it goes on from them
        log_write("[PARALLEL] %s: starts again after %u finished segments\n", path.s, finished);
        for (int i = 0; i < 50; i++) { // 5 s, while a cancel is still heard
            svcSleepThread(100'000'000ull);
            if (!g_running || (on_progress && !on_progress(size, static_cast<s64>(std::min<u64>(static_cast<u64>(size), finished * SEGMENT_SIZE)), 0, 0))) {
                return {ParallelStatus::Cancelled, result.code};
            }
        }
    }
}

} // namespace sphaira::curl
