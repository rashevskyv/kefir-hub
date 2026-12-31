// Switch 2 NUP tab: the NACP and the contents of a Switch 1 dump (NSP / NSZ / XCI), read from its
// Control and Meta NCAs (game_file.hpp).

#include "ui/menus/nup_games_internal.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "game_file.hpp"
#include "log.hpp"
#include "nacp_util.hpp"
#include "nsz_unpack.hpp"
#include "nup_launch.hpp"
#include "remote_shop.hpp"
#include "utils/utils.hpp"
#include "yati/container/nsp.hpp"
#include "yati/nx/ncm.hpp"

#include <algorithm>
#include <strings.h>

namespace sphaira::ui::menu::nup_games {
namespace {

using namespace sphaira::game_file;

// display version and publisher of a base game or an update, from the Control NCA its meta names
void ReadControlInfo(const Dump& dump, const NcmContentId& id, const keys::Keys& keys, std::string& version, std::string& publisher) {
    const auto name = std::string{utils::hexIdToStr(id).str} + ".nca";
    const auto f = std::ranges::find_if(dump.files, [&name](const auto& e) { return !strcasecmp(e.name.c_str(), name.c_str()); });
    static constexpr const char* NAMES[]{"/control.nacp"};
    nca::Header header{};
    std::unique_ptr<nca::NcaReader> reader;
    std::vector<u8> data;
    if (f == dump.files.end() || R_FAILED(ReadHeader(dump, *f, keys, header)) || R_FAILED(OpenNca(dump, *f, header, keys, reader))
        || R_FAILED(ReadRomfsFile(*reader, header, NAMES, data)) || data.size() < sizeof(NacpStruct)) {
        return;
    }
    auto nacp = std::make_unique<NacpStruct>();
    std::memcpy(nacp.get(), data.data(), sizeof(NacpStruct));
    version.assign(nacp->display_version, strnlen(nacp->display_version, sizeof(nacp->display_version)));
    NacpLanguageEntry* lang{};
    if (nacp_util::EnsurePlainTitles(*nacp) && R_SUCCEEDED(nacpGetLanguageEntry(nacp.get(), &lang)) && lang && lang->author[0]) {
        publisher.assign(lang->author, strnlen(lang->author, sizeof(lang->author)));
    }
}

// the packages of one file that are of this game. A file without an id in its name takes the first one it holds.
Result ReadPackages(fs::FsNativeSd& sd, const std::string& path, const keys::Keys& keys, Game& game) {
    Dump dump;
    R_TRY(OpenDump(sd, path, dump));
    const auto file = path.substr(path.find_last_of('/') + 1);

    for (const auto& f : dump.files) {
        if (!f.name.ends_with(".cnmt.nca")) {
            continue;
        }
        // the meta NCA holds a PFS0 with the one .cnmt file
        nca::Header header{};
        R_TRY(ReadHeader(dump, f, keys, header));
        std::unique_ptr<nca::NcaReader> reader;
        R_TRY(OpenNca(dump, f, header, keys, reader));
        yati::container::Collections inner;
        R_TRY((yati::container::Nsp{reader.get()}.GetCollections(inner,
            header.fs_table[0].GetOffset() + header.fs_header[0].hash_data.hierarchical_sha256_data.pfs0_layer.offset)));
        R_UNLESS(!inner.empty(), 0x1);

        ncm::PackagedContentMeta meta{};
        R_TRY(reader->Read2(&meta, inner[0].offset, sizeof(meta)));
        const auto app = ncm::GetAppId(meta);
        if (!game.info.title_id) {
            game.info.title_id = app;
        }
        const u8 kind = meta.meta_type == NcmContentMetaType_Application ? 0 : meta.meta_type == NcmContentMetaType_Patch ? 1
            : meta.meta_type == NcmContentMetaType_AddOnContent ? 2 : meta.meta_type == NcmContentMetaType_DataPatch ? 3 : 0xFF;
        if (kind == 0xFF || app != game.info.title_id || std::ranges::any_of(game.info.parts, [&meta](const auto& p) {
                return p.id == meta.title_id && p.version == meta.title_version;
            })) {
            continue;
        }

        std::vector<NcmPackagedContentInfo> contents(meta.meta_header.content_count);
        if (!contents.empty()) {
            R_TRY(reader->Read2(contents.data(), inner[0].offset + sizeof(meta) + meta.meta_header.extended_header_size,
                contents.size() * sizeof(contents[0])));
        }
        nup_preview::Preview::Part part{kind, meta.title_id, meta.title_version};
        part.file = file;
        for (const auto& c : contents) {
            if (c.info.content_type == NcmContentType_DeltaFragment) {
                continue; // listed by an update, not in the file
            }
            u64 size{};
            ncmContentInfoSizeToU64(&c.info, &size);
            part.size += size;
            if (kind < 2 && c.info.content_type == NcmContentType_Control) {
                ReadControlInfo(dump, c.info.content_id, keys, part.display, game.info.publisher);
            }
        }
        game.info.parts.push_back(std::move(part));
    }
    R_SUCCEED();
}

// the game's file and the other dumps of the same game beside it (an update, DLC)
auto DumpsOfGame(fs::FsNativeSd& sd, const Game& game) -> std::vector<std::string> {
    std::vector<std::string> out{game.path};
    std::ranges::copy(game.extras, std::back_inserter(out)); // the list's: some are known by their ticket only
    const auto slash = game.path.find_last_of('/');
    fs::Dir d;
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(sd.OpenDirectory(fs::FsPath{slash ? game.path.substr(0, slash) : "/"}, FsDirOpenMode_ReadFiles, &d)) || R_FAILED(d.ReadAll(entries))) {
        return out;
    }
    for (const auto& e : entries) {
        const auto other = game.path.substr(0, slash + 1) + e.name;
        const std::string_view name{e.name};
        // the later parts of a split dump are read with its first one
        const bool later_part = name.size() > 4 && name[name.size() - 4] == '.'
            && std::all_of(name.end() - 3, name.end(), [](char c) { return c >= '0' && c <= '9'; }) && !name.ends_with(".001");
        if (std::ranges::find(out, other) != out.end() || later_part || nup_launch::Switch1Dump(name) == nup_launch::Switch1::No) {
            continue;
        }
        u64 id{};
        // "Game.nsp.update.nsp", as BreRun names an update, also beside a split "Game.nsp.001"
        if (nup_launch::FolderKey(other).starts_with(nup_launch::Switch1Whole(game.path) + ".")
            || (shop::ParseTitleId(other, id) ? nup_launch::Switch1SameFamily(game.info.title_id, id)
                : nup_launch::DisplayName(other) == nup_launch::DisplayName(game.path))) {
            out.push_back(other);
        }
    }
    // an NSZ kept beside the NSP made of it holds the same: read once
    const auto all = out;
    std::erase_if(out, [&all](const std::string& path) {
        return nup_launch::Switch1Whole(path).ends_with(".nsz") && std::ranges::find(all, nsz::NspPath(path)) != all.end();
    });
    return out;
}

} // namespace

