#include "ui/menus/appstore.hpp"
#include "ui/menus/appstore/appstore_internal.hpp"
#include "ui/menus/appstore_util.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "image.hpp"
#include "i18n.hpp"
#include "yyjson_helper.hpp"
#include "path_util.hpp"
#include <switch.h>
#include <yyjson.h>
#include <stb_image.h>
#include <algorithm>
#include <ranges>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace sphaira::ui::menu::appstore {
auto LoadSources() -> std::vector<std::string> {
    auto sources = DefaultSources();
    std::vector<u8> text;
    if (R_SUCCEEDED(fs::read_entire_file(SOURCES_PATH, text))) {
        AppendSourceList(std::string_view{(const char*)text.data(), text.size()}, sources);
    }
    return sources;
}

auto BuildRepoCachePath(u32 source) -> fs::FsPath {
    fs::FsPath out;
    if (!source) { // keep the old cache file name for the first source
        std::snprintf(out, sizeof(out), "%s/repo.json", CACHE_PATH.s);
    } else {
        std::snprintf(out, sizeof(out), "%s/repo_%u.json", CACHE_PATH.s, source);
    }
    return out;
}

// Tinfoil is closed source and not on GitHub: the Hub takes the official file, our catalog hosts no copy.
// Installed by InstallDirectApp, like a Switch 2 catalog app.
void AppendBuiltinApps([[maybe_unused]] std::vector<Entry>& out) {
#ifndef __SWITCH2__
    Entry e;
    e.name = "tinfoil";
    e.title = "Tinfoil";
    e.author = "Blawar";
    e.category = "tool";
    e.description = "Game installer and shop client.";
    e.details = "Game installer and shop client. Downloaded from the official site, tinfoil.io.\n\n"
        "Run it once from the homebrew menu: it installs Tinfoil to the HOME menu.";
    e.url = "https://tinfoil.io/Download";
    // ponytail: pinned to one file. A new Tinfoil release needs a new version, date, url and sha256 here.
    e.version = "20.0";
    e.updated = "27/06/2025";
    e.download = "https://tinfoil.media/repo/Tinfoil%20Self%20Installer%20%5B050000BADDAD0000%5D%5B20.0%5D%5Bv2%5D.zip";
    e.sha256 = "79f9fa1b3dc270d029f7b30d79440a9840826fa422003fc3dc59b4482c34a992";
    e.asset = "tinfoil.zip";
    e.target = "/"; // the zip has the card layout: switch/tinfoil/...
    e.binary = "/switch/tinfoil/tinfoil.nro";
    e.filesize = 27848; // KiB
    e.extracted = 48060;
    e.direct = true;
    out.emplace_back(std::move(e));
#endif
}

auto BuildIconUrl(const Entry& e) -> std::string {
    if (!e.icon.empty()) {
        return e.icon;
    }
    return e.base_url + "/packages/" + e.name + "/icon.png";
}

auto BuildBannerUrl(const Entry& e) -> std::string {
    return e.base_url + "/packages/" + e.name + "/screen.png";
}

auto BuildManifestUrl(const Entry& e) -> std::string {
    return e.base_url + "/packages/" + e.name + "/manifest.install";
}

auto IsRetroArchPackage(const Entry& e) -> bool {
    return IsRetroArchPackageName(e.name, e.title);
}

auto BuildZipUrl(const Entry& e) -> std::string {
    return ResolveAppstoreZipUrl(e.name, e.title, e.base_url, e.download);
}

auto BuildIconCachePath(const Entry& e) -> fs::FsPath {
    fs::FsPath out;
    std::snprintf(out, sizeof(out), "%s/icons/%s.png", CACHE_PATH.s, e.name.c_str());
    return out;
}

auto BuildBannerCachePath(const Entry& e) -> fs::FsPath {
    fs::FsPath out;
    std::snprintf(out, sizeof(out), "%s/banners/%s.png", CACHE_PATH.s, e.name.c_str());
    return out;
}

