#include "ui/menus/kefir/kefir_firmware.hpp"
#include "version_compare.hpp"
#include "ui/menus/kefir/kefir_changelog.hpp"
#include "hats_version.hpp"
#include "app.hpp"
#include "download.hpp"
#include "threaded_file_transfer.hpp"
#include "utils/utils.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include <yyjson.h>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <cstdio>
#include <cstdlib>
#include <cstring>


namespace sphaira::ui::menu::kefir {
namespace detail {

constexpr const char* KEFIR_VERSION_PATH = "/switch/kefir-updater/version";
constexpr const char* NXLINKS_CACHE = "/config/kefir-updater/nx-links.json";
constexpr const char* FIRMWARE_DEST = "/firmware";
constexpr const char* CACHE_DIR = "/config/kefir-updater";
constexpr const char* FIRMWARE_ZIP = "/config/kefir-updater/firmware.zip";

auto ReadLineNumber(const char* path, size_t line_index) -> std::string {
    FILE* file = std::fopen(path, "r");
    if (!file) {
        return "Not Found";
    }
    ON_SCOPE_EXIT(std::fclose(file));

    char line[128]{};
    for (size_t i = 0; i <= line_index; i++) {
        if (!std::fgets(line, sizeof(line), file)) {
            return "Not Found";
        }
    }

    auto value = ::sphaira::utils::TrimAsciiWhitespace(line);
    return value.empty() ? "Not Found" : value;
}

auto ReadFirstLine(const char* path) -> std::string {
    return ReadLineNumber(path, 0);
}

auto ReadSecondLine(const char* path) -> std::string {
    return ReadLineNumber(path, 1);
}

auto IsKnownVersion(const std::string& version) -> bool {
    if (version.empty() || version == "Not Found" || version == "Unknown") {
        return false;
    }

    return std::any_of(version.begin(), version.end(), [](unsigned char c) {
        return std::isdigit(c);
    });
}

auto FirmwareUnsupportedReason(const std::string& target, const std::string& supported) -> std::string {
    std::string message = "Firmware " + target + " is not supported by the current Kefir.";
    if (IsKnownVersion(supported)) {
        message += "\n\nCurrent Kefir supports system firmware up to " + supported + ".";
    }
    message += "\n\nUpdate Kefir first?";
    return message;
}

auto UnsupportedFirmwareLabel(const std::string& supported) -> std::string {
    if (IsKnownVersion(supported)) {
        return "Unsupported > " + supported;
    }
    return "Unsupported";
}

auto ReadKefirSupportList(std::string* newest_release) -> fwguard::SupportList {
    fwguard::SupportList list;
    auto* doc = yyjson_read_file(NXLINKS_CACHE, YYJSON_READ_NOFLAG, nullptr, nullptr);
    if (!doc) {
        return list;
    }
    ON_SCOPE_EXIT(yyjson_doc_free(doc));
    auto* root = yyjson_doc_get_root(doc);
    size_t i, max;
    yyjson_val *key, *value;
    yyjson_obj_foreach(yyjson_obj_get(root, "supported_firmware"), i, max, key, value) {
        if (yyjson_is_str(value)) {
            list.emplace_back(yyjson_get_str(key), yyjson_get_str(value));
        }
    }
    if (newest_release) {
        auto* packs = yyjson_obj_get(yyjson_obj_get(root, "cfws"), "Atmosphere");
        yyjson_obj_foreach(packs, i, max, key, value) {
            const auto release = ExtractKefirVersion(yyjson_get_str(key), yyjson_is_str(value) ? yyjson_get_str(value) : "");
            if (fwguard::IsVersion(release) && (newest_release->empty() || version::IsLower(*newest_release, release))) {
                *newest_release = release;
            }
        }
    }
    return list;
}

auto ReadCurrentKefirSupportedFirmware() -> std::string {
    // the server list (cached on the card), then line 2 of the pack's own file
    auto line2 = ReadSecondLine(KEFIR_VERSION_PATH);
    if (!IsKnownVersion(line2)) {
        line2 = "Not Found";
    }
    return fwguard::InstalledSupported(ReadKefirSupportList(), ReadFirstLine(KEFIR_VERSION_PATH), line2);
}

auto FindDigitsAfter(const std::string& value, std::string_view marker) -> std::string {
    auto pos = value.find(marker);
    if (pos == std::string::npos) {
        return {};
    }

    pos += marker.size();
    const auto start = pos;
    while (pos < value.size() && std::isdigit(static_cast<unsigned char>(value[pos]))) {
        pos++;
    }

    if (pos == start) {
        return {};
    }
    return value.substr(start, pos - start);
}

auto ExtractKefirVersion(const std::string& name, const std::string& url) -> std::string {
    for (const auto* value : { &url, &name }) {
        if (auto version = FindDigitsAfter(*value, "/download/"); !version.empty()) {
            return version;
        }
        if (auto version = FindDigitsAfter(*value, "kefir_"); !version.empty()) {
            return version;
        }
    }

    for (const auto* value : { &url, &name }) {
        for (size_t i = 0; i < value->size(); i++) {
            if (!std::isdigit(static_cast<unsigned char>((*value)[i]))) {
                continue;
            }

            size_t end = i;
            while (end < value->size() && std::isdigit(static_cast<unsigned char>((*value)[end]))) {
                end++;
            }

            const auto len = end - i;
            if (len >= 3 && len <= 4) {
                return value->substr(i, len);
            }
            i = end;
        }
    }

    return {};
}

auto MakeKefirLatestLabel(const UpdaterEntry& entry) -> std::string {
    if (const auto version = ExtractKefirVersion(entry.name, entry.url); !version.empty()) {
        return version;
    }
    return entry.name;
}

auto ParseVersion(const std::string& version) -> std::vector<int> {
    return version::Parse(version);
}

auto IsVersionLower(const std::string& target, const std::string& current) -> bool {
    return version::IsLower(target, current);
}

auto GetFirmwareTargetName() -> std::string {
    bool emummc = false;
    Result rc = splInitialize();
    if (R_SUCCEEDED(rc)) {
        u64 value{};
        if (R_SUCCEEDED(splGetConfig((SplConfigItem)65007, &value))) {
            emummc = value != 0;
        }
        splExit();
    }
    return emummc ? "emuMMC" : "sysMMC";
}

auto IsVersionHeaderLine(const std::string& line) -> bool {
    const auto trimmed = ::sphaira::utils::TrimAsciiWhitespace(line);
    if (!IsFullBoldLine(trimmed)) {
        return false;
    }

    const auto content = trimmed.substr(2, trimmed.size() - 4);
    return !content.empty() && std::all_of(content.begin(), content.end(), [](unsigned char c) {
        return std::isdigit(c);
    });
}

auto BuildFirmwareServicePath(const fs::FsPath& path) -> std::string {
    std::string service_path = path.s;
    if (service_path.empty()) {
        service_path = FIRMWARE_DEST;
    }
    if (service_path.back() != '/') {
        service_path += '/';
    }
    return service_path;
}

auto FormatFirmwareVersion(u32 version) -> std::string {
    return version::FormatPacked(version);
}

auto ValidateFirmware(FirmwareValidation* out, const fs::FsPath& path) -> Result {
    Result rc = amssuInitialize();
    if (R_FAILED(rc)) {
        return rc;
    }
    ON_SCOPE_EXIT(amssuExit());

    const auto service_path = BuildFirmwareServicePath(path);
    R_TRY(amssuGetUpdateInformation(&out->info, service_path.c_str()));
    R_TRY(amssuValidateUpdate(&out->validation, service_path.c_str()));
    if (R_FAILED(out->validation.result)) {
        // which file of the folder is bad: the error box has only the code
        log_write_error("[firmware] validation failed 0x%X (exfat 0x%X) in %s: title %016lX, content %s",
            out->validation.result, out->validation.exfat_result, path.s, out->validation.invalid_key.id,
            utils::hexIdToStr(out->validation.invalid_content_id).str);
    }
    return out->validation.result;
}



auto IsSelectableEntry(const UpdaterEntry& entry) -> bool {
    return entry.type != UpdaterEntryType::Section;
}

auto SelectableCount(const std::vector<UpdaterEntry>& entries) -> s64 {
    return std::count_if(entries.begin(), entries.end(), IsSelectableEntry);
}

auto SelectablePosition(const std::vector<UpdaterEntry>& entries, s64 index) -> s64 {
    s64 position{};
    for (s64 i = 0; i <= index && i < static_cast<s64>(entries.size()); i++) {
        if (IsSelectableEntry(entries[i])) {
            position++;
        }
    }
    return position;
}

auto TypeLabel(UpdaterEntryType type) -> const char* {
    switch (type) {
        case UpdaterEntryType::Section:
            return "";
        case UpdaterEntryType::Network:
            return "Network";
        case UpdaterEntryType::CustomLink:
            return "Other";
        case UpdaterEntryType::Kefir:
            return "Kefir";
        case UpdaterEntryType::Firmware:
            return "Firmware";
        case UpdaterEntryType::FirmwareManual:
            return "Firmware";
    }
    return "";
}

auto ResetFirmwareFolder(fs::FsNativeSd& sd) -> Result {
    if (sd.DirExists(FIRMWARE_DEST)) {
        if (const auto rc = sd.DeleteDirectoryRecursively(FIRMWARE_DEST); R_FAILED(rc)) {
            log_write_error("[firmware] cannot delete %s: 0x%X", FIRMWARE_DEST, rc);
            App::Notify("Failed to delete firmware folder"_i18n);
            return rc;
        }
    }
    const auto rc = sd.CreateDirectoryRecursively(FIRMWARE_DEST);
    if (R_FAILED(rc)) {
        log_write_error("[firmware] cannot create %s: 0x%X", FIRMWARE_DEST, rc);
    }
    return rc;
}

auto DownloadAndExtractFirmware(ProgressBox* pbox, const UpdaterEntry& entry) -> Result {
    // the firmware store first: only the NCAs the console does not have already are downloaded
    if (const auto version = StoreVersionOf(entry); !version.empty()) {
        const auto rc = DownloadFirmwareFromStore(pbox, version);
        if (R_SUCCEEDED(rc) || rc == Result_TransferCancelled || rc == Result_GameMoveNotEnoughSpace) {
            return rc;
        }
        log_write("[fwstore] not used (0x%X): the zip is downloaded instead\n", rc);
    }

    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());

