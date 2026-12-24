// openpak.org: the signed ceiling and the network profile (rules: openpak_rules.hpp), saved in the Hub config
// folder, and the newest OpenPak Switch Patcher release for the OpenPak page. No request while OpenPak is off,
// except when the user switches it on.

#include "openpak_apply.hpp"
#include "openpak_snapshot.hpp"
#include "openpak_titles.hpp"

#include "download.hpp"
#include "log.hpp"
#include "option.hpp"
extern "C" {
#include "openpak/ed25519.h" // plain C, next to this file
}

#include <yyjson.h>

#include <cstdio>
#include <ctime>
#include <mutex>
#include <sys/stat.h>
#include <unordered_map>

namespace sphaira::openpak {

namespace {

constexpr const char* kCeilingUrl = "https://openpak.org/api/v1/network/ceiling";
constexpr const char* kProfileUrl = "https://openpak.org/api/v1/network/profile?platform=switch";
constexpr const char* kReleaseUrl = "https://api.github.com/repos/openpak/switch-patcher/releases/latest";
constexpr const char* kDir = "/config/kefir/openpak";
constexpr const char* kCeilingFile = "/config/kefir/openpak/ceiling.json"; // the envelope, bytes as received
constexpr const char* kProfileFile = "/config/kefir/openpak/profile.json";
constexpr std::size_t kMaxCeiling = 64 * 1024;
constexpr std::size_t kMaxProfile = 256 * 1024;
constexpr const char* kTitlesUrl = "https://openpak.org/api/v1/titles";
constexpr const char* kTitlesFile = "/config/kefir/openpak/titles.json";
constexpr std::size_t kMaxTitles = 2 * 1024 * 1024;

option::OptionLong g_last_refresh{"openpak", "last_refresh", 0};
option::OptionLong g_ceiling_version{"openpak", "ceiling_version", 0}; // highest ever accepted: no rollback
std::mutex g_files_mutex;

struct Doc {
    yyjson_doc* doc{};
    explicit Doc(const void* data, std::size_t size) : doc{yyjson_read(static_cast<const char*>(data), size, 0)} {}
    ~Doc() { yyjson_doc_free(doc); }
    auto root() const -> yyjson_val* { return doc ? yyjson_doc_get_root(doc) : nullptr; }
};

auto Str(yyjson_val* obj, const char* key) -> std::string {
    const char* s = yyjson_get_str(yyjson_obj_get(obj, key));
    return s ? s : "";
}

auto Strings(yyjson_val* arr) -> std::vector<std::string> {
    std::vector<std::string> out;
    std::size_t i, n;
    yyjson_val* v;
    yyjson_arr_foreach(arr, i, n, v) {
        if (const char* s = yyjson_get_str(v)) {
            out.emplace_back(s);
        }
    }
    return out;
}

struct Ceiling {
    long version{};
    std::vector<std::string> families; // switch only
};

// The signature is over the decoded payload bytes; only then are they parsed.
auto ReadCeiling(const std::string& envelope) -> Ceiling {
    Ceiling out;
    if (envelope.size() > kMaxCeiling) {
        return out;
    }
    const Doc env{envelope.data(), envelope.size()};
    const auto payload = Base64Decode(Str(env.root(), "payload"));
    if (!payload) {
        return out;
    }
    bool signed_ok = false;
    std::size_t i, n;
    yyjson_val* sig;
    yyjson_arr_foreach(yyjson_obj_get(env.root(), "signatures"), i, n, sig) {
        const auto bytes = Base64Decode(Str(sig, "sig"));
        if (Str(sig, "keyid") == kCeilingKeyId && bytes && bytes->size() == 64) {
            signed_ok = signed_ok || openpak_ed25519_verify(bytes->data(), payload->data(), payload->size(), kCeilingKey);
        }
    }
    if (!signed_ok) {
        return out;
    }
    const Doc doc{payload->data(), payload->size()};
    const auto version = yyjson_get_sint(yyjson_obj_get(doc.root(), "version"));
    if (Str(doc.root(), "type") != "openpak-ceiling" || version <= 0) {
        return out;
    }
    auto families = Strings(yyjson_obj_get(yyjson_obj_get(doc.root(), "platforms"), "switch"));
    for (const auto& f : families) {
        if (!IsFamily(f)) {
            return out;
        }
    }
    out.version = static_cast<long>(version);
    out.families = std::move(families);
    return out;
}

auto ReadProfile(const std::string& text, const std::vector<std::string>& families) -> Network {
    Network out;
    if (text.size() > kMaxProfile) {
        return out;
    }
    const Doc doc{text.data(), text.size()};
    auto* root = doc.root();
    // "version" is not checked: the server counts it up at every content change, it is no format number
    if (Str(root, "platform") != "switch") {
        return out;
    }
    const auto server = Str(yyjson_obj_get(root, "server"), "address");
    if (!IsPublicIpv4(server)) {
        return out;
    }
    auto* redirect = yyjson_obj_get(root, "redirect");
    Profile p;
    p.suffixes = Strings(yyjson_obj_get(redirect, "suffixes"));
    p.exact = Strings(yyjson_obj_get(redirect, "exact"));
    std::size_t i, n;
    yyjson_val* name;
    yyjson_val* address;
    yyjson_obj_foreach(yyjson_obj_get(redirect, "overrides"), i, n, name, address) {
        if (const char* a = yyjson_get_str(address)) {
            p.overrides.emplace_back(yyjson_get_str(name), a);
        }
    }
    out.rules = ProfileRules(p, families);
    out.server = server;
    return out;
}

auto ReadFile(const char* path, std::size_t max = kMaxProfile) -> std::string {
    std::string out;
    if (FILE* f = std::fopen(path, "rb")) {
        char buf[4096];
        for (std::size_t n; out.size() <= max && (n = std::fread(buf, 1, sizeof(buf), f)) > 0;) {
            out.append(buf, n);
        }
        std::fclose(f);
    }
    return out;
}

auto SaveFile(const char* path, const std::vector<u8>& data) -> bool {
    mkdir("/config", 0777);
    mkdir("/config/kefir", 0777);
    mkdir(kDir, 0777);
    const auto tmp = std::string{path} + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) {
        return false;
    }
    const bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    std::fclose(f);
    std::remove(path);
    return ok && !std::rename(tmp.c_str(), path);
}

// Saves a fetched pair only when both check out.
auto Accept(const std::vector<u8>& envelope, const std::vector<u8>& profile) -> bool {
    std::scoped_lock lock{g_files_mutex};
    const auto ceiling = ReadCeiling({envelope.begin(), envelope.end()});
    if (!ceiling.version || ceiling.version < g_ceiling_version.Get()) {
        log_write("[openpak] ceiling rejected (version %ld)\n", ceiling.version);
        return false;
    }
    if (ReadProfile({profile.begin(), profile.end()}, ceiling.families).rules.empty()) {
        log_write("[openpak] profile rejected\n");
        return false;
    }
    if (!SaveFile(kCeilingFile, envelope) || !SaveFile(kProfileFile, profile)) {
        return false;
    }
    g_ceiling_version.Set(ceiling.version);
    g_last_refresh.Set(static_cast<long>(std::time(nullptr)));
    return true;
}

// Title list: main thread only (the games list draws from it, OnComplete arrives there too).
option::OptionLong g_last_titles{"openpak", "last_titles", 0};
std::unordered_map<u64, TitleStatus> g_titles;
bool g_titles_loaded{};
bool g_titles_busy{};

auto ParseTitles(const std::string& text) -> std::unordered_map<u64, TitleStatus> {
    std::unordered_map<u64, TitleStatus> out;
    if (text.size() > kMaxTitles) {
        return out;
    }
    const Doc doc{text.data(), text.size()};
    std::size_t i, n;
    yyjson_val* title;
    yyjson_arr_foreach(yyjson_obj_get(doc.root(), "titles"), i, n, title) {
        const auto status = ParseTitleStatus(Str(title, "status"));
        if (status == TitleStatus::None || Str(title, "console") != "Switch") {
            continue;
        }
        for (const auto& id : Strings(yyjson_obj_get(title, "title_ids"))) {
            if (const auto tid = ParseTitleId(id)) {
                out[tid] = status;
            }
        }
    }
    return out;
}

// Main thread only (OnComplete arrives through the event loop, see download.cpp).
Versions g_versions{kPinnedTag, {}};
std::int64_t g_versions_checked{};
bool g_versions_busy{};

} // namespace

