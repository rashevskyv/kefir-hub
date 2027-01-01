// g++ -std=c++20 -I sphaira/include tests/test_direct_link.cpp -o /tmp/test_direct_link && /tmp/test_direct_link
#include "direct_link.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using namespace sphaira::direct_link;

    assert(OriginOf("http://192.168.0.2:8080/a/b.nsp") == "http://192.168.0.2:8080");
    assert(OriginOf("http://192.168.0.2") == "http://192.168.0.2");
    assert(OriginOf("http://pc?x=1") == "http://pc");
    for (const char* url : {"", "http://", "http:///a", "https://192.168.0.2/a", "ftp://192.168.0.2/a", "http://me:pw@192.168.0.2/a"}) {
        assert(OriginOf(url).empty());
    }

    assert(DirectOrigin("http://192.168.0.2:8080", "192.168.137.1") == "http://192.168.137.1:8080");
    assert(DirectOrigin("http://pc", "10.42.0.1") == "http://10.42.0.1");

    const auto map = [](const char* url) { return Replace(url, "http://192.168.0.2:80", "http://192.168.137.1:80"); };
    assert(map("http://192.168.0.2:80/a b/c.nsp?x") == "http://192.168.137.1:80/a b/c.nsp?x");
    assert(map("http://192.168.0.2:80") == "http://192.168.137.1:80");
    // another port or a longer address is another server
    assert(map("http://192.168.0.2:8080/a") == "http://192.168.0.2:8080/a");
    assert(map("http://192.168.0.20/a") == "http://192.168.0.20/a");
    assert(Replace("ftp://x/a", "", "http://y") == "ftp://x/a"); // no origin: nothing is changed

    const Offer good{"Hub-1", "12345678", "192.168.137.1"};
    assert(IsUsable(good));
    assert(!IsUsable({}));
    assert(!IsUsable({"", good.key, good.host}));
    assert(!IsUsable({std::string(33, 'a'), good.key, good.host}));
    assert(!IsUsable({good.ssid, "1234567", good.host}));
    assert(!IsUsable({good.ssid, std::string(64, 'a'), good.host}));
    assert(!IsUsable({good.ssid, good.key, "8.8.8.8"}));            // only a local address
    assert(!IsUsable({good.ssid, good.key, "192.168.1.1@evil.com"})); // only an address

    std::puts("test_direct_link: ok");
    return 0;
}
