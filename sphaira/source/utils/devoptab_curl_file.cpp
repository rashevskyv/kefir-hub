#include "utils/devoptab_curl_device.hpp"
#include "direct_link.hpp"
#include "log.hpp"
#include "net.hpp"
#include "net_address.hpp"
#include "defines.hpp"
#include <yyjson.h>
#include <cstring>
#include <cctype>
#include <algorithm>
#include <sstream>
#include <vector>
#include <string>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

namespace sphaira::devoptab::common {

PushThreadData* MountCurlDevice::CreatePushData(CURL* curl_handle, const std::string& url, size_t offset) {
    auto data = new PushThreadData{curl_handle};
    if (!data) {
        log_write("[PUSH:PULL] Failed to allocate PushThreadData\n");
        return nullptr;
    }

    curl_set_common_options(curl_handle, url);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, PushThreadData::push_thread_callback);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)data);

    if (offset > 0) {
        // not CURLOPT_RANGE: a server that ignores it sends the file from its start, without an error.
        log_write("[PUSH:PULL] Requesting offset: %zu\n", offset);
        curl_easy_setopt(curl_handle, CURLOPT_RESUME_FROM_LARGE, static_cast<curl_off_t>(offset));
    }

    if (R_FAILED(data->CreateAndStart())) {
        log_write("[PUSH:PULL] Failed to create and start push thread\n");
        delete data;
        return nullptr;
    }

    return data;
}

PullThreadData* MountCurlDevice::CreatePullData(CURL* curl_handle, const std::string& url, bool append, s64 size) {
    auto data = new PullThreadData{curl_handle};
    if (!data) {
        log_write("[PUSH:PULL] Failed to allocate PullThreadData\n");
        return nullptr;
    }
    data->upload = true;

    curl_set_common_options(curl_handle, url);
    curl_easy_setopt(curl_handle, CURLOPT_UPLOAD, 1L);
    curl_easy_setopt(curl_handle, CURLOPT_READFUNCTION, PullThreadData::pull_thread_callback);
    curl_easy_setopt(curl_handle, CURLOPT_READDATA, (void *)data);
    // the answer of the server has no use here, curl would print it.
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, +[](char*, size_t size, size_t nmemb, void*) -> size_t { return size * nmemb; });
    if (size >= 0) {
        // without it http sends chunks, which some servers refuse or store as an empty file.
        curl_easy_setopt(curl_handle, CURLOPT_INFILESIZE_LARGE, static_cast<curl_off_t>(size));
    }

    if (append) {
        log_write("[PUSH:PULL] Setting append mode for upload\n");
        curl_easy_setopt(curl_handle, CURLOPT_APPEND, 1L);
    }

    if (R_FAILED(data->CreateAndStart())) {
        log_write("[PUSH:PULL] Failed to create and start pull thread\n");
        delete data;
        return nullptr;
    }

    return data;
}

CURLcode MountCurlDevice::curl_perform_cancellable(CURL* curl_handle) {
    // stack lifetime is fine: the callback only reads it during this perform,
    // and every caller re-sets XFERINFODATA before the next request.
    u64 generation = GetCurlCancelGeneration();
    curl_easy_setopt(curl_handle, CURLOPT_XFERINFODATA, &generation);
    curl_easy_setopt(curl_handle, CURLOPT_XFERINFOFUNCTION, CurlOpCancelProgressCallback);
    const auto res = curl_easy_perform(curl_handle);
    if (res != CURLE_OK && res != CURLE_ABORTED_BY_CALLBACK) {
        net::NotifyIfWifiOff();
    }

    // keep the login that the server took: with "any" each request is refused once first, and an
    // upload cannot send its data a second time.
    if (res == CURLE_OK && m_http_auth == (long)CURLAUTH_ANY) {
        long offered{};
        curl_easy_getinfo(curl_handle, CURLINFO_HTTPAUTH_AVAIL, &offered);
        if (offered & CURLAUTH_DIGEST) {
            m_http_auth = CURLAUTH_DIGEST;
        } else if (offered == (long)CURLAUTH_BASIC) {
            m_http_auth = CURLAUTH_BASIC;
        }
    }
    return res;
}