auto LoadNetwork() -> Network {
    std::scoped_lock lock{g_files_mutex};
    const auto ceiling = ReadCeiling(ReadFile(kCeilingFile));
    if (!ceiling.version || ceiling.version < g_ceiling_version.Get()) {
        return {};
    }
    return ReadProfile(ReadFile(kProfileFile), ceiling.families);
}

auto FetchNetwork(bool* online) -> bool {
    // ponytail: two small blocking requests on the UI thread, only when the user switches OpenPak on
    const auto ceiling = curl::Api().ToMemory(curl::Url{kCeilingUrl});
    const auto profile = curl::Api().ToMemory(curl::Url{kProfileUrl});
    const bool ok = ceiling.success && profile.success && Accept(ceiling.data, profile.data);
    if (online) {
        *online = ok;
    }
    return ok || !LoadNetwork().rules.empty();
}

void RefreshTitlesAsync() {
    const std::int64_t now = std::time(nullptr);
    const std::int64_t last = g_last_titles.Get();
    struct stat st{};
    if (g_titles_busy || !Active() || (last > 0 && now >= last && now - last < 24 * 60 * 60 && !stat(kTitlesFile, &st))) {
        return;
    }
    g_titles_busy = true;
    curl::Api().ToMemoryAsync(curl::Url{kTitlesUrl}, curl::StopToken{}, curl::OnComplete{[](auto& result) {
        g_titles_busy = false;
        if (!result.success) {
            return;
        }
        auto titles = ParseTitles({result.data.begin(), result.data.end()});
        if (titles.empty() || !SaveFile(kTitlesFile, result.data)) {
            return;
        }
        g_titles = std::move(titles);
        g_titles_loaded = true;
        g_last_titles.Set(static_cast<long>(std::time(nullptr)));
    }});
}