#if 0
auto BuildScreensCachePath(const Entry& e, u8 num) -> fs::FsPath {
    fs::FsPath out;
    std::snprintf(out, sizeof(out), "%s/screens/%s%u.png", CACHE_PATH, e.name.c_str(), num+1);
    return out;
}
#endif

// use appstore path in order to maintain compat with appstore
auto BuildPackageCachePath(const Entry& e) -> fs::FsPath {
#ifdef __SWITCH2__
    return fs::FsPath{CACHE_PATH} + "/packages/" + e.name;
#else
    return "/switch/appstore/.get/packages/" + e.name;
#endif
}

auto BuildInfoCachePath(const Entry& e) -> fs::FsPath {
    return BuildPackageCachePath(e) + "/info.json";
}

auto BuildManifestCachePath(const Entry& e) -> fs::FsPath {
    return BuildPackageCachePath(e) + "/manifest.install";
}

auto BuildFeedbackCachePath(const Entry& e) -> fs::FsPath {
    return BuildPackageCachePath(e) + "/feedback.json";
}

void from_json(yyjson_val* json, Entry& e) {
    JSON_OBJ_ITR(
        JSON_SET_STR(category);
        JSON_SET_STR(binary);
        JSON_SET_STR(updated);
        JSON_SET_STR(name);
        JSON_SET_STR(license);
        JSON_SET_STR(title);
        JSON_SET_STR(url);
        JSON_SET_STR(description);
        JSON_SET_STR(author);
        JSON_SET_STR(changelog);
        JSON_SET_UINT(screens);
        JSON_SET_UINT(extracted);
        JSON_SET_STR(version);
        JSON_SET_UINT(filesize);
        JSON_SET_STR(details);
        JSON_SET_UINT(app_dls);
        JSON_SET_STR(md5);
        JSON_SET_STR(download);
        JSON_SET_STR(icon);
        JSON_SET_STR(download_url);
        JSON_SET_STR(sha256);
        JSON_SET_STR(asset);
        JSON_SET_STR(target);
        JSON_SET_STR(stripPrefix);
        JSON_SET_UINT(size);
    );
}

namespace {

// brewstore: the app is the release asset itself; an .nro goes to <target>/<asset>.
void NormalizeDirectEntry(Entry& e) {
    e.direct = true;
    e.download = e.download_url;
    e.target = CatalogTarget(e.target, e.name);
    e.filesize = e.size / 1024;
    e.extracted = e.filesize; // the catalogs give only the download size
    if (e.title.empty()) {
        e.title = e.name;
    }
    if (e.asset.ends_with(".nro")) {
        e.binary = (e.target == "/" ? std::string{} : e.target) + "/" + e.asset;
    }
}

void FromCheeseTsv(std::string_view text, std::vector<Entry>& out) {
    for (auto& a : ParseCheeseTsv(text)) {
        Entry e;
        e.name = a.name; e.title = a.title; e.author = a.author; e.category = a.category;
        e.description = a.description; e.version = a.version; e.url = a.url;
        e.download = a.download; e.sha256 = a.sha256; e.size = a.size; e.filesize = a.size / 1024; e.extracted = e.filesize;
        e.binary = a.binary; e.asset = a.name + ".nro"; e.target = "/switch/" + a.name;
        e.direct = true;
        out.emplace_back(std::move(e));
    }
}

} // namespace

namespace {

void FromRepoJson(const std::vector<u8>& data, std::vector<appstore::Entry>& e) {
    JSON_INIT_VEC(data, nullptr);
    JSON_OBJ_ITR(
        JSON_SET_ARR_OBJ2(packages, e);
    );
}

} // namespace

