// The I/O of "Check OpenPak". Blocks for up to about ten seconds: call it on a worker.
#include "openpak_apply.hpp"
#include "openpak_certs.hpp"

#include "defines.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>

namespace sphaira::openpak {

namespace {

constexpr const char* NAT_NAMES[] = {"nncs1-lp1.n.n.srv.nintendo.net", "nncs2-lp1.n.n.srv.nintendo.net"};
constexpr const char* SERVICE_NAME = "dauth-lp1.ndas.srv.nintendo.net"; // the sign-in: redirected by old and new rules
constexpr u16 NAT_PORTS[] = {10025, 10125};

auto Resolve(const char* name) -> u32 {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    addrinfo* list{};
    if (getaddrinfo(name, nullptr, &hints, &list) || !list) {
        return 0;
    }
    const auto ip = reinterpret_cast<sockaddr_in*>(list->ai_addr)->sin_addr.s_addr;
    freeaddrinfo(list);
    return ip;
}

auto ParseIp(const std::string& text) -> u32 {
    in_addr a{};
    return inet_aton(text.c_str(), &a) ? a.s_addr : 0;
}

// What the running ssl service has in the slot. The file on the card says nothing about this boot.
auto CertActive() -> Check {
    const auto ca = OpenPakCa();
    if (ca.empty() || R_FAILED(sslInitialize(1))) {
        return Check::Unknown;
    }
    ON_SCOPE_EXIT(sslExit());
    u32 id = SslCaCertificateId_DSTRootCAX3, size{}, total{};
    if (R_FAILED(sslGetCertificateBufSize(&id, 1, &size)) || size < sizeof(SslBuiltInCertificateInfo) || size > 1024 * 1024) {
        return Check::Unknown;
    }
    std::vector<u64> buf((size + 7) / 8); // aligned for the info struct
    if (R_FAILED(sslGetCertificates(buf.data(), size, &id, 1, &total))) {
        return Check::Unknown;
    }
    const auto* info = reinterpret_cast<const SslBuiltInCertificateInfo*>(buf.data());
    if (total != 1 || info->cert_id != id || info->status != SslTrustedCertStatus_EnabledTrusted || info->cert_size != ca.size()) {
        return Check::Bad;
    }
    const auto start = reinterpret_cast<uintptr_t>(buf.data()), data = reinterpret_cast<uintptr_t>(info->cert_data);
    if (data < start || data - start > size || ca.size() > size - (data - start)) {
        return Check::Unknown;
    }
    return std::memcmp(info->cert_data, ca.data(), ca.size()) ? Check::Bad : Check::Ok;
}

// Both servers on both ports from one socket. The addresses come from the profile, never from a DNS answer.
auto ProbeNat(u32 server, u32 second, NatProbe& out) -> bool {
    const int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        return false;
    }
    ON_SCOPE_EXIT(close(fd));
    sockaddr_in dst[4]{};
    for (int i = 0; i < 4; i++) {
        dst[i].sin_family = AF_INET;
        dst[i].sin_addr.s_addr = i / 2 ? second : server;
        dst[i].sin_port = htons(NAT_PORTS[i % 2]);
    }
    const u32 request[4] = {htonl(1)};
    for (int round = 0; round < 3 && out.replies != 15; round++) {
        for (unsigned i = 0; i < 4; i++) {
            if (!(out.replies & (1u << i))) {
                sendto(fd, request, sizeof(request), 0, reinterpret_cast<const sockaddr*>(&dst[i]), sizeof(dst[i]));
            }
        }
        for (int quiet = 0, n = 0; quiet < 4 && n < 12 && out.replies != 15; n++) {
            pollfd p{fd, POLLIN, 0};
            if (poll(&p, 1, 200) <= 0) {
                quiet++;
                continue;
            }
            sockaddr_in src{};
            socklen_t len = sizeof(src);
            u32 reply[5]{};
            const auto size = recvfrom(fd, reply, sizeof(reply), 0, reinterpret_cast<sockaddr*>(&src), &len);
            for (unsigned i = 0; size > 0 && i < 4; i++) {
                if (src.sin_addr.s_addr == dst[i].sin_addr.s_addr && src.sin_port == dst[i].sin_port) {
                    out.Reply(i, reply, size, request[0]);
                }
            }
        }
    }
    return true;
}

} // namespace

auto RunCheck() -> CheckReport {
    using namespace ui::menu::settings::detail;
    CheckReport r;
    FetchNetwork(&r.online);
    const auto rc = Reconcile(r.repaired);
    const auto net = LoadNetwork();
    r.files_ok = R_SUCCEEDED(rc) && !net.rules.empty();
    r.kefir_ready = KefirReady();
    r.cert_file = CertStoreState();
    r.restart = RestartNeeded();
    r.patcher_left = fs::FileExists("/atmosphere/package3-openpak") &&
                     ReadTextFile("/bootloader/hekate_ipl.ini").find("package3-openpak") != std::string::npos;
    if (!r.restart) {
        r.cert = CertActive();
        if (r.online) {
            const auto server = ParseIp(net.server);
            u32 second{};
            for (const auto& rule : net.rules) {
                if (rule.host == NAT_NAMES[1]) {
                    second = ParseIp(rule.address);
                }
            }
            r.names = JudgeNames(Resolve(SERVICE_NAME), r.kefir_ready ? Resolve(NAT_NAMES[0]) : 0,
                                 r.kefir_ready ? Resolve(NAT_NAMES[1]) : 0, server, second, r.kefir_ready);
            r.probed = server && second && ProbeNat(server, second, r.nat);
        }
    }
    log_write("[openpak] check: online %d files %d (0x%X) repaired %d restart %d kefir %d patcher %d cert file %d cert %d names %d nat %x changed %d\n",
        r.online, r.files_ok, rc, r.repaired, r.restart, r.kefir_ready, r.patcher_left, static_cast<int>(r.cert_file),
        static_cast<int>(r.cert), static_cast<int>(r.names), r.nat.replies, r.nat.changed);
    return r;
}

} // namespace sphaira::openpak
