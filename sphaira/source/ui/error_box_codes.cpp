#include "ui/error_box.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "fs_diag.hpp"
#include "hats_version.hpp"
#include "version_compare.hpp"
#include <cstdio>

namespace sphaira::ui {

auto GetResultModuleName(Result rc) -> const char* {
    switch (R_MODULE(rc)) {
        case Module_Svc: return "Svc";
        case Module_Fs: return "Fs";
        case Module_Os: return "Os";
        case Module_Ncm: return "Ncm";
        case Module_Ns: return "Ns";
        case Module_Sm: return "Sm";
        case Module_Spl: return "Spl";
        case Module_Account: return "Account";
        case Module_Applet: return "Applet";
        case Module_Usb: return "Usb";
        case Module_Irsensor: return "Irsensor";
        case Module_Libnx: return "Libnx";
        case Module_Sphaira: return "Sphaira";
    }

    return nullptr;
}

auto GetResultCodeName(Result rc) -> const char* {
    if (R_MODULE(rc) == Module_Fs && R_DESCRIPTION(rc) >= 3500 && R_DESCRIPTION(rc) <= 3999) {
        return "FsError_MmcAccessFailed";
    }
    if (R_MODULE(rc) == Module_Fs && R_DESCRIPTION(rc) >= 4301 && R_DESCRIPTION(rc) <= 4499) {
        return "FsError_SaveDataCorrupted";
    }
    // a code from fs can carry extra bits above the module and description (issue 72)
    switch (R_VALUE(rc)) {
        case SvcError_TimedOut: return "SvcError_TimedOut";
        case SvcError_Cancelled: return "SvcError_Cancelled";

        case AccountError_Cancelled: return "AccountError_Cancelled";
        case AccountError_CancelledByUser: return "AccountError_CancelledByUser";

        case FsError_PathNotFound: return "FsError_PathNotFound";
        case FsError_PathAlreadyExists: return "FsError_PathAlreadyExists";
        case FsError_TargetLocked: return "FsError_TargetLocked";
        case FsError_DirectoryNotEmpty: return "FsError_DirectoryNotEmpty";
        case FsError_TooLongPath: return "FsError_TooLongPath";
        case FsError_InvalidCharacter: return "FsError_InvalidCharacter";
        case FsError_InvalidOffset: return "FsError_InvalidOffset";
        case FsError_InvalidSize: return "FsError_InvalidSize";

        case UsbError_UrbFailed: return "UsbError_UrbFailed";
        case UsbError_UrbCancelled: return "UsbError_UrbCancelled";
        case UsbError_UrbBadStatus: return "UsbError_UrbBadStatus";

        case MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer): return "LibnxError_IncompatSysVer";
        case MAKERESULT(Module_Ncm, 210): return "NcmError_SystemUpdateNotFoundInPackage";
        case MAKERESULT(Module_Ns, 830): return "NsError_InvalidArgument";
        case MAKERESULT(Module_Sm, 3): return "SmError_OutOfSessions";

        case Result_TransferCancelled: return "SphairaError_TransferCancelled";
        case Result_StreamBadSeek: return "SphairaError_StreamBadSeek";
        case Result_StreamUnexpectedEof: return "SphairaError_StreamUnexpectedEof";
        case Result_FsTooManyEntries: return "SphairaError_FsTooManyEntries";
        case Result_FsNewPathTooLarge: return "SphairaError_FsNewPathTooLarge";
        case Result_FsInvalidType: return "SphairaError_FsInvalidType";
        case Result_FsEmpty: return "SphairaError_FsEmpty";
        case Result_FsAlreadyRoot: return "SphairaError_FsAlreadyRoot";
        case Result_FsNoCurrentPath: return "SphairaError_FsNoCurrentPath";
        case Result_FsBrokenCurrentPath: return "SphairaError_FsBrokenCurrentPath";
        case Result_FsIndexOutOfBounds: return "SphairaError_FsIndexOutOfBounds";
        case Result_FsFsNotActive: return "SphairaError_FsFsNotActive";
        case Result_FsNewPathEmpty: return "SphairaError_FsNewPathEmpty";
        case Result_FsLoadingCancelled: return "SphairaError_FsLoadingCancelled";
        case Result_FsBrokenRoot: return "SphairaError_FsBrokenRoot";
        case Result_FsUnknownStdioError: return "SphairaError_FsUnknownStdioError";
        case Result_FsReadOnly: return "SphairaError_FsReadOnly";
        case Result_FsNotActive: return "SphairaError_FsNotActive";
        case Result_FsFailedStdioStat: return "SphairaError_FsFailedStdioStat";
        case Result_FsFailedStdioOpendir: return "SphairaError_FsFailedStdioOpendir";
        case Result_NroBadMagic: return "SphairaError_NroBadMagic";
        case Result_NroBadSize: return "SphairaError_NroBadSize";
        case Result_Nro32NeedsForwarder: return "SphairaError_Nro32NeedsForwarder";
        case Result_Nro32OverrideExists: return "SphairaError_Nro32OverrideExists";
        case Result_AppFailedMusicDownload: return "SphairaError_AppFailedMusicDownload";
        case Result_CurlFailedEasyInit: return "SphairaError_CurlFailedEasyInit";
        case Result_DumpFailedNetworkUpload: return "SphairaError_DumpFailedNetworkUpload";
        case Result_UnzOpen2_64: return "SphairaError_UnzOpen2_64";
        case Result_UnzGetGlobalInfo64: return "SphairaError_UnzGetGlobalInfo64";
        case Result_UnzLocateFile: return "SphairaError_UnzLocateFile";
        case Result_UnzGoToFirstFile: return "SphairaError_UnzGoToFirstFile";
        case Result_UnzGoToNextFile: return "SphairaError_UnzGoToNextFile";
        case Result_UnzOpenCurrentFile: return "SphairaError_UnzOpenCurrentFile";
        case Result_UnzGetCurrentFileInfo64: return "SphairaError_UnzGetCurrentFileInfo64";
        case Result_UnzReadCurrentFile: return "SphairaError_UnzReadCurrentFile";
        case Result_ZipOpen2_64: return "SphairaError_ZipOpen2_64";
        case Result_ZipOpenNewFileInZip: return "SphairaError_ZipOpenNewFileInZip";
        case Result_ZipWriteInFileInZip: return "SphairaError_ZipWriteInFileInZip";
        case Result_MmzBadLocalHeaderSig: return "SphairaError_MmzBadLocalHeaderSig";
        case Result_MmzBadLocalHeaderRead: return "SphairaError_MmzBadLocalHeaderRead";
        case Result_FileBrowserFailedUpload: return "SphairaError_FileBrowserFailedUpload";
        case Result_FileBrowserDirNotDaybreak: return "SphairaError_FileBrowserDirNotDaybreak";
        case Result_AppstoreFailedZipDownload: return "SphairaError_AppstoreFailedZipDownload";
        case Result_AppstoreFailedMd5: return "SphairaError_AppstoreFailedMd5";
        case Result_AppstoreFailedParseManifest: return "SphairaError_AppstoreFailedParseManifest";
        case Result_GameUpdatesListDownload: return "SphairaError_GameUpdatesListDownload";
        case Result_GameUpdatesListParse: return "SphairaError_GameUpdatesListParse";
        case Result_GameBadReadForDump: return "SphairaError_GameBadReadForDump";
        case Result_GameEmptyMetaEntries: return "SphairaError_GameEmptyMetaEntries";
        case Result_GameMultipleKeysFound: return "SphairaError_GameMultipleKeysFound";
        case Result_GameNoNspEntriesBuilt: return "SphairaError_GameNoNspEntriesBuilt";
        case Result_GameMoveNoAppManager: return "SphairaError_GameMoveNoAppManager";
        case Result_GameMoveNotEnoughSpace: return "SphairaError_GameMoveNotEnoughSpace";
        case Result_KeyMissingNcaKeyArea: return "SphairaError_KeyMissingNcaKeyArea";
        case Result_KeyMissingTitleKek: return "SphairaError_KeyMissingTitleKek";
        case Result_KeyMissingMasterKey: return "SphairaError_KeyMissingMasterKey";
        case Result_KeyFailedDecyptETicketDeviceKey: return "SphairaError_KeyFailedDecyptETicketDeviceKey";
        case Result_NcaFailedNcaHeaderHashVerify: return "SphairaError_NcaFailedNcaHeaderHashVerify";
        case Result_NcaBadSigKeyGen: return "SphairaError_NcaBadSigKeyGen";
        case Result_GcBadReadForDump: return "SphairaError_GcBadReadForDump";
        case Result_GcEmptyGamecard: return "SphairaError_GcEmptyGamecard";
        case Result_GcBadXciMagic: return "SphairaError_GcBadXciMagic";
        case Result_GcBadXciRomSize: return "SphairaError_GcBadXciRomSize";
        case Result_GcFailedToGetSecurityInfo: return "SphairaError_GcFailedToGetSecurityInfo";
        case Result_GhdlEmptyAsset: return "SphairaError_GhdlEmptyAsset";
        case Result_GhdlFailedToDownloadAsset: return "SphairaError_GhdlFailedToDownloadAsset";
        case Result_GhdlFailedToDownloadAssetJson: return "SphairaError_GhdlFailedToDownloadAssetJson";
        case Result_GhdlFileTooLarge: return "SphairaError_GhdlFileTooLarge";
        case Result_ThemezerFailedToDownloadThemeMeta: return "SphairaError_ThemezerFailedToDownloadThemeMeta";
        case Result_ThemezerFailedToDownloadTheme: return "SphairaError_ThemezerFailedToDownloadTheme";
        case Result_MainFailedToDownloadUpdate: return "SphairaError_MainFailedToDownloadUpdate";
        case Result_UsbDsBadDeviceSpeed: return "SphairaError_UsbDsBadDeviceSpeed";
        case Result_NspBadMagic: return "SphairaError_NspBadMagic";
        case Result_XciBadMagic: return "SphairaError_XciBadMagic";
        case Result_XciSecurePartitionNotFound: return "SphairaError_XciSecurePartitionNotFound";
        case Result_EsBadTitleKeyType: return "SphairaError_EsBadTitleKeyType";
        case Result_EsPersonalisedTicketDeviceIdMissmatch: return "SphairaError_EsPersonalisedTicketDeviceIdMissmatch";
        case Result_EsFailedDecryptPersonalisedTicket: return "SphairaError_EsFailedDecryptPersonalisedTicket";
        case Result_EsBadDecryptedPersonalisedTicketSize: return "SphairaError_EsBadDecryptedPersonalisedTicketSize";
        case Result_EsInvalidTicketBadRightsId: return "SphairaError_EsInvalidTicketBadRightsId";
        case Result_EsInvalidTicketFromatVersion: return "SphairaError_EsInvalidTicketFromatVersion";
        case Result_EsInvalidTicketKeyType: return "SphairaError_EsInvalidTicketKeyType";
        case Result_EsInvalidTicketKeyRevision: return "SphairaError_EsInvalidTicketKeyRevision";
        case Result_OwoBadArgs: return "SphairaError_OwoBadArgs";
        case Result_UsbCancelled: return "SphairaError_UsbCancelled";
        case Result_UsbBadMagic: return "SphairaError_UsbBadMagic";
        case Result_UsbBadVersion: return "SphairaError_UsbBadVersion";
        case Result_UsbBadCount: return "SphairaError_UsbBadCount";
        case Result_UsbBadBufferAlign: return "SphairaError_UsbBadBufferAlign";
        case Result_UsbBadTransferSize: return "SphairaError_UsbBadTransferSize";
        case Result_UsbEmptyTransferSize: return "SphairaError_UsbEmptyTransferSize";
        case Result_UsbOverflowTransferSize: return "SphairaError_UsbOverflowTransferSize";
        case Result_UsbGoldleafFailed: return "SphairaError_UsbGoldleafFailed";
        case Result_UsbUploadBadMagic: return "SphairaError_UsbUploadBadMagic";
        case Result_UsbUploadExit: return "SphairaError_UsbUploadExit";
        case Result_UsbUploadBadCount: return "SphairaError_UsbUploadBadCount";
        case Result_UsbUploadBadTransferSize: return "SphairaError_UsbUploadBadTransferSize";
        case Result_UsbUploadBadTotalSize: return "SphairaError_UsbUploadBadTotalSize";
        case Result_UsbUploadBadCommand: return "SphairaError_UsbUploadBadCommand";
        case Result_YatiContainerNotFound: return "SphairaError_YatiContainerNotFound";
        case Result_YatiNcaNotFound: return "SphairaError_YatiNcaNotFound";
        case Result_YatiInvalidNcaReadSize: return "SphairaError_YatiInvalidNcaReadSize";
        case Result_YatiInvalidNcaSigKeyGen: return "SphairaError_YatiInvalidNcaSigKeyGen";
        case Result_YatiInvalidNcaMagic: return "SphairaError_YatiInvalidNcaMagic";
        case Result_YatiInvalidNcaSignature0: return "SphairaError_YatiInvalidNcaSignature0";
        case Result_YatiInvalidNcaSignature1: return "SphairaError_YatiInvalidNcaSignature1";
        case Result_YatiInvalidNcaSha256: return "SphairaError_YatiInvalidNcaSha256";
        case Result_YatiNczSectionNotFound: return "SphairaError_YatiNczSectionNotFound";
        case Result_YatiInvalidNczSectionCount: return "SphairaError_YatiInvalidNczSectionCount";
        case Result_YatiNczBlockNotFound: return "SphairaError_YatiNczBlockNotFound";
        case Result_YatiInvalidNczBlockVersion: return "SphairaError_YatiInvalidNczBlockVersion";
        case Result_YatiInvalidNczBlockType: return "SphairaError_YatiInvalidNczBlockType";
        case Result_YatiInvalidNczBlockTotal: return "SphairaError_YatiInvalidNczBlockTotal";
        case Result_YatiInvalidNczBlockSizeExponent: return "SphairaError_YatiInvalidNczBlockSizeExponent";
        case Result_YatiInvalidNczZstdError: return "SphairaError_YatiInvalidNczZstdError";
        case Result_YatiNczZstdOutOfMemory: return "SphairaError_YatiNczZstdOutOfMemory";
        case Result_YatiTicketNotFound: return "SphairaError_YatiTicketNotFound";
        case Result_YatiInvalidTicketBadRightsId: return "SphairaError_YatiInvalidTicketBadRightsId";
        case Result_YatiCertNotFound: return "SphairaError_YatiCertNotFound";
        case Result_YatiNcmDbCorruptHeader: return "SphairaError_YatiNcmDbCorruptHeader";
        case Result_YatiNcmDbCorruptInfos: return "SphairaError_YatiNcmDbCorruptInfos";
        case Result_SmbConnectionFailed: return "SphairaError_SmbConnectionFailed";
        case Result_SmbNotSupported: return "SphairaError_SmbNotSupported";
        case Result_SaveSyncFailed: return "SphairaError_SaveSyncFailed";
        case Result_NtpNoConnection: return "SphairaError_NtpNoConnection";
        case Result_NtpResolveFailed: return "SphairaError_NtpResolveFailed";
        case Result_NtpSocketFailed: return "SphairaError_NtpSocketFailed";
        case Result_NtpSendFailed: return "SphairaError_NtpSendFailed";
        case Result_NtpRecvFailed: return "SphairaError_NtpRecvFailed";
        case Result_NtpBadReply: return "SphairaError_NtpBadReply";
        case Result_NtpSetTimeFailed: return "SphairaError_NtpSetTimeFailed";
        case Result_ArchiveUnsupported: return "SphairaError_ArchiveUnsupported";
        case Result_ArchiveDamaged: return "SphairaError_ArchiveDamaged";
        case Result_ArchiveSourceRead: return "SphairaError_ArchiveSourceRead";
        case Result_ArchiveNoMemory: return "SphairaError_ArchiveNoMemory";
        case Result_ArchiveSolidRar: return "SphairaError_ArchiveSolidRar";
        case Result_ArchivePassword: return "SphairaError_ArchivePassword";
        case Result_YatiHttpReadFailed: return "SphairaError_YatiHttpReadFailed";
        case Result_UpdateNoNetwork: return "SphairaError_UpdateNoNetwork";
        case Result_UpdatePeerLost: return "SphairaError_UpdatePeerLost";
        case Result_UpdateBadOffer: return "SphairaError_UpdateBadOffer";
        case Result_UpdateGameUnknown: return "SphairaError_UpdateGameUnknown";
        case Result_UpdateGameRunning: return "SphairaError_UpdateGameRunning";
        case Result_UpdateWrongConsole: return "SphairaError_UpdateWrongConsole";
        case Result_UpdateFileUnsupported: return "SphairaError_UpdateFileUnsupported";
        case Result_UpdateFileCompressed: return "SphairaError_UpdateFileCompressed";
        case Result_UpdateFileNoIdentity: return "SphairaError_UpdateFileNoIdentity";
        case Result_UpdateFileIncomplete: return "SphairaError_UpdateFileIncomplete";
        case Result_CurlResolveHost: return "SphairaError_CurlResolveHost";
        case Result_CurlTimeout: return "SphairaError_CurlTimeout";
        case Result_SaveTooSmall: return "SphairaError_SaveTooSmall";
        case Result_EsNoCommonTicket: return "SphairaError_EsNoCommonTicket";
        case Result_GitHubRateLimit: return "SphairaError_GitHubRateLimit";
        case Result_FsFileInFolderPath: return "SphairaError_FsFileInFolderPath";
        case Result_FsHeldByModules: return "SphairaError_FsHeldByModules";
        case Result_KeyMissingProdKeys: return "SphairaError_KeyMissingProdKeys";
    }

