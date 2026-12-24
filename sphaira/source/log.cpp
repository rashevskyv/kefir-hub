#include "log.hpp"
#include "log_redact.hpp"
#include "app_paths.hpp"
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <string>
#include <string_view>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <mutex>
#include <switch.h>

#if sphaira_USE_LOG
namespace {

const auto& logpath = sphaira::paths::LOG;
constexpr auto& errorpath = sphaira::paths::ERROR_LOG;

// the error log is append-only across launches (unlike log.txt, which is
// truncated on every start) so a failure can still be read after a reboot.
// Rolled over once it gets big rather than growing without bound.
constexpr off_t MAX_ERROR_LOG_BYTES = 256u * 1024u;

int nxlink_socket = -1;
bool g_file_open{}; // guarded by mutex
bool g_prev_unclean{}; // guarded by mutex; the log before this session never reached "closing log"
std::mutex mutex{};
// Held from "take the buffer" to "write done" by every flusher, so batches reach the file in order and a
// log_flush() sees the lines a flush thread has taken but not written yet. Order: g_io, then mutex.
// log_write only takes `mutex`, so it never waits for an SD write (see the try_lock in log_write_arg_internal).
std::mutex g_io{};

// true when the log at `path` is from a session that never ended: it has content,
// and its last 256 bytes lack the "closing log" line the normal exit writes.
bool log_is_unclean(const char* path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return false;
    }
    char tail[256];
    ssize_t n = 0;
    const off_t size = lseek(fd, 0, SEEK_END);
    if (size >= 0 && lseek(fd, size > (off_t)sizeof(tail) ? size - (off_t)sizeof(tail) : 0, SEEK_SET) >= 0) {
        n = read(fd, tail, sizeof(tail));
    }
    close(fd);
    return n > 0 && std::string_view(tail, (size_t)n).find("closing log") == std::string_view::npos;
}

// Static zero-heap-allocation asynchronous logging buffer.
// Avoids malloc/realloc/free churn from background threads during graphics/game loading.
constexpr size_t STATIC_LOG_CAPACITY = 64u * 1024u;
char g_buffer_data[STATIC_LOG_CAPACITY];
size_t g_buffer_len{}; // guarded by mutex
char g_flush_batch[STATIC_LOG_CAPACITY]; // guarded by g_io

Thread g_flush_thread{};
bool g_thread_running{}; // guarded by mutex
bool g_thread_stop{}; // guarded by mutex (read by the flush thread under it)

// flush interval. short enough that a crash loses little, long enough that
// writes are well batched.
constexpr u64 FLUSH_INTERVAL_NS = 100'000'000ULL;

// performs the actual io. must be called WITHOUT the mutex held so the sd/socket
// write never blocks log_write(). the open flags are snapshotted by the caller.
void do_flush(const char* data, size_t size, bool file_open, int sock) {
    if (!data || size == 0) {
        return;
    }
    if (file_open) {
        int fd = open(logpath.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0666);
        if (fd >= 0) {
            write(fd, data, size);
            close(fd);
            fsdevCommitDevice("sdmc");
        }
    }
    if (sock >= 0) {
        send(sock, data, size, 0);
    }
}

// writes everything buffered now. Safe from any thread; waits for a write that is already running.
void flush_pending() {
    std::scoped_lock io{g_io};
    size_t batch_len = 0;
    bool file_open;
    int sock;
    {
        std::scoped_lock lock{mutex};
        if (g_buffer_len > 0) {
            std::memcpy(g_flush_batch, g_buffer_data, g_buffer_len);
            batch_len = g_buffer_len;
            g_buffer_len = 0;
        }
        file_open = g_file_open;
        sock = nxlink_socket;
    }
    do_flush(g_flush_batch, batch_len, file_open, sock);
}

void flush_thread_func(void*) {
    for (;;) {
        svcSleepThread(FLUSH_INTERVAL_NS);

        // read before the flush: a stop requested now still gets one flush of everything written before it
        bool stop;
        {
            std::scoped_lock lock{mutex};
            stop = g_thread_stop;
        }

        flush_pending();

        if (stop) {
            break;
        }
    }
}