auto TitleBadge(u64 app_id) -> const char* {
    if (!g_titles_loaded) {
        g_titles_loaded = true;
        if (Active()) { // the setting changes only with a restart
            g_titles = ParseTitles(ReadFile(kTitlesFile, kMaxTitles));
        }
    }
    const auto it = g_titles.find(app_id);
    return it == g_titles.end() ? nullptr : TitleBadgeText(it->second);
}

void RefreshNetworkAsync() {
    RefreshTitlesAsync();
    const std::int64_t now = std::time(nullptr);
    const std::int64_t last = g_last_refresh.Get();
    if (!Active() || (last > 0 && now >= last && now - last < 24 * 60 * 60)) {
        return; // OpenPak off: no network call at all
    }
    curl::Api().ToMemoryAsync(curl::Url{kCeilingUrl}, curl::StopToken{}, curl::OnComplete{[](auto& ceiling) {
        if (!ceiling.success) {
            return;
        }
        curl::Api().ToMemoryAsync(curl::Url{kProfileUrl}, curl::StopToken{},
            curl::OnComplete{[envelope = ceiling.data](auto& profile) {
                bool changed{};
                if (profile.success && Accept(envelope, profile.data) && R_FAILED(Reconcile(changed))) {
                    log_write("[openpak] apply after the refresh failed\n");
                }
            }});
    }});
}

auto CurrentVersions() -> Versions {
    return g_versions;
}

auto UpdateAvailable(const Versions& v) -> bool {
    return IsNewerTag(v.latest, v.hub);
}

void RefreshVersionsAsync() {
    const std::int64_t now = std::time(nullptr);
    if (g_versions_busy || (g_versions_checked && now >= g_versions_checked && now - g_versions_checked < 60 * 60)) {
        return;
    }
    g_versions_checked = now; // stamped on send: a failed try waits an hour too
    g_versions_busy = true;
    curl::Api().ToMemoryAsync(curl::Url{kReleaseUrl}, curl::StopToken{}, curl::OnComplete{[](auto& result) {
        g_versions_busy = false;
        const Doc doc{result.data.data(), result.success ? result.data.size() : 0};
        g_versions.latest = Str(doc.root(), "tag_name");
    }});
}

} // namespace sphaira::openpak
