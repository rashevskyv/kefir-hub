#!/bin/sh
# The patched libusbhsfs: the free space of a drive and its root folder at the same time, and the calls that the Hub makes
# in every frame while the library waits for a drive, see tests/libusbhsfs/main.c.
# Uses the sources that a Switch build fetched.
set -e
root="$(pwd)"
src=""
for d in build/ReleaseWithInstall build/Switch2 build; do
    [ -d "$d/_deps/libusbhsfs-src/source" ] && src="$d/_deps/libusbhsfs-src" && break
done
[ -n "$src" ] || { echo "skipped: no build has fetched libusbhsfs"; exit 0; }

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cp -r "$src" "$tmp/lib"
cd "$tmp/lib"
cmake -P "$root/sphaira/cmake/patch_libusbhsfs.cmake" > "$tmp/patch.log" 2>&1 || { cat "$tmp/patch.log"; exit 1; }
cd source

# the body of one function: from the line with its name (not a prototype or a call) to the closing brace
fn() { awk -v n="$2(" 'index($0, n) && /^[A-Za-z]/ && !/;$/ {p=1} p {print} p && /^}/ {exit}' "$1"; }
{
    echo 'static Mutex g_managerMutex = 0; static UsbHsFsDriveContext **g_driveContexts; static u32 g_driveCount;'
    fn usbhsfs_manager.c usbHsFsManagerIsDriveContextPointerValid
    awk '/^typedef struct/ {s=""; p=1} p {s=s $0 "\n"} /^} UsbHsFsMountDevice;/ {print s; exit}' usbhsfs_mount.c
    echo 'static UsbHsFsDriveLogicalUnitContext *g_fatFsVolumeLunTable[FF_VOLUMES];'
    fn usbhsfs_mount.c usbHsFsMountLockVolume
    fn usbhsfs_mount.c usbHsFsMountGetFatVolumeLogicalUnitContext
    fn usbhsfs_manager.c usbHsFsManagerGetLogicalUnitContextForFatFsDriveNumber
    grep -h '^__thread char __usbhsfs_dev_path_buf' ./*.c
    awk '/^#define MAX_USB_INTERFACES/ || /^static .* g_(list|usbHsFsInitialized|isSXOS|sxOSDevice|usbStatusChangeEvent)/' usbhsfs_manager.c
    for f in FillDeviceElement PopulateDeviceList UpdateList GetStatusChangeUserEvent ListMountedDevices; do
        fn usbhsfs_manager.c "usbHsFs$f"
    done
} > "$tmp/lib_parts.h"

gcc -std=gnu11 -O1 -w -Werror=implicit-function-declaration -I "$tmp" -I "$root/tests/libusbhsfs" -I . -I ../include -o "$tmp/t" "$root/tests/libusbhsfs/main.c" \
    fatfs/ff.c fatfs/ff_dev.c fatfs/diskio.c fatfs/ffsystem.c fatfs/ffunicode.c -lpthread
"$tmp/t" exfat
"$tmp/t" fat32
