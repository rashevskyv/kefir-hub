#pragma once

#include "ui/menus/appstore.hpp"
#include "ui/nvg_util.hpp"
#include "app_paths.hpp"
#include "nro.hpp"
#include <string>
#include <vector>
#include <span>

namespace sphaira::ui {
    struct ProgressBox;
}

namespace sphaira::ui::menu::appstore {

// Switch 2 keeps its own catalog cache, source list and install records, so a card that moves
// between consoles never mixes the two stores.
#ifdef __SWITCH2__
inline constexpr fs::FsPath CACHE_PATH{"/switch/sphaira/cache/appstore_sw2"};
inline const std::string SOURCES_PATH = paths::DATA_ROOT + "/appstore_sources_sw2.txt";
#else
inline constexpr fs::FsPath CACHE_PATH{"/switch/sphaira/cache/appstore"};
// extra sources added by the user, see AppendSourceList().
inline const std::string SOURCES_PATH = paths::DATA_ROOT + "/appstore_sources.txt";
#endif
inline constexpr auto URL_POST_FEEDBACK = "http://switchbru.com/appstore/feedback";
inline constexpr auto URL_GET_FEEDACK = "http://switchbru.com/appstore/feedback";

inline constexpr const u8 UPDATE_IMAGE_DATA[]{
    #embed <icons/UPDATE.png>
};

inline constexpr const u8 GET_IMAGE_DATA[]{
    #embed <icons/GET.png>
};

inline constexpr const u8 LOCAL_IMAGE_DATA[]{
    #embed <icons/LOCAL.png>
};

inline constexpr const u8 INSTALLED_IMAGE_DATA[]{
    #embed <icons/INSTALLED.png>
};

inline constexpr const char* FILTER_STR[] = {
    "All",
    "Games",
    "Emulators",
    "Tools",
    "Advanced",
    "Themes",
    "Legacy",
    "Misc",
    "Ports",
};

inline constexpr const char* SORT_STR[] = {
    "Updated",
    "Downloads",
    "Size",
    "Alphabetical",
};

inline constexpr const char* ORDER_STR[] = {
    "Desc",
    "Asc",
};

// URL builders
auto BuildIconUrl(const Entry& e) -> std::string;
auto BuildBannerUrl(const Entry& e) -> std::string;
auto BuildManifestUrl(const Entry& e) -> std::string;
auto BuildZipUrl(const Entry& e) -> std::string;

// Sources
auto LoadSources() -> std::vector<std::string>; // defaults + SOURCES_PATH
auto BuildRepoCachePath(u32 source) -> fs::FsPath; // repo.json of source N
void AppendBuiltinApps(std::vector<Entry>& out); // apps no source lists (Switch 1: Tinfoil)
inline auto BuildArtworkCachePath() -> fs::FsPath { return fs::FsPath{CACHE_PATH} + "/artwork.bin"; }

// Switch 2 catalogs have no icon or changelog: read them from the app's GitHub release (appstore_github.cpp).
// the icon is cut out of the release .nro with range requests and written to cache.
void FetchNroIconAsync(const std::string& nro_url, const fs::FsPath& cache, std::stop_token token, std::function<void(bool)> done);
// the release body of the tag in a github.com/<owner>/<repo>/releases/download/<tag>/ url.
void FetchReleaseNotesAsync(const std::string& download, std::stop_token token, std::function<void(std::string)> done);

// Cache path builders
auto BuildIconCachePath(const Entry& e) -> fs::FsPath;
auto BuildBannerCachePath(const Entry& e) -> fs::FsPath;
auto BuildScreensCachePath(const Entry& e, u8 num) -> fs::FsPath;
auto BuildPackageCachePath(const Entry& e) -> fs::FsPath;
auto BuildInfoCachePath(const Entry& e) -> fs::FsPath;
auto BuildManifestCachePath(const Entry& e) -> fs::FsPath;
auto BuildFeedbackCachePath(const Entry& e) -> fs::FsPath;

// Manifest and json
void from_json(const fs::FsPath& path, std::vector<appstore::Entry>& e);
auto ParseManifest(std::span<const char> view) -> ManifestEntries;
auto LoadAndParseManifest(const Entry& entry) -> ManifestEntries;

// Image loading & drawing
auto EntryLoadImageData(std::span<const u8> image_buf, LazyImage& image) -> bool;
auto EntryLoadImageFile(fs::Fs& fs, const fs::FsPath& path, LazyImage& image) -> bool;
auto EntryLoadImageFile(const fs::FsPath& path, LazyImage& image) -> bool;
auto EntryLoadDefaultImage(LazyImage& image) -> bool;
void DrawIcon(NVGcontext* vg, const LazyImage& l, const LazyImage& d, float x, float y, float w, float h, bool rounded = true, float scale = 1.0);
void DrawIcon(NVGcontext* vg, const LazyImage& l, const LazyImage& d, Vec4 vec, bool rounded = true, float scale = 1.0);

// Info & utilities
auto AppDlToStr(u32 value) -> std::string;
void ReadFromInfoJson(Entry& e);
void ClassifyInstalledBinary(Entry& e); // e.binary is on the card: sets installed_version and status
#ifdef __SWITCH2__
// moves a direct entry's binary to where the app really is on the card. Shared with the Updater's Apps tab.
void FindDirectBinary(Entry& e, std::span<const NroEntry> nros);
#endif
auto FindCaseInsensitive(std::string_view base, std::string_view term) -> bool;
auto IsRetroArchPackage(const Entry& e) -> bool;
// Onyx Shell replaces HOME (three exefs.nsp) and updates itself: Hub must not auto-update or remove it.
inline auto IsProtectedPackage(const Entry& e) -> bool { return e.name == "onyxshell"; }

// App operations
auto ExtractPhysfsArchive(ProgressBox* pbox, const fs::FsPath& archive_path, const fs::FsPath& dest_path) -> Result;
auto UninstallApp(ProgressBox* pbox, const Entry& entry) -> Result;
auto InstallApp(ProgressBox* pbox, const Entry& entry) -> Result;
auto InstallDirectApp(ProgressBox* pbox, const Entry& entry) -> Result; // Switch 2 catalogs, appstore_direct.cpp

} // namespace sphaira::ui::menu::appstore
