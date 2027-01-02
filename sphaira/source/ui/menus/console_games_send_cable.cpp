// Console Transfer → Send installed games / game update over a USB cable: this console is the USB host (usb:hs)
// and speaks the tinfoil protocol to the other console, exactly like Dump → USB transfer (Switch 2 Switch); one
// NSP per chosen component, then one list of the chosen mods and saves (EXTRAS_NAME).
#include "console_games_transfer_internal.hpp"

#include "ui/menus/game/game_internal.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "dumper.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "mod_share.hpp"
#include "title_info.hpp"
#include "title_nsp.hpp"
#include "web_games.hpp"
#include "web_http.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <utility>

namespace sphaira::ui::menu::games_transfer {
namespace {

// the NSPs, the list of mods and saves, and the files that list names. Nothing else of the card can be read.
struct CableSource final : dump::BaseSource {
    CableSource(const std::vector<title::NspEntry>& entries, const std::string& extras) : m_nsps{entries} {
        const u64 length = extras.size();
        m_list.assign(reinterpret_cast<const char*>(&length), sizeof(length));
        m_list += extras;

        // read the list as the receiver does.
        yyjson_doc* doc = yyjson_read(extras.data(), extras.size(), 0);
        ON_SCOPE_EXIT(yyjson_doc_free(doc));
        size_t i, max;
        yyjson_val* v;
        yyjson_val* games = yyjson_obj_get(yyjson_doc_get_root(doc), "games");
        yyjson_arr_foreach(games, i, max, v) {
            RemoteGame game;
            ParseExtras(v, game);
            for (const auto& mod : game.mods) {
                for (const auto& [_, f] : mod.files) {
                    m_files[f.path] = f.size;
                }
            }
            for (const auto& s : game.saves) {
                m_files[s.path] = s.size;
            }
        }
    }

    Result Read(const std::string& path, void* buf, s64 off, s64 size, u64* bytes_read) override {
        if (path == EXTRAS_NAME) {
            // the receiver does not know the length yet: past the end there are zeros.
            std::memset(buf, 0, size);
            if (off < static_cast<s64>(m_list.size())) {
                std::memcpy(buf, m_list.data() + off, std::min<s64>(size, m_list.size() - off));
            }
            *bytes_read = size;
            R_SUCCEED();
        }
        if (!m_files.contains(path)) {
            return m_nsps.Read(path, buf, off, size, bytes_read);
        }
        if (m_open != path) {
            m_open.clear();
            m_file = {};
            R_TRY(m_sd.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &m_file));
            m_open = path;
        }
        return m_file.Read(off, buf, size, FsReadOption_None, bytes_read);
    }

    auto GetName(const std::string& path) const -> std::string override {
        if (path == EXTRAS_NAME) {
            return "Mods and saves"_i18n;
        }
        return m_files.contains(path) ? path.substr(path.rfind('/') + 1) : m_nsps.GetName(path);
    }

    auto GetSize(const std::string& path) const -> s64 override {
        if (path == EXTRAS_NAME) {
            return m_list.size();
        }
        const auto it = m_files.find(path);
        return it != m_files.end() ? it->second : m_nsps.GetSize(path);
    }

    auto GetIcon(const std::string& path) const -> int override {
        return path == EXTRAS_NAME || m_files.contains(path) ? App::GetDefaultImage() : m_nsps.GetIcon(path);
    }

private:
    static constexpr const char* EXTRAS_NAME = sphaira::games_transfer::EXTRAS_NAME;

    game::NspSource m_nsps;
    std::string m_list{};
    std::unordered_map<std::string, s64> m_files{}; // by path on this card
    fs::FsNativeSd m_sd{};
    fs::File m_file{};
    std::string m_open{};
};

struct Prepared {
    std::vector<title::NspEntry> entries{};
    std::string extras{}; // empty: no mods and no saves
};

Result Prepare(ProgressBox* pbox, const std::vector<Pick>& picks, const std::vector<PackedSave>& saves, Prepared& out) {
    std::string games;
    for (const auto& pick : picks) {
        R_TRY(pbox->ShouldExitResult());
        const auto id = pick.app_id;
        std::string name;
        if (const auto data = title::Get(id); data && data->status == title::NacpLoadStatus::Loaded && data->lang.name[0]) {
            name = data->lang.name;
        }
        pbox->SetTitle(name);

        std::vector<title::NspEntry> game;
        R_TRY(title::BuildNspEntries(id, name.c_str(), title::ContentFlag_All, false, game));
        std::ranges::copy_if(game, std::back_inserter(out.entries), [&pick](const auto& e) { return pick.HasPart(e.status.application_id); });

        auto chosen = mods::ListShared(id);
        std::erase_if(chosen, [&pick](const auto& m) { return !pick.HasMod(m.name); });
        if (!chosen.empty() || std::ranges::any_of(saves, [id](const auto& s) { return s.app_id == id; })) {
            char hex[17];
            std::snprintf(hex, sizeof(hex), "%016lX", id);
            games += (games.empty() ? "{\"id\":\"" : ",{\"id\":\"") + std::string{hex} + "\",\"name\":\"" + web::detail::JsonEscape(name) + "\","
                + GameExtrasJson(id, chosen, saves, true) + "}";
        }
    }
    if (!games.empty()) {
        out.extras = "{\"games\":[" + games + "]}";
    }
    R_SUCCEED();
}

} // namespace

void StartSendingByCable(const std::vector<Pick>& picks, const std::vector<PackedSave>& saves, const std::string& wait) {
    if (R_FAILED(title::Init())) {
        DeletePackedSaves();
        App::Notify("Could not read the installed games"_i18n);
        return;
    }

    auto ready = std::make_shared<Prepared>();
    App::Push<ProgressBox>(0, "Reading"_i18n, "", [picks, saves, ready](ProgressBox* pbox) -> Result {
        return Prepare(pbox, picks, saves, *ready);
    }, [ready, wait](Result rc) {
        if (R_FAILED(rc) || (ready->entries.empty() && ready->extras.empty())) {
            title::Exit();
            DeletePackedSaves();
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Failed to prepare NSP dump"_i18n);
            } else {
                App::Notify("No matching installed content to dump"_i18n);
            }
            return;
        }

        std::vector<fs::FsPath> paths;
        for (const auto& e : ready->entries) {
            paths.emplace_back(e.path);
        }
        if (!ready->extras.empty()) {
            paths.emplace_back(sphaira::games_transfer::EXTRAS_NAME);
        }

        dump::DumpLocation location{};
        location.entry = {dump::DumpLocationType_UsbS2S, 0};
        location.usb_stream = false;
        location.usb_wait = wait;
        dump::Dump(std::make_shared<CableSource>(ready->entries, ready->extras), location, paths, [](Result) {
            title::Exit();
            DeletePackedSaves();
        });
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

} // namespace sphaira::ui::menu::games_transfer