// a source's cache file (repo_N.json) holds whatever the source serves: hbstore/brewstore JSON or Cheese TSV.
void from_json(const fs::FsPath& path, std::vector<appstore::Entry>& e) {
    std::vector<u8> data;
    if (R_FAILED(fs::read_entire_file(path, data))) {
        return;
    }
    const std::string_view text{(const char*)data.data(), data.size()};
    if (text.starts_with("IZSTORE")) {
        FromCheeseTsv(text, e);
    } else {
        FromRepoJson(data, e);
        for (auto& entry : e) {
            if (!entry.download_url.empty()) {
                NormalizeDirectEntry(entry);
            }
        }
    }
    // Switch 2 catalogs (brewstore, Cheese) have only "description"; the entry page shows "details".
    for (auto& entry : e) {
        // a catalog built from a Windows zip can write '\' between folders (issue 71)
        entry.binary = path::StorePackagePath(entry.binary);
        if (entry.details.empty()) {
            entry.details = entry.description;
        }
    }
    // each console lists only its own apps: Switch 2 catalogs on Switch 2, hbstore repos on Switch 1.
#ifdef __SWITCH2__
    // catalogs are untrusted: a name, asset or target that is not a plain path would let uninstall delete
    // outside the app's folder; an app without a SHA-256 cannot be checked after download.
    std::erase_if(e, [](const Entry& entry) {
        return !entry.direct || !IsSafeCatalogName(entry.name) || entry.target.empty() || entry.sha256.size() != 64 ||
            (!entry.asset.empty() && !IsSafeCatalogName(entry.asset));
    });
#else
    std::erase_if(e, [](const Entry& entry) { return entry.direct; });
#endif
}

auto ParseManifest(std::span<const char> view) -> ManifestEntries {
    ManifestEntries entries;
    // auto view = std::string_view{manifest_data.data(), manifest_data.size()};

    for (const auto line : std::views::split(view, '\n')) {
        if (line.size() <= 3) {
            continue;
        }

        // a path that does not fit with its end byte is a broken line: skipped, not cut (the buffer is zeroed below)
        if (line.size() - 3 >= sizeof(ManifestEntry::path)) {
            continue;
        }

        ManifestEntry entry{};
        entry.command = line[0];
        std::memcpy(entry.path, line.data() + 3, line.size() - 3);
        // the unzip step reads zip names with '/'; the card path may differ from them (issues 65, 71)
        entry.zip_name = path::WithForwardSlashes(entry.path.s);
        entry.path = path::StorePackagePath(entry.path.s);
        entries.emplace_back(entry);
    }

    return entries;
}

auto LoadAndParseManifest(const Entry& e) -> ManifestEntries {
    const auto path = BuildManifestCachePath(e);

    std::vector<u8> data;
    if (R_FAILED(fs::FsNativeSd().read_entire_file(path, data))) {
        return {};
    }

    return ParseManifest(std::span{(const char*)data.data(), data.size()});
}

auto EntryLoadImageData(std::span<const u8> image_buf, LazyImage& image) -> bool {
    // already have the image
    if (image.image) {
        // log_write("warning, tried to load image: %s when already loaded\n", path);
        return true;
    }
    auto vg = App::GetVg();

    int channels_in_file;
    auto buf = stbi_load_from_memory(image_buf.data(), image_buf.size(), &image.w, &image.h, &channels_in_file, 4);
    if (buf) {
        ON_SCOPE_EXIT(stbi_image_free(buf));
        std::memcpy(image.first_pixel, buf, sizeof(image.first_pixel));
        image.image = nvgCreateImageRGBA(vg, image.w, image.h, 0, buf);
    }

    return image.image;
}

auto EntryLoadImageFile(fs::Fs& fs, const fs::FsPath& path, LazyImage& image) -> bool {
    // already have the image
    if (image.image) {
        // log_write("warning, tried to load image: %s when already loaded\n", path);
        return true;
    }

    std::vector<u8> image_buf;
    if (R_FAILED(fs.read_entire_file(path, image_buf))) {
        log_write("failed to load image from file: %s\n", path.s);
    } else {
        EntryLoadImageData(image_buf, image);
    }

    if (!image.image) {
        log_write("failed to load image from file: %s\n", path.s);
        return false;
    } else {
        // log_write("loaded image from file: %s\n", path);
        return true;
    }
}

