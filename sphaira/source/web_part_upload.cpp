// Multi-connection file upload: the browser cuts a file into parts and sends several at once.
//   POST /upload?part=new&path=&name=&size=N   -> creates the file at its final size, {"id":..,"name":..}
//   PUT  /upload?part=<id>&offset=N            -> writes the body at offset N (no truncate)
//   POST /upload?part=<id>&done=1|0            -> closes the file; done=0 deletes it
// One transfer at a time (g_transfer_busy), but all connections of that transfer write the same file.
// Horizon refuses a second write handle on one file, so all parts share one fs::File (positional writes).

#include "web_upload_routes.hpp"
#include "web_fs.hpp"
#include "web_upload.hpp"
#include "web.hpp"
#include "web_part_range.hpp"
#include "web_upload_conns.hpp"
#include "ftp_store.hpp"
#include "app.hpp"
#include "fs_diag.hpp"
#include "log.hpp"
#include "path_util.hpp"
#include "defines.hpp"
#include "ui/progress_box.hpp"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>
#include <sys/socket.h>

namespace sphaira {

std::atomic_bool g_transfer_busy{false};

auto UniqueUploadPath(fs::Fs& sd, const fs::FsPath& dir, const std::string& name) -> fs::FsPath {
    auto out = fs::AppendPath(dir, name);
    if (!sd.FileExists(out) && !sd.DirExists(out)) {
        return out;
    }

    auto stem = name;
    std::string ext;
    if (const auto dot = name.find_last_of('.'); dot != std::string::npos) {
        stem = name.substr(0, dot);
        ext = name.substr(dot);
    }

    for (u64 i = 1; ; i++) {
        char buf[FS_MAX_PATH]{};
        std::snprintf(buf, sizeof(buf), "%s (%llu)%s", stem.c_str(), static_cast<unsigned long long>(i), ext.c_str());
        out = fs::AppendPath(dir, buf);
        if (!sd.FileExists(out) && !sd.DirExists(out)) {
            return out;
        }
    }
}

auto NroTempPath(fs::Fs& fs, const fs::FsPath& target) -> fs::FsPath {
    fs::FsPath tmp{};
    if (ftp_store::SideName(target.s, ftp_store::TMP, tmp.s, sizeof(tmp.s))) {
        fs.DeleteFile(tmp); // left by a power loss
    }
    return tmp;
}

auto StoreNro(fs::Fs& fs, fs::File& file, const fs::FsPath& tmp, const fs::FsPath& target, s64 received) -> bool {
    s64 on_card = -1;
    file.GetSize(&on_card);
    const auto closed = file.Close();
    if (!ftp_store::MayReplace(true, R_SUCCEEDED(closed), on_card, received)) {
        fs_diag::LogFailure("web upload", "close", &fs, tmp, closed);
        fs.DeleteFile(tmp);
        return false;
    }

    fs::FsPath bak{};
    ftp_store::SideName(target.s, ftp_store::BAK, bak.s, sizeof(bak.s)); // as long as the temporary name: it fits
    const auto rc = ftp_store::Replace(target.s, tmp.s, bak.s,
        [&](const char* path) { return fs.FileExists(path); },
        [&](const char* from, const char* to) { return fs_diag::RetryLocked([&] { return fs.RenameFile(from, to); }); },
        [&](const char* path) { fs.DeleteFile(path); });
    if (R_FAILED(rc)) {
        fs_diag::LogFailure("web upload", "replace the old file", &fs, target, rc);
    }
    return R_SUCCEEDED(rc);
}

option::OptionLong& WebUploadConnsOption() {
    static option::OptionLong opt{App::INI_SECTION, "web_upload_conns", 7}; // 7 = Auto
    return opt;
}

namespace {

using namespace web::detail;

constexpr u64 STALE_NS = 30'000'000'000ULL; // a browser that went away without "done"
// with nobody waiting for the slot, a phone gets longer to come back from sleep
constexpr u64 ABANDONED_NS = 120'000'000'000ULL;

struct PartUpload {
    FtpPause ftp_pause; // made right after the slot is taken, resumes FTP when the last reference drops
    std::unique_ptr<fs::Fs> fs;
    fs::FsPath path;   // the parts are written here
    fs::FsPath target; // the final name, another one for a .nro
    bool is_nro{};
    fs::File file;
    std::string id;
    s64 total{};
    std::atomic<u64> last_tick{};
    std::mutex parts_mutex; // guards parts and unique
    std::map<s64, s64> parts; // offset -> length of every part written (a retry rewrites the same key)
    s64 unique{};            // bytes in parts

