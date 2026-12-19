#include "report/report.hpp"
#include "report/report_packet.hpp"
#include "app.hpp"
#include "app_paths.hpp"
#include "download.hpp"
#include "hats_version.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include <minIni.h>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <set>

namespace sphaira::report {

enum class State { Idle, Sending, Sent, Fixed, Failed };

struct Job {
    Meta meta; // the error fields; the version fields are added when the report is sent
    std::mutex mutex;
    State state{State::Idle}; // all below: guarded by mutex
    std::string id;
    std::string fixed_in;
};

namespace {

constexpr size_t ERRORS_TAIL = 16 * 1024;
constexpr size_t LOG_TAIL = 64 * 1024;

std::atomic<int> g_consent{-1}; // -1: not read from the config file yet
std::atomic<bool> g_asking{false};
std::mutex g_seen_mutex;
std::set<std::string> g_seen; // fingerprints sent by themselves in this Hub session (Always)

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

void Start(const JobPtr& job, bool by_itself) {
    if (!job) {
        return;
    }

    Meta meta;
    {
        std::scoped_lock lock{job->mutex};
        // a failed send can be retried by hand (X); a send by itself never retries
        if (job->state != State::Idle && !(job->state == State::Failed && !by_itself)) {
            return;
        }
        if (by_itself) {
            std::scoped_lock seen_lock{g_seen_mutex};
            if (!g_seen.insert(Fingerprint(job->meta.code, job->meta.site)).second) {
                return;
            }
        }
        job->state = State::Sending;
        meta = job->meta;
    }

    meta.hub = APP_VERSION;
    meta.hub_hash = APP_VERSION_HASH;
    meta.fw = hats::getSystemFirmware();
    meta.ams = hats::getAtmosphereVersion();
    meta.kefir = hats::getKefirVersion();
    meta.mode = App::IsApplet() ? "applet" : "app";
    meta.emummc = App::IsEmummc() ? "1" : "0";
    meta.lang = std::string{i18n::GetCurrentLanguageCode()};

    // the lines of this error are in the buffer of the log thread: write them to log.txt first
    log_flush();
    // log.txt belongs to the session in which "Logging" was on: with the setting off the file is an old one
    const auto log = App::GetLogEnable() ? ReadTail(paths::LOG, LOG_TAIL) : std::string{};
    const auto body = BuildPacket(meta, ReadTail(paths::ERROR_LOG, ERRORS_TAIL), log);
    log_write("[report] sending %zu bytes for %s %s\n", body.size(), meta.code.c_str(), meta.site.c_str());

    // the answer arrives on the main thread (the event loop); `job` keeps the state alive
    const auto queued = curl::Api().ToMemoryAsync(
        curl::Url{std::string{ENDPOINT}},
        curl::StopToken{},
        curl::Priority::Normal, // behind icons and other downloads
        curl::Timeout{10, 20},  // seconds: connect, whole request
        curl::Fields{body},
        curl::Header{{"Content-Type", "text/plain; charset=utf-8"}, {"User-Agent", "KefirHub/" + meta.hub}},
        curl::OnComplete{[job](auto& result) {
            std::optional<Reply> reply;
            if (result.success && result.code == 200 && result.data.size() <= 1024) {
                reply = ParseReply(std::string_view{reinterpret_cast<const char*>(result.data.data()), result.data.size()});
            }
            if (!reply) {
                log_write("[report] not sent (success %d, http %ld)\n", result.success ? 1 : 0, result.code);
                Finish(job, State::Failed, nullptr);
                return;
            }
            log_write("[report] sent: %s %s\n", reply->id.c_str(), reply->status.c_str());
            Finish(job, reply->status == "fixed" ? State::Fixed : State::Sent, &*reply);
        }}
    );
    if (!queued) {
        Finish(job, State::Failed, nullptr);
    }
}

} // namespace

auto GetConsent() -> Consent {
    auto value = g_consent.load();
    if (value < 0) {
        value = static_cast<int>(ini_getl("report", "consent", 0, paths::CONFIG.c_str()));
        if (value < 0 || value > static_cast<int>(Consent::Never)) {
            value = 0;
        }
        g_consent.store(value);
    }
    return static_cast<Consent>(value);
}

void SetConsent(Consent mode) {
    g_consent.store(static_cast<int>(mode));
    ini_putl("report", "consent", static_cast<long>(mode), paths::CONFIG.c_str());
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
    return job;
}

void OnShown(const JobPtr& job) {
    switch (GetConsent()) {
        case Consent::Always:
            Start(job, true);
            break;
        case Consent::Unasked:
            if (!g_asking.exchange(true)) {
                // Buttons of a 3-option box: A = the focused one, B = a (index 0), Minus = b, Plus = c.
                // B must never send, so a = "Ask each time"; the focus starts there too, so a reflex A does not send.
                // The guard clears g_asking when the box dies, with or without an answer.
                struct Asking {
                    ~Asking() { g_asking = false; }
                };
                const auto asking = std::make_shared<Asking>();
                App::Push<ui::OptionBox>(
                    "Send error reports to the developer? A report holds the error, the versions and the Kefir Hub log. Passwords and addresses are removed."_i18n,
                    "Ask each time"_i18n, "Never"_i18n, "Always"_i18n, 0, [job, asking](std::optional<s64> index) {
                        if (index == 2) {
                            SetConsent(Consent::Always);
                            Start(job, true);
                        } else if (index == 1) {
                            SetConsent(Consent::Never);
                        } else {
                            SetConsent(Consent::Ask);
                        }
                    }
                );
            }
            break;
        default:
            break;
    }
}

void OnPress(const JobPtr& job) {
    if (GetConsent() == Consent::Ask) {
        Start(job, false);
    }
}

auto StatusLine(const JobPtr& job) -> std::string {
    if (!job) {
        return {};
    }
    std::scoped_lock lock{job->mutex};
    char text[200]{};
    switch (job->state) {
        case State::Idle:
            return GetConsent() == Consent::Ask ? "Press X to send a report to the developer."_i18n : std::string{};
        case State::Sending:
            return "Sending the report..."_i18n;
        case State::Sent:
            std::snprintf(text, sizeof(text), "Report sent. Code: %s"_i18n.c_str(), job->id.c_str());
            return text;
        case State::Fixed:
            std::snprintf(text, sizeof(text), "This error is fixed in %s. Update Kefir Hub."_i18n.c_str(), job->fixed_in.c_str());
            return text;
        case State::Failed:
            return "The report was not sent."_i18n;
    }
    return {};
}

auto ConsentLabel() -> std::string {
    switch (GetConsent()) {
        case Consent::Always: return "Always"_i18n;
        case Consent::Ask: return "Ask each time"_i18n;
        case Consent::Never: return "Never"_i18n;
        default: return "Not asked yet"_i18n;
    }
}

void OpenConsentPicker() {
    const auto mode = GetConsent();
    App::Push<ui::PopupList>("Send error reports"_i18n, ui::PopupList::Items{"Always"_i18n, "Ask each time"_i18n, "Never"_i18n},
        [](std::optional<s64> index) {
            if (index) {
                SetConsent(static_cast<Consent>(*index + 1));
            }
        }, static_cast<s64>(mode == Consent::Unasked ? 1 : static_cast<int>(mode) - 1));
}

} // namespace sphaira::report
