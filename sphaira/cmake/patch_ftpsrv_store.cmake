# Part of patch_ftpsrv.cmake (same working directory: the ftpsrv source root).
# 10. STOR over an existing file goes to a temporary file and replaces the old one only when it is whole
#     (source/ftpsrv_store.cpp). Every other end of a transfer runs ftp_data_transfer_end(): it gives the temporary
#     file up. Before, an upload of /hbmenu.nro that Hub's exit cut left 287 KB of 41 MB.
#     APPE, REST + STOR, a new file and the install folder write to the target itself, as upstream.

# replaces each old/new pair in the file; "sphaira: <marker>" in the new text says that it is done.
function(sphaira_store_patch file marker)
    if(NOT EXISTS "${file}")
        return()
    endif()
    file(READ "${file}" text)
    if(text MATCHES "sphaira: ${marker}")
        message(STATUS "[ftpsrv-patch] ${file} ${marker} already patched")
        return()
    endif()
    math(EXPR last "${ARGC} - 1")
    foreach(i RANGE 2 ${last} 2)
        math(EXPR j "${i} + 1")
        string(FIND "${text}" "${ARGV${i}}" pos)
        if(pos EQUAL -1)
            message(FATAL_ERROR "[ftpsrv-patch] failed to apply the ${marker} patch to ${file}: ${ARGV${i}}")
        endif()
        string(REPLACE "${ARGV${i}}" "${ARGV${j}}" text "${text}")
    endforeach()
    file(WRITE "${file}" "${text}")
    message(STATUS "[ftpsrv-patch] applied the ${marker} patch to ${file}")
endfunction()

