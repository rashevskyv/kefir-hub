#include "ui/error_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "hats_version.hpp"
#include "report/report.hpp"
#include "version_compare.hpp"
#include <atomic>
#include <cstdio>

namespace sphaira::ui {
namespace {

auto GetModule(Result rc) -> const char* {
    switch (R_MODULE(rc)) {
        case Module_Svc: return "Svc";
        case Module_Fs: return "Fs";
        case Module_Os: return "Os";
        case Module_Ncm: return "Ncm";
        case Module_Ns: return "Ns";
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
auto GetCodeMessage(Result rc) -> const char* {
    switch (rc) {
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
    }

    return "";
}

auto GetErrorDescription(Result rc) -> std::string {
    switch (rc) {
        case Result_Nro32NeedsForwarder:
            return "Hold R while starting a game, or open Kefir Hub from its HOME Menu icon. The icon must start /hbmenu.nro."_i18n;
        case Result_Nro32OverrideExists:
            return "This title has an ExeFS mod. Hold R while starting a different game, or open Kefir Hub from its HOME Menu icon."_i18n;
        case FsError_TargetLocked:
            return "The file is locked by the system or another app. If you just took a screenshot, wait a moment and try again."_i18n;
        case FsError_PathNotFound:
            return "The specified file or directory path was not found."_i18n;
        case FsError_PathAlreadyExists:
            return "A file or directory with this name already exists."_i18n;
        case FsError_DirectoryNotEmpty:
            return "The folder is not empty: some files in it could not be deleted. Delete them from a PC, then try again."_i18n;
        case FsError_TooLongPath:
            return "The path is too long. The Switch filesystem has a 768-character limit."_i18n;
        case FsError_InvalidCharacter:
            return "The name contains invalid characters. Do not use characters like *, ?, :, etc."_i18n;
        case Result_FsReadOnly:
            return "This directory or file is write-protected."_i18n;
        // 2016-0290, ams:su CardUpdateAlreadySetup: ams_mitm keeps one update per boot and
        // never clears it. An earlier install in this boot (failed or stopped) blocks the next one.
        case MAKERESULT(Module_Ns, 290):
            return "An earlier firmware install attempt is still held by the system. Only a restart clears it. Restart the console, then install the firmware again."_i18n;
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
        case Result_CurlFailedEasyInit:
            return "Please check your internet connection and try again."_i18n;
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

    const auto code = rc.value();

    if (R_MODULE(code) == Module_Nifm) {
        return false;
    }

    switch (code) {
        case Result_AppstoreFailedZipDownload:
        case Result_GhdlFailedToDownloadAsset:
        case Result_GhdlFailedToDownloadAssetJson:
        case Result_ThemezerFailedToDownloadTheme:
        case Result_ThemezerFailedToDownloadThemeMeta:
        case Result_MainFailedToDownloadUpdate:
        case Result_AppFailedMusicDownload:
        case Result_DumpFailedNetworkUpload:
        case Result_CurlFailedEasyInit:
        case Result_NetNoConnection:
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
        case FsError_TargetLocked:
        case FsError_PathNotFound:
        case FsError_PathAlreadyExists:
        case FsError_DirectoryNotEmpty:
        case FsError_TooLongPath:
        case FsError_InvalidCharacter:
        case Result_FsReadOnly:
        case MAKERESULT(Module_Ns, 290):
        case Result_GameMoveNotEnoughSpace:
        case FsError_UsableSpaceNotEnoughSdCard:
        case FsError_UsableSpaceNotEnoughMmcUser:
        case FsError_UsableSpaceNotEnoughMmcSystem:
        case Result_KeyMissingNcaKeyArea:
        case Result_KeyMissingTitleKek:
        case Result_KeyMissingMasterKey:
        case Result_KeyFailedDecyptETicketDeviceKey:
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

} // namespace

auto GetResultCodeName(Result rc) -> const char* {
    return GetCodeMessage(rc);
}

auto GetResultDescription(Result rc) -> std::string {
    return GetErrorDescription(rc);
}

auto FormatResult(Result rc) -> std::string {
    char out[16]{};
    std::snprintf(out, sizeof(out), "0x%08X", R_VALUE(rc));
    return out;
}

namespace {
std::atomic<int> g_error_boxes{0};
} // namespace

auto ErrorBoxShown() -> bool {
    return g_error_boxes > 0;
}

ErrorBox::~ErrorBox() {
    --g_error_boxes;
}

ErrorBox::ErrorBox(const std::string& message) : m_message{message} {
    ++g_error_boxes;
    log_write("[ERROR] %s\n", m_message.c_str());

    m_pos.w = 770.f;
    m_pos.h = 430.f;
    m_pos.x = 255;
    m_pos.y = 145;

    SetAction(Button::A, Action{[this](){
        SetPop();
    }});
    SetAction(Button::B, Action{[this](){
        SetPop();
    }});

    App::PlaySoundEffect(SoundEffect::SoundEffect_Error);
}

ErrorBox::ErrorBox(Result code, const std::string& message, std::source_location loc) : ErrorBox{message} {
    m_code = code;
    m_code_message = GetCodeMessage(code);
    m_code_module = std::to_string(R_MODULE(code));
    if (auto str = GetModule(code)) {
        m_code_module += " (" + std::string(str) + ")";
    }

    const auto desc = GetErrorDescription(code);
    if (!desc.empty()) {
        m_message += "\n\n" + desc;
    }

    // errors.txt survives restarts, so a user can send the error box text and code later
    log_write_error("%s | Code: 0x%X Module: %s Description: %u", m_message.c_str(), R_VALUE(code), m_code_module.c_str(), R_DESCRIPTION(code));

    if (ShouldShowIssue(m_code)) {
        m_report = report::MakeJob(code, m_code_message, m_code_module, m_message, loc);
    }
}

auto ErrorBox::Update(Controller* controller, TouchInfo* touch) -> void {
    Widget::Update(controller, touch);

    if (touch->is_clicked && touch->in_range(m_ok_box)) {
        SetPop();
    }

    // the box is on the stack now: the report of this error is sent now
    if (!m_shown) {
        m_shown = true;
        if (m_report) {
            report::OnShown(m_report);
        }
    }
}

auto ErrorBox::Draw(NVGcontext* vg, Theme* theme) -> void {
    gfx::dimBackground(vg);

    const bool show_issue = ShouldShowIssue(m_code);

    std::string code_str;
    if (m_code.has_value()) {
        const auto code = m_code.value();
        if (!m_code_message.empty()) {
            code_str = "Code: " + FormatResult(code) + " (" + m_code_message + ")";
        } else if (!m_code_module.empty()) {
            code_str = "Code: " + FormatResult(code) + " (" + m_code_module + ")";
        } else {
            code_str = "Code: " + FormatResult(code);
        }
    }

    const float padding = 45.f;
    const float text_w = m_pos.w - padding * 2.f;

    nvgSave(vg);

    // Measure the error description text height dynamically
    float message_bounds[4]{};
    gfx::fontSize(vg, 22.f);
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    nvgTextLineHeight(vg, 1.25f);
    nvgTextBoxBounds(vg, 0, 0, text_w, m_message.c_str(), nullptr, message_bounds);
    const float message_h = message_bounds[3] - message_bounds[1];

    // Measure code_str height
    float code_bounds[4]{};
    float code_h = 0.f;
    if (!code_str.empty()) {
        gfx::fontSize(vg, 18.f);
        nvgTextBoxBounds(vg, 0, 0, text_w, code_str.c_str(), nullptr, code_bounds);
        code_h = code_bounds[3] - code_bounds[1];
    }

    // Measure the help text height dynamically
    // the state of the error report (sent or fixed); empty when there is nothing to say
    const std::string help_text = show_issue ? report::StatusLine(m_report) : std::string{};
    float help_bounds[4]{};
    float help_h = 0.f;
    if (!help_text.empty()) {
        gfx::fontSize(vg, 18.f);
        nvgTextLineHeight(vg, 1.25f);
        nvgTextBoxBounds(vg, 0, 0, text_w, help_text.c_str(), nullptr, help_bounds);
        help_h = help_bounds[3] - help_bounds[1];
    }

    nvgRestore(vg);

    // Dynamically calculate the popup window height
    float content_h = 125.f + 25.f + 40.f + message_h;
    if (!code_str.empty()) {
        content_h += 20.f + code_h;
    }
    if (!help_text.empty()) {
        content_h += 20.f + help_h;
    }
    content_h += 30.f + 65.f + 35.f;
    m_pos.h = std::max(400.f, content_h);
    m_pos.y = (SCREEN_HEIGHT - m_pos.h) / 2.f;

    gfx::drawDialog(vg, theme, m_pos);

    const auto center_x = m_pos.x + m_pos.w / 2.f;
    const float text_x = m_pos.x + padding;

    // Draw Error Icon
    gfx::drawText(vg, center_x, m_pos.y + 35.f, 63.f, theme->GetColour(ThemeEntryID_ERROR), "\uE140", NVG_ALIGN_CENTER | NVG_ALIGN_TOP);

    // Draw Title
    float next_y = m_pos.y + 125.f;
    gfx::drawText(vg, center_x, next_y, 25.f, theme->GetColour(ThemeEntryID_TEXT), "An error occurred"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP);

    // Draw Error Description Message
    next_y += 40.f;
    gfx::drawTextBox(vg, text_x, next_y, 22.f, text_w, theme->GetColour(ThemeEntryID_TEXT), m_message.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    next_y += message_h;

    // Draw diagnostic code string
    if (!code_str.empty()) {
        next_y += 20.f;
        gfx::drawTextBox(vg, text_x, next_y, 18.f, text_w, theme->GetColour(ThemeEntryID_TEXT_INFO), code_str.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
        next_y += code_h;
    }

    // Draw the state of the error report (wrapped to prevent overflow)
    if (!help_text.empty()) {
        next_y += 20.f;
        gfx::drawTextBox(vg, text_x, next_y, 18.f, text_w, theme->GetColour(ThemeEntryID_TEXT_INFO), help_text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP, nullptr, 1.25f);
    }

    // Draw OK button box relative to dynamically calculated height
    const Vec4 box = m_ok_box = {
        m_pos.x + (m_pos.w - 365.f) / 2.f,
        m_pos.y + m_pos.h - 65.f - 35.f,
        365.f,
        65.f
    };
    gfx::drawRectOutline(vg, theme, 4.f, box);
    gfx::drawText(vg, center_x, box.y + box.h / 2.f, 23.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), "OK"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

} // namespace sphaira::ui
