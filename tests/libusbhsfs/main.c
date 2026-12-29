// Runs the real FatFs, devoptab and lock code of the patched libusbhsfs (tests/test_libusbhsfs.sh) on a made-up drive
// that needs 1 ms for a command. One thread asks for the free space while another opens the root folder, as the file
// browser does. v0.14.840 hung here for ever; without the free space patch the folder waits for 1900 commands.
#define _GNU_SOURCE
#include "usbhsfs_utils.h"
#include "usbhsfs_manager.h"
#include "usbhsfs_scsi.h"
#include "usbhsfs_mount.h"

const devoptab_t *ffdev_get_devoptab();
#include "lib_parts.h" // the lock functions, cut out of the library by the script

enum { SECTOR = 512, SPC = 256, FAT_AT = 2048, HEAP_AT = 65536, FILES = 5 }; // SPC: sectors per cluster
static u64 volume_sectors, image_sectors; // everything after the image reads as zeros
static u8 *image;
static u32 reads;

static void w32(u64 at, u32 v) { memcpy(image + at, &v, 4); }
static void w64(u64 at, u64 v) { memcpy(image + at, &v, 8); }

bool usbHsFsScsiReadLogicalUnitBlocks(UsbHsFsDriveLogicalUnitContext *lun, void *buf, u64 at, u32 count)
{
    (void)lun;
    reads++;
    usleep(1000);
    memset(buf, 0, count * (size_t)SECTOR);
    for (u32 i = 0; i < count && at + i < image_sectors; i++) memcpy((u8*)buf + i * SECTOR, image + (at + i) * SECTOR, SECTOR);
    return true;
}

bool usbHsFsScsiWriteLogicalUnitBlocks(UsbHsFsDriveLogicalUnitContext *lun, const void *buf, u64 at, u32 count)
{
    (void)lun; (void)buf; (void)at; (void)count;
    return false;
}

ssize_t decode_utf8(u32 *out, const u8 *in) { *out = *in; return *in < 0x80 ? 1 : -1; } // ASCII names only
bool usbHsFsMountSetDefaultDevoptabDevice(UsbHsFsDriveLogicalUnitFileSystemContext *fs) { (void)fs; return true; }

// 954 GB, a random allocation bitmap, five files. Returns the number of free clusters.
static u64 make_exfat(void)
{
    volume_sectors = 2000409264ull;
    image_sectors = HEAP_AT + 16 * SPC;
    image = calloc(image_sectors, SECTOR);

    const u32 clusters = (volume_sectors - HEAP_AT) / SPC, bytes = (clusters + 7) / 8;
    const u32 upcase = 2 + (bytes + SPC * SECTOR - 1) / (SPC * SECTOR), root = upcase + 1; // cluster numbers, the bitmap is at 2

    memcpy(image, "\xEB\x76\x90" "EXFAT   ", 11);
    w64(72, volume_sectors); w32(80, FAT_AT); w32(84, HEAP_AT - FAT_AT); w32(88, HEAP_AT); w32(92, clusters); w32(96, root);
    image[105] = 1; image[108] = 9; image[109] = 8; image[110] = 1; image[510] = 0x55; image[511] = 0xAA;

    for (u32 c = 2; c <= root; c++) w32(FAT_AT * SECTOR + c * 4, c + 1 < upcase ? c + 1 : 0xFFFFFFFF);

    u8 *bitmap = image + HEAP_AT * SECTOR;
    u64 free_clusters = 0;
    for (u32 i = 0; i < bytes; i++) bitmap[i] = rand();
    for (u32 c = 0; c < clusters; c++) free_clusters += !(bitmap[c / 8] >> (c % 8) & 1);

    const u64 dir = (HEAP_AT + (u64)(root - 2) * SPC) * SECTOR;
    image[dir] = 0x81; w32(dir + 20, 2); w64(dir + 24, bytes);
    image[dir + 32] = 0x82; w32(dir + 52, upcase); w64(dir + 56, 5836);
    for (int f = 0; f < FILES; f++) {
        u8 *e = image + dir + 64 + f * 96;
        const char name[] = {'g', 'a', 'm', 'e', '0' + f};
        e[0] = 0x85; e[1] = 2; e[4] = 0x20; e[32] = 0xC0; e[33] = 1; e[35] = sizeof(name); e[64] = 0xC1;
        for (size_t i = 0; i < sizeof(name); i++) e[66 + i * 2] = name[i];
        u16 sum = 0;
        for (int i = 0; i < 96; i++) if (i != 2 && i != 3) sum = (u16)((sum << 15 | sum >> 1) + e[i]);
        memcpy(e + 2, &sum, 2);
    }
    return free_clusters;
}

