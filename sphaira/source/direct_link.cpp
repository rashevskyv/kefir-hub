#include "direct_link.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "net.hpp"
#include "ui/types.hpp"

#include <yyjson.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <switch.h>

namespace sphaira::direct_link {
namespace {

constexpr u64 JOIN_TIMEOUT_MS = 25'000;
constexpr u64 HOME_TIMEOUT_MS = 20'000;
constexpr u64 IDLE_MS = 10'000;          // the next file of a queue starts sooner than this
constexpr u64 HOMEWARD_MS = 60'000;      // then the system looks for its network alone
constexpr u64 RETRY_MS = 10 * 60 * 1000; // after a join that failed
constexpr Result NOT_FOUND = MAKERESULT(110, 1100); // nifm: no such access point

std::mutex g_join_mutex{}; // one join at a time
std::mutex g_mutex{};      // everything below
NifmRequest g_request{};
Service g_profile{};       // the system forgets the network when this is closed
bool g_open{};
bool g_joined{};
bool g_homeward{};         // left, the own network is not back yet
std::atomic<u32> g_ip{};                // of the console in the direct network
int g_users{};
TimeStamp g_idle{};
std::string g_origin{};    // the server over the router
std::string g_direct{};    // the same server in the direct network
std::string g_failed_origin{};
TimeStamp g_failed_ts{};

void CloseLocked() {
    if (!g_open) {
        return;
    }
    if (serviceIsActive(&g_request.s)) {
        nifmRequestCancel(&g_request);
        nifmRequestClose(&g_request);
    }
    if (serviceIsActive(&g_profile)) {
        serviceAssumeDomain(&g_profile);
        serviceClose(&g_profile);
    }
    g_request = {};
    g_profile = {};
    g_open = g_joined = false;
    g_homeward = true;
    g_idle.Update();
    log_write("[DIRECT] left the direct network\n");
}

// the system needs a moment to drop the old address, and some seconds to find its own Wi-Fi again.
void WaitHome(const std::function<bool()>& cancelled = nullptr) {
    TimeStamp ts{};
    while (ts.GetMs() < HOME_TIMEOUT_MS && !(cancelled && cancelled())) {
        u32 ip{};
        nifmGetCurrentIpAddress(&ip);
        if (ip && ip != g_ip) {
            log_write("[DIRECT] back in the own network after %llu ms\n", (unsigned long long)ts.GetMs());
            return;
        }
        if (!ip) {
            net::TryConnect(1000, cancelled);
        } else {
            svcSleepThread(100'000'000);
        }
    }
}

auto ParseOffer(const std::string& json) -> Offer {
    Offer out{};
    auto* doc = yyjson_read(json.data(), json.size(), 0);
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    auto* root = yyjson_doc_get_root(doc);
    const auto get = [root](const char* key) -> std::string {
        const auto* s = yyjson_get_str(yyjson_obj_get(root, key));
        return s ? s : "";
    };
    out.ssid = get("ssid");
    out.key = get("key");
    out.host = get("host");
    return out;
}

template <typename T>
Result SetRequest(u32 command, T value) {
    serviceAssumeDomain(&g_request.s);
    return serviceDispatchIn(&g_request.s, command, value);
}

// a WPA2 network through a temporary profile, the way a game joins one.
Result SubmitLocked(const Offer& offer) {
    NifmSfNetworkProfileData data{};
    data.ip_setting_data.ip_address_setting.is_automatic = true;
    data.ip_setting_data.dns_setting.is_automatic = true;
    data.ip_setting_data.mtu = 1400;
    std::snprintf(data.network_name, sizeof(data.network_name), "%s", offer.ssid.c_str());
    data.unk_x112 = NifmNetworkProfileType_Temporary;
    data.unk_x113 = NifmInternetConnectionType_WiFi;
    data.unk_x114 = 1; // auto-connect and large capacity: as Nintendo's own temporary profiles
    data.unk_x115 = 1;
    auto& wifi = data.wireless_setting_data;
    wifi.ssid_len = offer.ssid.size();
    std::memcpy(wifi.ssid, offer.ssid.data(), offer.ssid.size());
    wifi.unk_x22 = NifmAuthentication_Wpa2Psk;
    wifi.unk_x23 = NifmEncryption_Aes;
    wifi.passphrase[0] = offer.key.size(); // the length, then the text
    std::memcpy(wifi.passphrase + 1, offer.key.data(), offer.key.size());

    g_open = true;
    g_homeward = false;
    Uuid id{};
    auto* general = nifmGetServiceSession_GeneralService();
    serviceAssumeDomain(general);
    R_TRY(serviceDispatchOut(general, 14, id, // CreateTemporaryNetworkProfile
        .buffer_attrs = { SfBufferAttr_FixedSize | SfBufferAttr_HipcPointer | SfBufferAttr_In },
        .buffers = { { &data, sizeof(data) } },
        .out_num_objects = 1,
        .out_objects = &g_profile,
    ));
    R_TRY(nifmCreateRequest(&g_request, true));
    R_TRY(SetRequest(6, s32{7}));  // SetRequirementPreset
    R_TRY(SetRequest(11, s8{1}));  // SetConnectionConfirmationOption: this network has no internet
    R_TRY(nifmRequestSetNetworkProfileId(&g_request, id));
    return nifmRequestSubmit(&g_request);
}

bool WaitJoined(const std::function<bool()>& cancelled) {
    TimeStamp ts{};
    while (ts.GetMs() < JOIN_TIMEOUT_MS && !cancelled()) {
        NifmRequestState state{};
        {
            std::scoped_lock lock{g_mutex};
            if (!g_open || R_FAILED(nifmGetRequestState(&g_request, &state))) {
                return false;
            }
        }
        if (state == NifmRequestState_Available) {
            log_write("[DIRECT] joined in %llu ms\n", (unsigned long long)ts.GetMs());
            return true;
        }
        if (state == NifmRequestState_Unknown1 || state == NifmRequestState_Invalid) { // refused
            break;
        }
        {
            // the system looks for the network once, then it only waits: a new network is often missed by the first look.
            std::scoped_lock lock{g_mutex};
            if (g_open && nifmGetResult(&g_request) == NOT_FOUND) {
                log_write("[DIRECT] not found after %llu ms, looking again\n", (unsigned long long)ts.GetMs());
                nifmRequestCancel(&g_request);
                nifmRequestSubmit(&g_request);
            }
        }
        svcSleepThread(100'000'000);
    }
    log_write("[DIRECT] not joined after %llu ms\n", (unsigned long long)ts.GetMs());
    return false;
}

} // namespace

auto Enter(const std::string& url, const std::function<std::string(const std::string&)>& get, const std::function<bool()>& cancelled) -> bool {
    const auto origin = OriginOf(url);
    if (origin.empty()) {
        return false;
    }

    std::scoped_lock join{g_join_mutex};
    {
        std::scoped_lock lock{g_mutex};
        if (g_joined) {
            if (origin != g_origin) {
                return false;
            }
            g_users++;
            return true;
        }
        if (origin == g_failed_origin && g_failed_ts.GetMs() < RETRY_MS) {
            return false;
        }
    }
    if (net::GetLinkStatus().type != NifmInternetConnectionType_WiFi) {
        return false; // a cable is faster
    }

    const auto offer = ParseOffer(get(origin + OFFER_PATH));
    const auto direct = DirectOrigin(origin, offer.host);
    if (!IsUsable(offer) || direct == origin) {
        return false;
    }
    log_write("[DIRECT] the server offers its own network, joining\n");

    Result rc{};
    g_ip = 0;
    {
        std::scoped_lock lock{g_mutex};
        rc = SubmitLocked(offer);
    }
    if (R_FAILED(rc)) {
        log_write("[DIRECT] the request failed: 0x%X\n", R_VALUE(rc));
    } else if (WaitJoined(cancelled)) {
        u32 ip{};
        nifmGetCurrentIpAddress(&ip);
        g_ip = ip;
        std::scoped_lock lock{g_mutex};
        g_origin = origin;
        g_direct = direct;
        g_joined = true;
        g_users = 1;
        return true;
    }

    {
        std::scoped_lock lock{g_mutex};
        CloseLocked();
        if (!cancelled()) {
            g_failed_origin = origin;
            g_failed_ts.Update();
        }
    }
    WaitHome(cancelled);
    return false;
}

void Leave() {
    std::scoped_lock lock{g_mutex};
    g_users = std::max(0, g_users - 1);
    g_idle.Update();
}

auto GiveUp(const std::string& url) -> bool {
    {
        std::scoped_lock lock{g_mutex};
        if (!g_joined || OriginOf(url) != g_origin) {
            return false;
        }
        g_failed_origin = g_origin;
        g_failed_ts.Update();
        CloseLocked();
    }
    WaitHome();
    return true;
}

auto Map(const std::string& url) -> std::string {
    {
        std::scoped_lock lock{g_mutex};
        if (!g_joined) {
            return url;
        }
        auto mapped = Replace(url, g_origin, g_direct);
        if (g_users || mapped != url) {
            return mapped;
        }
        CloseLocked();
    }
    WaitHome();
    return url;
}

void Tick() {
    std::unique_lock lock{g_mutex, std::try_to_lock};
    if (!lock) {
        return;
    }
    if (g_homeward) {
        u32 ip{};
        nifmGetCurrentIpAddress(&ip);
        if (!ip) {
            net::TryConnect(0); // only asks. Each second: one request can fail, and the system alone needs up to a minute
        }
        g_homeward = (!ip || ip == g_ip) && g_idle.GetMs() < HOMEWARD_MS;
    }
    if (g_joined && !g_users && g_idle.GetMs() >= IDLE_MS) {
        CloseLocked();
    }
}

void Exit() {
    std::scoped_lock lock{g_mutex};
    CloseLocked();
}

} // namespace sphaira::direct_link
