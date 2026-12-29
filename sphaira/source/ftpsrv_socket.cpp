#include "ftpsrv_socket.hpp"

#include <cerrno>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

extern "C" {
#include <switch/services/bsd.h>
}

extern "C" int _convert_errno(int bsd_errno);

namespace {

using sphaira::ftpsrv::FtpSocketFailure;

thread_local FtpSocketFailure g_failure;
thread_local bool g_sent;
thread_local bool g_opening_listener;
thread_local bool g_listener_is_fd_zero;

auto BsdFailure(const char* step) -> FtpSocketFailure {
    return {step, g_bsdErrno > 0 ? _convert_errno(g_bsdErrno) : 0, g_bsdResult};
}

void RecordPressure(const char* step) {
    const auto failure = BsdFailure(step);
    if (!g_failure.step && (failure.error == ENOBUFS || failure.error == ENOMEM ||
        failure.error == EMFILE || failure.error == ENFILE)) {
        g_failure = failure;
    }
}

} // namespace

// Only the ftpsrv target calls these adapters. Preserve the library's return values
// and capture the error before its cleanup overwrites the thread's last BSD result.
extern "C" int HubFtpBsdSocket(int domain, int type, int protocol) {
    const auto fd = bsdSocket(domain, type, protocol);
    if (g_opening_listener) {
        g_listener_is_fd_zero = fd == 0;
    } else if (fd < 0) {
        RecordPressure("socket()");
    }
    return fd;
}

extern "C" int HubFtpBsdAccept(int fd, sockaddr* address, socklen_t* size) {
    const auto client = bsdAccept(fd, address, size);
    if (client < 0) {
        RecordPressure("accept()");
        return client;
    }

    // A client that vanishes (sleep, Wi-Fi lost) sends no FIN. BSD asks after 2 hours by default, and until then the
    // session keeps its file open: no delete, rename or upload. Ask after 30 s of silence, end the session after 60 s.
    const auto set = [client](int level, int name, int value) {
        bsdSetSockOpt(client, level, name, &value, sizeof(value));
    };
    set(SOL_SOCKET, SO_KEEPALIVE, 1);
    set(IPPROTO_TCP, TCP_KEEPINTVL, 10);
    set(IPPROTO_TCP, TCP_KEEPCNT, 3);
    set(IPPROTO_TCP, TCP_KEEPIDLE, 30); // last: it starts the timer with the values above
    return client;
}

extern "C" int HubFtpBsdGetSockName(int fd, sockaddr* address, socklen_t* size) {
    const auto rc = bsdGetSockName(fd, address, size);
    if (rc < 0) {
        RecordPressure("getsockname()");
    }
    return rc;
}

extern "C" ssize_t HubFtpBsdSend(int fd, const void* data, size_t size, int flags) {
    const auto sent = bsdSend(fd, data, size, flags);
    if (sent < 0) {
        RecordPressure("send()");
    }
    g_sent |= sent > 0;
    return sent;
}

namespace sphaira::ftpsrv {

auto StartFtpListener(const FtpSrvConfig& config) -> FtpSocketFailure {
    // Reserve a socket until the listener is ready so opening the port
    // cannot consume the only socket BSD had available for a client.
    const auto spare = bsdSocket(AF_INET, SOCK_STREAM, 0);
    if (spare < 0) {
        return BsdFailure("socket() probe");
    }

    g_opening_listener = true;
    const auto rc = ftpsrv_init(&config);
    g_opening_listener = false;
    const auto failure = rc < 0 ? BsdFailure("socket()/bind()/listen()") : FtpSocketFailure{};
    bsdClose(spare);
    return failure;
}

auto PollFtpListener(bool& served) -> FtpSocketFailure {
    g_failure = {};
    g_sent = false;
    const auto rc = ftpsrv_loop(100);
    served = g_sent;
    if (g_failure.step) {
        return g_failure;
    }
    return rc != FTP_API_LOOP_ERROR_OK ? BsdFailure("poll()/listener") : FtpSocketFailure{};
}

void StopFtpListener() {
    ftpsrv_exit();
    // The upstream NX socket backend treats fd 0 as invalid when closing.
    if (g_listener_is_fd_zero) {
        bsdClose(0);
        g_listener_is_fd_zero = false;
    }
}

} // namespace sphaira::ftpsrv