auto ReadDumpId(const std::string& path) -> u64 {
    keys::Keys keys;
    fs::FsNativeSd sd;
    Game game;
    if (R_FAILED(LoadKeys(keys)) || R_FAILED(ReadPackages(sd, path, keys, game)) || game.info.parts.empty()) {
        return 0;
    }
    const auto base = std::ranges::find(game.info.parts, 0, &nup_preview::Preview::Part::kind);
    return base != game.info.parts.end() ? base->id : game.info.parts.front().id;
}

auto ReadNacp(const Game& game) -> std::vector<u8> {
    static constexpr const char* NAMES[]{"/control.nacp"};
    std::vector<u8> nacp;
    if (game.switch1) {
        if (const auto rc = ReadControlFile(game.path, NAMES, nacp); R_FAILED(rc)) {
            log_write("[NUP] no NACP in %s: 0x%X\n", game.path.c_str(), rc);
            return {};
        }
        return nacp;
    }
    fs::FsNativeSd sd;
    fs::File first;
    s64 first_size{};
    if (!game.info.nacp_size || R_FAILED(sd.OpenFile(fs::FsPath{game.path}, FsOpenMode_Read, &first)) || R_FAILED(first.GetSize(&first_size))) {
        return {};
    }
    nacp.resize(game.info.nacp_size);
    return SplitReader(sd, game.path, first_size).Read(game.info.nacp_at, nacp.data(), nacp.size()) ? nacp : std::vector<u8>{};
}

// ponytail: read when the card opens; many separate DLC files make it wait. Cache it if that shows.
void ReadSwitch1Content(Game& game) {
    keys::Keys keys;
    if (R_FAILED(LoadKeys(keys))) {
        return;
    }
    // the badges the list set from the files' names: counted again here from what the files hold
    game.info.has_base = game.info.has_update = false;
    game.info.dlc_count = 0;
    fs::FsNativeSd sd;
    game.info.parts.clear();
    // the game's own file first: it gives the game's id. The id in a name can be a DLC's, not the game's
    const auto named = game.info.title_id;
    game.info.title_id = 0;
    if (const auto rc = ReadPackages(sd, game.path, keys, game); R_FAILED(rc)) {
        log_write("[NUP] no contents in %s: 0x%X\n", game.path.c_str(), rc);
    }
    if (!game.info.title_id) {
        game.info.title_id = named;
    }
    for (const auto& path : DumpsOfGame(sd, game)) {
        if (path != game.path) {
            if (const auto rc = ReadPackages(sd, path, keys, game); R_FAILED(rc)) {
                log_write("[NUP] no contents in %s: 0x%X\n", path.c_str(), rc);
            }
        }
    }
    std::ranges::stable_sort(game.info.parts, [](const auto& a, const auto& b) {
        return a.kind != b.kind ? a.kind < b.kind : a.id != b.id ? a.id < b.id : a.version < b.version;
    });

    // what the card's header shows: the newest update names the version
    for (const auto& p : game.info.parts) {
        game.info.has_base = game.info.has_base || p.kind == 0;
        game.info.dlc_count += p.kind == 2;
        if (p.kind == 0 && game.info.version.empty()) {
            game.info.version = p.display;
        } else if (p.kind == 1 && p.version >= game.info.update_version) {
            game.info.has_update = true;
            game.info.update_version = p.version;
            if (!p.display.empty()) {
                game.info.version = p.display;
            }
        }
    }
}

} // namespace sphaira::ui::menu::nup_games
