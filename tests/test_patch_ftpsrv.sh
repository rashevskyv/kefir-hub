#!/bin/sh
set -e

ROOT="$(pwd)"
PATCH_SCRIPT="$ROOT/sphaira/cmake/patch_ftpsrv.cmake"
TMPDIR="$(mktemp -d)"
trap 'rm -rf "$TMPDIR"' EXIT

SRC_DIR=""
if [ -d "build/ReleaseWithInstall/_deps/ftpsrv-src" ]; then
    SRC_DIR="build/ReleaseWithInstall/_deps/ftpsrv-src"
elif [ -d "build/_deps/ftpsrv-src" ]; then
    SRC_DIR="build/_deps/ftpsrv-src"
fi

if [ -n "$SRC_DIR" ]; then
    cp -r "$SRC_DIR" "$TMPDIR/ftpsrv"
    cd "$TMPDIR/ftpsrv"

    # Pass 1: Run on currently patched / configured source
    cmake -P "$PATCH_SCRIPT" > "$TMPDIR/out1.log" 2>&1
    grep -q "sphaira: filesystem mutation notifications" "src/platform/nx/vfs_nx.h"
    grep -q "sphaira: filesystem mutation callbacks" "src/platform/nx/vfs/vfs_nx_fs.c"
    grep -q "sphaira: NAND backup" "src/platform/nx/vfs/vfs_nx_storage.c"
    for f in ftpsrv.c platform/nx/vfs_nx.c platform/nx/vfs/vfs_nx_fs.c; do
        grep -q "sphaira: safe overwrite" "src/$f"
    done
    grep -q "sphaira: resume guard" src/ftpsrv.c

    # Pass 2: Verify idempotency
    cmake -P "$PATCH_SCRIPT" > "$TMPDIR/out2.log" 2>&1
    grep -q "vfs_nx.h mutation notifications already patched" "$TMPDIR/out2.log"
    grep -q "vfs_nx_fs.c already patched" "$TMPDIR/out2.log"
    [ "$(grep -c "safe overwrite already patched" "$TMPDIR/out2.log")" -eq 3 ]
    grep -q "resume guard already patched" "$TMPDIR/out2.log"

    # The patched library runs here on its Linux platform.
    set -- -O1 -Isrc -Isrc/platform/unistd \
        -DFTP_VFS_HEADER='"platform/unistd/vfs_unistd.h"' -DFTP_SOCKET_HEADER='"platform/unistd/socket_unistd.h"' \
        -DFTPSRV_VERSION_STR='"x"' -DFTPSRV_VERSION_HASH='"x"' -DFTP_PATHNAME_SIZE=0x301 -DFTP_MAX_SESSIONS=16 \
        -DFTP_FILE_BUFFER_SIZE=524288 -DHAVE_POLL=1 -DHAVE_LSTAT=1 -DHAVE_STRNCASECMP=1 -DHAVE_GMTIME_R=1 \
        -DHAVE_LOCALTIME_R=1 -DHAVE_SO_REUSEADDR=1
    g++ -std=c++20 "$@" -I"$ROOT/sphaira/include" -c "$ROOT/sphaira/source/ftpsrv_store.cpp" -o "$TMPDIR/store.o"
    cc "$@" -o "$TMPDIR/busy" "$ROOT/tests/test_ftpsrv_busy.c" src/ftpsrv.c src/platform/unistd/vfs_unistd.c \
        "$TMPDIR/store.o" -lstdc++
    truncate -s 64M "$TMPDIR/big.bin"
    timeout 60 "$TMPDIR/busy" "$TMPDIR/big.bin"

    # Pass 3: Verify rejection of corrupted file
    echo "corrupted" > "src/platform/nx/vfs/vfs_nx_fs.c"
    if cmake -P "$PATCH_SCRIPT" > /dev/null 2>&1; then
        echo "ERROR: patch script did not fail on corrupted file!"
        exit 1
    fi
fi

echo "ok  ftpsrv_patch_check: all checks passed"
