// Switch 2 catalogs (brewstore, IZ2S Cheese) carry no icon and no changelog.
// Both come from the app's own GitHub release: the icon is read out of the release .nro
// with three small range requests (header, asset header, icon), the notes from the release body.
#include "ui/menus/appstore/appstore_internal.hpp"
#include "defines.hpp"
#include "download.hpp"
#include "fs.hpp"
#include "log.hpp"

#include <yyjson.h>
#include <cstring>
#include <memory>

namespace sphaira::ui::menu::appstore {
namespace {

u64 Le(const std::vector<u8>& d, size_t off, size_t bytes) {
    u64 v = 0;
    for (size_t i = 0; i < bytes && off + i < d.size(); i++) {
        v |= u64{d[off + i]} << (8 * i);
    }
    return v;
}

using Done = std::function<void(bool)>;

void GetRange(const std::string& url, u64 off, u64 size, std::stop_token token, std::function<void(std::vector<u8>&)> next, Done done) {
    curl::Api().ToMemoryAsync(
        curl::Url{url},
        curl::Header{{"Range", "bytes=" + std::to_string(off) + "-" + std::to_string(off + size - 1)}},
        curl::StopToken{token},
        curl::OnComplete{[next, done, size](auto& result) {
            // a server that ignores Range sends the whole file: only the first bytes count.
            if (!result.success || result.data.size() < size) {
                done(false);
                return;
            }
            result.data.resize(size);
            next(result.data);
        }});
}

// "https://github.com/<owner>/<repo>/releases/download/<tag>/<asset>" -> api url of that release.
std::string ReleaseApiUrl(const std::string& download) {
    constexpr std::string_view host = "https://github.com/";
    if (!download.starts_with(host)) {
        return {};
    }
    const auto rest = download.substr(host.size());
    const auto mark = rest.find("/releases/download/");
    if (mark == std::string::npos) {
        return {};
    }
    const auto tag_start = mark + std::strlen("/releases/download/");
    const auto tag_end = rest.find('/', tag_start);
    if (tag_end == std::string::npos) {
        return {};
    }
    return "https://api.github.com/repos/" + rest.substr(0, mark) + "/releases/tags/" + rest.substr(tag_start, tag_end - tag_start);
}

} // namespace

void FetchNroIconAsync(const std::string& url, const fs::FsPath& cache, std::stop_token token, Done done) {
    // NroStart (0x10) + NroHeader: "NRO0" at 0x10, the nro size at 0x18; the asset header follows the nro.
    GetRange(url, 0, 0x20, token, [url, cache, token, done](std::vector<u8>& head) {
        if (std::memcmp(head.data() + 0x10, "NRO0", 4)) {
            done(false);
            return;
        }
        const u64 nro_size = Le(head, 0x18, 4);
        GetRange(url, nro_size, 0x18, token, [url, cache, token, done, nro_size](std::vector<u8>& aset) {
            const u64 icon_off = Le(aset, 0x08, 8), icon_size = Le(aset, 0x10, 8);
            if (std::memcmp(aset.data(), "ASET", 4) || !icon_size || icon_size > 512 * 1024) {
                done(false);
                return;
            }
            GetRange(url, nro_size + icon_off, icon_size, token, [cache, done](std::vector<u8>& icon) {
                fs::FsNativeSd fs;
                fs.CreateDirectoryRecursivelyWithPath(cache);
                done(R_SUCCEEDED(fs.write_entire_file(cache, icon)));
            }, done);
        }, done);
    }, done);
}

void FetchReleaseNotesAsync(const std::string& download, std::stop_token token, std::function<void(std::string)> done) {
    const auto api = ReleaseApiUrl(download);
    if (api.empty()) {
        return;
    }
    curl::Api().ToMemoryAsync(
        curl::Url{api},
        curl::Header{{"Accept", "application/vnd.github+json"}},
        curl::StopToken{token},
        curl::OnComplete{[done, api](auto& result) {
            if (!result.success) {
                log_write("[APPSTORE] release notes %s: %ld\n", api.c_str(), result.code);
                return;
            }
            yyjson_doc* doc = yyjson_read(reinterpret_cast<const char*>(result.data.data()), result.data.size(), 0);
            if (!doc) {
                return;
            }
            ON_SCOPE_EXIT(yyjson_doc_free(doc));
            const char* body = yyjson_get_str(yyjson_obj_get(yyjson_doc_get_root(doc), "body"));
            if (body && *body) {
                std::string text = body;
                std::erase(text, '\r');
                done(std::move(text));
            }
        }});
}

} // namespace sphaira::ui::menu::appstore