auto EntryLoadImageFile(const fs::FsPath& path, LazyImage& image) -> bool {
    if (!strncasecmp("romfs:/", path, 7)) {
        fs::FsStdio fs;
        return EntryLoadImageFile(fs, path, image);
    } else {
        fs::FsNativeSd fs;
        return EntryLoadImageFile(fs, path, image);
    }
}

void DrawIcon(NVGcontext* vg, const LazyImage& l, const LazyImage& d, float x, float y, float w, float h, bool rounded, float scale) {
    const auto& i = l.image ? l : d;

    const float iw = (float)i.w / scale;
    const float ih = (float)i.h / scale;
    float ix = x;
    float iy = y;
    bool rounded_image = rounded;

    if (w > iw) {
        ix = x + abs((w - iw) / 2);
    } else if (w < iw) {
        ix = x - abs((w - iw) / 2);
    }
    if (h > ih) {
        iy = y + abs((h - ih) / 2);
    } else if (h < ih) {
        iy = y - abs((h - ih) / 2);
    }

    bool crop = false;
    if (iw < w || ih < h) {
        rounded_image = false;
        gfx::drawRect(vg, x, y, w, h, nvgRGB(i.first_pixel[0], i.first_pixel[1], i.first_pixel[2]), rounded ? 5 : 0);
    }
    if (iw > w || ih > h) {
        crop = true;
        nvgSave(vg);
        nvgIntersectScissor(vg, x, y, w, h);
    }

    gfx::drawImage(vg, ix, iy, iw, ih, i.image, rounded_image ? 5 : 0);
    if (crop) {
        nvgRestore(vg);
    }
}

void DrawIcon(NVGcontext* vg, const LazyImage& l, const LazyImage& d, Vec4 vec, bool rounded, float scale) {
    DrawIcon(vg, l, d, vec.x, vec.y, vec.w, vec.h, rounded, scale);
}

auto AppDlToStr(u32 value) -> std::string {
    auto str = std::to_string(value);
    u32 inc = 3;
    for (u32 i = inc; i < str.size(); i += inc) {
        str.insert(str.cend() - i , ',');
        inc++;
    }
    return str;
}

void ReadFromInfoJson(Entry& e) {
    const auto info_path = BuildInfoCachePath(e);

    yyjson_read_err err;
    auto doc = yyjson_read_file(info_path, YYJSON_READ_NOFLAG, nullptr, &err);
    if (doc) {
        const auto root = yyjson_doc_get_root(doc);
        const auto version = yyjson_obj_get(root, "version");
        if (version) {
            const char* v_str = yyjson_get_str(version);
            if (v_str) {
                e.installed_version = v_str;
            }
            if (IsRetroArchPackage(e)) {
                if (e.installed_version == "Nightly") {
                    e.status = EntryStatus::Installed;
                } else {
                    e.status = EntryStatus::Update;
                    log_write("RetroArch needs Nightly update: %s\n", e.installed_version.c_str());
                }
            } else if (!std::strcmp(yyjson_get_str(version), e.version.c_str())) {
                e.status = EntryStatus::Installed;
            } else {
                e.status = EntryStatus::Update;
                log_write("info.json said %s needs update: %s vs %s\n", e.name.c_str(), yyjson_get_str(version), e.version.c_str());
            }
        }
        // log_write("got info for: %s\n", e.name.c_str());
        yyjson_doc_free(doc);
    }
}

// this ignores ShouldExit() as leaving somthing in a half
// deleted state is a bad idea :)

auto FindCaseInsensitive(std::string_view base, std::string_view term) -> bool {
    const auto it = std::search(base.cbegin(), base.cend(), term.cbegin(), term.cend(), [](char a, char b){
        return std::toupper(a) == std::toupper(b);
    });
    return it != base.cend();
}

} // namespace sphaira::ui::menu::appstore