size_t MountCurlDevice::write_memory_callback(char *ptr, size_t size, size_t nmemb, void *userdata) {
    auto data = static_cast<std::vector<char>*>(userdata);

    // increase by chunk size.
    const auto realsize = size * nmemb;
    if (data->capacity() < data->size() + realsize) {
        const auto rsize = std::max(realsize, data->size() + 1024 * 1024);
        data->reserve(rsize);
    }

    // store the data.
    const auto offset = data->size();
    data->resize(offset + realsize);
    std::memcpy(data->data() + offset, ptr, realsize);

    return realsize;
}

// libcurl doesn't handle html encodings, so we have to do it manually.
std::string MountCurlDevice::html_decode(const std::string_view& str) {
    struct Entry {
        std::string_view key;
        char value;
    };

    static constexpr Entry map[]{
        { "&amp;", '&' },
        { "&lt;", '<' },
        { "&gt;", '>' },
        { "&quot;", '"' },
        { "&apos;", '\'' },
        { "&nbsp;", ' ' },
        { "&#38;", '&' },
        { "&#60;", '<' },
        { "&#62;", '>' },
        { "&#34;", '"' },
        { "&#39;", '\'' },
        { "&#160;", ' ' },
        { "&#35;", '#' },
        { "&#37;", '%' },
        { "&#43;", '+' },
        { "&#61;", '=' },
        { "&#64;", '@' },
        { "&#91;", '[' },
        { "&#93;", ']' },
        { "&#123;", '{' },
        { "&#125;", '}' },
        { "&#126;", '~' },
    };

    std::string output{};
    output.reserve(str.size());

    for (size_t i = 0; i < str.size(); i++) {
        if (str[i] == '&') {
            bool found = false;
            for (const auto& e : map) {
                if (!str.compare(i, e.key.length(), e.key)) {
                    output += e.value;
                    i += e.key.length() - 1; // skip ahead.
                    found = true;
                    break;
                }
            }

            if (!found) {
                output += '&';
            }
        } else {
            output += str[i];
        }
    }

    return output;
}

// Note: This url_decode uses curl_unescape and html_decode since it runs in the curl devoptab context.
// It differs from the manual UrlDecode implemented in web_http.cpp for the embedded web server.
std::string MountCurlDevice::url_decode(const std::string& str) {
    auto unescaped = curl_unescape(str.c_str(), str.length());
    if (!unescaped) {
        return str;
    }
    ON_SCOPE_EXIT(curl_free(unescaped));

    return html_decode(unescaped);
}

// the path as it appears on the server: the base path of the mount url (eg /base/dir) in front of the browse path.
std::string MountCurlDevice::build_path(const std::string& _path, bool is_dir) const {
    auto path = _path;
    if (is_dir && !path.ends_with('/')) {
        path += '/'; // append trailing slash for folder.
    }

    if (!m_url_path.empty()) {
        // join base and path with exactly one slash. A host-only source url
        // (eg "http://host:8080") parses to a base path of "/", so a browse
        // path that already starts with "/" would otherwise produce a double
        // slash ("//games/..."). Some http servers list and HEAD such urls
        // fine but stall the streaming GET, hanging installs.
        auto base = m_url_path;
        if (base.ends_with('/')) {
            base.pop_back();
        }
        if (path.starts_with('/')) {
            path = base + path;
        } else {
            path = base + '/' + path;
        }
    }

    return path;
}

