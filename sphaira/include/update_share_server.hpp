#pragma once

// The sockets of update_share_net.cpp, and the server that gives an update file to the receiving system.

#include "defines.hpp"
#include "log.hpp"
#include "update_share.hpp"
#include "utils/thread.hpp"
#include "yati/source/base.hpp"

#include <arpa/inet.h>
#include <atomic>
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <malloc.h> // memalign: the CI devkitPro image has no std::aligned_alloc
#include <memory>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <string>
#include <switch.h>
#include <sys/socket.h>
#include <unistd.h>

namespace sphaira::update_share {

inline constexpr size_t BUFFER_SIZE = 1024 * 1024;
inline constexpr size_t MAX_SEND = 1024 * 128;
inline constexpr u64 SECOND = 1'000'000'000;

inline auto Now() -> u64 {
    return armTicksToNs(armGetSystemTick());
}

inline auto AddressText(u32 ip) -> std::string {
    const in_addr a{htonl(ip)};
    char buf[INET_ADDRSTRLEN]{};
    inet_ntop(AF_INET, &a, buf, sizeof(buf));
    return buf;
}

inline auto OwnAddress() -> u32 {
    u32 ip{};
    return R_SUCCEEDED(nifmGetCurrentIpAddress(&ip)) ? ntohl(ip) : 0;
}

// sends or receives exactly `size` bytes on a non-blocking socket; `stop` is asked at least every 100 ms.
template <typename Stop>
bool Transfer(int fd, void* data, size_t size, bool sending, const Stop& stop) {
    auto* p = static_cast<u8*>(data);
    while (size) {
        if (stop()) {
            return false;
        }
        pollfd pfd{fd, static_cast<short>(sending ? POLLOUT : POLLIN), 0};
        const auto ready = poll(&pfd, 1, 100);
        if (ready < 0) {
            return false;
        } else if (!ready) {
            continue;
        }
        const auto n = sending ? send(fd, p, std::min(size, MAX_SEND), 0) : recv(fd, p, size, 0);
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            continue;
        } else if (n <= 0) {
            return false;
        }
        p += n;
        size -= n;
    }
    return true;
}

inline void SetNonBlocking(int fd) {
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
}

// -1 on failure. Set before listen(): accepted sockets inherit it.
inline int Listen(u16 port) {
    const auto fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }
    const int on = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
    for (const auto option : {SO_SNDBUF, SO_RCVBUF}) {
        for (int size = 1024 * 1024; size >= 1024 * 128 && setsockopt(fd, SOL_SOCKET, option, &size, sizeof(size)); size /= 2);
    }
    // ShareBridge measured 40 KiB/s on connections of a console to its own address. An Ethernet sized
    // segment instead of the loopback one is a guess at the cause; the log line at the end has the speed.
    const int segment = 1460;
    const auto segment_rc = setsockopt(fd, IPPROTO_TCP, TCP_MAXSEG, &segment, sizeof(segment));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) || listen(fd, 2)) {
        log_write("[UPDATE] cannot listen on %u: %d\n", port, errno);
        close(fd);
        return -1;
    }
    SetNonBlocking(fd); // a connection that ends between poll() and accept() must not block accept()
    log_write("[UPDATE] listening on %u, segment size set: %d\n", port, !segment_rc);
    return fd;
}

// one connection within 100 ms, or -1.
inline int Accept(int listener, u32& peer) {
    pollfd pfd{listener, POLLIN, 0};
    if (poll(&pfd, 1, 100) <= 0) {
        return -1;
    }
    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    const auto fd = accept(listener, reinterpret_cast<sockaddr*>(&addr), &len);
    if (fd >= 0) {
        SetNonBlocking(fd);
        peer = ntohl(addr.sin_addr.s_addr);
    }
    return fd;
}

// serves an update file to the receiving system, which is `peer` or, installing here, this console.
struct FileServer {
    FileServer(const Package& package, yati::source::Base* source, u32 peer) : m_package{package}, m_source{source}, m_peer{peer} {}

    ~FileServer() {
        m_stop = true;
        m_thread.reset();
        if (m_listener >= 0) {
            close(m_listener);
        }
    }

    Result Start() {
        m_buffer.reset(static_cast<u8*>(memalign(0x1000, BUFFER_SIZE)));
        R_UNLESS(m_buffer, Result_UpdatePeerLost);
        m_listener = Listen(CONTENT_PORT);
        R_UNLESS(m_listener >= 0, Result_UpdatePeerLost);
        m_thread = std::make_unique<utils::Async>([this]() { Loop(); });
        R_UNLESS(m_thread->Started(), Result_UpdatePeerLost);
        R_SUCCEED();
    }

    auto Finished() const { return m_finished.load(); }
    auto Served() const { return m_served.load(); }
    // the reason this transfer cannot finish any more; 0 while it can.
    Result Failure() const {
        if (const auto rc = m_failure.load()) {
            return rc;
        }
        // the receiving system does not come back on a new connection
        const auto broken = m_broken_at.load();
        return broken && Now() - broken > 15 * SECOND ? static_cast<Result>(Result_UpdatePeerLost) : Result{0};
    }

private:
    void Loop() {
        const auto stop = [this]() { return m_stop.load(); };
        while (!m_stop) {
            u32 peer{};
            const auto fd = Accept(m_listener, peer);
            if (fd < 0) {
                continue;
            }
            ON_SCOPE_EXIT(close(fd));
            if (peer != m_peer && !(m_peer == OwnAddress() && peer == INADDR_LOOPBACK)) {
                log_write("[UPDATE] refused a connection from %s\n", AddressText(peer).c_str());
                continue;
            }
            m_broken_at = 0;
            const ServeIo io{
                [&](void* buf, size_t size) { return Transfer(fd, buf, size, false, stop); },
                [&](const void* buf, size_t size) { return Transfer(fd, const_cast<void*>(buf), size, true, stop); },
                [&](void* buf, s64 offset, size_t size) {
                    u64 done{};
                    auto rc = m_source->Read(buf, offset, size, &done);
                    if (R_SUCCEEDED(rc) && done != size) {
                        rc = Result_StreamUnexpectedEof;
                    }
                    if (R_FAILED(rc)) {
                        m_failure = rc;
                    }
                    return R_SUCCEEDED(rc);
                },
                [this](s64 served) { m_served = served; },
            };
            const auto end = Serve(m_package, io, m_buffer.get(), BUFFER_SIZE);
            log_write("[UPDATE] served %ld of %ld bytes, end %d\n", m_served.load(), m_package.total, static_cast<int>(end));
            if (end == ServeEnd::Finished) {
                // like a sending console: close our side, the receiving system closes its own
                shutdown(fd, SHUT_WR);
                const auto until = Now() + 5 * SECOND;
                u8 byte{};
                Transfer(fd, &byte, 1, false, [&]() { return m_stop || Now() > until; });
                m_finished = true;
                return;
            }
            if (end == ServeEnd::Refused) {
                m_failure = Result_UpdateFileIncomplete;
            }
            if (m_failure.load()) {
                return;
            }
            m_broken_at = Now();
        }
    }

private:
    struct Free { void operator()(u8* p) const { std::free(p); } };

    const Package& m_package;
    yati::source::Base* m_source;
    const u32 m_peer;
    int m_listener{-1};
    std::unique_ptr<u8, Free> m_buffer{};
    std::atomic<bool> m_stop{};
    std::atomic<bool> m_finished{};
    std::atomic<s64> m_served{};
    std::atomic<u64> m_broken_at{};
    std::atomic<Result> m_failure{};
    std::unique_ptr<utils::Async> m_thread{};
};

} // namespace sphaira::update_share
