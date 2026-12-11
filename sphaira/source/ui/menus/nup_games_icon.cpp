// Switch 2 NUP tab: the icon of a Switch 1 dump (NSP / NSZ / XCI), read from its Control NCA.
// The NCA is decrypted in software with the keys of /switch/prod.keys. A 7-Zip split dump has no icon.

#include "ui/menus/nup_games_internal.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "utils/devoptab_buffered.hpp"
#include "utils/devoptab_romfs.hpp"
#include "utils/utils.hpp"
#include "yati/container/nsp.hpp"
#include "yati/container/xci.hpp"
#include "yati/nx/crypto.hpp"
#include "yati/nx/es.hpp"
#include "yati/nx/keys.hpp"
#include "yati/nx/nca.hpp"
#include "yati/source/file.hpp"

#include <algorithm>
#include <strings.h>

namespace sphaira::ui::menu::nup_games {
namespace {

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

Result ReadIcon(const std::string& path, std::vector<u8>& icon) {
    keys::Keys keys;
    R_TRY(keys::parse_keys_file(keys));

    fs::FsNativeSd sd;
    const auto file = std::make_shared<yati::source::File>(&sd, fs::FsPath{path});
    R_TRY(file->GetOpenResult());
    yati::container::Collections files;
    if (path.size() > 4 && !strcasecmp(path.c_str() + path.size() - 4, ".xci")) {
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

        for (const auto* language : {"AmericanEnglish", "BritishEnglish", "Japanese", "French", "German", "Spanish",
                "LatinAmericanSpanish", "CanadianFrench", "Italian", "Dutch", "Portuguese", "BrazilianPortuguese",
                "Russian", "Korean", "TraditionalChinese", "SimplifiedChinese"}) {
            devoptab::romfs::FileEntry entry;
            if (devoptab::romfs::find_file(romfs, "/icon_" + std::string{language} + ".dat", entry) && entry.size && entry.size <= 0x100000) {
                icon.resize(entry.size);
                return reader.Read2(icon.data(), entry.offset, icon.size());
            }
        }
        break;
    }
    R_THROW(0x1);
}

} // namespace

auto ReadSwitch1Icon(const std::string& path) -> std::vector<u8> {
    std::vector<u8> icon;
    if (const auto rc = ReadIcon(path, icon); R_FAILED(rc)) {
        log_write("[NUP] no icon in %s: 0x%X\n", path.c_str(), rc);
        return {};
    }
    return icon;
}

} // namespace sphaira::ui::menu::nup_games