// caller must hold `mutex`. starts the flush thread if it isn't already up.
void ensure_thread_started() {
    if (g_thread_running) {
        return;
    }
    g_thread_stop = false;
    if (R_SUCCEEDED(threadCreate(&g_flush_thread, flush_thread_func, nullptr, nullptr, 0x8000, 0x3B, -2))) {
        if (R_SUCCEEDED(threadStart(&g_flush_thread))) {
            g_thread_running = true;
        } else {
            threadClose(&g_flush_thread);
        }
    }
}

// stops and joins the flush thread. its final iteration flushes any pending
// bytes while the consumers are still marked open. caller must NOT hold `mutex`.
void stop_thread() {
    {
        std::scoped_lock lock{mutex};
        if (!g_thread_running) {
            return;
        }
        g_thread_stop = true;
    }
    threadWaitForExit(&g_flush_thread);
    threadClose(&g_flush_thread);
    std::scoped_lock lock{mutex};
    g_thread_running = false;
}

// caller must hold `mutex`.
void log_write_arg_internal(const char* s, std::va_list* v) {
    const auto t = std::time(nullptr);
    struct tm tm{};
    localtime_r(&t, &tm);

    char buf[512];
    buf[0] = '\0';
    // wall time has whole seconds only; the uptime in ms gives the gaps between lines.
    const auto up_ms = armTicksToNs(armGetSystemTick()) / 1000000;
    const auto len = std::snprintf(buf, sizeof(buf), "[%02u:%02u:%02u %llu.%03llu] -> ", tm.tm_hour, tm.tm_min, tm.tm_sec,
        (unsigned long long)(up_ms / 1000), (unsigned long long)(up_ms % 1000));
    if (len > 0 && (size_t)len < sizeof(buf)) {
        std::vsnprintf(buf + len, sizeof(buf) - len, s, *v);
    } else {
        std::vsnprintf(buf, sizeof(buf), s, *v);
    }
    buf[sizeof(buf) - 1] = '\0';
    sphaira::RedactLogins(buf);
    const size_t total_len = std::strlen(buf);

    if (total_len > 0 && g_buffer_len + total_len <= STATIC_LOG_CAPACITY) {
        std::memcpy(g_buffer_data + g_buffer_len, buf, total_len);
        g_buffer_len += total_len;
    }

    // no flush thread: write here. try_lock, never lock: a flusher holds g_io and then waits for `mutex`,
    // which this caller holds. If it is busy, the lines stay buffered for the next write or log_flush.
    if (!g_thread_running && g_buffer_len > 0 && g_io.try_lock()) {
        std::memcpy(g_flush_batch, g_buffer_data, g_buffer_len);
        const size_t batch_len = g_buffer_len;
        g_buffer_len = 0;
        do_flush(g_flush_batch, batch_len, g_file_open, nxlink_socket);
        g_io.unlock();
    }
}

} // namespace