    R_TRY(fs.CreateDirectoryRecursively(CACHE_DIR));

    if (fs.FileExists(FIRMWARE_ZIP)) {
        fs.DeleteFile(FIRMWARE_ZIP);
    }

    pbox->NewTransfer("Downloading"_i18n + " " + entry.name);
    const auto result = curl::Api().ToFile(
        curl::Url{ZipUrlOf(entry)},
        curl::Path{FIRMWARE_ZIP},
        curl::OnProgress{pbox->OnDownloadProgressCallback()}
    );
    if (!result.success) {
        if (pbox->ShouldExit()) {
            R_THROW(Result_TransferCancelled);
        }
        R_THROW(curl::FailureResult(result, Result_AppstoreFailedZipDownload));
    }

    R_TRY(ResetFirmwareFolder(fs));

    pbox->NewTransfer("Extracting to /firmware..."_i18n);
    R_TRY(thread::TransferUnzipAll(pbox, FIRMWARE_ZIP, &fs, FIRMWARE_DEST));
    R_TRY(fs.Commit());

    if (fs.FileExists(FIRMWARE_ZIP)) {
        fs.DeleteFile(FIRMWARE_ZIP);
    }
    R_TRY(fs.Commit());

    R_SUCCEED();
}

auto ExtractManualFirmwareZip(ProgressBox* pbox, const fs::FsPath& zip_path) -> Result {
    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());

    R_TRY(fs.CreateDirectoryRecursively(CACHE_DIR));

    if (fs.DirExists(MANUAL_FIRMWARE_DEST)) {
        R_TRY(fs.DeleteDirectoryRecursively(MANUAL_FIRMWARE_DEST));
    }
    R_TRY(fs.CreateDirectoryRecursively(MANUAL_FIRMWARE_DEST));

    pbox->NewTransfer("Extracting firmware..."_i18n);
    const Result rc = thread::TransferUnzipAll(pbox, zip_path, &fs, MANUAL_FIRMWARE_DEST);
    if (R_FAILED(rc)) {
        if (fs.DirExists(MANUAL_FIRMWARE_DEST)) {
            fs.DeleteDirectoryRecursively(MANUAL_FIRMWARE_DEST);
            fs.Commit();
        }
        return rc;
    }
    R_TRY(fs.Commit());

    R_SUCCEED();
}

} // namespace detail


} // namespace sphaira::ui::menu::kefir