    return "";
}

auto GetResultDescription(Result rc) -> std::string {
    if (R_MODULE(rc) == Module_Fs && R_DESCRIPTION(rc) >= 3500 && R_DESCRIPTION(rc) <= 3999) {
        return "Failed to read or write the console storage (microSD or eMMC). Check the microSD card or try a different card."_i18n;
    }
    // 2002-4301..4499: the save itself is damaged (issues 74, 75)
    if (R_MODULE(rc) == Module_Fs && R_DESCRIPTION(rc) >= 4301 && R_DESCRIPTION(rc) <= 4499) {
        return "This save data is damaged: the console cannot open it, so it cannot be copied or restored. You can delete it in System Settings > Data Management."_i18n;
    }
    switch (R_VALUE(rc)) {
        case Result_Nro32NeedsForwarder:
            return "Hold R while starting a game, or open Kefir Hub from its HOME Menu icon. The icon must start /hbmenu.nro."_i18n;
        case Result_Nro32OverrideExists:
            return "This title has an ExeFS mod. Hold R while starting a different game, or open Kefir Hub from its HOME Menu icon."_i18n;
        case Result_NroBadMagic:
        case Result_NroBadSize:
            return "This NRO file is invalid or incomplete. Download or copy the app again."_i18n;
        case Result_FsHeldByModules:
            return "The console uses files in /atmosphere/contents while system modules and mods run. Turn the module off and restart, or change the folder on a PC: with a card reader or the hekate USB mode."_i18n;
        case FsError_TargetLocked:
            // a lock that outlives the Hub belongs to another program: only a restart is sure to clear it (issue 34).
            // A restart does not clear the Read-only attribute of a PC copy (report 57).
            return "The file is locked by the system or another app. If you just took a screenshot, wait a moment and try again. If it stays locked, restart the console."_i18n
                + "\n" + "If a restart does not help, clear the file's Read-only attribute on a PC."_i18n;
        case FsError_PathNotFound:
            return "The specified file or directory path was not found."_i18n;
        case FsError_PathAlreadyExists:
            return "A file or directory with this name already exists."_i18n;
        case FsError_DirectoryNotEmpty:
            return "The folder is not empty: some files in it could not be deleted. Delete them from a PC, then try again."_i18n;
        case FsError_TooLongPath:
            return "The path is too long. The microSD card accepts about 255 characters for the folders and the file name together. Use a folder closer to the root of the card or shorter folder names, then try again."_i18n;
        case FsError_InvalidCharacter:
            return "The name contains invalid characters. Do not use characters like *, ?, :, etc."_i18n;
        case 0x274002: // FatFsTooManyFilesOpenedS
        case 0x274202: // FatFsTooManyFilesOpenedU
            return "The console has too many files open. Close other apps or restart the console, then try again."_i18n;
        case Result_FsReadOnly:
            return "This directory or file is write-protected."_i18n;
        // stdio is also usb drives, phones and network shares: do not blame the console's storage.
        case Result_FsUnknownStdioError:
            return "Failed to read or write a file. Check the microSD card, USB drive, phone or network share, then try again."_i18n;
        // 2016-0290, ams:su CardUpdateAlreadySetup: ams_mitm keeps one update per boot and
        // never clears it. An earlier install in this boot (failed or stopped) blocks the next one.
        case MAKERESULT(Module_Ns, 290):
            return "An earlier firmware install attempt is still held by the system. Only a restart clears it. Restart the console, then install the firmware again."_i18n;
        case MAKERESULT(Module_Ns, 2):
            return "The console could not find this game. Refresh the game list or restart the console, then try again."_i18n;
        case MAKERESULT(Module_Ns, 830):
            return "The system rejected the update request. Make sure the game is installed on this console, the update is newer than the installed version and matches this console generation, or restart the console and try again."_i18n;
        case MAKERESULT(Module_Ncm, 210):
            return "This folder does not contain a valid Nintendo Switch firmware package. Select the folder with the .nca files inside, or download the firmware again."_i18n;
        case MAKERESULT(Module_Sm, 3):
            return "The system service is busy or has no free sessions left. Restart the console and try again."_i18n;
        case UsbError_UrbFailed:
        case UsbError_UrbCancelled:
        case UsbError_UrbBadStatus:
            return "The USB connection dropped mid-transfer. Check the cable and the port, then try again."_i18n;
        case Result_SmbConnectionFailed:
            return "Failed to connect to the SMB server. Please check your network connection, server IP address, share name, and credentials."_i18n;
        case Result_SmbNotSupported:
            return "Samba support is not enabled in this build of Sphaira."_i18n;
        case Result_SaveSyncFailed:
            return "Save synchronization failed. Please check your WebDAV server connection and credentials."_i18n;
        case MAKERESULT(Module_Libnx, LibnxError_IncompatSysVer): {
            const auto min_ver = version::FormatPacked(4 << 26);
            const auto current_ver = hats::getSystemFirmware();
            char buf[512]{};
            std::snprintf(buf, sizeof(buf), "This operation requires system firmware %s or higher (installed: %s). Please update your console system firmware before retrying."_i18n.c_str(), min_ver.c_str(), current_ver.c_str());
            return buf;
        }
        case Result_StreamUnexpectedEof:
            return "The file or transfer ended early before all data was read. Please copy or download the file again."_i18n;
        case Result_ArchiveUnsupported:
            return "Cannot open this archive. Its format is not supported, or it is damaged. A split archive needs all of its parts in the same folder."_i18n;
        case Result_ArchiveDamaged:
            return "The archive is damaged or incomplete, or a part of a multi-part archive is missing. Copy or download it again."_i18n;
        case Result_ArchiveSourceRead:
            return "The archive file could not be read from the drive. Check the USB cable or the card, then try again."_i18n;
        case Result_ArchiveNoMemory:
            return "Not enough memory to unpack this archive (it needs a very large dictionary). Extract it on a PC."_i18n;
        case Result_ArchiveSolidRar:
            return "This RAR archive is packed as solid (RAR4), which the Hub cannot read. Unpack it on a PC, or pack it again without the solid option."_i18n;
        case Result_ArchivePassword:
            return "This archive is encrypted. The Hub cannot open encrypted archives. Unpack it on a PC."_i18n;
        case Result_NspBadMagic:
            return "The file is not a valid NSP and may be damaged or incomplete. Please copy or download the file again."_i18n;
        case Result_AppstoreFailedZipDownload:
        case Result_GhdlFailedToDownloadAsset:
        case Result_GhdlFailedToDownloadAssetJson:
        case Result_ThemezerFailedToDownloadTheme:
        case Result_ThemezerFailedToDownloadThemeMeta:
        case Result_MainFailedToDownloadUpdate:
        case Result_GameUpdatesListDownload:
        case Result_CurlFailedEasyInit:
            return "Please check your internet connection and try again."_i18n;
        case Result_CurlResolveHost:
            return "The download server address could not be resolved. Check the console's DNS settings or try again later."_i18n;
        case Result_CurlTimeout:
            return "The download server did not respond in time. Check the connection or try again later."_i18n;
        case Result_GitHubRateLimit:
            return "GitHub allows only a few requests per hour from one internet address. Try again in about an hour."_i18n;
        case Result_FsFileInFolderPath:
            return "A file and a folder need the same path. Rename or move the existing item, then try again."_i18n
                + "\n" + fs_diag::BlockingFile();
        case Result_AppstoreFailedMd5:
            return "The downloaded file did not match its checksum. Check your internet connection and try again."_i18n;
        case Result_UnzOpen2_64:
            return "Could not open the downloaded archive. The file may be incomplete or corrupted. Try downloading it again."_i18n;
        case Result_GameNoNspEntriesBuilt:
            return "This title has no dumpable content on the console."_i18n;
        case Result_EsNoCommonTicket:
            return "This game cannot be copied: the console has no ticket for it that apps can read."_i18n;
        case Result_AppFailedMusicDownload:
            return "Failed to download background music. Please check your internet connection."_i18n;
        case Result_GameMoveNotEnoughSpace:
            return "There is not enough free space on the selected storage."_i18n;
        case FsError_UsableSpaceNotEnoughSdCard:
        case FsError_UsableSpaceNotEnoughMmcUser:
        case FsError_UsableSpaceNotEnoughMmcSystem:
            return "Not enough free space on the install location. Free up space or change the install location."_i18n;
        case Result_KeyMissingNcaKeyArea:
        case Result_KeyMissingTitleKek:
        case Result_KeyMissingMasterKey:
        case Result_KeyFailedDecyptETicketDeviceKey:
            return "Your keys are missing or outdated. Dump prod.keys again with the latest Lockpick_RCM."_i18n;
        case Result_KeyMissingProdKeys:
            return "Switch 1 games need the console's keys: /switch/prod.keys."_i18n;
        case Result_YatiInvalidNczZstdError:
            return "Failed to decompress the NCZ. Try installing from the SD card or use the USB install script."_i18n;
        case Result_YatiNczZstdOutOfMemory:
            if (App::IsApplet()) {
                return "Cannot install: Applet Mode has too little memory. Start any game while holding R and open Kefir Hub from there."_i18n;
            }
            return "Not enough memory to decompress this NCZ. It may use a compression window that is too large."_i18n;
        case FsError_RomNcaHeaderSignature1VerificationFailed:
            return "The console refused this file: it is not signed by Nintendo, and the signature patches are missing. Update Kefir to restore them."_i18n;
        case EsError_TicketRejected:
            return "The console refused the ticket: the signature patches (ES) are missing. Update Kefir to restore them."_i18n;
        case NcmError_SdCardContentStorageNotActive:
        case NcmError_SdCardContentMetaDatabaseNotActive:
            return "The console can't use the microSD card for games right now. Restart the console, or set Install location to System memory."_i18n;
        case Result_GcEmptyGamecard:
            return "No game card was found. Make sure it is inserted correctly."_i18n;
        case Result_UpdateNoNetwork:
            return "The console is not connected to a network. Connect both consoles to the same Wi-Fi."_i18n;
        case Result_UpdatePeerLost:
            return "The connection to the other console was lost or refused. Check that both consoles are on the same Wi-Fi, keep the Hub open on both, and try again."_i18n;
        case Result_UpdateBadOffer:
            return "The other console offered something that is not a game update."_i18n;
        case Result_UpdateGameUnknown:
            return "This console does not have the game. Install the game first, then its update."_i18n;
        case Result_UpdateGameRunning:
            return "The Hub runs inside this game now. Close it, open the Hub from another game, and try again."_i18n;
        case Result_UpdateWrongConsole:
            return "This update is for Nintendo Switch 2 only."_i18n;
        case Result_UpdateFileUnsupported:
            return "This is not a single game update in an NSP file."_i18n;
        case Result_UpdateFileCompressed:
            return "The file is compressed (NSZ). Unpack it to NSP on a PC first."_i18n;
        case Result_UpdateFileNoIdentity:
            return "The Hub cannot tell which update this is. Put the title ID and the version in the file name: Game [0100000000000800][v65536].nsp"_i18n;
        case Result_SaveTooSmall:
            return "The save on the console is too small for this backup. Open this game in Games, go to its Saves tab, use Increase save size, then restore again."_i18n;
        case Result_UpdateFileIncomplete:
            return "The update file has no part that the console asked for. Copy or download the file again."_i18n;
        default:
            return "";
    }
}