extern "C" {

auto log_file_init() -> bool {
    std::scoped_lock lock{mutex};
    if (g_file_open) {
        return false;
    }

    // keep the previous session's log: after a crash or an odd exit it is the only record of what
    // happened, and the next launch would otherwise wipe it. A log that never ended (freeze, power
    // loss) goes to log.unclean.txt, so the next normal start cannot rotate it away from log.prev.txt.
    // Clean logs keep the last 3 sessions: log.txt, log.prev.txt, log.prev2.txt (a user's report often comes
    // after a restart or two).
    g_prev_unclean = log_is_unclean(logpath.c_str());
    const auto slot = [](const char* tag) {
        std::string p = logpath;
        if (const auto dot = p.rfind('.'); dot != std::string::npos) {
            p.insert(dot, tag);
        }
        return p;
    };
    const auto prev = slot(g_prev_unclean ? ".unclean" : ".prev");
    if (!g_prev_unclean) {
        const auto prev2 = slot(".prev2");
        remove(prev2.c_str());
        rename(prev.c_str(), prev2.c_str());
    }
    remove(prev.c_str());
    rename(logpath.c_str(), prev.c_str());

    int fd = open(logpath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) {
        g_file_open = true;
        close(fd);
        ensure_thread_started();
        return true;
    }

    return false;
}

auto log_nxlink_init() -> bool {
    std::scoped_lock lock{mutex};
    if (nxlink_socket >= 0) {
        return false;
    }

    nxlink_socket = nxlinkConnectToHost(true, false);
    if (nxlink_socket >= 0) {
        ensure_thread_started();
    }
    return nxlink_socket >= 0;
}

void log_file_exit() {
    // is the flush thread still needed by nxlink after the file closes?
    bool shared;
    {
        std::scoped_lock lock{mutex};
        if (!g_file_open) {
            return;
        }
        shared = nxlink_socket >= 0;
    }

    // the end marker log_is_unclean looks for; written here so that turning logging off in settings also ends the log cleanly.
    log_write("closing log\n");

    if (!shared) {
        // stop the thread first; its last iteration flushes the tail to the
        // file (still marked open), then we mark it closed.
        stop_thread();
        flush_pending(); // a line that stayed buffered when no thread was running
        std::scoped_lock lock{mutex};
        g_file_open = false;
        return;
    }

    flush_pending();
    std::scoped_lock lock{mutex};
    g_file_open = false;
}

void log_nxlink_exit() {
    bool shared;
    {
        std::scoped_lock lock{mutex};
        if (nxlink_socket < 0) {
            return;
        }
        shared = g_file_open;
    }

    if (!shared) {
        stop_thread();
    }

    std::scoped_lock lock{mutex};
    if (nxlink_socket >= 0) {
        close(nxlink_socket);
        nxlink_socket = -1;
    }
}

bool log_is_init() {
    std::scoped_lock lock{mutex};
    return g_file_open || nxlink_socket >= 0;
}

bool log_prev_unclean() {
    std::scoped_lock lock{mutex};
    return g_prev_unclean;
}

void log_flush() {
    flush_pending();
}

void log_write(const char* s, ...) {
    if (!log_is_init()) {
        return;
    }

    std::scoped_lock lock{mutex};
    std::va_list v{};
    va_start(v, s);
    log_write_arg_internal(s, &v);
    va_end(v);
}

void log_write_arg(const char* s, va_list* v) {
    if (!log_is_init()) {
        return;
    }

    std::scoped_lock lock{mutex};
    log_write_arg_internal(s, v);
}

void log_write_error(const char* s, ...) {
    char msg[512];
    std::va_list v{};
    va_start(v, s);
    std::vsnprintf(msg, sizeof(msg), s, v);
    va_end(v);
    sphaira::RedactLogins(msg);

    // the error log carries the full date, not just the time: it survives
    // reboots, so "12:26:59" alone would be ambiguous.
    const auto t = std::time(nullptr);
    struct tm tm{};
    localtime_r(&t, &tm);
    char line[640];
    const auto len = std::snprintf(line, sizeof(line), "[%04u-%02u-%02u %02u:%02u:%02u] %s\n",
        1900u + tm.tm_year, 1u + tm.tm_mon, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, msg);

    {
        std::scoped_lock lock{mutex};
        int fd = open(errorpath, O_WRONLY | O_CREAT | O_APPEND, 0666);
        if (fd >= 0) {
            if (lseek(fd, 0, SEEK_END) > MAX_ERROR_LOG_BYTES) {
                close(fd);
                fd = open(errorpath, O_WRONLY | O_CREAT | O_TRUNC, 0666);
            }
        }
        if (fd >= 0) {
            write(fd, line, len > 0 ? (size_t)len : 0);
            close(fd);
            fsdevCommitDevice("sdmc");
        }
    }

    // mirror into the normal log too, so a trace stays in one place when
    // logging is on.
    log_write("[ERROR] %s\n", msg);
}

} // extern "C"

#endif