std::string MountCurlDevice::build_url(const std::string& _path, bool is_dir) {
    log_write("[CURL] building url for path: %s\n", _path.c_str());

    if (m_sphaira_state == SphairaShareState::Detected) {
        std::string logical_path = _path;
        if (!m_url_path.empty()) {
            auto base = m_url_path;
            if (base.ends_with('/')) {
                base.pop_back();
            }
            if (logical_path.starts_with('/')) {
                logical_path = base + logical_path;
            } else {
                logical_path = base + '/' + logical_path;
            }
        }
        if (logical_path.empty() || !logical_path.starts_with('/')) {
            logical_path = '/' + logical_path;
        }

        CURL* handle = curl ? curl : transfer_curl;
        char* escaped = handle ? curl_easy_escape(handle, logical_path.c_str(), logical_path.length()) : nullptr;
        std::string query = "path=" + std::string(escaped ? escaped : "");
        if (escaped) {
            curl_free(escaped);
        }

        const char* route = is_dir ? "/list" : "/download";
        curl_url_set(curlu, CURLUPART_PATH, route, 0);
        curl_url_set(curlu, CURLUPART_QUERY, query.c_str(), 0);

        char* encoded_url{};
        const auto rc = curl_url_get(curlu, CURLUPART_URL, &encoded_url, 0);
        curl_url_set(curlu, CURLUPART_QUERY, nullptr, 0);

        if (rc != CURLUE_OK || !encoded_url) {
            log_write("[CURL] failed to get encoded Sphaira url: %s\n", curl_url_strerror_wrap(rc));
            return {};
        }
        ON_SCOPE_EXIT(curl_free(encoded_url));

        log_write("[CURL] encoded Sphaira url: %s\n", encoded_url);
        return encoded_url;
    }

    curl_url_set(curlu, CURLUPART_QUERY, nullptr, 0);
    const auto path = build_path(_path, is_dir);

    if (!path.empty()) {
        const auto rc = curl_url_set(curlu, CURLUPART_PATH, path.c_str(), CURLU_URLENCODE);
        if (rc != CURLUE_OK) {
            log_write("[CURL] failed to set path: %s\n", curl_url_strerror_wrap(rc));
            return {};
        }
    }

    char* encoded_url;
    const auto rc = curl_url_get(curlu, CURLUPART_URL, &encoded_url, 0);
    if (rc != CURLUE_OK) {
        log_write("[CURL] failed to get encoded url: %s\n", curl_url_strerror_wrap(rc));
        return {};
    }
    ON_SCOPE_EXIT(curl_free(encoded_url));

    log_write("[CURL] encoded url: %s\n", encoded_url);
    return encoded_url;
}


