// Host test for sphaira/include/nextendo_hosts.hpp (removal of what Nextendo left on the card)

#include "nextendo_hosts.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::nextendo;

int main() {
    assert(HasMark("# ====\n# NEXTENDO NETWORK - Atmosphere DNS-MITM\n"));
    assert(!HasMark("127.0.0.1 x\n") && !HasMark(std::string(600, '#') + "NEXTENDO NETWORK - Atmosphere DNS-MITM"));

    const std::vector<std::string> ips{kServerIp, kServerIpNncs2, std::string{kBrowserCheckIp}};
    const std::string check = std::string{kBrowserCheckIp} + " bvc-hac-lp1.cdn.nintendo.net\n";
    const std::string mine = "127.0.0.1 *.example.com\r\n# 51.178.29.194 comment\n";

    auto s = SplitServerLines(mine + check, ips);
    assert(s.rest == mine && s.browser_check && !s.nextendo);
    s = SplitServerLines(mine + "51.178.29.194 *.nintendo.com\n", ips);
    assert(s.rest == mine && s.nextendo);

    // the browser check line goes only when it points at one of the given addresses
    assert(WithoutBrowserCheckLine(mine + check, ips) == mine);
    const std::string other = "10.0.0.1 bvc-hac-lp1.cdn.nintendo.net\n";
    assert(WithoutBrowserCheckLine(other, ips) == other);

    std::puts("test_nextendo_hosts: ok");
    return 0;
}
