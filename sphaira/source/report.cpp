#include "report/report.hpp"
#include "report/report_packet.hpp"
#include "app.hpp"
#include "app_paths.hpp"
#include "download.hpp"
#include "hats_version.hpp"
#include "i18n.hpp"
#include "log.hpp"
#ifdef __SWITCH2__
#include "kaihen_update.hpp"
#endif
#include <minIni.h>
#include <atomic>
#include <cstdio>
#include <map>
#include <mutex>

namespace sphaira::report {

enum class State { Idle, Sending, Sent, Fixed, Failed };

struct Job {
    Meta meta; // the error fields; the version fields are added when the report is sent
    std::string fingerprint;
    std::mutex mutex;
    State state{State::Idle}; // all below: guarded by mutex
    std::string id;
    std::string fixed_in;
};

namespace {

constexpr size_t ERRORS_TAIL = 16 * 1024;
constexpr size_t LOG_TAIL = 64 * 1024;

std::atomic<int> g_disabled{-1}; // -1: not read from the config file yet

// Errors sent in this Hub session: fingerprint -> the job of the first box. A later box shares that
// job when it is in flight or already sent; transient send failures are retried if the error recurs.
std::mutex g_seen_mutex;
std::map<std::string, JobPtr> g_seen;

auto ReadTail(const std::string& path, size_t max_bytes) -> std::string {
    std::string text;
    if (auto* f = std::fopen(path.c_str(), "rb")) {
        if (std::fseek(f, 0, SEEK_END) == 0) {
            const long size = std::ftell(f);
            const long from = size > static_cast<long>(max_bytes) ? size - static_cast<long>(max_bytes) - 1 : 0;
            if (size > 0 && std::fseek(f, from, SEEK_SET) == 0) {
                text.resize(static_cast<size_t>(size - from));
                text.resize(std::fread(text.data(), 1, text.size(), f));
            }
        }
        std::fclose(f);
    }
    return TailLines(text, max_bytes);
}

void Finish(const JobPtr& job, State state, const Reply* reply) {
    std::scoped_lock lock{job->mutex};
    job->state = state;
    if (reply) {
        job->id = reply->id;
        job->fixed_in = reply->fixed_in;
    }
}

void FillVersions(Meta& meta) {
    meta.hub = APP_VERSION;
    meta.hub_hash = APP_VERSION_HASH;
    meta.fw = hats::getSystemFirmware();
#ifdef __SWITCH2__
    meta.ams = "kaiHEN " + kaihen_update::InstalledVersion(); // the custom firmware of this console
#else
    meta.ams = hats::getAtmosphereVersion();
#endif
    meta.kefir = hats::getKefirVersion();
    meta.mode = App::IsApplet() ? "applet" : "app";
    meta.emummc = App::IsEmummc() ? "1" : "0";
    meta.lang = std::string{i18n::GetCurrentLanguageCode()};
}

// `done` gets the answer on the main thread (the event loop); empty: not sent
void Post(const std::string& body, std::function<void(const std::optional<Reply>&)> done) {
    const auto queued = curl::Api().ToMemoryAsync(
        curl::Url{std::string{ENDPOINT}},
        curl::StopToken{},
        curl::Priority::Normal, // behind icons and other downloads
        curl::Timeout{10, 20},  // seconds: connect, whole request
        curl::Fields{body},
        curl::Header{{"Content-Type", "text/plain; charset=utf-8"}, {"User-Agent", std::string{"KefirHub/"} + APP_VERSION}},
        curl::OnComplete{[done](auto& result) {
            std::optional<Reply> reply;
            if (result.success && result.code == 200 && result.data.size() <= 1024) {
                reply = ParseReply(std::string_view{reinterpret_cast<const char*>(result.data.data()), result.data.size()});
            }
            if (!reply) {
                log_write("[report] not sent (success %d, http %ld)\n", result.success ? 1 : 0, result.code);
            } else {
                log_write("[report] sent: %s %s\n", reply->id.c_str(), reply->status.c_str());
            }
            done(reply);
        }}
    );
    if (!queued) {
        done(std::nullopt);
    }
}

void Start(const JobPtr& job) {
    Meta meta;
    {
        std::scoped_lock lock{job->mutex};
        job->state = State::Sending;
        meta = job->meta;
    }
    FillVersions(meta);

    // the lines of this error are in the buffer of the log thread: write them to log.txt first
    log_flush();
    // log.txt belongs to the session in which "Logging" was on: with the setting off the file is an old one
    const auto log = App::GetLogEnable() ? ReadTail(paths::LOG, LOG_TAIL) : std::string{};
    const auto errors = TailLines(DropCleanShutdowns(ReadTail(paths::ERROR_LOG, 4 * ERRORS_TAIL)), ERRORS_TAIL);
    const auto body = BuildPacket(meta, errors, log);
    log_write("[report] sending %zu bytes for %s %s\n", body.size(), meta.code.c_str(), meta.site.c_str());

    Post(body, [job](const std::optional<Reply>& reply) { // `job` keeps the state alive
        if (reply) {
            Finish(job, reply->status == "fixed" ? State::Fixed : State::Sent, &*reply);
        } else {
            Finish(job, State::Failed, nullptr);
        }
    });
}

} // namespace

auto IsDisabled() -> bool {
    auto value = g_disabled.load();
    if (value < 0) {
        value = ini_getbool("report", "disabled", 0, paths::CONFIG.c_str()) ? 1 : 0;
        g_disabled.store(value);
    }
    return value != 0;
}

void SetDisabled(bool disabled) {
    g_disabled.store(disabled ? 1 : 0);
    ini_putl("report", "disabled", disabled ? 1 : 0, paths::CONFIG.c_str());
}

auto MakeJob(Result rc, const std::string& code_name, const std::string& module, const std::string& message, const std::source_location& loc) -> JobPtr {
    auto job = std::make_shared<Job>();
    char code[16]{};
    std::snprintf(code, sizeof(code), "0x%08X", R_VALUE(rc));
    job->meta.code = code;
    job->meta.code_name = code_name;
    job->meta.module = module;
    job->meta.site = SiteOf(loc);
    job->meta.message = message;
    job->fingerprint = Fingerprint(job->meta.code, job->meta.site);
    return job;
}

void OnShown(JobPtr& job) {
    if (!job || IsDisabled()) {
        return;
    }
    {
        std::scoped_lock lock{g_seen_mutex};
        const auto [it, inserted] = g_seen.try_emplace(job->fingerprint, job);
        if (!inserted) {
            State prev_state;
            {
                std::scoped_lock job_lock{it->second->mutex};
                prev_state = it->second->state;
            }
            if (prev_state != State::Failed) {
                // sent or in-flight already in this session: share that job
                job = it->second;
                return;
            }
            it->second = job;
        }
    }
    Start(job);
}

void SendNote(const std::string& note, std::function<void(const std::string& id)> done) {
    Meta meta;
    meta.kind = "manual";
    meta.note = note;
    FillVersions(meta);
    Post(BuildPacket(meta, {}, {}), [done = std::move(done)](const std::optional<Reply>& reply) { done(reply ? reply->id : std::string{}); });
}

auto StatusLine(const JobPtr& job) -> std::string {
    if (!job) {
        return {};
    }
    std::scoped_lock lock{job->mutex};
    char text[200]{};
    switch (job->state) {
        case State::Sent:
            std::snprintf(text, sizeof(text), "Error report sent (%s). It will be fixed in the next update."_i18n.c_str(), job->id.c_str());
            return text;
        case State::Fixed:
            std::snprintf(text, sizeof(text), "This error is fixed in %s. Update Kefir Hub."_i18n.c_str(), job->fixed_in.c_str());
            return text;
        case State::Idle:
        case State::Sending:
        case State::Failed:
            break; // nothing to say: no line while sending, none after a failed send
    }
    return {};
}

} // namespace sphaira::report