int MountCurlDevice::devoptab_open(void *fileStruct, const char *path, int flags, int mode) {
    auto* state = static_cast<CurlFileState*>(fileStruct);
    // the memory devoptab hands us is raw: the state (and its std::string)
    // must be constructed in-place, assignment would crash.
    new (state) CurlFileState();

    state->curl = curl_easy_init();
    if (!state->curl) {
        state->~CurlFileState();
        return -ENOMEM;
    }

    state->url = build_url(path, false);
    if (state->url.empty()) {
        curl_easy_cleanup(state->curl);
        state->~CurlFileState();
        return -EINVAL;
    }

    state->write_mode = (flags & O_ACCMODE) != O_RDONLY;

    const bool is_ftp = state->url.starts_with("ftp://") || state->url.starts_with("ftps://");
    if (state->write_mode) {
        // the upload starts with the first write, when ftruncate has given the size.
        state->append = (flags & O_APPEND) != 0;
        if (state->append && !is_ftp) {
            // http has no append: the new part would replace the file.
            curl_easy_cleanup(state->curl);
            state->~CurlFileState();
            return -ENOTSUP;
        }
        struct stat st{};
        state->make_empty = (flags & O_TRUNC) || ((flags & O_CREAT) && devoptab_lstat(path, &st) == -ENOENT);
    } else if (is_ftp) {
        // ftp answers a HEAD with no size: the listing of the folder has it.
        struct stat st{};
        if (devoptab_lstat(path, &st) == -ENOENT) {
            curl_easy_cleanup(state->curl);
            state->~CurlFileState();
            return -ENOENT;
        }
        state->size = st.st_size > 0 ? (size_t)st.st_size : 0;
    } else {
        log_write("[CURL] devoptab_open: performing HEAD request for %s\n", state->url.c_str());
        curl_set_common_options(state->curl, state->url);
        curl_easy_setopt(state->curl, CURLOPT_NOBODY, 1L);
        auto res = curl_perform_cancellable(state->curl);
        log_write("[CURL] devoptab_open: HEAD returned %d\n", res);
        if ((res == CURLE_COULDNT_CONNECT || res == CURLE_OPERATION_TIMEDOUT) && direct_link::GiveUp(state->url)) {
            curl_set_common_options(state->curl, state->url);
            curl_easy_setopt(state->curl, CURLOPT_NOBODY, 1L);
            res = curl_perform_cancellable(state->curl);
            log_write("[CURL] devoptab_open: HEAD over the router returned %d\n", res);
        }
        if (res == CURLE_OK) {
            double cl{};
            curl_easy_getinfo(state->curl, CURLINFO_CONTENT_LENGTH_DOWNLOAD, &cl);
            state->size = (cl > 0) ? (size_t)cl : 0;
            log_write("[CURL] devoptab_open: HEAD success, size: %zu\n", state->size);
        } else {
            long code{};
            curl_easy_getinfo(state->curl, CURLINFO_RESPONSE_CODE, &code);
            log_write("[CURL] devoptab_open: HEAD failed, response code: %ld\n", code);
            if (code == 404 || res == CURLE_REMOTE_FILE_NOT_FOUND) {
                curl_easy_cleanup(state->curl);
                state->~CurlFileState();
                return -ENOENT;
            }
            // the server rejects HEAD (eg dbibackend replies 501): probe the
            // size with a 1-byte ranged GET so seeks and fstat keep working.
            log_write("[CURL] devoptab_open: probing size via range\n");
            const auto total = probe_size_via_range(state->curl, state->url);
            log_write("[CURL] devoptab_open: range probe returned: %lld\n", (long long)total);
            if (total >= 0) {
                state->size = total;
            }
        }

        const char* ip{};
        curl_easy_getinfo(state->curl, CURLINFO_PRIMARY_IP, &ip);
        state->lan = ip && net::IsLanAddress(ip);

        // the download transfer is created lazily on the first read: callers
        // often seek right after opening (container parsing), and starting a
        // full-file stream here would only be torn down again immediately.
    }

    return 0;
}

int MountCurlDevice::devoptab_close(void *fd) {
    auto* state = static_cast<CurlFileState*>(fd);
    bool curl_leaked{};
    DropParts(state);
    if (state->push_data) {
        curl_leaked |= !DestroyTransfer(state->push_data);
        state->push_data = nullptr;
    }
    if (state->direct) {
        direct_link::Leave();
        state->direct = false;
    }
    bool failed{};
    if (state->write_mode && !state->pull_data && state->make_empty) {
        state->pull_data = CreatePullData(state->curl, state->url, false, 0);
        failed = !state->pull_data;
        state->size = 0;
    }
    if (state->pull_data) {
        // less data than announced: the writer stopped, so the upload must not end as a whole file.
        failed = (state->sized && state->offset != state->size) || !state->pull_data->Finish();
        if (failed) {
            log_write("[CURL] upload failed: %zu of %zu bytes, code: %ld\n", state->offset, state->size, state->pull_data->code);
        }
        curl_leaked |= !DestroyTransfer(state->pull_data);
        state->pull_data = nullptr;
    }
    if (state->curl) {
        // a leaked zombie thread still uses the handle: it must outlive us.
        if (!curl_leaked) {
            curl_easy_cleanup(state->curl);
        }
        state->curl = nullptr;
    }
    if (state->write_mode) {
        // the file changed on the server: the cached listing is stale.
        SCOPED_MUTEX(&m_handle_mutex);
        m_ftp_stat.clear();
        m_ftp_listed.clear();
    }
    state->~CurlFileState();
    return failed ? -EIO : 0;
}

