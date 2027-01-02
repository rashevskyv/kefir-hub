// Switch 2 catalogs (brewstore, IZ2S Cheese): each app is one direct file with its SHA-256.
// An .nro goes to entry.binary; a .zip is extracted to entry.target (stripPrefix applied).
// The installed files are recorded as a manifest + info.json, so status and uninstall work as for hbstore apps.
#include "ui/menus/appstore.hpp"
#include "ui/menus/appstore/appstore_internal.hpp"
#include "ui/menus/appstore_util.hpp"
#include "ui/progress_box.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "fs_diag.hpp"
#include "log.hpp"
#include "i18n.hpp"
#include "hasher.hpp"
#include "threaded_file_transfer.hpp"
#include <strings.h>
#include <string>
#include <vector>

namespace sphaira::ui::menu::appstore {

auto InstallDirectApp(ProgressBox* pbox, const Entry& entry) -> Result {
    const bool is_nro = entry.asset.ends_with(".nro") && !entry.binary.empty();
    const bool is_zip = entry.asset.ends_with(".zip");
    if (!is_nro && !is_zip) {
        log_write("[APPSTORE] unsupported asset: %s\n", entry.asset.c_str());
        R_THROW(Result_AppstoreFailedZipDownload);
    }

    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());
    fs.CreateDirectoryRecursively(CACHE_PATH);
    const fs::FsPath temp = fs::FsPath{CACHE_PATH} + (is_nro ? "/temp.nro" : "/temp.zip");
    fs.DeleteFile(temp);
    ON_SCOPE_EXIT(fs.DeleteFile(temp));

    pbox->NewTransfer("Downloading "_i18n + entry.title);
    const auto api_result = curl::Api().ToFile(
        curl::Url{entry.download}, curl::Path{temp}, curl::OnProgress{pbox->OnDownloadProgressCallback()});
    if (pbox->ShouldExit()) {
        return Result_TransferCancelled;
    }
    R_UNLESS(api_result.success, curl::FailureResult(api_result, Result_AppstoreFailedZipDownload));

    // from_json drops entries without a SHA-256, so every download is checked.
    pbox->NewTransfer("Checking SHA-256"_i18n);
    std::string hash_out;
    R_TRY(hash::Hash(pbox, hash::Type::Sha256, &fs, temp, hash_out));
    if (hash_out.size() != entry.sha256.size() || strncasecmp(hash_out.c_str(), entry.sha256.c_str(), hash_out.size())) {
        // errors.txt: the size tells a cut or foreign reply from a changed release (report 14)
        s64 size = -1;
        if (fs::File file; R_SUCCEEDED(fs.OpenFile(temp, FsOpenMode_Read, &file))) {
            file.GetSize(&size);
        }
        log_write_error("[APPSTORE] bad sha256 of %ld bytes: %s vs %s", size, hash_out.c_str(), entry.sha256.c_str());
        R_THROW(Result_AppstoreFailedMd5);
    }

    // the previous install's files go first, so files dropped by the new version do not stay behind.
    // info.json and the manifest go before them: a failed update then shows the app as not installed.
    const auto old_files = LoadAndParseManifest(entry);
    fs.DeleteFile(BuildInfoCachePath(entry));
    fs.DeleteFile(BuildManifestCachePath(entry));
    for (const auto& old : old_files) {
        fs.DeleteFile(fs::AppendPath("/", old.path));
    }

    std::string manifest;
    if (is_nro) {
        const fs::FsPath dst{entry.binary};
        fs.CreateDirectoryRecursivelyWithPath(dst);
        fs_diag::RetryLocked([&] { return fs.DeleteFile(dst); });
        if (const auto rc = fs_diag::RetryLocked([&] { return fs.RenameFile(temp, dst); }); R_FAILED(rc)) {
            fs_diag::LogFailure("store", "put in place", &fs, dst, rc);
            return rc;
        }
        manifest = "U: " + entry.binary.substr(1) + "\n";
    } else {
        pbox->NewTransfer("Extracting app files"_i18n);
        R_TRY(thread::TransferUnzipAll(pbox, temp, &fs, "/", [&](const fs::FsPath& name, fs::FsPath& out) -> bool {
            const auto rel = StripCatalogPrefix(name.s, entry.stripPrefix);
            if (rel.empty()) {
                return false;
            }
            const auto path = (entry.target == "/" ? std::string{} : entry.target) + "/" + std::string(rel);
            out = path;
            fs.CreateDirectoryRecursivelyWithPath(out);
            manifest += "U: " + path.substr(1) + "\n";
            return true;
        }));
    }

    const auto info_path = BuildInfoCachePath(entry);
    fs.CreateDirectoryRecursivelyWithPath(info_path);
    const std::string info = "{\"version\":\"" + entry.version + "\"}\n";
    fs.write_entire_file(info_path, std::vector<u8>(info.begin(), info.end()));
    fs.write_entire_file(BuildManifestCachePath(entry), std::vector<u8>(manifest.begin(), manifest.end()));

    log_write("[APPSTORE] installed %s\n", entry.name.c_str());
    R_SUCCEED();
}

} // namespace sphaira::ui::menu::appstore
