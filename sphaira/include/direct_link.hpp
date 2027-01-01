#pragma once

#include "net_address.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

// A direct Wi-Fi network with the PC that sends a big file: the way over a router takes the air twice.
// The PC answers GET /.hub/direct with {"ssid":"..","key":"..","host":"192.168.137.1"} when its network is up.
// The console joins it for the time of the download. Nobody types a name or a key, and nothing is saved.
namespace sphaira::direct_link {

constexpr const char* OFFER_PATH = "/.hub/direct";
// the join takes 10-25 s: a smaller file is there sooner over the router.
constexpr std::uint64_t MIN_SIZE = 1024ULL * 1024 * 512;

struct Offer {
    std::string ssid{};
    std::string key{};
    std::string host{}; // the address of the PC in its own network
};

// what the console can join: WPA2 with a text key, and a PC in a local network.
inline auto IsUsable(const Offer& offer) -> bool {
    return !offer.ssid.empty() && offer.ssid.size() <= 32 && offer.key.size() >= 8 && offer.key.size() <= 63
        && net::IsLanAddress(offer.host) && offer.host.find_first_not_of("0123456789.") == std::string::npos;
}

// "http://192.168.0.2:8080" of "http://192.168.0.2:8080/a/b.nsp". Empty: not plain http, or it has a login in it.
inline auto OriginOf(std::string_view url) -> std::string {
    constexpr std::string_view SCHEME{"http://"};
    if (!url.starts_with(SCHEME)) {
        return {};
    }
    const auto end = url.find_first_of("/?#", SCHEME.size());
    const auto origin = url.substr(0, end);
    return origin.size() == SCHEME.size() || origin.find('@') != origin.npos ? std::string{} : std::string{origin};
}

// the same server at its address in the direct network, with the same port.
inline auto DirectOrigin(std::string_view origin, std::string_view host) -> std::string {
    const auto port = origin.find(':', std::string_view{"http://"}.size());
    return "http://" + std::string{host} + std::string{port == origin.npos ? std::string_view{} : origin.substr(port)};
}

inline auto Replace(const std::string& url, std::string_view origin, std::string_view direct) -> std::string {
    return !origin.empty() && OriginOf(url) == origin ? std::string{direct} + url.substr(origin.size()) : url;
}

// Joins the network of the server of this url. Takes up to half a minute: for a worker thread.
// `get` answers with the body of a url, empty on an error. false: the download stays on the router.
// true: call Leave() at its end.
auto Enter(const std::string& url, const std::function<std::string(const std::string&)>& get, const std::function<bool()>& cancelled) -> bool;
// The console goes back to its own Wi-Fi a little later, so the next file of a queue finds the network still there.
void Leave();
// The server of this url does not answer in the direct network: goes back now and waits for the own network.
// The next downloads from it stay on the router for a while. false: the url did not go through the direct network.
auto GiveUp(const std::string& url) -> bool;
// The address to use for a url now: that of the direct network while the console is in it.
// A url of another server ends an unused direct network first.
auto Map(const std::string& url) -> std::string;

void Tick(); // once a second: ends a network that nobody uses
void Exit(); // before nifmExit

} // namespace sphaira::direct_link