int MountCurlDevice::devoptab_ftruncate(void *fd, off_t len) {
    auto* state = static_cast<CurlFileState*>(fd);
    if (!state->write_mode) {
        return -EBADF;
    }
    if (len < 0 || state->append) {
        return -EINVAL;
    }
    if (state->pull_data) {
        // the size was sent with the start of the upload.
        return (size_t)len == state->offset ? 0 : -EINVAL;
    }

    // CopyFile makes the file with its size, then opens it again for the data: only a file of
    // zero bytes is made here.
    state->make_empty = !len;
    state->size = len;
    state->sized = true;
    return 0;
}

ssize_t MountCurlDevice::devoptab_read(void *fd, char *ptr, size_t len) {
    auto* state = static_cast<CurlFileState*>(fd);
    if (state->write_mode) {
        return -EBADF;
    }

    size_t done{};
    if (CanReadParts(state, len)) {
        const auto n = ReadParts(state, ptr, len);
        if (n < 0 || (size_t)n == len || state->offset >= state->size) {
            return n;
        }
        done = n;
        ptr += done;
        len -= done;
    }

    if (!state->push_data) {
        log_write("[CURL] devoptab_read: creating push data for %s at offset %zu\n", state->url.c_str(), state->offset);
        state->push_data = state->curl ? CreatePushData(state->curl, state->url, state->offset) : nullptr;
        if (!state->push_data) {
            log_write("[CURL] devoptab_read: failed to create push data\n");
            return -EIO;
        }
    }

    log_write("[CURL] devoptab_read: calling PullData for %zu bytes\n", len);
    size_t read = state->push_data->PullData(ptr, len, false);
    log_write("[CURL] devoptab_read: PullData returned %zu bytes\n", read);
    // a short/empty read is either a genuine eof or a dropped transfer.
    // without this check a failed download would look like a smaller file,
    // silently truncating copies.
    if (read < len && state->push_data->HasError()) {
        log_write("[CURL] devoptab_read: short read detected, error: %d\n", state->push_data->HasError());
        return -EIO;
    }

    state->offset += read;
    state->streak += read;
    return done + read;
}

ssize_t MountCurlDevice::devoptab_write(void *fd, const char *ptr, size_t len) {
    auto* state = static_cast<CurlFileState*>(fd);
    if (!state->write_mode) {
        return -EBADF;
    }
    if (!len) {
        return 0;
    }
    if (!state->pull_data) {
        state->pull_data = CreatePullData(state->curl, state->url, state->append, state->sized ? (s64)state->size : -1);
        if (!state->pull_data) {
            return -EIO;
        }
    }

    size_t written = state->pull_data->PushData(ptr, len, false);
    // PushData only returns 0 once the upload thread has died (error or
    // finished) - report an error instead of letting callers spin on 0.
    if (!written) {
        return -EIO;
    }

    state->offset += written;
    return written;
}

ssize_t MountCurlDevice::devoptab_seek(void *fd, off_t pos, int dir) {
    auto* state = static_cast<CurlFileState*>(fd);

    off_t target_offset = state->offset;
    if (dir == SEEK_SET) {
        target_offset = pos;
    } else if (dir == SEEK_CUR) {
        target_offset += pos;
    } else if (dir == SEEK_END) {
        target_offset = state->size + pos;
    }

    if (target_offset < 0) {
        return -EINVAL;
    }

    if ((size_t)target_offset != state->offset) {
        if (state->write_mode) {
            return -ENOSYS;
        }

        DropParts(state);
        state->streak = 0;

        // only tear down here: the transfer at the new offset is created
        // lazily by the next read, so back-to-back seeks cost nothing.
        DropStream(state);
        if (!state->curl) {
            return -EIO;
        }
        state->offset = target_offset;
    }

    return state->offset;
}

int MountCurlDevice::devoptab_fstat(void *fd, struct stat *st) {
    auto* state = static_cast<CurlFileState*>(fd);
    std::memset(st, 0, sizeof(*st));
    st->st_mode = S_IFREG | S_IRUSR | S_IRGRP | S_IROTH;
    if (state->write_mode) {
        st->st_mode |= S_IWUSR;
    }
    st->st_nlink = 1;
    st->st_size = state->size;
    return 0;
}


} // namespace sphaira::devoptab::common