sphaira_store_patch("src/ftpsrv.c" "safe overwrite"
[==[    struct Pathname temp_path; // rename from buffer / LIST fullpath
]==]
[==[    struct Pathname temp_path; // rename from buffer / LIST fullpath
    struct Pathname store_target; /* sphaira: safe overwrite: the old file, while STOR writes to a temporary one */
]==]

[==[static void ftp_data_transfer_end(struct FtpSession* session) {
]==]
[==[/* sphaira: safe overwrite (source/ftpsrv_store.cpp) */
extern const char* sphaira_ftp_store_begin(const char* target);
extern int sphaira_ftp_store_end(const char* target, int finished, int closed, unsigned long long received);

static int ftp_store_end(struct FtpSession* session, int finished) {
    const int closed = ftp_vfs_close(&session->transfer.file_vfs) >= 0;
    const int rc = sphaira_ftp_store_end(session->store_target.s, finished, closed, session->transfer.offset);
    session->store_target.s[0] = '\0';
    return rc;
}

static void ftp_data_transfer_end(struct FtpSession* session) {
    if (session->store_target.s[0]) {
        ftp_store_end(session, 0);
    }

]==]

[==[    } else if (state == FTP_FILE_TRANSFER_STATE_FINISHED) {
        ftp_client_msg(session, 226, "Closing data connection.");
]==]
[==[    } else if (state == FTP_FILE_TRANSFER_STATE_FINISHED) {
        /* sphaira: safe overwrite: the answer comes after the old file is replaced */
        if (session->store_target.s[0] && ftp_store_end(session, 1) < 0) {
            ftp_client_msg(session, 451, "Requested action aborted, %s. The old file was not replaced.", strerror(errno));
        } else {
            ftp_client_msg(session, 226, "Closing data connection.");
        }
]==]

[==[            rc = ftp_vfs_open(&session->transfer.file_vfs, fullpath.s, open_mode);
]==]
[==[            /* sphaira: safe overwrite */
            const char* open_path = fullpath.s;
            if (open_mode == FtpVfsOpenMode_WRITE && !session->transfer.offset) {
                open_path = sphaira_ftp_store_begin(fullpath.s);
            }
            rc = ftp_vfs_open(&session->transfer.file_vfs, open_path, open_mode);
            if (rc >= 0 && open_path != fullpath.s) {
                session->store_target = fullpath;
            }
]==]
)

# a root drop that the installer takes must not get a temporary name (the router reads the extension).
sphaira_store_patch("src/platform/nx/vfs_nx.c" "safe overwrite"
[==[int ftp_vfs_read(struct FtpVfsFile* f, void* buf, size_t size) {
]==]
[==[/* sphaira: safe overwrite: 1 = a plain copy to a native filesystem */
int sphaira_ftp_store_plain(const char* path) {
    return get_type(path) == VFS_TYPE_FS &&
        !(g_vfs[VFS_TYPE_USER] && g_sphaira_root_router && g_sphaira_root_router(path));
}

int ftp_vfs_read(struct FtpVfsFile* f, void* buf, size_t size) {
]==]
)

# the last block (up to 1 MiB) is written in close: a full card must not look like a whole file.
# a file that was read has buf_off too, its flush always failed.
sphaira_store_patch("src/platform/nx/vfs/vfs_nx_fs.c" "safe overwrite"
[==[#if VFS_NX_BUFFER_IO
    if (f->buf_off) {
        flush_buffered_write(f);
    }
#else
    if (f->chunk_size) {
        fsFileSetSize(&f->fd, f->off); // shrink
    }
#endif

    fsFileClose(&f->fd);
    f->is_valid = false;
    return 0;
]==]
[==[    Result rc = 0; /* sphaira: safe overwrite: report a failed last write */
#if VFS_NX_BUFFER_IO
    if (f->is_write && f->buf_off) {
        rc = flush_buffered_write(f);
    }
#else
    if (f->chunk_size) {
        rc = fsFileSetSize(&f->fd, f->off); // shrink
    }
#endif

    fsFileClose(&f->fd);
    f->is_valid = false;
    return R_FAILED(rc) ? vfs_fs_set_errno(rc) : 0;
]==]
)

# 11. After a cut overwrite the card has the old file, but the client takes its size for the part that was sent: APPE put
#     the end of the new file onto the old one, and REST + STOR emptied it first. Both are refused until the whole file
#     is sent. An allowed REST + STOR appends. An upload to the file itself also answers 451 if its last block failed.
#     A step of its own: a source tree that has step 10 gets this one on top.
sphaira_store_patch("src/ftpsrv.c" "resume guard"
[==[    struct Pathname store_target; /* sphaira: safe overwrite: the old file, while STOR writes to a temporary one */
]==]
[==[    struct Pathname store_target; /* sphaira: safe overwrite: the old file, while STOR writes to a temporary one */
    int store_direct; /* sphaira: resume guard: an upload to the file itself, on a native filesystem */
]==]

[==[extern int sphaira_ftp_store_end(const char* target, int finished, int closed, unsigned long long received);
]==]
[==[extern const char* sphaira_ftp_store_resume(const char* target, unsigned long long offset);
extern int sphaira_ftp_store_plain(const char* path);
extern int sphaira_ftp_store_end(const char* target, struct FtpVfsFile* file, int finished, unsigned long long received);
]==]

[==[    const int closed = ftp_vfs_close(&session->transfer.file_vfs) >= 0;
    const int rc = sphaira_ftp_store_end(session->store_target.s, finished, closed, session->transfer.offset);
]==]
[==[    const int rc = sphaira_ftp_store_end(session->store_target.s, &session->transfer.file_vfs, finished, session->transfer.offset);
]==]

[==[        ftp_store_end(session, 0);
    }
]==]
[==[        ftp_store_end(session, 0);
    }
    session->store_direct = 0;
]==]

[==[ The old file was not replaced.", strerror(errno));
        } else {
]==]
[==[ The old file was not replaced.", strerror(errno));
        } else if (session->store_direct && ftp_vfs_close(&session->transfer.file_vfs) < 0) {
            ftp_client_msg(session, 451, "Requested action aborted, %s. The end of the file was not written.", strerror(errno));
        } else {
]==]

[==[                open_path = sphaira_ftp_store_begin(fullpath.s);
            }
]==]
[==[                open_path = sphaira_ftp_store_begin(fullpath.s);
            } else if (open_mode != FtpVfsOpenMode_READ && sphaira_ftp_store_plain(fullpath.s)) {
                /* sphaira: resume guard */
                const char* refused = sphaira_ftp_store_resume(fullpath.s, session->transfer.offset);
                if (refused) {
                    ftp_client_msg(session, 550, "Requested action not taken, %s: %s", refused, fullpath.s);
                    return;
                }
                open_mode = FtpVfsOpenMode_APPEND; // WRITE would empty the file
            }
]==]

[==[                    ftp_data_open(session, transfer_mode);
]==]
[==[                    session->store_direct = open_mode != FtpVfsOpenMode_READ && open_path == fullpath.s && sphaira_ftp_store_plain(fullpath.s);
                    ftp_data_open(session, transfer_mode);
]==]
)