    // true once the parts cover [0, total) without a hole
    auto Covered() -> bool {
        std::scoped_lock lock{parts_mutex};
        s64 end = 0;
        for (const auto& [off, len] : parts) {
            if (off > end) {
                return false;
            }
            end = std::max(end, off + len);
        }
        return end >= total;
    }
};

std::mutex g_mutex;
std::shared_ptr<PartUpload> g_part;
u32 g_next_id = 1;

auto Now() -> u64 {
    return armTicksToNs(armGetSystemTick());
}

auto Find(const std::string& id) -> std::shared_ptr<PartUpload> {
    std::scoped_lock lock{g_mutex};
    if (g_part && g_part->id == id) {
        return g_part;
    }
    return {};
}

// closes an upload that is out of the slot and frees the transfer slot. true = the file is on the card
auto Finish(PartUpload& p, bool keep) -> bool {
    if (keep && p.is_nro) {
        keep = StoreNro(*p.fs, p.file, p.path, p.target, p.total);
    } else {
        p.file.Close();
        if (!keep) {
            p.fs->DeleteFile(p.path);
        }
    }
    log_write("[WEB] part upload %s: %s\n", keep ? "done" : "dropped", p.target.s);
    g_upload_state.active.store(false);
    g_transfer_busy.store(false);
    return keep;
}

auto Release(const std::shared_ptr<PartUpload>& p, bool keep) -> bool {
    {
        std::scoped_lock lock{g_mutex};
        if (g_part != p) {
            return keep;
        }
        g_part.reset();
    }
    return Finish(*p, keep);
}

// takes the upload out of the slot when no request is inside it and none ended for `idle_ns`.
// One lock for the check and the take, so no PUT can join in between.
auto TakeIdle(u64 idle_ns) -> std::shared_ptr<PartUpload> {
    std::scoped_lock lock{g_mutex};
    if (!g_part || g_part.use_count() > 1 || Now() - g_part->last_tick.load() < idle_ns) {
        return {};
    }
    return std::move(g_part); // leaves g_part empty
}

void HandleCreate(Socket sock, const std::string& query) {
    // the page falls back to one plain PUT on 403
    const auto opt = WebUploadConnsOption().Get();
    const int conns = web::UploadConnsMax(opt, false);
    if (conns < 2) {
        SendResponse(sock, "403 Forbidden", "text/plain", "disabled");
        return;
    }

    bool expected = false;
    if (!g_transfer_busy.compare_exchange_strong(expected, true)) {
        // an abandoned upload (tab closed) must not block the server for ever
        if (const auto stale = TakeIdle(STALE_NS)) {
            Finish(*stale, false);
        }
        expected = false;
        if (!g_transfer_busy.compare_exchange_strong(expected, true)) {
            SendResponse(sock, "409 Conflict", "text/plain", "Another transfer is already in progress");
            return;
        }
    }

    auto p = std::make_shared<PartUpload>();
    bool armed = false;
    // frees the slot on every early return below
    struct Guard {
        bool& armed;
        ~Guard() { if (!armed) g_transfer_busy.store(false); }
    } guard{armed};

    const auto name = SanitizeFileName(GetQueryValue(query, "name"));
    const auto total = std::strtoll(GetQueryValue(query, "size").c_str(), nullptr, 10);
    if (name.empty() || total < 0) {
        SendResponse(sock, "400 Bad Request", "text/plain", "Bad name or size");
        return;
    }

    // same routing as a plain upload: homebrew goes to /switch/<name>/, the rest to the browsed folder
    const bool is_nro = path::EqualsIC(path::Extension(name), "nro");
    std::string dir;
    if (is_nro) {
        auto stem = name;
        if (const auto dot = stem.find_last_of('.'); dot != std::string::npos) {
            stem.resize(dot);
        }
        dir = "/switch/" + stem;
    } else {
        const auto raw_path = GetQueryValue(query, "path");
        dir = CanonicalizeAbsolutePath(raw_path.empty() ? GetMountRoot() : raw_path);
    }

    p->fs = OpenFs(dir);
    auto& fs = *p->fs;
    if (is_nro) {
        fs.CreateDirectoryRecursively(dir);
        p->is_nro = true;
        p->target = fs::AppendPath(dir, name);
        p->path = NroTempPath(fs, p->target);
    } else if (!fs.DirExists(dir)) {
        SendResponse(sock, "404 Not Found", "text/plain", "Upload folder not found");
        return;
    } else {
        p->path = p->target = UniqueUploadPath(fs, dir, name);
    }

    if (auto rc = fs.CreateFile(p->path, total, 0); R_FAILED(rc)) {
        fs_diag::LogFailure("web upload", "create", &fs, p->path, rc);
        SendResponse(sock, "500 Internal Server Error", "text/plain", "Could not create file");
        return;
    }
    if (const auto rc = fs.OpenFile(p->path, FsOpenMode_Write, &p->file); R_FAILED(rc)) {
        fs_diag::LogFailure("web upload", "open for writing", &fs, p->path, rc);
        fs.DeleteFile(p->path);
        SendResponse(sock, "500 Internal Server Error", "text/plain", "Could not open output file");
        return;
    }

    p->total = total;
    p->last_tick.store(Now());
    {
        std::scoped_lock lock{g_mutex};
        p->id = std::to_string(g_next_id++);
        g_part = p;
    }
    armed = true;
    log_write("[WEB] part upload started: %s, %lld bytes\n", p->path.toString().c_str(), static_cast<long long>(total));

    {
        std::scoped_lock lock{g_upload_state.name_mutex};
        g_upload_state.name = name;
    }
    g_upload_state.total.store(total);
    g_upload_state.bytes.store(0);
    g_upload_state.active.store(true);

    // 1 in applet mode: it has only 2 workers
    const auto final_name = p->target.toString();
    SendResponse(sock, "200 OK", "application/json",
        "{\"id\":\"" + p->id + "\",\"name\":\"" + JsonEscape(final_name.substr(final_name.find_last_of('/') + 1)) +
        "\",\"conns\":" + (App::IsApplet() ? std::string("1") : std::to_string(conns)) +
        ",\"auto\":" + (web::UploadConnsAuto(opt) ? "true" : "false") + "}");
}

void HandlePut(Socket sock, const std::string& req, const std::string& query, const std::string& id) {
    const auto p = Find(id);
    if (!p) {
        SendResponse(sock, "404 Not Found", "text/plain", "Unknown upload");
        return;
    }
    // failed requests count too: the page retries, and the upload must still be there
    ON_SCOPE_EXIT(p->last_tick.store(Now()));

    const auto len_str = HeaderValue(req, "content-length");
    const auto len = len_str.empty() ? -1 : std::strtoll(len_str.c_str(), nullptr, 10);
    const auto offset = std::strtoll(GetQueryValue(query, "offset").c_str(), nullptr, 10);
    if (!WebPartRangeOk(offset, len, p->total)) {
        SendResponse(sock, "400 Bad Request", "text/plain", "Bad part range");
        return;
    }

    std::vector<u8> buf;
    if (const auto err = ReadPartBody(sock, req, len, buf)) {
        if (err->status) {
            SendResponse(sock, err->status, "text/plain", err->message);
        }
        return;
    }

    if (const auto rc = p->file.Write(offset, buf.data(), len, FsWriteOption_None); R_FAILED(rc)) {
        log_write_error("[WEB] part write failed 0x%X at %lld: %s", rc, static_cast<long long>(offset), p->path.toString().c_str());
        SendResponse(sock, "500 Internal Server Error", "text/plain", "Could not write file");
        return;
    }

    {
        std::scoped_lock lock{p->parts_mutex};
        auto& slot = p->parts[offset];
        p->unique += len - slot;
        slot = len;
        g_upload_state.bytes.store(p->unique);
    }
    SendResponse(sock, "200 OK", "text/plain", "ok");
}

void HandleDone(Socket sock, const std::string& id, bool ok) {
    const auto p = Find(id);
    if (!p) {
        SendResponse(sock, "404 Not Found", "text/plain", "Unknown upload");
        return;
    }

    const bool complete = ok && p->Covered();
    const bool stored = Release(p, complete);
    if (!complete) {
        SendResponse(sock, ok ? "409 Conflict" : "200 OK", "text/plain", ok ? "Upload incomplete" : "dropped");
        return;
    }
    if (!stored) {
        SendResponse(sock, "500 Internal Server Error", "text/plain", "Could not save the new file");
        return;
    }
    SendResponse(sock, "200 OK", "text/plain", "ok");
}

} // namespace

void DropPartUpload(bool only_abandoned) {
    std::shared_ptr<PartUpload> p;
    if (only_abandoned) {
        p = TakeIdle(ABANDONED_NS);
    } else {
        std::scoped_lock lock{g_mutex}; // the workers are joined: no request is inside it
        p = std::move(g_part);
    }
    if (p) {
        Finish(*p, p->Covered()); // every byte arrived and only "done" is missing: the file is whole
    }
}

auto ReadPartBody(Socket sock, const std::string& req, s64 len, std::vector<u8>& buf) -> std::optional<PartBodyError> {
    using namespace web::detail;
    buf.resize(len);
    s64 fill = 0;
    if (const auto header_end = req.find("\r\n\r\n"); header_end != std::string::npos) {
        const auto body_start = header_end + 4;
        fill = std::min<s64>(static_cast<s64>(req.size() - body_start), len);
        if (fill > 0) {
            std::memcpy(buf.data(), req.data() + body_start, fill);
        }
    }

    u32 idle_count = 0;
    while (fill < len) {
        if (!WebShareIsRunning()) {
            return PartBodyError{nullptr, ""};
        }
        if (auto pbox = WebGetProgressBox(); pbox && pbox->ShouldExit()) {
            return PartBodyError{"400 Bad Request", "Cancelled by user"};
        }
        const auto got = recv(sock, buf.data() + fill, len - fill, 0);
        if (got > 0) {
            idle_count = 0;
            NoteFileActivity();
            fill += got;
        } else if (got == 0) {
            return PartBodyError{"400 Bad Request", "Part ended early"};
        } else if (errno == EWOULDBLOCK || errno == EAGAIN) {
            if (++idle_count > IDLE_TIMEOUT_MS) {
                return PartBodyError{"408 Request Timeout", "Receive timeout"};
            }
            svcSleepThread(1'000'000);
        } else {
            return PartBodyError{"500 Internal Server Error", "Socket read failed"};
        }
    }
    return std::nullopt;
}

void HandlePartUpload(Socket sock, const std::string& req, const std::string& method, const std::string& query) {
    const auto part = GetQueryValue(query, "part");
    if (method == "POST" && part == "new") {
        if (GetQueryValue(query, "install") == "1") {
            HandleInstallCreate(sock, query);
        } else {
            HandleCreate(sock, query);
        }
    } else if (method == "GET") {
        HandleInstallState(sock, part);
    } else if (method == "POST" && IsInstallPartId(part)) {
        HandleInstallCancel(sock, part);
    } else if (method == "POST") {
        HandleDone(sock, part, GetQueryValue(query, "done") == "1");
    } else if (method == "PUT") {
        if (IsInstallPartId(part)) {
            HandleInstallPut(sock, req, query, part);
        } else {
            HandlePut(sock, req, query, part);
        }
    } else {
        SendResponse(sock, "405 Method Not Allowed", "text/plain", "Bad method");
    }
}

} // namespace sphaira
