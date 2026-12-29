# Patches the fetched libusbhsfs library. Run as a FetchContent PATCH_COMMAND
# (working directory = libusbhsfs source root):
#   ${CMAKE_COMMAND} -P .../patch_libusbhsfs.cmake
#
# The patch is idempotent: skipped if its marker is already present.
#
# The standard INQUIRY asks for sizeof(ScsiInquiryStandardData) = 0x2C bytes.
# SCSI only guarantees 36 (0x24); many flash drives and USB-SATA bridges send
# 36 and then STALL the endpoint, so INQUIRY fails and the drive never mounts.
# Ask for 36. The struct keeps its 0x2C size: inquiry_data is zeroed, so the
# legacy serial_number fallback just reads empty (the VPD 0x80 page still
# provides the serial where the drive has one).

set(scsi_c "source/usbhsfs_scsi.c")
if(NOT EXISTS "${scsi_c}")
    message(STATUS "[libusbhsfs-patch] ${scsi_c} not found (cwd unexpected), skipping")
    return()
endif()

# patches/libusbhsfs-fixes.patch is from Fire 1.1.7 (NaGaa95/sphaira 6382839e): no hang when a drive is pulled out
# during a copy, no use after free with files still open, every GPT partition mounts, a bad name or a write to a
# read-only NTFS volume is an error, a damaged NTFS entry does not hide the rest of its folder.
# patches/libusbhsfs-exit.patch is ours: usbHsFsExit() and the drive thread could wait for each other for ever.
# patches/libusbhsfs-freespace.patch is ours: the free space of a big drive took thousands of commands, and nothing else
# could use the drive in that time (the file browser asks for it in the moment it opens the drive).
function(apply_patch name file marker)
    file(READ "${file}" text)
    if(text MATCHES "${marker}")
        return()
    endif()
    execute_process(
        COMMAND git apply --ignore-whitespace "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/${name}"
        RESULT_VARIABLE result
    )
    file(READ "${file}" text) # git apply can say 0 and change nothing if the folder is not its own repository
    if(NOT result EQUAL 0 OR NOT text MATCHES "${marker}")
        message(FATAL_ERROR "[libusbhsfs-patch] failed to apply ${name}")
    endif()
    message(STATUS "[libusbhsfs-patch] applied ${name}")
endfunction()

apply_patch(libusbhsfs-fixes.patch "source/usbhsfs_mount.c" "usbHsFsMountLockVolume")
apply_patch(libusbhsfs-exit.patch "source/usbhsfs_manager.c" "usbHsFsLockManagerMutexOrExit")
apply_patch(libusbhsfs-freespace.patch "source/fatfs/ff.c" "sphaira: 64 KB at a time")

