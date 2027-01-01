// The patched ftpsrv library itself, one session: a second transfer command during a download must not lose
// the open file of the first, and a lost data connection must close the file while the session goes on.
// An upload over an existing file replaces it only when it is whole (with source/ftpsrv_store.cpp).
// Built and run by test_patch_ftpsrv.sh (Linux: it counts /proc/self/fd).
#include "ftpsrv.h"
#include "ftpsrv_vfs.h"

#include <arpa/inet.h>
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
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

static int g_plain = 1; // 0 = a save, or a drop that goes to the installer
int sphaira_ftp_store_plain(const char* path) { (void)path; return g_plain; }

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

// Horizon's rename: never over an existing file. g_stuck: the new file cannot move to this path.
static const char* g_stuck;
int rename(const char* from, const char* to) {
    if (g_stuck && !strcmp(to, g_stuck) && strstr(from, ".hubtmp")) {
        errno = EBUSY;
        return -1;
    }
    return syscall(SYS_renameat2, AT_FDCWD, from, AT_FDCWD, to, 1 /* RENAME_NOREPLACE */);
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

static int login(void) {
    const int ctrl = dial(PORT);
    ask(ctrl, "USER x\r\n%s", "");
    ask(ctrl, "TYPE I\r\n%s", "");
    return ctrl;
}

static int dial_data(int ctrl) {
    const char* pasv = strchr(ask(ctrl, "PASV\r\n%s", ""), '(');
    int a, b, c, d, hi, lo;
    assert(pasv && sscanf(pasv, "(%d,%d,%d,%d,%d,%d", &a, &b, &c, &d, &hi, &lo) == 6);
    return dial(hi * 256 + lo);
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

static void put(const char* path, const char* text) {
    FILE* f = fopen(path, "wb");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}

// "-" = the file is not there.
static int is(const char* path, const char* text, size_t size) {
    char got[64];
    FILE* f = fopen(path, "rb");
    if (!f) {
        return !strcmp(text, "-");
    }
    const size_t len = fread(got, 1, sizeof(got), f);
    fclose(f);
    return len == size && !memcmp(got, text, size);
}
#define IS(path, text) is(path, text, sizeof(text) - 1)

// the client is gone without a goodbye.
static void reset(int s) {
    const struct linger now = {.l_onoff = 1, .l_linger = 0};
    setsockopt(s, SOL_SOCKET, SO_LINGER, &now, sizeof(now));
    close(s);
}

static void check_store(const struct FtpSrvConfig* cfg, const char* big) {
    char target[400], tmp[420], bak[420];
    snprintf(target, sizeof(target), "%s.nro", big);
    snprintf(tmp, sizeof(tmp), "%s.hubtmp", target);
    snprintf(bak, sizeof(bak), "%s.hubbak", target);

    enum { WHOLE, STUCK, RESET, ABOR, GONE, HUB_EXIT, ENDS };
    for (int end = 0; end < ENDS; end++) {
        put(target, "old file");
        put(bak, "left by a crash");
        const int ctrl = login();
        const int data = dial_data(ctrl);
        ask(ctrl, "STOR %s\r\n", target);
        assert(send(data, "new", 3, 0) == 3);
        pump();
        assert(IS(target, "old file") && IS(tmp, "new"));

        g_stuck = end == STUCK ? target : NULL;
        if (end == ABOR) {
            assert(strstr(ask(ctrl, "ABOR\r\n%s", ""), "426"));
        }
        if (end == HUB_EXIT) {
            ftpsrv_exit();
            assert(ftpsrv_init(cfg) >= 0);
        }
        if (end == GONE) { // both connections end at once, in the normal way
            close(ctrl);
        }
        end == RESET ? reset(data) : (void)close(data);
        pump();
        if (end == WHOLE || end == STUCK || end == RESET) {
            static const char* code[] = {"226", "451", "426"};
            assert(strstr(ask(ctrl, "NOOP\r\n%s", ""), code[end]));
        }
        if (end != GONE) {
            close(ctrl);
            pump();
        }

        assert(end == WHOLE ? IS(target, "new") : IS(target, "old file"));
        assert(IS(tmp, "-") && !open_handles(tmp));
        assert(end == WHOLE || end == STUCK ? IS(bak, "-") : IS(bak, "left by a crash"));
        unlink(bak);
    }
    g_stuck = NULL;

    // these write to the target itself, as before.
    enum { APPEND, RESUME, NOT_PLAIN, NEW_FILE, DIRECT };
    for (int way = 0; way < DIRECT; way++) {
        way == NEW_FILE ? (void)unlink(target) : put(target, "old");
        g_plain = way != NOT_PLAIN;
        const int ctrl = login();
        const int data = dial_data(ctrl);
        if (way == RESUME) {
            ask(ctrl, "REST %s\r\n", "4");
        }
        ask(ctrl, way == APPEND ? "APPE %s\r\n" : "STOR %s\r\n", target);
        assert(send(data, "new", 3, 0) == 3);
        pump();
        assert(IS(tmp, "-"));
        reset(data); // what came stays: the client can go on from there
        pump();
        close(ctrl);
        pump();
        assert(way == APPEND ? IS(target, "oldnew") : way == RESUME ? IS(target, "\0\0\0\0new") : IS(target, "new"));
    }
    g_plain = 1;
    unlink(target);
    puts("ok  ftpsrv_store: a cut upload leaves the old file, a whole one replaces it");
}

int main(int argc, char** argv) {
    assert(argc == 2); // a file bigger than the socket buffers
    signal(SIGPIPE, SIG_IGN);
    struct FtpSrvConfig cfg = {.anon = true, .port = PORT};
    assert(ftpsrv_init(&cfg) >= 0);

    static const char* second[] = {"RETR %s\r\n", "APPE %s\r\n", "LIST %s\r\n"};
    for (size_t i = 0; i < sizeof(second) / sizeof(second[0]); i++) {
        const int ctrl = login();
        const int data = dial_data(ctrl);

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

    check_store(&cfg, argv[1]);
    ftpsrv_exit();
    puts("ok  ftpsrv_busy: a second transfer or a lost data connection does not leak the file");
    return 0;
}
