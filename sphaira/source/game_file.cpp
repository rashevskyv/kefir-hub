#include "game_file.hpp"

#include "defines.hpp"
#include "log.hpp"
#include "nup_launch.hpp"
#include "nup_preview.hpp"
#include "utils/devoptab_buffered.hpp"
#include "utils/devoptab_romfs.hpp"
#include "utils/utils.hpp"
#include "yati/container/nsp.hpp"
#include "yati/container/xci.hpp"
#include "yati/nx/crypto.hpp"
#include "yati/nx/es.hpp"

#include <algorithm>
#include <strings.h>

namespace sphaira::game_file {
namespace {

// Adapt the same numbered-file reader used for NUP previews to the container parsers.
struct SplitSource final : yati::source::Base {
    SplitSource(fs::Fs& fs, const std::string& path, s64 size) : m_reader{SplitReader(fs, path, size)} {}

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

// the card, or a USB drive ("ums0:/...")
struct Drive {
    auto Of(const std::string& path) -> fs::Fs& {
        return path.find(':') == std::string::npos ? static_cast<fs::Fs&>(sd) : usb;
    }

    fs::FsNativeSd sd;
    fs::FsStdio usb;
};

// the icon a NUP carries in the open
auto ReadNupIcon(const std::string& path) -> std::vector<u8> {
    Drive drive;
    auto& fs = drive.Of(path);
    fs::File first;
    s64 size{};
    if (R_FAILED(fs.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &first)) || R_FAILED(first.GetSize(&size)) || size <= 0) {
        return {};
    }
    auto file = SplitReader(fs, path, size);
    const auto read = [&file](uint64_t at, void* out, size_t n) { return file.Read(at, out, n); };
    const auto info = nup_preview::Read(read, path.ends_with(".001") ? UINT64_MAX : static_cast<uint64_t>(size));
    std::vector<u8> icon(info.icon_size);
    return !icon.empty() && file.Read(info.icon_at, icon.data(), icon.size()) ? icon : std::vector<u8>{};
}

} // namespace

auto SplitReader(fs::Fs& fs, const std::string& path, s64 size) -> nup_split::Reader {
    const auto size_of = [&fs](const std::string& name, uint64_t& size_out) {
        fs::File f;
        s64 size{};
        if (R_FAILED(fs.OpenFile(fs::FsPath{name}, FsOpenMode_Read, &f)) || R_FAILED(f.GetSize(&size)) || size <= 0) return false;
        size_out = static_cast<uint64_t>(size);
        return true;
    };
    const auto read = [&fs](const std::string& name, uint64_t at, void* out, size_t n) {
        fs::File f;
        u64 got{};
        return R_SUCCEEDED(fs.OpenFile(fs::FsPath{name}, FsOpenMode_Read, &f)) &&
            R_SUCCEEDED(f.Read(static_cast<s64>(at), out, n, FsReadOption_None, &got)) && got == n;
    };
    return {path, static_cast<uint64_t>(size), size_of, read};
}

// Switch 2: every key from /switch/prod.keys. Switch 1: the header key from spl, as the installer does.
Result LoadKeys(keys::Keys& out) {
#ifdef __SWITCH2__
    return keys::parse_keys_file(out);
#else
    return keys::parse_keys(out, true);
#endif
}

Result OpenDump(fs::Fs& fs, const std::string& path, Dump& out) {
    fs::File first;
    s64 first_size{};
    R_TRY(fs.OpenFile(fs::FsPath{path}, FsOpenMode_Read, &first));
    R_TRY(first.GetSize(&first_size));
    R_UNLESS(first_size >= 0, FsError_InvalidSize);
    out.file = std::make_shared<SplitSource>(fs, path, first_size);
    const auto whole = nup_launch::Switch1Whole(path);
    if (whole.ends_with(".xci") || whole.ends_with(".xcz")) {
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

Result ReadControlFile(const std::string& path, std::span<const char* const> names, std::vector<u8>& out) {
    keys::Keys keys;
    R_TRY(LoadKeys(keys));
    Drive drive;
    Dump dump;
    R_TRY(OpenDump(drive.Of(path), path, dump));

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

auto ReadIcon(const std::string& path) -> std::vector<u8> {
    if (nup_launch::Switch1Whole(path).ends_with(".nup")) {
        return ReadNupIcon(path);
    }
    static constexpr const char* NAMES[]{
        "/icon_AmericanEnglish.dat", "/icon_BritishEnglish.dat", "/icon_Japanese.dat", "/icon_French.dat",
        "/icon_German.dat", "/icon_Spanish.dat", "/icon_LatinAmericanSpanish.dat", "/icon_CanadianFrench.dat",
        "/icon_Italian.dat", "/icon_Dutch.dat", "/icon_Portuguese.dat", "/icon_BrazilianPortuguese.dat",
        "/icon_Russian.dat", "/icon_Korean.dat", "/icon_TraditionalChinese.dat", "/icon_SimplifiedChinese.dat",
    };
    std::vector<u8> icon;
    if (const auto rc = ReadControlFile(path, NAMES, icon); R_FAILED(rc)) {
        log_write("[GAME] no icon in %s: 0x%X\n", path.c_str(), rc);
        return {};
    }
    return icon;
}

} // namespace sphaira::game_file
