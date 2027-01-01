// FTP STOR over an existing file: a cut upload leaves the old file as it was. Called from the patched ftpsrv
// (cmake/patch_ftpsrv_store.cmake). No libnx: tests/test_patch_ftpsrv.sh runs it with the library on Linux.
// After a cut the temporary file stays, empty. It is the mark that the card has the old file, so that APPE and REST are
// refused until the whole file is sent. It is there from the start of the upload, so a crash or a power loss leaves it too.
// Only ENOENT means that a file is not there. Horizon's stat opens the file, so it fails with EBUSY while another session
// writes to it: a lost client comes back before the server sees that its first connection is dead.
// ponytail: FTP sends no length, so a client that closes the data connection cleanly in the middle of a file looks
// finished. A client that is gone closes its control connection too, and that one is read first.
#include "ftp_store.hpp"

#include <cerrno>
#include <cstring>
#include <ftpsrv_vfs.h>

namespace {

// ftpsrv has one thread with a small stack.
constexpr std::size_t PATH_SIZE = 0x301; // FTPSRV_LIB_PATH_SIZE
char g_tmp[PATH_SIZE];
char g_bak[PATH_SIZE];

} // namespace

extern "C" {

// patched vfs_nx.c: a native filesystem (a save has no room for two copies), not a drop that goes to the installer.
int sphaira_ftp_store_plain(const char* path);

// a new STOR: the path to write to. The temporary file if target exists, else target itself (also if its folder fills
// the path).
const char* sphaira_ftp_store_begin(const char* target) {
    using namespace sphaira::ftp_store;
    if (!sphaira_ftp_store_plain(target) || !SideName(target, TMP, g_tmp, PATH_SIZE)) {
        return target;
    }
    struct stat st{};
    if (!ftp_vfs_stat(target, &st)) {
        return S_ISREG(st.st_mode) ? g_tmp : target;
    }
    if (errno != ENOENT) {
        return g_tmp;
    }
    ftp_vfs_unlink(g_tmp); // the mark of a file that is gone
    return target;
}

// APPE or REST + STOR on a plain path: the reason to refuse, NULL = append to target.
const char* sphaira_ftp_store_resume(const char* target, unsigned long long offset) {
    using namespace sphaira::ftp_store;
    struct stat st{}, mark{};
    const bool exists = !ftp_vfs_stat(target, &st);
    if (!exists && errno != ENOENT) {
        return strerror(errno);
    }
    const bool marked = SideName(target, TMP, g_tmp, PATH_SIZE) && (!ftp_vfs_stat(g_tmp, &mark) || errno != ENOENT);
    if (marked && !exists) {
        ftp_vfs_unlink(g_tmp);
    }
    return WhyNotResume(marked && exists, exists ? st.st_size : 0, offset);
}

// closes the temporary file and puts it in place of target (0), or keeps target and empties the temporary file (-1 and
// errno).
int sphaira_ftp_store_end(const char* target, struct FtpVfsFile* file, int finished, unsigned long long received) {
    using namespace sphaira::ftp_store;
    const bool closed = ftp_vfs_close(file) >= 0;
    int error = closed ? EIO : errno;
    SideName(target, TMP, g_tmp, PATH_SIZE);
    SideName(target, BAK, g_bak, PATH_SIZE);

    struct stat st{};
    const long long on_card = ftp_vfs_stat(g_tmp, &st) ? -1 : static_cast<long long>(st.st_size);
    if (MayReplace(finished, closed, on_card, received)) {
        // Horizon does not rename over a file: the old one steps aside and comes back if the new one cannot move in.
        ftp_vfs_unlink(g_bak);
        const bool had = !ftp_vfs_rename(target, g_bak);
        if (had || errno == ENOENT) {
            if (!ftp_vfs_rename(g_tmp, target)) {
                if (had) {
                    ftp_vfs_unlink(g_bak);
                }
                return 0;
            }
            error = errno;
            if (had && ftp_vfs_rename(g_bak, target)) {
                errno = error;
                return -1; // both files stay on the card under their side names
            }
        } else {
            error = errno;
        }
    }

    if (ftp_vfs_open(file, g_tmp, FtpVfsOpenMode_WRITE) >= 0) {
        ftp_vfs_close(file);
    }
    errno = error;
    return -1;
}

} // extern "C"