auto ShouldShowIssue(std::optional<Result> rc) -> bool {
    if (!rc.has_value()) {
        return false;
    }

    const auto code = R_VALUE(rc.value());

    if (R_MODULE(code) == Module_Nifm) {
        return false;
    }
    if (R_MODULE(code) == Module_Fs && R_DESCRIPTION(code) >= 3500 && R_DESCRIPTION(code) <= 3999) {
        return false;
    }
    // a damaged save (see the description above): no Hub change can open it (report 76)
    if (R_MODULE(code) == Module_Fs && R_DESCRIPTION(code) >= 4301 && R_DESCRIPTION(code) <= 4499) {
        return false;
    }

    switch (code) {
        case Result_NetNoConnection:
        // DNS or server trouble: no Hub change can fix it.
        case Result_CurlResolveHost:
        case Result_CurlTimeout:
        case Result_SmbConnectionFailed:
        case Result_SmbNotSupported:
        case Result_SaveSyncFailed:
        case Result_NtpNoConnection:
        case Result_NtpResolveFailed:
        case Result_NtpSocketFailed:
        case Result_NtpSendFailed:
        case Result_NtpRecvFailed:
        case Result_NtpBadReply:
        case Result_NtpSetTimeFailed:
        case Result_Nro32NeedsForwarder:
        case Result_Nro32OverrideExists:
        case MAKERESULT(Module_Ns, 290):
        case MAKERESULT(Module_Ncm, 210):
        case Result_GameMoveNotEnoughSpace:
        case FsError_UsableSpaceNotEnoughSdCard:
        case FsError_UsableSpaceNotEnoughMmcUser:
        case FsError_UsableSpaceNotEnoughMmcSystem:
        case Result_KeyMissingNcaKeyArea:
        case Result_KeyMissingTitleKek:
        case Result_KeyMissingMasterKey:
        case Result_KeyFailedDecyptETicketDeviceKey:
        case Result_KeyMissingProdKeys:
        case Result_GcEmptyGamecard:
        case Result_YatiNczZstdOutOfMemory:
        case FsError_RomNcaHeaderSignature1VerificationFailed:
        case EsError_TicketRejected:
        case NcmError_SdCardContentStorageNotActive:
        case NcmError_SdCardContentMetaDatabaseNotActive:
        case Result_ArchiveUnsupported:
        case Result_ArchiveDamaged:
        case Result_ArchiveSourceRead:
        case Result_ArchiveNoMemory:
        case Result_ArchiveSolidRar:
        case Result_ArchivePassword:
        case Result_UpdateNoNetwork:
        case Result_UpdatePeerLost:
        case Result_UpdateGameUnknown:
        case Result_UpdateGameRunning:
        case Result_UpdateWrongConsole:
        case Result_UpdateFileUnsupported:
        case Result_UpdateFileCompressed:
        case Result_UpdateFileNoIdentity:
        case Result_SaveTooSmall:
        case Result_EsNoCommonTicket:
        case Result_GitHubRateLimit:
        case Result_FsFileInFolderPath:
        case Result_FsHeldByModules:
        case FsError_TooLongPath:
        case UsbError_UrbFailed:
        case UsbError_UrbCancelled:
        case UsbError_UrbBadStatus:
        case Result_TransferCancelled:
        case SvcError_Cancelled:
        case SvcError_TimedOut:
            return false;
        default:
            return true;
    }
}

auto FormatResult(Result rc) -> std::string {
    char out[16]{};
    std::snprintf(out, sizeof(out), "0x%08X", R_VALUE(rc));
    return out;
}

} // namespace sphaira::ui
