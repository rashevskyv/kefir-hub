// The search for the other console, over the loopback: a stand-in Hub answers the way source/nxlink.cpp does.
#include "console_find.hpp"

#include <cassert>
#include <thread>

using namespace sphaira::console_find;

int main() {
    const auto loopback = htonl(INADDR_LOOPBACK);
    const auto never = [] { return false; };

    Fd hub{socket(AF_INET, SOCK_DGRAM, 0)};
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_port = htons(ASK_PORT);
    at.sin_addr.s_addr = loopback;
    assert(!bind(hub.fd, reinterpret_cast<const sockaddr*>(&at), sizeof(at)));
    std::thread answer{[&hub] {
        for (int round = 0; round < 2; round++) {
            char ask[16];
            sockaddr_in from{};
            socklen_t len = sizeof(from);
            assert(recvfrom(hub.fd, ask, sizeof(ask), 0, reinterpret_cast<sockaddr*>(&from), &len) == 6);
            assert(!std::memcmp(ask, "nxboot", 6));
            from.sin_port = htons(ANSWER_PORT);
            for (const auto* text : {"bootnx", "nobody", "bootnx"}) { // a stray packet and a second answer change nothing
                sendto(hub.fd, text, 6, 0, reinterpret_cast<const sockaddr*>(&from), sizeof(from));
            }
        }
    }};
    const in_addr_t targets[]{loopback};
    const auto found = AskHubs(targets, 0, 300, never);
    assert(found.size() == 1 && found[0] == "127.0.0.1");
    assert(AskHubs(targets, loopback, 300, never).empty()); // its own answer
    answer.join();
    assert(AskHubs(targets, 0, 5000, [] { return true; }).empty()); // cancelled: no wait

    Fd server{socket(AF_INET, SOCK_STREAM, 0)};
    at.sin_port = 0;
    assert(!bind(server.fd, reinterpret_cast<const sockaddr*>(&at), sizeof(at)) && !listen(server.fd, 1));
    socklen_t len = sizeof(at);
    assert(!getsockname(server.fd, reinterpret_cast<sockaddr*>(&at), &len));
    assert(PortOpen("127.0.0.1", ntohs(at.sin_port), 300));
    close(server.fd);
    server.fd = -1;
    assert(!PortOpen("127.0.0.1", ntohs(at.sin_port), 300));
    assert(!PortOpen("not an address", 80, 300));
    return 0;
}
