# Part of patch_ftpsrv.cmake (same working directory: the ftpsrv source root).
# 8. NAND backup over the "bis:" device: reads from any offset (partitions are read
#    in whole blocks only, sphaira_nand_read in source/ftpsrv_nand.cpp), partitions
#    that the system has locked are not listed, CalibrationBinary on Switch 2.
set(bis_c "src/platform/nx/vfs/vfs_nx_storage.c")
if(EXISTS "${bis_c}")
    file(READ "${bis_c}" bis)
    if(NOT bis MATCHES "sphaira: NAND backup")
        # a function, not a macro: a macro would read the backslashes of the C code again.
        function(sphaira_bis_replace old new)
            string(FIND "${bis}" "${old}" pos)
            if(pos EQUAL -1)
                message(FATAL_ERROR "[ftpsrv-patch] failed to apply the NAND backup patch to ${bis_c}")
            endif()
            string(REPLACE "${old}" "${new}" bis "${bis}")
            set(bis "${bis}" PARENT_SCOPE)
        endfunction()

        sphaira_bis_replace(
"    // { \"CalibrationBinary.bin\", FsBisPartitionId_CalibrationBinary },
"
"#ifdef __SWITCH2__ /* sphaira: NAND backup */
    { \"CalibrationBinary.bin\", FsBisPartitionId_CalibrationBinary },
#endif
")

        sphaira_bis_replace(
"                log_file_fwrite(\"failed: fsOpenBisStorage(%u) 0x%X\\n\", id, rc);
"
"                for (int j = 0; j < ARRAY_SIZE(BIS_NAMES); j++) {
                    if (BIS_NAMES[j].id == id) {
                        log_file_fwrite(\"[FTP] NAND: %s is not available: 0x%X\\n\", BIS_NAMES[j].name, rc);
                    }
                }
")

        sphaira_bis_replace(
"    if (f->index < ARRAY_SIZE(BIS_NAMES)) {
        const struct MountEntry e = BIS_NAMES[f->index++];
        entry->id = e.id;
        return e.name;
    } else {
        return NULL;
    }
"
"    while (f->index < ARRAY_SIZE(BIS_NAMES)) {
        const struct MountEntry e = BIS_NAMES[f->index++];
        // locked partitions are not listed.
        if (mount_storage(e.id)) {
            unmount_storage(e.id);
            entry->id = e.id;
            return e.name;
        }
    }
    return NULL;
")

        sphaira_bis_replace(
"    size = min(size, f->size - f->off);

    Result rc;
    if (R_FAILED(rc = fsStorageRead(&f->s, f->off, buf, size))) {
        return -1;
    }

    f->off += size;
    return size;
"
"    extern u32 sphaira_nand_read(FsStorage* s, s64 off, void* buf, u64 size, s64 total, u64* out);
    u64 done = 0;
    const Result rc = sphaira_nand_read(&f->s, f->off, buf, size, f->size, &done);
    if (R_FAILED(rc)) {
        vfs_fs_set_errno(rc);
        return -1;
    }

    f->off += done;
    return done;
")

        file(WRITE "${bis_c}" "${bis}")
        message(STATUS "[ftpsrv-patch] applied NAND backup patch")
    endif()
endif()
