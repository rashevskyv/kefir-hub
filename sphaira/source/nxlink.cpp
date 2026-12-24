// very quick and dirty way to talk to nxlink-pc
#include "nxlink.h"
#include "defines.hpp"
#include "nro.hpp"
#include "log.hpp"
#include "fs.hpp"

#include <cstring>
#include <vector>
#include <mutex>
#include <string>
// #include <string_view>

#include <zlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <poll.h>

namespace {

using Socket = int;
constexpr s32 SERVER_PORT = NXLINK_SERVER_PORT;
constexpr s32 CLIENT_PORT = NXLINK_CLIENT_PORT;
constexpr s32 ZLIB_CHUNK = 0x4000;

constexpr s32 ERR_OK = 0;
constexpr s32 ERR_FILE = -1;
constexpr s32 ERR_SPACE = -2;
constexpr s32 ERR_MEM = -3;

constexpr const char UDP_MAGIC_SERVER[] = {"nxboot"};
constexpr const char UDP_MAGIC_CLIENT[] = {"bootnx"};

Thread g_thread{};
std::mutex g_mutex{};
std::atomic_bool g_quit{false};
bool g_is_running{false}; // guarded by g_mutex (nxlinkInitialize/nxlinkExit)
NxlinkCallback g_callback{};

struct SocketWrapper {
    SocketWrapper(Socket socket) : sock{socket} {
        this->nonBlocking();
    }
    SocketWrapper(int af, int type, int proto) {
        this->sock = socket(af, type, proto);
        this->nonBlocking();
    }
    ~SocketWrapper() {
        if (this->sock >= 0) {
            shutdown(this->sock, SHUT_RDWR);
            close(this->sock);
        }
    }
    SocketWrapper(const SocketWrapper&) = delete;
    SocketWrapper& operator=(const SocketWrapper&) = delete;
    SocketWrapper(SocketWrapper&& other) noexcept : sock{other.sock} {
        other.sock = -1;
    }
    SocketWrapper& operator=(SocketWrapper&& other) noexcept {
        if (this != &other) {
            if (this->sock >= 0) {
                shutdown(this->sock, SHUT_RDWR);
                close(this->sock);
            }
            this->sock = other.sock;
            other.sock = -1;
        }
        return *this;
    }
    void nonBlocking() {
        if (sock >= 0) {
            fcntl(sock, F_SETFL, fcntl(sock, F_GETFL) | O_NONBLOCK);
        }
    }
    operator int() const { return this->sock; }
    Socket sock{-1};
};

struct ZlibWrapper {
    ZlibWrapper() { inflateInit(&strm); }
    ZlibWrapper(u8* out, size_t size) {
        inflateInit(&strm);
        strm.avail_out = size;
        strm.next_out = out;
    }
    ~ZlibWrapper() { inflateEnd(&strm); }
    z_stream* operator&() { return &this->strm; }
    int Inflate(int flush) { return inflate(&this->strm, flush); }
    void Setup(u8* in, size_t size) {
        strm.next_in = in;
        strm.avail_in = size;
    }
    z_stream strm{};
};

void WriteCallbackNone(NxlinkCallbackType type) {
    if (!g_callback) {
        return;
    }
    NxlinkCallbackData data = {type};
    g_callback(&data);
}

void WriteCallbackFile(NxlinkCallbackType type, const char* name) {
    if (!g_callback || !name) {
        return;
    }
    NxlinkCallbackData data = {type};
    std::strncpy(data.file.filename, name, sizeof(data.file.filename) - 1);
    data.file.filename[sizeof(data.file.filename) - 1] = '\0';
    g_callback(&data);
}

void WriteCallbackProgress(NxlinkCallbackType type, s64 offset, s64 size) {
    if (!g_callback) {
        return;
    }
    NxlinkCallbackData data = {type};
    data.progress.offset = offset;
    data.progress.size = size;
    g_callback(&data);
}

auto recvall(int sock, void* buf, int size) -> bool {
    auto p = static_cast<u8*>(buf);
    int got{}, left{size};
    while (!g_quit && got < size) {
        const auto len = recv(sock, p + got, left, 0);
        if (len == -1) {
            if (errno != EWOULDBLOCK && errno != EAGAIN) {
                return false;
            }
            svcSleepThread(1e+6);
        } else if (!len) {
            // the peer closed: recv keeps returning 0, so without this the loop
            // spins on a dead socket forever (no sleep, no progress).
            return false;
        } else {
            got += len;
            left -= len;
        }
    }
    return !g_quit;
}

auto sendall(Socket sock, const void* buf, int size) -> bool {
    auto p = static_cast<const u8*>(buf);
    int sent{}, left{size};
    while (!g_quit && sent < size) {
        const auto len = send(sock, p + sent, left, 0);
        if (len == -1) {
            if (errno != EWOULDBLOCK && errno != EAGAIN) {
                return false;
            }
            svcSleepThread(1e+6);
            // len is -1: falling through would rewind the offset past the buffer.
            continue;
        }
        sent += len;
        left -= len;
    }
    return !g_quit;
}

auto get_file_data(Socket sock, int max) -> std::vector<u8> {
    std::vector<u8> buf(max);
    std::vector<u8> chunk(ZLIB_CHUNK);
    ZlibWrapper zlib{buf.data(), buf.size()};
    u32 want{};

    while (zlib.strm.total_out < buf.size()) {
        if (g_quit) {
            return {};
        }

        if (!recvall(sock, &want, sizeof(want))) {
            return {};
        }

        // clamping instead would leave the rest of the chunk in the stream and
        // desync every following read.
        if (want > chunk.size()) {
            log_write("nxlink chunk too big: %u\n", want);
            return {};
        }

        if (!recvall(sock, chunk.data(), want)) {
            return {};
        }

        WriteCallbackProgress(NxlinkCallbackType_WriteProgress, want, max);
        zlib.Setup(chunk.data(), want);
        // the loop only ends on total_out == max, so a stream that ends (or
        // breaks) early has to be caught here or we ask a finished sender for
        // more data forever.
        const auto zlib_rc = zlib.Inflate(Z_NO_FLUSH);
        if (zlib_rc == Z_STREAM_END) {
            break;
        }
        if (zlib_rc != Z_OK) {
            log_write("nxlink inflate failed: %d\n", zlib_rc);
            return {};
        }
    }

    // a truncated transfer must not be written out as if it were complete.
    if (zlib.strm.total_out != buf.size()) {
        log_write("nxlink short transfer: %lu of %zu\n", zlib.strm.total_out, buf.size());
        return {};
    }

    return buf;
}

void loop(void* args) {
    log_write("in nxlink thread func\n");
    const sockaddr_in servaddr{
        .sin_family = AF_INET,
        .sin_port = htons(SERVER_PORT),
        .sin_addr = htonl(INADDR_ANY),
    };

    Result rc;

    const auto poll_network_change = []() -> bool {
        static u32 current_addr, subnet_mask, gateway, primary_dns_server, secondary_dns_server;
        u32 t_current_addr, t_subnet_mask, t_gateway, t_primary_dns_server, t_secondary_dns_server;

        if (R_FAILED(nifmGetCurrentIpConfigInfo(&t_current_addr, &t_subnet_mask, &t_gateway, &t_primary_dns_server, &t_secondary_dns_server))) {
            return true;
        }

        if (current_addr != t_current_addr || subnet_mask != t_subnet_mask || gateway != t_gateway || primary_dns_server != t_primary_dns_server || secondary_dns_server != t_secondary_dns_server) {
            current_addr = t_current_addr;
            subnet_mask = t_subnet_mask;
            gateway = t_gateway;
            primary_dns_server = t_primary_dns_server;
            secondary_dns_server = t_secondary_dns_server;
            return true;
        }

        return false;
    };

    bool bind_failed = false;
    bool socket_failed = false;
    int socket_retry_ticks = 0;
    while (!g_quit) {
        svcSleepThread(100'000'000);
        if (socket_retry_ticks > 0) {
            --socket_retry_ticks;
            continue;
        }

        if (g_quit || poll_network_change()) {
            continue;
        }

        SocketWrapper sock{AF_INET, SOCK_STREAM, 0};
        SocketWrapper sock_udp{sock < 0 ? -1 : socket(AF_INET, SOCK_DGRAM, 0)};
        if (sock < 0 || sock_udp < 0) {
            const int error = errno;
            if (!socket_failed) {
                log_write("[NXLINK] %s socket() failed: %d %s (retrying every 5 s)\n",
                    sock < 0 ? "TCP" : "UDP", error, std::strerror(error));
            }
            socket_failed = true;
            socket_retry_ticks = 49;
            continue;
        }
        socket_failed = false;

        u32 tmpval = 1;
        if (0 > setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &tmpval, sizeof(tmpval))) {
            log_write("set sockopt(): 0x%X\n", socketGetLastResult());
            continue;
        }

        if (0 > setsockopt(sock_udp, SOL_SOCKET, SO_REUSEADDR, &tmpval, sizeof(tmpval))) {
            log_write("set sockopt(): 0x%X\n", socketGetLastResult());
            continue;
        }

        if (0 > bind(sock, (const sockaddr*)&servaddr, sizeof(servaddr))) {
            // the port is taken (another Hub or an old session): retrying every 100 ms wrote 500 000 log lines in a
            // day. Log the first failure of a streak, retry once a second.
            if (!bind_failed) {
                bind_failed = true;
                log_write("failed to get bind(sock): 0x%X (retrying quietly every second)\n", socketGetLastResult());
            }
            svcSleepThread(900'000'000ULL);
            continue;
        }
        bind_failed = false;

        if (0 > bind(sock_udp, (const sockaddr*)&servaddr, sizeof(servaddr))) {
            log_write("failed to get bind(sock_udp): 0x%X\n", socketGetLastResult());
            continue;
        }

        if (0 > listen(sock, 10)) {
            log_write("failed to get listen: 0x%X\n", socketGetLastResult());
            continue;
        }

        sockaddr_in sa_remote{};

        pollfd pfds[2];
        pfds[0].fd = sock;
        pfds[0].events = POLLIN;
        pfds[1].fd = sock_udp;
        pfds[1].events = POLLIN;

        while (!g_quit) {
            auto poll_rc = poll(pfds, std::size(pfds), 1000/60);
            if (poll_rc < 0) {
                break;
            } else if (poll_rc == 0) {
                continue;
            } else if ((pfds[0].revents & (POLLERR|POLLHUP|POLLNVAL)) || (pfds[1].revents & (POLLERR|POLLHUP|POLLNVAL))) {
                break;
            }

            if (pfds[1].revents & POLLIN) {
                char recvbuf[6];
                socklen_t from_len = sizeof(sa_remote);
                auto udp_len = recvfrom(sock_udp, recvbuf, sizeof(recvbuf), 0, (sockaddr*)&sa_remote, &from_len);
                if (udp_len == sizeof(recvbuf) && !std::strncmp(recvbuf, UDP_MAGIC_SERVER, std::strlen(UDP_MAGIC_SERVER))) {
                    // log_write("got udp len: %d - %.*s\n", udp_len, udp_len, recvbuf);
                    sa_remote.sin_family = AF_INET;
                    sa_remote.sin_port = htons(NXLINK_CLIENT_PORT);
                    udp_len = sendto(sock_udp, UDP_MAGIC_CLIENT, std::strlen(UDP_MAGIC_CLIENT), 0, (const sockaddr*)&sa_remote, sizeof(sa_remote));
                    if (udp_len != std::strlen(UDP_MAGIC_CLIENT)) {
                        log_write("nxlink failed to send udp packet\n");
                        continue;
                    }
                }
            }

            if (!(pfds[0].revents & POLLIN)) {
                continue; // only a search over UDP: accept() would block here until somebody connects
            }

            socklen_t accept_len = sizeof(sa_remote);
            SocketWrapper connfd = accept(sock, (sockaddr*)&sa_remote, &accept_len);
            if (connfd < 0) {
                continue;
            }
            WriteCallbackNone(NxlinkCallbackType_Connected);

            u32 namelen{};
            if (!recvall(connfd, &namelen, sizeof(namelen))) {
                log_write("failed to get name: 0x%X\n", socketGetLastResult());
                continue;
            }

            fs::FsPath name{};
            if (namelen >= sizeof(name)) {
                log_write("namelen is bigger than name: 0x%X\n", socketGetLastResult());
                continue;
            }

            if (!recvall(connfd, name, namelen)) {
                log_write("failed to get name: 0x%X\n", socketGetLastResult());
                continue;
            }

            log_write("got name: %s\n", name.s);

            u32 filesize{};
            if (!recvall(connfd, &filesize, sizeof(filesize))) {
                log_write("failed to get filesize: 0x%X\n", socketGetLastResult());
                continue;
            }

            // check that we have enough space
            fs::FsNativeSd fs;
            s64 sd_storage_space_free;
            if (R_FAILED(fs.GetFreeSpace("/", &sd_storage_space_free)) || filesize >= sd_storage_space_free) {
                sendall(connfd, &ERR_SPACE, sizeof(ERR_SPACE));
                continue;
            }

            // tell nxlink that we want this file
            if (!sendall(connfd, &ERR_OK, sizeof(ERR_OK))) {
                log_write("failed to tell nxlink that we want the file: 0x%X\n", socketGetLastResult());
                continue;
            }

            // todo: verify nro magic here
            WriteCallbackFile(NxlinkCallbackType_WriteBegin, name);
            const auto file_data = get_file_data(connfd, filesize);
            WriteCallbackFile(NxlinkCallbackType_WriteEnd, name);

            if (file_data.empty()) {
                continue;
            }

            std::string name_str = name.s;
            if (name_str.starts_with("sdmc:/")) {
                name_str = name_str.substr(5);
            } else if (name_str.starts_with("sdmc:")) {
                name_str = name_str.substr(5);
            }
            if (!name_str.starts_with("/")) {
                name_str = "/switch/" + name_str;
            }
            const fs::FsPath path{name_str};

            if (R_FAILED(rc = fs.CreateDirectoryRecursivelyWithPath(path))) {
                sendall(connfd, &ERR_FILE, sizeof(ERR_FILE));
                log_write("failed to create directories: %X\n", rc);
                continue;
            }

            // this is the path we will write to
            const auto temp_path = path + "~";
            if (R_FAILED(rc = fs.CreateFile(temp_path, file_data.size(), 0)) && rc != FsError_PathAlreadyExists) {
                sendall(connfd, &ERR_FILE, sizeof(ERR_FILE));
                log_write("failed to create file: %X\n", rc);
                continue;
            }
            ON_SCOPE_EXIT(fs.DeleteFile(temp_path));

            {
                fs::File f;
                if (R_FAILED(rc = fs.OpenFile(temp_path, FsOpenMode_Write, &f))) {
                    sendall(connfd, &ERR_FILE, sizeof(ERR_FILE));
                    log_write("failed to open file %X\n", rc);
                    continue;
                }

                if (R_FAILED(rc = f.SetSize(file_data.size()))) {
                    sendall(connfd, &ERR_FILE, sizeof(ERR_FILE));
                    log_write("failed to set file size: 0x%X\n", socketGetLastResult());
                    continue;
                }

                u64 offset = 0;
                while (offset < file_data.size()) {
                    svcSleepThread(YieldType_WithoutCoreMigration);

                    u64 chunk_size = ZLIB_CHUNK;
                    if (offset + chunk_size > file_data.size()) {
                        chunk_size = file_data.size() - offset;
                    }
                    if (R_FAILED(rc = f.Write(offset, file_data.data() + offset, chunk_size, FsWriteOption_None))) {
                        break;
                    }
                    offset += chunk_size;
                }

                if (R_FAILED(rc)) {
                    sendall(connfd, &ERR_FILE, sizeof(ERR_FILE));
                    log_write("failed to write: 0x%X\n", socketGetLastResult());
                    continue;
                }
            }

            fs.Commit();
            fsdevCommitDevice("sdmc");

            if (R_FAILED(rc = fs.DeleteFile(path)) && rc != FsError_PathNotFound) {
                log_write("failed to delete %X\n", rc);
                continue;
            }

            if (R_FAILED(rc = fs.RenameFile(temp_path, path))) {
                log_write("failed to rename %X\n", rc);
                continue;
            }

            fs.Commit();
            fsdevCommitDevice("sdmc");

            if (!sendall(connfd, &ERR_OK, sizeof(ERR_OK))) {
                log_write("failed to send ok message: 0x%X\n", socketGetLastResult());
                continue;
            }

            if (R_SUCCEEDED(sphaira::nro_verify(file_data))) {
                std::string args{};

                // try and get args
                u32 args_len{};
                char args_buf[256]{};
                if (recvall(connfd, &args_len, sizeof(args_len))) {
                    args_len = std::min<u32>(args_len, sizeof(args_buf) - 1);
                    if (recvall(connfd, args_buf, args_len) && args_len > 0) {
                        args_buf[args_len] = '\0';
                        // change NULL into spaces
                        for (u32 i = 0; i < args_len; i++) {
                            if (args_buf[i] == '\0') {
                                args_buf[i] = ' ';
                            }
                        }
                        args += args_buf;
                    }
                }

                // this allows for nxlink server to be activated
                char nxlinked[17]{};
                std::snprintf(nxlinked, sizeof(nxlinked), "%08X_NXLINK_", sa_remote.sin_addr.s_addr);
                if (!args.empty()) {
                    args += ' ';
                }
                args += nxlinked;

                // log_write("launching with: %s %s\n", path.c_str(), args.c_str());
                if (R_SUCCEEDED(sphaira::nro_launch(path.s, args))) {
                    g_quit = true;
                }
            }
        }
    }
}

} // namespace

extern "C" {

bool nxlinkInitialize(NxlinkCallback callback) {
    std::scoped_lock lock{g_mutex};
    if (g_is_running) {
        return false;
    }

    g_callback = callback;
    g_quit = false;

    Result rc;
    if (R_FAILED(rc = threadCreate(&g_thread, loop, nullptr, nullptr, 1024*64, PRIO_PREEMPTIVE, 2))) {
        log_write("failed to create nxlink thread: 0x%X\n", rc);
        return false;
    }

    if (R_FAILED(rc = threadStart(&g_thread))) {
        log_write("failed to start nxlink thread: 0x%X\n", rc);
        threadClose(&g_thread);
        return false;
    }

    return g_is_running = true;
}

void nxlinkExit() {
    std::scoped_lock lock{g_mutex};
    if (!g_is_running) {
        return;
    }
    g_is_running = false;
    g_quit = true;
    threadWaitForExit(&g_thread);
    threadClose(&g_thread);
}

} // extern "C"