// FAT32 without a stored free count (no FSInfo sector) and with an empty root folder.
static u64 make_fat32(void)
{
    const u32 clusters = 200000, fat_sectors = ((clusters + 2) * 4 + SECTOR - 1) / SECTOR, reserved = 32;
    volume_sectors = reserved + fat_sectors + clusters;
    image_sectors = reserved + fat_sectors;
    image = calloc(image_sectors, SECTOR);

    memcpy(image, "\xEB\x58\x90" "MSDOS5.0", 11);
    image[12] = SECTOR >> 8; image[13] = 1; image[14] = reserved; image[16] = 1;
    w32(32, volume_sectors); w32(36, fat_sectors); w32(44, 2);
    memcpy(image + 82, "FAT32   ", 8); image[510] = 0x55; image[511] = 0xAA;

    u64 free_clusters = 0;
    for (u32 c = 0; c < clusters + 2; c++) {
        const bool used = c < 3 || rand() % 3; // 0 and 1 are reserved, 2 is the root folder
        w32(reserved * SECTOR + c * 4, used ? 0x0FFFFFFF : 0xF0000000); // the top 4 bits do not count
        free_clusters += !used;
    }
    return free_clusters;
}

static void *device_data;
static struct statvfs space;
static volatile int space_done, folder_done; // 1 good, -1 failed
static int files;

static void *space_thread(void *arg)
{
    struct _reent r = {0, device_data};
    space_done = ffdev_get_devoptab()->statvfs_r(&r, "ums0:", &space) ? -1 : 1;
    return arg;
}

static void *folder_thread(void *arg)
{
    const devoptab_t *dev = ffdev_get_devoptab();
    struct _reent r = {0, device_data};
    DIR dir;
    DIR_ITER it = {0, &dir};
    char name[1024];
    struct stat st;

    usleep(3000); // the other thread is in the middle of its work
    if (!dev->diropen_r(&r, &it, "ums0:/")) {
        folder_done = -1;
        return arg;
    }
    while (!dev->dirnext_r(&r, &it, name, &st)) files++;
    dev->dirclose_r(&r, &it);
    folder_done = 1;
    return arg;
}

static void *busy_thread(void *arg)
{
    mutexLock(&g_managerMutex);
    space_done = 2;
    sleep(1);
    mutexUnlock(&g_managerMutex);
    return arg;
}

// The drive thread holds g_managerMutex while it waits for a drive, up to 30 seconds. The Hub makes these calls in every
// frame, so they must not wait for it (v0.14.875 did).
static bool screen_waits(void)
{
    UsbHsFsDevice list[4];
    struct timespec a, b;
    pthread_t busy;

    if (usbHsFsGetStatusChangeUserEvent() || usbHsFsListMountedDevices(list, 4)) return true; // before the start
    g_usbHsFsInitialized = true;
    usbHsFsUpdateList();
    pthread_create(&busy, NULL, busy_thread, NULL);
    while (space_done != 2) usleep(100);

    clock_gettime(CLOCK_MONOTONIC, &a);
    const bool event = usbHsFsGetStatusChangeUserEvent();
    const u32 count = usbHsFsListMountedDevices(list, 4);
    clock_gettime(CLOCK_MONOTONIC, &b);
    pthread_join(busy, NULL);

    const double ms = (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6;
    printf("screen: %u drive(s) \"%s\", waited %.1f ms\n", count, count ? list[0].name : "", ms);
    return !event || count != 1 || strcmp(list[0].name, "ums0:") || ms > 500;
}

int main(int argc, char **argv)
{
    const bool fat32 = argc > 1 && !strcmp(argv[1], "fat32");
    const u64 want = fat32 ? make_fat32() : make_exfat();

    static FATFS fatfs;
    static UsbHsFsDriveContext drive, *drives[] = {&drive};
    static UsbHsFsDriveLogicalUnitContext lun, *luns[] = {&lun};
    static UsbHsFsDriveLogicalUnitFileSystemContext fs, *filesystems[] = {&fs};
    drive.lun_ctx = luns; drive.lun_count = 1;
    lun.drive_ctx = &drive; lun.block_length = SECTOR; lun.block_count = volume_sectors; lun.capacity = volume_sectors * SECTOR;
    lun.fs_ctx = filesystems; lun.fs_count = 1;
    fs.lun_ctx = &lun; fs.fs_type = UsbHsFsDriveLogicalUnitFileSystemType_FAT; fs.fatfs = &fatfs; fs.name = "ums0"; fs.cwd = "/";
    g_driveContexts = drives; g_driveCount = 1;
    static UsbHsFsMountDevice device;
    device.drive_ctx = &drive; device.fs_ctx = &fs;
    device_data = &device;
    g_fatFsVolumeLunTable[0] = &lun;

    memcpy(fatfs.win, image, SECTOR); // as usbHsFsMountRegisterFatVolume() does
    if (ff_mount(&fatfs, "0:", 1) != FR_OK) {
        printf("the drive does not mount\n");
        return 1;
    }
    reads = 0;

    pthread_t a, b;
    pthread_create(&a, NULL, space_thread, NULL);
    pthread_create(&b, NULL, folder_thread, NULL);
    for (int i = 0; i < 1000 && !(space_done && folder_done); i++) usleep(10000);
    if (!space_done || !folder_done) {
        printf("both threads wait for each other\n");
        return 1;
    }

    const u64 got = space.f_bfree * space.f_frsize / ((u64)fatfs.csize * SECTOR);
    printf("%s: %u reads, %llu free clusters of %llu, %d files\n", fat32 ? "fat32" : "exfat", reads,
        (unsigned long long)got, (unsigned long long)want, files);
    const bool good = space_done == 1 && folder_done == 1 && got == want && files == (fat32 ? 0 : FILES) && reads < 40;
    return !good || screen_waits();
}
