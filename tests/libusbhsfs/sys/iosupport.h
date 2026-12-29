#pragma once
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/time.h>

#define STD_MAX 35
struct _reent { int _errno; void *deviceData; };
typedef struct { int device; void *dirStruct; } DIR_ITER;
typedef struct {
    const char *name; size_t structSize;
    int (*open_r)(struct _reent*, void*, const char*, int, int); int (*close_r)(struct _reent*, void*);
    ssize_t (*write_r)(struct _reent*, void*, const char*, size_t); ssize_t (*read_r)(struct _reent*, void*, char*, size_t);
    off_t (*seek_r)(struct _reent*, void*, off_t, int); int (*fstat_r)(struct _reent*, void*, struct stat*);
    int (*stat_r)(struct _reent*, const char*, struct stat*); int (*link_r)(struct _reent*, const char*, const char*);
    int (*unlink_r)(struct _reent*, const char*); int (*chdir_r)(struct _reent*, const char*);
    int (*rename_r)(struct _reent*, const char*, const char*); int (*mkdir_r)(struct _reent*, const char*, int);
    size_t dirStateSize;
    DIR_ITER *(*diropen_r)(struct _reent*, DIR_ITER*, const char*); int (*dirreset_r)(struct _reent*, DIR_ITER*);
    int (*dirnext_r)(struct _reent*, DIR_ITER*, char*, struct stat*); int (*dirclose_r)(struct _reent*, DIR_ITER*);
    int (*statvfs_r)(struct _reent*, const char*, struct statvfs*); int (*ftruncate_r)(struct _reent*, void*, off_t);
    int (*fsync_r)(struct _reent*, void*); void *deviceData; int (*chmod_r)(struct _reent*, const char*, mode_t);
    int (*fchmod_r)(struct _reent*, void*, mode_t); int (*rmdir_r)(struct _reent*, const char*);
    int (*lstat_r)(struct _reent*, const char*, struct stat*); int (*utimes_r)(struct _reent*, const char*, const struct timeval*);
} devoptab_t;
