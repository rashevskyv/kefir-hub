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
