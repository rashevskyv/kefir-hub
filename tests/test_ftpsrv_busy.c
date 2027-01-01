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

// Horizon writes the last block in close. g_full: it does not fit on the card.
static int g_full;
int close(int fd) {
    struct stat st;
    const int file = !fstat(fd, &st) && S_ISREG(st.st_mode);
    const int rc = syscall(SYS_close, fd);
    if (g_full && file) {
        errno = ENOSPC;
        return -1;
    }
    return rc;
}

// Horizon's stat opens the file to read its size. g_locks: a file that is open for an upload is locked.
static int g_locks;
static int open_handles(const char* path);
int stat(const char* path, struct stat* st) {
    if (g_locks && open_handles(path)) {
        errno = EBUSY;
        return -1;
    }
    return syscall(SYS_newfstatat, AT_FDCWD, path, st, 0);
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

// one upload in a session of its own. Returns the refusal of the command, or what the server says at the end.
enum { WAIT, CUT };
static const char* upload(const char* command, const char* path, const char* rest, const char* text, int cut) {
    const int ctrl = login();
    const int data = dial_data(ctrl);
    if (rest) {
        ask(ctrl, "REST %s\r\n", rest);
    }
    const char* answer = ask(ctrl, command, path);
    const int open = !strncmp(answer, "150", 3);
    if (open) {
        assert(send(data, text, strlen(text), 0) == (ssize_t)strlen(text));
        pump();
    }
    cut ? reset(data) : (void)close(data);
    if (open) {
        pump();
        answer = ask(ctrl, "NOOP\r\n%s", "");
    }
    close(ctrl);
    pump();
    return answer;
}

static void check_store(const struct FtpSrvConfig* cfg, const char* big) {
    char target[400], tmp[420], bak[420];
    snprintf(target, sizeof(target), "%s.nro", big);
    snprintf(tmp, sizeof(tmp), "%s.hubtmp", target);
    snprintf(bak, sizeof(bak), "%s.hubbak", target);

    // WHOLE is the last one: it starts with the mark that the cut before it left.
    enum { STUCK, FULL_CARD, RESET, ABOR, GONE, HUB_EXIT, WHOLE, ENDS };
    for (int end = 0; end < ENDS; end++) {
        put(target, "old file");
        put(bak, "left by a crash");
        const int ctrl = login();
        const int data = dial_data(ctrl);
        ask(ctrl, "STOR %s\r\n", target);
        assert(send(data, "new", 3, 0) == 3);
        pump();
        assert(IS(target, "old file") && IS(tmp, "new"));

        if (end == RESET) { // the client lost the network and is back, the server still waits for the first connection
            g_locks = 1;
            assert(!strncmp(upload("APPE %s\r\n", target, NULL, "tail", WAIT), "550", 3));
            assert(!strncmp(upload("STOR %s\r\n", target, "8", "tail", WAIT), "550", 3));
            g_locks = 0;
            assert(IS(target, "old file") && IS(tmp, "new"));
        }

        g_stuck = end == STUCK ? target : NULL;
        g_full = end == FULL_CARD;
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
        g_full = 0;
        static const char* code[ENDS] = {[STUCK] = "451", [FULL_CARD] = "451", [RESET] = "426", [WHOLE] = "226"};
        if (code[end]) {
            assert(!strncmp(ask(ctrl, "NOOP\r\n%s", ""), code[end], 3));
        }
        if (end != GONE) {
            close(ctrl);
            pump();
        }

        assert(end == WHOLE ? IS(target, "new") : IS(target, "old file"));
        assert(end == WHOLE ? IS(tmp, "-") : IS(tmp, "")); // empty: the mark that the old file is here
        assert(!open_handles(tmp) && !open_handles(target));
        assert(end == WHOLE || end == STUCK ? IS(bak, "-") : IS(bak, "left by a crash"));
        unlink(bak);

        if (end != WHOLE) { // the client takes the size of the old file (8) for the part that it sent
            assert(!strncmp(upload("APPE %s\r\n", target, NULL, "tail", WAIT), "550", 3));
            assert(!strncmp(upload("STOR %s\r\n", target, "8", "tail", WAIT), "550", 3));
            assert(IS(target, "old file") && IS(tmp, ""));
        }
    }
    g_stuck = NULL;

    // no mark: APPE adds to the file.
    assert(!strncmp(upload("APPE %s\r\n", target, NULL, "er", WAIT), "226", 3) && IS(target, "newer"));

    // a new file is written in its place, and what came before a cut can be resumed. A mark of a deleted file goes.
    for (int rest = 0; rest < 2; rest++) {
        unlink(target);
        put(tmp, "");
        assert(!strncmp(upload("STOR %s\r\n", target, NULL, "new", CUT), "426", 3));
        assert(IS(target, "new") && IS(tmp, "-"));
        const char* answer = upload(rest ? "STOR %s\r\n" : "APPE %s\r\n", target, rest ? "3" : NULL, "er", WAIT);
        assert(!strncmp(answer, "226", 3) && IS(target, "newer"));
    }
    // an offset that is not the end of the file: refused, the file is not emptied.
    assert(!strncmp(upload("STOR %s\r\n", target, "4", "x", WAIT), "550", 3) && IS(target, "newer"));
    unlink(target);
    assert(!strncmp(upload("STOR %s\r\n", target, "4", "x", WAIT), "550", 3) && IS(target, "-"));

    // the same with a new file: the first connection still holds it, so it is not taken for a file that is gone.
    const int ctrl = login();
    const int data = dial_data(ctrl);
    ask(ctrl, "STOR %s\r\n", target);
    assert(send(data, "new", 3, 0) == 3);
    pump();
    g_locks = 1;
    assert(!strncmp(upload("APPE %s\r\n", target, NULL, "er", WAIT), "550", 3));
    assert(!strncmp(upload("STOR %s\r\n", target, NULL, "x", CUT), "426", 3));
    g_locks = 0;
    assert(IS(target, "new") && IS(tmp, ""));
    reset(data);
    close(ctrl);
    pump();
    unlink(tmp);
    unlink(target);

    // the last block of a new file does not fit.
    g_full = 1;
    assert(!strncmp(upload("STOR %s\r\n", target, NULL, "new", WAIT), "451", 3));

    // a save and the installer: everything goes to the path itself, with the answers of upstream.
    g_plain = 0;
    put(tmp, "");
    put(target, "old");
    assert(!strncmp(upload("STOR %s\r\n", target, NULL, "new", WAIT), "226", 3) && IS(target, "new"));
    assert(!strncmp(upload("APPE %s\r\n", target, NULL, "er", WAIT), "226", 3) && IS(target, "newer"));
    assert(!strncmp(upload("STOR %s\r\n", target, "4", "new", WAIT), "226", 3) && IS(target, "\0\0\0\0new"));
    assert(IS(tmp, ""));
    g_full = 0;
    g_plain = 1;
    unlink(tmp);
    unlink(target);
    puts("ok  ftpsrv_store: a cut upload leaves the old file, a whole one replaces it, a resume does not touch it");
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
