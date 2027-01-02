#include "web_games.hpp"
#include "web_http.hpp"
#include "web_part_range.hpp"
#include "web_upload.hpp"
#include "web.hpp"
#include "app.hpp"
#include "title_info.hpp"
#include "title_nsp.hpp"
#include "defines.hpp"
#include "evman.hpp"
#include "log.hpp"
#include "mod_share.hpp"
#include "ui/menus/console_updates_transfer.hpp"
#include "ui/progress_box.hpp"
#include "update_share.hpp"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

namespace sphaira {
namespace {

using namespace web::detail;

struct SharedGame {
    games_transfer::Pick pick{};
    std::string name{};
    // built on first request, kept for the life of the share.
    std::shared_ptr<std::vector<title::NspEntry>> entries{};
    std::string base{}; // the base NSP name, also when the base is not sent
    std::shared_ptr<std::vector<mods::ShareMod>> mods{}; // the chosen mods
    std::vector<games_transfer::PackedSave> saves{};
};

std::mutex g_mutex;
std::vector<SharedGame> g_shared;
bool g_title_init{};

// ncm content reads are not safe to issue concurrently (see FsGameProxy), and
// the server has several worker threads: one nsp read at a time.
std::mutex g_read_mutex;
std::atomic<u64> g_last_handoff_tick{0};

auto InstalledPatchVersion(u64 app_id) -> u32 {
    title::MetaEntries meta;
    if (R_FAILED(title::GetMetaEntries(app_id, meta))) {
        return 0;
    }
    u32 version{};
    for (const auto& e : meta) {
        if (e.meta_type == NcmContentMetaType_Patch && e.storageID != NcmStorageId_None) {
            version = std::max(version, e.version);
        }
    }
    return version;
}

auto GameName(u64 app_id) -> std::string {
    if (const auto data = title::Get(app_id); data && data->status == title::NacpLoadStatus::Loaded && data->lang.name[0]) {
        return data->lang.name;
    }
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016lX", app_id);
    return buf;
}

// g_mutex held.
auto Find(u64 app_id) -> SharedGame* {
    const auto it = std::ranges::find_if(g_shared, [app_id](const SharedGame& g){ return g.pick.app_id == app_id; });
    return it == g_shared.end() ? nullptr : &*it;
}

// the chosen entries of one shared game, built under the lock on first use.
auto GetEntries(u64 app_id) -> std::shared_ptr<std::vector<title::NspEntry>> {
    std::scoped_lock lock{g_mutex};
    auto* game = Find(app_id);
    if (!game) {
        return nullptr;
    }
    if (!game->entries) {
        auto entries = std::make_shared<std::vector<title::NspEntry>>();
        if (const auto rc = title::BuildNspEntries(app_id, game->name.c_str(), title::ContentFlag_All, false, *entries); R_FAILED(rc)) {
            log_write("[WEB-GAMES] BuildNspEntries %016lX failed 0x%X\n", app_id, rc);
            return nullptr;
        }
        for (const auto& e : *entries) {
            if (e.status.meta_type == NcmContentMetaType_Application) {
                game->base = e.path.s;
            }
        }
        std::erase_if(*entries, [game](const title::NspEntry& e) { return !game->pick.HasPart(e.status.application_id); });
        game->entries = std::move(entries);
    }
    return game->entries;
}

auto GetMods(u64 app_id) -> std::shared_ptr<std::vector<mods::ShareMod>> {
    std::scoped_lock lock{g_mutex};
    auto* game = Find(app_id);
    if (!game) {
        return nullptr;
    }
    if (!game->mods) {
        auto list = mods::ListShared(app_id);
        std::erase_if(list, [game](const mods::ShareMod& m) { return !game->pick.HasMod(m.name); });
        game->mods = std::make_shared<std::vector<mods::ShareMod>>(std::move(list));
    }
    return game->mods;
}

// the update goes only when it is chosen, on every road (files and ShareBridge).
auto SharedPatchVersion(u64 app_id) -> u32 {
    {
        std::scoped_lock lock{g_mutex};
        const auto* game = Find(app_id);
        if (!game || !game->pick.HasPart(app_id | 0x800)) {
            return 0;
        }
    }
    return InstalledPatchVersion(app_id);
}

auto ModFilesJson(u64 app_id, const std::string& mod) -> std::string {
    std::string json = "\"files\":[";
    bool first = true;
    for (const auto& f : mods::SharedFiles(app_id, mod)) {
        json += first ? "" : ",";
        first = false;
        json += "{\"path\":\"" + JsonEscape(f.path) + "\",\"rel\":\"" + JsonEscape(f.rel) + "\",\"size\":" + std::to_string(f.size) + "}";
    }
    return json + "]";
}

} // namespace

auto GameExtrasJson(u64 app_id, const std::vector<mods::ShareMod>& mods, const std::vector<games_transfer::PackedSave>& saves, bool mod_files) -> std::string {
    std::string json = "\"mods\":[";
    for (size_t m = 0; m < mods.size(); m++) {
        json += m ? "," : "";
        json += "{\"name\":\"" + JsonEscape(mods[m].name) + "\",\"on\":" + (mods[m].on ? "true" : "false");
        json += mod_files ? "," + ModFilesJson(app_id, mods[m].name) + "}" : "}";
    }
    json += "],\"saves\":[";
    bool first = true;
    for (const auto& s : saves) {
        if (s.app_id != app_id) {
            continue;
        }
        json += first ? "" : ",";
        first = false;
        json += "{\"name\":\"" + JsonEscape(s.name) + "\",\"path\":\"" + JsonEscape(s.path) + "\",\"rel\":\"" + JsonEscape(s.rel)
            + "\",\"size\":" + std::to_string(s.size) + "}";
    }
    return json + "]";
}

void WebGamesSetShared(std::vector<games_transfer::Pick> picks, const std::vector<games_transfer::PackedSave>& saves) {
    std::scoped_lock lock{g_mutex};
    if (!g_title_init) {
        g_title_init = R_SUCCEEDED(title::Init());
    }
    g_shared.clear();
    for (auto& pick : picks) {
        auto name = GameName(pick.app_id);
        auto& game = g_shared.emplace_back();
        game.pick = std::move(pick);
        game.name = std::move(name);
        std::ranges::copy_if(saves, std::back_inserter(game.saves), [&game](const auto& s) { return s.app_id == game.pick.app_id; });
    }
}

void WebGamesClear() {
    std::scoped_lock lock{g_mutex};
    g_shared.clear();
    if (g_title_init) {
        title::Exit();
        g_title_init = false;
    }
}

auto WebGamesIsSharing() -> bool {
    std::scoped_lock lock{g_mutex};
    return !g_shared.empty();
}

void HandleGamesList(Socket sock) {
    std::vector<u64> ids;
    {
        std::scoped_lock lock{g_mutex};
        for (const auto& g : g_shared) {
            ids.push_back(g.pick.app_id);
        }
    }

    std::string json = "{\"games\":[";
    bool first_game = true;
    for (const auto id : ids) {
        const auto entries = GetEntries(id);
        const auto mods = GetMods(id);
        std::string name, base;
        std::vector<games_transfer::PackedSave> saves;
        {
            std::scoped_lock lock{g_mutex};
            if (const auto* game = Find(id)) {
                name = game->name;
                base = game->base;
                saves = game->saves;
            }
        }
        if (!entries || !mods || (entries->empty() && mods->empty() && saves.empty())) {
            continue;
        }
        char hex[17];
        std::snprintf(hex, sizeof(hex), "%016lX", id);
        json += first_game ? "" : ",";
        first_game = false;
        json += "{\"id\":\"" + std::string{hex} + "\",\"name\":\"" + JsonEscape(name) + "\",\"base\":\"" + JsonEscape(base)
            + "\",\"update_version\":" + std::to_string(SharedPatchVersion(id)) + ",\"files\":[";
        for (size_t n = 0; n < entries->size(); n++) {
            const auto& e = (*entries)[n];
            json += n ? "," : "";
            json += "{\"n\":" + std::to_string(n) + ",\"name\":\"" + JsonEscape(e.path.s) + "\",\"size\":" + std::to_string(e.nsp_size) + "}";
        }
        json += "]," + GameExtrasJson(id, *mods, saves, false) + "}";
    }
    json += "]}";
    SendResponse(sock, "200 OK", "application/json", json);
}

void HandleGameMod(Socket sock, const std::string& query) {
    const auto app_id = std::strtoull(GetQueryValue(query, "id").c_str(), nullptr, 16);
    const auto m = std::strtoul(GetQueryValue(query, "m").c_str(), nullptr, 10);
    const auto mods = GetMods(app_id);
    if (!mods || m >= mods->size()) {
        SendResponse(sock, "404 Not Found", "text/plain", "No such mod");
        return;
    }

    SendResponse(sock, "200 OK", "application/json", "{" + ModFilesJson(app_id, (*mods)[m].name) + "}");
}

void SendGameFile(Socket sock, const std::string& req, const std::string& query) {
    const auto id_str = GetQueryValue(query, "id");
    const auto n_str = GetQueryValue(query, "n");
    if (id_str.empty() || n_str.empty()) {
        SendResponse(sock, "400 Bad Request", "text/plain", "Missing id or n");
        return;
    }
    const auto app_id = std::strtoull(id_str.c_str(), nullptr, 16);
    const auto n = std::strtoul(n_str.c_str(), nullptr, 10);

    const auto entries = GetEntries(app_id);
    if (!entries || n >= entries->size()) {
        SendResponse(sock, "404 Not Found", "text/plain", "No such game file");
        return;
    }
    auto& entry = (*entries)[n];
    const s64 size = entry.nsp_size;

    s64 start = 0, end = size - 1;
    const bool ranged = WebParseRange(HeaderValue(req, "Range"), size, start, end);
    const s64 length = end - start + 1;

    char header[768]{};
    if (ranged) {
        std::snprintf(header, sizeof(header),
            "HTTP/1.1 206 Partial Content\r\n"
            "Content-Type: application/octet-stream\r\n"
            "Content-Range: bytes %ld-%ld/%ld\r\n"
            "Content-Length: %ld\r\n"
            "Accept-Ranges: bytes\r\n"
            "Cache-Control: no-store\r\n"
            "Connection: close\r\n"
            "\r\n",
            start, end, size, length);
    } else {
        std::snprintf(header, sizeof(header),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/octet-stream\r\n"
            "Content-Disposition: attachment; filename=\"%s\"\r\n"
            "Content-Length: %ld\r\n"
            "Accept-Ranges: bytes\r\n"
            "Cache-Control: no-store\r\n"
            "Connection: close\r\n"
            "\r\n",
            SanitizeFileName(entry.path.s).c_str(), length);
    }
    if (!SendString(sock, header)) {
        return;
    }

    // the server box shows what is going out, the way it shows an upload.
    {
        std::scoped_lock lock{g_upload_state.name_mutex};
        g_upload_state.name = "Sending: " + std::string{entry.path.s};
    }
    g_upload_state.total.store(size);
    g_upload_state.bytes.store(start);
    g_upload_state.active.store(true);
    ON_SCOPE_EXIT(g_upload_state.active.store(false));

    std::vector<u8> buf(HTTP_FILE_CHUNK);
    s64 offset = start;
    while (offset <= end) {
        const auto todo = std::min<s64>(buf.size(), end - offset + 1);
        u64 bytes_read{};
        {
            std::scoped_lock lock{g_read_mutex};
            if (R_FAILED(entry.Read(buf.data(), offset, todo, &bytes_read)) || !bytes_read) {
                log_write("[WEB-GAMES] read failed at %ld of %s\n", offset, entry.path.s);
                return;
            }
        }
        if (!SendAll(sock, buf.data(), bytes_read)) {
            return;
        }
        NoteFileActivity();
        offset += bytes_read;
        g_upload_state.bytes.store(offset);
    }
}

void HandleShareUpdate(Socket sock, const std::string& query) {
    const auto id_str = GetQueryValue(query, "id");
    if (id_str.size() != 16) {
        SendResponse(sock, "400 Bad Request", "text/plain", "Invalid id");
        return;
    }
    const auto app_id = std::strtoull(id_str.c_str(), nullptr, 16);

    std::string name;
    {
        std::scoped_lock lock{g_mutex};
        const auto* game = Find(app_id);
        if (!game) {
            SendResponse(sock, "404 Not Found", "text/plain", "Game not shared");
            return;
        }
        name = game->name;
    }

    const auto version = SharedPatchVersion(app_id);
    if (!version) {
        SendResponse(sock, "404 Not Found", "text/plain", "No installed update");
        return;
    }

    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llX", app_id);
    const std::string reply = "{\"ok\":true,\"port\":" + std::to_string(update_share::OFFER_PORT)
        + ",\"id\":\"" + std::string{hex} + "\",\"version\":" + std::to_string(version)
        + ",\"name\":\"" + JsonEscape(name) + "\"}";
    SendResponse(sock, "200 OK", "application/json", reply);

    const u64 now = armGetSystemTick();
    const u64 prev = g_last_handoff_tick.load(std::memory_order_relaxed);
    if (prev && armTicksToNs(now - prev) < 3'000'000'000ULL) {
        return;
    }
    g_last_handoff_tick.store(now, std::memory_order_relaxed);

    evman::push(evman::FunctionalEventData{[app_id, name]() {
        log_write("[WEB-GAMES] switching to ShareBridge for %016llX (%s)\n", app_id, name.c_str());
        if (!App::GetWebBackground()) {
            if (auto* pb = WebGetProgressBox()) {
                pb->RequestExit();
            }
        }
        ui::menu::updates_transfer::SendOverWifi(app_id, name);
    }}, false);
}

} // namespace sphaira
