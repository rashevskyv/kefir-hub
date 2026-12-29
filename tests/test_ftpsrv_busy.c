// The patched ftpsrv library itself, one session: a second transfer command during a download must not lose
// the open file of the first, and a lost data connection must close the file while the session goes on.
// Built and run by test_patch_ftpsrv.sh (Linux: it counts /proc/self/fd).
#include "ftpsrv.h"
#include "ftpsrv_vfs.h"

#include <arpa/inet.h>
#include <assert.h>
#include <dirent.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

#define PORT 5198

long long sphaira_ftp_local_to_utc(long long t) { return t; }
int ftp_vfs_isfile_ready(struct FtpVfsFile* f) { (void)f; return 1; }
int ftp_vfs_isdir_ready(struct FtpVfsDir* f) { (void)f; return 1; }

// Horizon's poll: a dropped connection is an error alone, Linux would add POLLIN and POLLOUT.
int poll(struct pollfd* fds, nfds_t count, int timeout) {
    const int rc = syscall(SYS_poll, fds, count, timeout);
    for (nfds_t i = 0; i < count; i++) {
        if (fds[i].fd >= 0 && (fds[i].revents & (POLLERR | POLLHUP))) {
            fds[i].revents = POLLHUP;
        }
    }
    return rc;
}

static void pump(void) {
    for (int i = 0; i < 20; i++) {
        assert(ftpsrv_loop(5) == FTP_API_LOOP_ERROR_OK);
    }
}

static int dial(int port) {
    struct sockaddr_in sa = {.sin_family = AF_INET, .sin_port = htons(port), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    const int s = socket(AF_INET, SOCK_STREAM, 0);
    assert(!connect(s, (struct sockaddr*)&sa, sizeof(sa)));
    pump();
    return s;
}

// sends one command and returns everything the server answered.
static const char* ask(int s, const char* fmt, const char* arg) {
    static char out[2048];
    char line[512];
    const int len = snprintf(line, sizeof(line), fmt, arg);
    assert(send(s, line, len, 0) == len);
    pump();
    const ssize_t got = recv(s, out, sizeof(out) - 1, MSG_DONTWAIT);
    out[got > 0 ? got : 0] = '\0';
    return out;
}

static int open_handles(const char* path) {
    int count = 0;
    char link[64], target[512];
    DIR* dir = opendir("/proc/self/fd");
    for (struct dirent* e; (e = readdir(dir));) {
        snprintf(link, sizeof(link), "/proc/self/fd/%.20s", e->d_name);
        const ssize_t len = readlink(link, target, sizeof(target) - 1);
        target[len > 0 ? len : 0] = '\0';
        count += !strcmp(target, path);
    }
    closedir(dir);
    return count;
}

int main(int argc, char** argv) {
    assert(argc == 2); // a file bigger than the socket buffers
    signal(SIGPIPE, SIG_IGN);
    struct FtpSrvConfig cfg = {.anon = true, .port = PORT};
    assert(ftpsrv_init(&cfg) >= 0);

    static const char* second[] = {"RETR %s\r\n", "APPE %s\r\n", "LIST %s\r\n"};
    for (size_t i = 0; i < sizeof(second) / sizeof(second[0]); i++) {
        const int ctrl = dial(PORT);
        ask(ctrl, "USER x\r\n%s", "");
        ask(ctrl, "TYPE I\r\n%s", "");
        const char* pasv = strchr(ask(ctrl, "PASV\r\n%s", ""), '(');
        int a, b, c, d, hi, lo;
        assert(pasv && sscanf(pasv, "(%d,%d,%d,%d,%d,%d", &a, &b, &c, &d, &hi, &lo) == 6);
        const int data = dial(hi * 256 + lo);

        ask(ctrl, "RETR %s\r\n", argv[1]);
        assert(open_handles(argv[1]) == 1); // the download runs and waits for the client
        assert(!strncmp(ask(ctrl, second[i], argv[1]), "450", 3));
        assert(open_handles(argv[1]) == 1);

        close(data);
        assert(strstr(ask(ctrl, "NOOP\r\n%s", ""), "426"));
        assert(open_handles(argv[1]) == 0); // the file is free again, the session goes on
        close(ctrl);
        pump();
    }

    ftpsrv_exit();
    puts("ok  ftpsrv_busy: a second transfer or a lost data connection does not leak the file");
    return 0;
}
