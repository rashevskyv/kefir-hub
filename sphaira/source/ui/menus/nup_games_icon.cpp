// Switch 2 NUP tab: the icon, the NACP and the contents of a Switch 1 dump (NSP / NSZ / XCI), read from its
// Control and Meta NCAs. They are decrypted in software with the keys of /switch/prod.keys.

#include "ui/menus/nup_games_internal.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "nacp_util.hpp"
#include "nup_launch.hpp"
#include "remote_shop.hpp"
#include "utils/devoptab_buffered.hpp"
#include "utils/devoptab_romfs.hpp"
#include "utils/utils.hpp"
#include "yati/container/nsp.hpp"
#include "yati/container/xci.hpp"
#include "yati/nx/crypto.hpp"
#include "yati/nx/es.hpp"
#include "yati/nx/keys.hpp"
#include "yati/nx/nca.hpp"
#include "yati/nx/ncm.hpp"

#include <algorithm>
#include <span>
#include <strings.h>

namespace sphaira::ui::menu::nup_games {
namespace {

// Adapt the same numbered-file reader used for NUP previews to the container parsers.
struct SplitSource final : yati::source::Base {
    SplitSource(fs::FsNativeSd& sd, const std::string& path, s64 size) : m_reader{SplitReader(sd, path, size)} {}

    Result Read(void* buf, s64 off, s64 size, u64* bytes_read) override {
        *bytes_read = 0;
        R_UNLESS(off >= 0 && size >= 0, FsError_InvalidSize);
        R_UNLESS(m_reader.Read(static_cast<u64>(off), buf, static_cast<size_t>(size)), Result_StreamUnexpectedEof);
        *bytes_read = static_cast<u64>(size);
        R_SUCCEED();
    }

    Result GetSize(s64* out) override {
        *out = static_cast<s64>(m_reader.Size());
        R_SUCCEED();
    }

    nup_split::Reader m_reader;
};

// one file of the container, as a source of its own
struct Part final : yati::source::Base {
    Part(std::shared_ptr<yati::source::Base> whole, s64 at, s64 size) : m_whole{std::move(whole)}, m_at{at}, m_size{size} {}

    Result Read(void* buf, s64 off, s64 size, u64* bytes_read) override {
        return m_whole->Read(buf, m_at + off, std::max<s64>(0, std::min(size, m_size - off)), bytes_read);
    }

