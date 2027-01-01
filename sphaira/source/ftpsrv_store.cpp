// FTP STOR over an existing file: a cut upload leaves the old file as it was. Called from the patched ftpsrv
// (cmake/patch_ftpsrv_store.cmake). No libnx: tests/test_patch_ftpsrv.sh runs it with the library on Linux.
// ponytail: FTP sends no length, so a client that closes the data connection cleanly in the middle of a file looks
// finished. A client that is gone closes its control connection too, and that one is read first.
#include "ftp_store.hpp"

#include <cerrno>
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

// the path to write to: the temporary file if target exists, else target itself (also if its folder fills the path).
const char* sphaira_ftp_store_begin(const char* target) {
    using namespace sphaira::ftp_store;
    struct stat st{};
    const bool exists = !ftp_vfs_stat(target, &st) && S_ISREG(st.st_mode);
    return exists && sphaira_ftp_store_plain(target) && SideName(target, TMP, g_tmp, PATH_SIZE) ? g_tmp : target;
}

// the temporary file is closed: put it in place of target (0) or delete it (-1 and errno).
int sphaira_ftp_store_end(const char* target, int finished, int closed, unsigned long long received) {
    using namespace sphaira::ftp_store;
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

    ftp_vfs_unlink(g_tmp);
    errno = error;
    return -1;
}

} // extern "C"