# Switch 2 has no Atmosphère: do not read the Exosphère version (spl item 65000) and do not send
# sm the Atmosphère command 65100 ("has service"). No fsp-usb and no SX OS there, so the answer is no.
set(utils_c "source/usbhsfs_utils.c")
file(READ "${utils_c}" utils)
if(NOT utils MATCHES "sphaira: no Atmosphere calls on Switch 2")
    set(utils_old
"    bool ret = false;

    SCOPED_LOCK(&g_atmosphereVersionMutex)")
    set(utils_new
"#ifdef __SWITCH2__
    return false; /* sphaira: no Atmosphere calls on Switch 2 */
#endif

    bool ret = false;

    SCOPED_LOCK(&g_atmosphereVersionMutex)")
    string(REPLACE "${utils_old}" "${utils_new}" utils "${utils}")
    if(NOT utils MATCHES "sphaira: no Atmosphere calls on Switch 2")
        message(FATAL_ERROR "[libusbhsfs-patch] failed to apply the Switch 2 patch to usbhsfs_utils.c")
    endif()
    file(WRITE "${utils_c}" "${utils}")
    message(STATUS "[libusbhsfs-patch] applied the Switch 2 patch (no Atmosphere calls)")
endif()

# Switch 2: usb:hs has other commands there, see source/usb/usbhs_sw2.cpp. It can move data but it has no control
# transfers, and no event tells that a drive is gone. Each step puts text before and after `anchor`; `marker` is
# a part of that text and shows a patched file.
function(patch_sw2 file marker before anchor after)
    file(READ "${file}" text)
    string(FIND "${text}" "${marker}" at)
    if(NOT at EQUAL -1)
        return()
    endif()
    string(REPLACE "${anchor}" "${before}${anchor}${after}" text "${text}")
    string(FIND "${text}" "${marker}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "[libusbhsfs-patch] ${file} has no place for the Switch 2 part '${marker}'")
    endif()
    file(WRITE "${file}" "${text}")
    message(STATUS "[libusbhsfs-patch] ${file}: ${marker}")
endfunction()

# 1. Every data transfer goes through the synchronous call.
set(old [==[
    /* If we're running under a HOS version below 2.0.0, use __usbHsEpSubmitRequest() instead. */
]==])
patch_sw2("source/usbhsfs_request.c" "sphaira: Switch 2 transfer" [==[
#ifdef __SWITCH2__
    rc = usbHsEpPostBuffer(usb_ep_session, buf, size, xfer_size); /* sphaira: Switch 2 transfer */
    goto end;
#endif

]==] "${old}" "")

# 2. The thread looks at the drives once a second instead of waiting for events.
set(old [==[
    /* Check if any UMS devices are already connected to the console (no timeout). */
]==])
patch_sw2("source/usbhsfs_manager.c" "sphaira: Switch 2 drive loop" [==[
#ifdef __SWITCH2__
    /* sphaira: Switch 2 drive loop. A command to each idle drive shows if it is still there. */
    void usbHsFsScsiPollDrive(UsbHsFsDriveContext *drive_ctx, bool last);
    (void)idx;
    (void)usb_if_available_waiter;
    (void)usb_if_state_change_waiter;
    (void)usbHsFsResetDrives;

    while(R_FAILED(rc = waitSingle(thread_exit_waiter, 1000000000)))
    {
        /* usbHsFsExit() holds this mutex while it waits for this thread: never block on it. */
        if (!mutexTryLock(&g_managerMutex)) continue;

        for(u32 i = 0; i < g_driveCount; i++)
        {
            UsbHsFsDriveContext *drive_ctx = g_driveContexts[i];
            if (!drive_ctx || !mutexTryLock(&(drive_ctx->mutex))) continue;
            usbHsFsScsiPollDrive(drive_ctx, false);
            mutexUnlock(&(drive_ctx->mutex));
        }

        bool removed = usbHsFsUpdateDriveContexts(true), added = usbHsFsUpdateDriveContexts(false);
        if (removed || added)
        {
            ueventSignal(&g_usbStatusChangeEvent);
            usbHsFsExecutePopulateCallback();
        }

        mutexUnlock(&g_managerMutex);
    }
#else
]==] "${old}" "")

set(old [==[
    if (g_driveContexts)
    {
        /* Destroy drive contexts, one by one. */
]==])
patch_sw2("source/usbhsfs_manager.c" "sphaira: Switch 2 end of the drive loop" [==[
#endif /* sphaira: Switch 2 end of the drive loop */

]==] "${old}" "")

# 3. A drive gets only the commands that every drive knows: an unknown one can STALL it, and only a control
#    transfer clears that. Without MODE SENSE there is no FUA bit, so the cache is flushed after the writes.
set(old [==[
static __thread bool g_mediumPresent = true;
]==])
patch_sw2("source/usbhsfs_scsi.c" "sphaira: Switch 2 state" "" "${old}" [==[

#ifdef __SWITCH2__
/* sphaira: Switch 2 state. One drive at a time. */
static bool g_usbDriveDirty = false;    /* written since the last good cache flush */
static bool g_usbDrivePoll = false;     /* the command of the drive loop runs */
static u32 g_usbDriveRepeats = 0;       /* how many times the current command was sent again */
#endif
]==])

set(old [==[
static bool usbHsFsScsiTransferCommand(UsbHsFsDriveContext *drive_ctx, ScsiCommandBlockWrapper *cbw, void *buf)
{
    if (!drive_ctx || !cbw || (cbw->dCBWDataTransferLength && !buf))
    {
        USBHSFS_LOG_MSG("Invalid parameters!");
        return false;
    }
]==])
patch_sw2("source/usbhsfs_scsi.c" "sphaira: Switch 2 commands" [==[
#ifdef __SWITCH2__
/* For the drive loop, and once more (last) before the drive is released. */
void usbHsFsScsiPollDrive(UsbHsFsDriveContext *drive_ctx, bool last)
{
    g_usbDrivePoll = !last;
    if (g_usbDriveDirty)
    {
        if (usbHsFsScsiSendSynchronizeCache10Command(drive_ctx, 0, 0, 0) || last) g_usbDriveDirty = false;
    } else
    if (!last)
    {
        usbHsFsScsiSendTestUnitReadyCommand(drive_ctx, 0);
    }
    g_usbDrivePoll = false;
}
#endif

]==] "${old}" [==[

#ifdef __SWITCH2__
    /* sphaira: Switch 2 commands. */
    switch(cbw->CBWCB[0])
    {
        case ScsiCommandOperationCode_TestUnitReady:
        case ScsiCommandOperationCode_RequestSense:
        case ScsiCommandOperationCode_ReadCapacity10:
        case ScsiCommandOperationCode_ServiceActionIn:
        case ScsiCommandOperationCode_Read10:
        case ScsiCommandOperationCode_Read16:
        case ScsiCommandOperationCode_SynchronizeCache10:
            break;
        case ScsiCommandOperationCode_Inquiry:
            if (cbw->CBWCB[1] & 1) return false; /* Vital Product Data pages. */
            break;
        case ScsiCommandOperationCode_Write10:
        case ScsiCommandOperationCode_Write16:
            g_usbDriveDirty = true;
            break;
        default:
            return false;
    }
#endif
]==])

set(old [==[
        /* Reference: https://www.stix.id.au/wiki/SCSI_Sense_Data. */
]==])
patch_sw2("source/usbhsfs_scsi.c" "sphaira: Switch 2 answers" [==[
#ifdef __SWITCH2__
        /* sphaira: Switch 2 answers. The code below takes a refused read or write for a good one and can repeat a command for ever. */
        const u8 command = cbw->CBWCB[0], key = sense_data.sense_key;
        const bool flush = (command == ScsiCommandOperationCode_SynchronizeCache10);
        const bool data = (flush || command == ScsiCommandOperationCode_Read10 || command == ScsiCommandOperationCode_Read16 || \
                           command == ScsiCommandOperationCode_Write10 || command == ScsiCommandOperationCode_Write16);
        const bool busy = (key == ScsiSenseKey_NotReady && sense_data.additional_sense_code != SCSI_ASC_MEDIUM_NOT_PRESENT);

        if (flush && key == ScsiSenseKey_IllegalRequest)
        {
            ret = true; /* This drive has no cache to flush. */
            goto end;
        }

        if (g_usbDrivePoll)
        {
            ret = false; /* The next look comes in a second. */
            goto end;
        }

        /* Unit Attention: the drive only told that it is new and did not run the command. */
        if (busy || key == ScsiSenseKey_AbortedCommand || key == ScsiSenseKey_UnitAttention || \
            (data && (key == ScsiSenseKey_NoSense || (key == ScsiSenseKey_RecoveredError && csw.dCSWDataResidue))))
        {
            ret = false;
            if (g_usbDriveRepeats < 10)
            {
                g_usbDriveRepeats++;
                if (busy) usbHsFsUtilsSleep(1);
                ret = usbHsFsScsiTransferCommand(drive_ctx, cbw, buf);
                g_usbDriveRepeats--;
            }
            goto end;
        }
#endif

]==] "${old}" "")

# 4. The last cache flush: after the filesystem is unmounted, before the endpoints close.
set(old [==[
    /* Close USB interface and endpoint sessions. */
]==])
patch_sw2("source/usbhsfs_drive.c" "sphaira: Switch 2 last flush" [==[
#ifdef __SWITCH2__
    /* sphaira: Switch 2 last flush. */
    void usbHsFsScsiPollDrive(UsbHsFsDriveContext *drive_ctx, bool last);
    if (serviceIsActive(&(usb_out_ep_session_1->s)) && serviceIsActive(&(usb_in_ep_session_1->s))) usbHsFsScsiPollDrive(drive_ctx, true);
#endif

]==] "${old}" "")

# 5. Several drives at once: the dirty flag of step 3 belongs to the drive, and the other two to the thread that
#    runs the command. This changes the text that the steps above put in, so it also reaches a tree that has it.
set(old [==[
    UsbHsFsDriveLogicalUnitContext **lun_ctx;]==])
patch_sw2("source/usbhsfs_drive.h" "sphaira: Switch 2 dirty drive" [==[
#ifdef __SWITCH2__
    bool sw2_dirty; /* sphaira: Switch 2 dirty drive. Written since the last good cache flush. */
#endif
]==] "${old}" "")

file(READ "${scsi_c}" src)
string(FIND "${src}" "drive_ctx->sw2_dirty" at)
if(at EQUAL -1)
    string(REPLACE "static bool g_usbDriveDirty = false;" "/* dirty: UsbHsFsDriveContext.sw2_dirty */" src "${src}")
    string(REPLACE "g_usbDriveDirty" "drive_ctx->sw2_dirty" src "${src}")
    string(REPLACE "static bool g_usbDrivePoll" "static __thread bool g_usbDrivePoll" src "${src}")
    string(REPLACE "static u32 g_usbDriveRepeats" "static __thread u32 g_usbDriveRepeats" src "${src}")
    string(REPLACE "State. One drive at a time. */" "State. */" src "${src}")
    foreach(marker "drive_ctx->sw2_dirty" "static __thread bool g_usbDrivePoll" "static __thread u32 g_usbDriveRepeats")
        string(FIND "${src}" "${marker}" at)
        if(at EQUAL -1)
            message(FATAL_ERROR "[libusbhsfs-patch] no place for the Switch 2 part '${marker}'")
        endif()
    endforeach()
    file(WRITE "${scsi_c}" "${src}")
    message(STATUS "[libusbhsfs-patch] ${scsi_c}: Switch 2 state per drive")
endif()

# 6. Both consoles, after the steps above because it changes the Switch 2 drive loop too: patches/libusbhsfs-screen.patch
#    is ours. The screen waited up to 30 seconds for a drive that was slow or did not answer.
apply_patch(libusbhsfs-screen.patch "source/usbhsfs_manager.c" "sphaira: list for the screen")

file(READ "${scsi_c}" src)
if(src MATCHES "sphaira: 36-byte standard INQUIRY")
    message(STATUS "[libusbhsfs-patch] usbhsfs_scsi.c already patched")
    return()
endif()

set(old
"usbHsFsScsiSendInquiryCommand(drive_ctx, lun, false, ScsiInquiryVitalProductDataPageCode_None, sizeof(ScsiInquiryStandardData), &inquiry_data)")
set(new
"usbHsFsScsiSendInquiryCommand(drive_ctx, lun, false, ScsiInquiryVitalProductDataPageCode_None, 0x24 /* sphaira: 36-byte standard INQUIRY */, &inquiry_data)")

string(REPLACE "${old}" "${new}" src "${src}")
if(NOT src MATCHES "sphaira: 36-byte standard INQUIRY")
    message(FATAL_ERROR "[libusbhsfs-patch] failed to apply the INQUIRY length patch to usbhsfs_scsi.c")
endif()

file(WRITE "${scsi_c}" "${src}")
message(STATUS "[libusbhsfs-patch] applied 36-byte standard INQUIRY patch")