    std::shared_ptr<yati::source::Base> m_whole;
    const s64 m_at, m_size;
};

// the key of the NCA: from its ticket inside the dump, or from the key area in its header
Result NcaKey(yati::source::Base& file, const yati::container::Collections& files, const nca::Header& header, const keys::Keys& keys, keys::KeyEntry& out) {
    if (es::IsRightsIdValid(header.rights_id)) {
        const auto name = std::string{utils::hexIdToStr(header.rights_id).str} + ".tik";
        const auto tik = std::ranges::find_if(files, [&name](const auto& e) { return !strcasecmp(e.name.c_str(), name.c_str()); });
        R_UNLESS(tik != files.end() && tik->size > 0 && tik->size <= 0x1000, 0x1);
        std::vector<u8> ticket(tik->size);
        R_TRY(file.Read2(ticket.data(), tik->offset, ticket.size()));
        return es::GetTitleKeyDecrypted(ticket, header.rights_id, header.GetKeyGeneration(), keys, out);
    }
    keys::KeyEntry kek;
    R_TRY(keys.GetNcaKeyArea(&kek, header.GetKeyGeneration(), header.kaek_index));
    crypto::cryptoAes128(std::addressof(header.key_area[2]), out.key, kek.key, false);
    R_SUCCEED();
}

// one file of a dump: the NCAs and tickets inside it
struct Dump {
    std::shared_ptr<SplitSource> file;
    yati::container::Collections files;
};

Result OpenDump(fs::FsNativeSd& sd, const std::string& path, Dump& out) {
    fs::File first;
    s64 first_size{};
    R_TRY(sd.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &first));
    R_TRY(first.GetSize(&first_size));
    R_UNLESS(first_size >= 0, FsError_InvalidSize);
    out.file = std::make_shared<SplitSource>(sd, path, first_size);
    if (nup_launch::Switch1IsXci(path)) {
        return yati::container::Xci{out.file.get()}.GetCollections(out.files);
    }
    return yati::container::Nsp{out.file.get()}.GetCollections(out.files);
}

Result ReadHeader(const Dump& dump, const yati::container::CollectionEntry& f, const keys::Keys& keys, nca::Header& out) {
    R_UNLESS(f.size >= static_cast<s64>(sizeof(nca::Header)), FsError_InvalidSize);
    R_TRY(dump.file->Read2(&out, f.offset, sizeof(out)));
    return nca::DecryptHeader(&out, keys, out);
}

Result OpenNca(const Dump& dump, const yati::container::CollectionEntry& f, const nca::Header& header, const keys::Keys& keys, std::unique_ptr<nca::NcaReader>& out) {
    keys::KeyEntry key;
    R_TRY(NcaKey(*dump.file, dump.files, header, keys, key));
    const auto part = std::make_shared<Part>(dump.file, f.offset, f.size);
    out = std::make_unique<nca::NcaReader>(header, key.key, static_cast<u64>(f.size), std::make_shared<devoptab::common::LruBufferedData>(part, f.size));
    R_SUCCEED();
}

// the first of `names` in the romfs of a Control NCA
Result ReadRomfsFile(nca::NcaReader& reader, const nca::Header& header, std::span<const char* const> names, std::vector<u8>& out) {
    const auto offset = NCA_MEDIA_REAL(header.fs_table[0].media_start_offset)
        + header.fs_header[0].hash_data.integrity_meta_info.info_level_hash.levels[5].logical_offset;
    devoptab::romfs::RomfsCollection romfs;
    R_TRY(devoptab::romfs::LoadRomfsCollection(&reader, offset, romfs));

    for (const std::string name : names) {
        devoptab::romfs::FileEntry entry;
        if (devoptab::romfs::find_file(romfs, name, entry) && entry.size && entry.size <= 0x100000) {
            out.resize(entry.size);
            return reader.Read2(out.data(), entry.offset, out.size());
        }
    }
    R_THROW(0x1);
}

// the first of `names` that the Control NCA of the dump has
Result ReadControlFile(const std::string& path, std::span<const char* const> names, std::vector<u8>& out) {
    keys::Keys keys;
    R_TRY(keys::parse_keys_file(keys));
    fs::FsNativeSd sd;
    Dump dump;
    R_TRY(OpenDump(sd, path, dump));

    for (const auto& f : dump.files) {
        if (!f.name.ends_with(".nca") || f.name.ends_with(".cnmt.nca")) {
            continue;
        }
        nca::Header header{};
        R_TRY(ReadHeader(dump, f, keys, header));
        if (header.content_type != nca::ContentType_Control) {
            continue;
        }
        std::unique_ptr<nca::NcaReader> reader;
        R_TRY(OpenNca(dump, f, header, keys, reader));
        return ReadRomfsFile(*reader, header, names, out);
    }
    R_THROW(0x1);
}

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
        if (other == game.path || later_part || nup_launch::Switch1Dump(name) == nup_launch::Switch1::No) {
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
    return out;
}

} // namespace

auto ReadSwitch1Icon(const std::string& path) -> std::vector<u8> {
    static constexpr const char* NAMES[]{
        "/icon_AmericanEnglish.dat", "/icon_BritishEnglish.dat", "/icon_Japanese.dat", "/icon_French.dat",
        "/icon_German.dat", "/icon_Spanish.dat", "/icon_LatinAmericanSpanish.dat", "/icon_CanadianFrench.dat",
        "/icon_Italian.dat", "/icon_Dutch.dat", "/icon_Portuguese.dat", "/icon_BrazilianPortuguese.dat",
        "/icon_Russian.dat", "/icon_Korean.dat", "/icon_TraditionalChinese.dat", "/icon_SimplifiedChinese.dat",
    };
    std::vector<u8> icon;
    if (const auto rc = ReadControlFile(path, NAMES, icon); R_FAILED(rc)) {
        log_write("[NUP] no icon in %s: 0x%X\n", path.c_str(), rc);
        return {};
    }
    return icon;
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
    if (R_FAILED(keys::parse_keys_file(keys))) {
        return;
    }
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
