#pragma once

// Finds the other consoles of the home network. Every Hub answers the nxlink search (source/nxlink.cpp):
// "nxboot" to UDP 28280, and "bootnx" comes back to UDP 28771 of the asker. The answer says only that a Hub
// runs there; what it offers is asked by the caller. Sockets only, no libnx: tests/test_console_find.cpp.

#include <algorithm>
#include <chrono>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace sphaira::console_find {

inline constexpr uint16_t ASK_PORT = 28280;
inline constexpr uint16_t ANSWER_PORT = 28771;

struct Fd {
    explicit Fd(int fd) : fd{fd} {}
    ~Fd() {
        if (fd >= 0) {
            close(fd);
        }
    }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    int fd;
};

// one round: asks every address of `targets` and collects the answers for `window_ms`. `own` (network byte
// order) is left out. A new socket each time, since one that was open during a sleep gets nothing any more.
inline auto AskHubs(std::span<const in_addr_t> targets, in_addr_t own, int window_ms, const std::function<bool()>& stop) -> std::vector<std::string> {
    std::vector<std::string> out;
    Fd s{socket(AF_INET, SOCK_DGRAM, 0)};
    const int on = 1;
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port = htons(ANSWER_PORT);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (s.fd < 0 || setsockopt(s.fd, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on))
        || setsockopt(s.fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on))
        || bind(s.fd, reinterpret_cast<const sockaddr*>(&local), sizeof(local))) {
        return out;
    }
    for (const auto target : targets) {
        sockaddr_in to{};
        to.sin_family = AF_INET;
        to.sin_port = htons(ASK_PORT);
        to.sin_addr.s_addr = target;
        sendto(s.fd, "nxboot", 6, 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to));
    }

    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds{window_ms};
    while (!stop() && std::chrono::steady_clock::now() < until) {
        pollfd p{s.fd, POLLIN, 0};
        if (poll(&p, 1, 50) <= 0) {
            continue;
        }
        char text[16];
        sockaddr_in from{};
        socklen_t len = sizeof(from);
        const auto n = recvfrom(s.fd, text, sizeof(text), 0, reinterpret_cast<sockaddr*>(&from), &len);
        if (n < 0) {
            break;
        }
        if (n != 6 || std::memcmp(text, "bootnx", 6) || from.sin_addr.s_addr == own) {
            continue;
        }
        char ip[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
        if (std::ranges::find(out, std::string_view{ip}) == out.end()) {
            out.emplace_back(ip);
        }
    }
    return out;
}

// whether something listens there. A console that is on refuses a closed port at once, so this costs the
// wait only when the console is gone.
inline auto PortOpen(const std::string& ip, uint16_t port, int timeout_ms) -> bool {
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &to.sin_addr) != 1) {
        return false;
    }
    Fd s{socket(AF_INET, SOCK_STREAM, 0)};
    if (s.fd < 0) {
        return false;
    }
    fcntl(s.fd, F_SETFL, fcntl(s.fd, F_GETFL, 0) | O_NONBLOCK);
    if (!connect(s.fd, reinterpret_cast<const sockaddr*>(&to), sizeof(to))) {
        return true;
    }
    pollfd p{s.fd, POLLOUT, 0};
    if (errno != EINPROGRESS || poll(&p, 1, timeout_ms) <= 0) {
        return false;
    }
    int error = -1;
    socklen_t len = sizeof(error);
    return !getsockopt(s.fd, SOL_SOCKET, SO_ERROR, &error, &len) && !error;
}

} // namespace sphaira::console_find
