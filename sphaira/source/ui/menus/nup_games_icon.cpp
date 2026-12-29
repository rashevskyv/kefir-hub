// Switch 2 NUP tab: the icon and the NACP of a Switch 1 dump (NSP / NSZ / XCI), read from its Control NCA.
// The NCA is decrypted in software with the keys of /switch/prod.keys.

#include "ui/menus/nup_games_internal.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "nup_launch.hpp"
#include "utils/devoptab_buffered.hpp"
#include "utils/devoptab_romfs.hpp"
#include "utils/utils.hpp"
#include "yati/container/nsp.hpp"
#include "yati/container/xci.hpp"
#include "yati/nx/crypto.hpp"
#include "yati/nx/es.hpp"
#include "yati/nx/keys.hpp"
#include "yati/nx/nca.hpp"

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

// the first of `names` that the Control NCA of the dump has
Result ReadControlFile(const std::string& path, std::span<const char* const> names, std::vector<u8>& out) {
    keys::Keys keys;
    R_TRY(keys::parse_keys_file(keys));

    fs::FsNativeSd sd;
    fs::File first;
    s64 first_size{};
    R_TRY(sd.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &first));
    R_TRY(first.GetSize(&first_size));
    R_UNLESS(first_size >= 0, FsError_InvalidSize);
    const auto file = std::make_shared<SplitSource>(sd, path, first_size);
    yati::container::Collections files;
    if (nup_launch::Switch1IsXci(path)) {
        R_TRY(yati::container::Xci{file.get()}.GetCollections(files));
    } else {
        R_TRY(yati::container::Nsp{file.get()}.GetCollections(files));
    }

    for (const auto& f : files) {
        if (!f.name.ends_with(".nca") || f.name.ends_with(".cnmt.nca") || f.size < static_cast<s64>(sizeof(nca::Header))) {
            continue;
        }
        nca::Header header{};
        R_TRY(file->Read2(&header, f.offset, sizeof(header)));
        R_TRY(nca::DecryptHeader(&header, keys, header));
        if (header.content_type != nca::ContentType_Control) {
            continue;
        }

        keys::KeyEntry key;
        R_TRY(NcaKey(*file, files, header, keys, key));
        const auto part = std::make_shared<Part>(file, f.offset, f.size);
        nca::NcaReader reader{header, key.key, static_cast<u64>(f.size), std::make_shared<devoptab::common::LruBufferedData>(part, f.size)};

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
        break;
    }
    R_THROW(0x1);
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

} // namespace sphaira::ui::menu::nup_games
