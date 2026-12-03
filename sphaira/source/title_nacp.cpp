#include "title_internal.hpp"
#include "title_info.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "ui/types.hpp"
#include "yati/nx/nca.hpp"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <vector>
#include <zlib.h>

namespace sphaira::title {

// also sets the status to error.
void FakeNacpEntry(ThreadResultData* e) {
    e->status = NacpLoadStatus::Error;
    // fake the nacp entry
    std::strcpy(e->lang.name, "Corrupted"); // literal, bounded
    std::strcpy(e->lang.author, "Corrupted"); // literal, bounded
}

// NACP format v2 (Nintendo FW 20.0+): titles section is zlib-deflated at offset 0x3215.
// Returns true and fills out_name/out_author if the new format is detected and decodes successfully.
bool TryParseNacpV2(const u8* raw_nacp, size_t raw_size, char* out_name, char* out_author) {
    constexpr size_t kOffset     = 0x3215;
    constexpr size_t kDecompSize = 0x6000;     // must be exact multiple of sizeof(NacpLanguageEntry)
    constexpr size_t kEntrySize  = sizeof(NacpLanguageEntry);
    constexpr size_t kEntryCount = kDecompSize / kEntrySize;
    static_assert(kEntryCount * kEntrySize == kDecompSize);

    // where the deflate stream starts and how long it is
    size_t in_offset = kOffset;
    size_t in_size = raw_size > kOffset ? raw_size - kOffset : 0;
#ifdef __SWITCH2__
    // TitlesDataFormat 1 (FW 21+): lang_data is {u16 buffer_size; u8 buffer[0x2FFE]} (libounce nacp.h).
    if (raw_size >= sizeof(NacpStruct)) {
        const auto* nacp = reinterpret_cast<const NacpStruct*>(raw_nacp);
        if (nacp->titles_data_format == 1) {
            in_offset = offsetof(NacpStruct, lang_data.compressed_data.buffer);
            in_size = std::min<size_t>(nacp->lang_data.compressed_data.buffer_size, sizeof(nacp->lang_data.compressed_data.buffer));
        }
    }
#endif
    if (!in_size) {
        return false;
    }

    // Decompress raw deflate stream (wbits = -15 means raw deflate, no zlib header)
    std::vector<u8> decompressed(kDecompSize);

    z_stream zs{};
    zs.next_in   = const_cast<Bytef*>(raw_nacp + in_offset);
    zs.avail_in  = static_cast<uInt>(in_size);
    zs.next_out  = decompressed.data();
    zs.avail_out = static_cast<uInt>(kDecompSize);

    if (inflateInit2(&zs, -15) != Z_OK) {
        return false;
    }
    const int ret = inflate(&zs, Z_FINISH);
    inflateEnd(&zs);

    if (ret != Z_STREAM_END && ret != Z_OK) {
        return false;
    }

    // Map SetLanguage -> language entry index (mirrors Goldleaf commit 54ba947)
    SetLanguage sys_lang = SetLanguage_ENUS;
    u64 languageCode = 0;
    if (R_SUCCEEDED(setGetSystemLanguage(&languageCode))) {
        setMakeLanguage(languageCode, &sys_lang);
    }

    auto GetIndex = [](SetLanguage lang) -> int {
        switch (lang) {
            case SetLanguage_ENUS:   return 0;
            case SetLanguage_ENGB:   return 1;
            case SetLanguage_JA:     return 2;
            case SetLanguage_FR:     return 3;
            case SetLanguage_DE:     return 4;
            case SetLanguage_IT:     return 5;
            case SetLanguage_ES:     return 6;
            case SetLanguage_ZHCN:   return 7;
            case SetLanguage_KO:     return 8;
            case SetLanguage_NL:     return 9;
            case SetLanguage_PT:     return 10;
            case SetLanguage_RU:     return 11;
            case SetLanguage_ZHTW:   return 12;
            case SetLanguage_FRCA:   return 13;
            case SetLanguage_ES419:  return 14;
            case SetLanguage_ZHHANS: return 15;
            default:                 return 0;
        }
    };

    const auto* entries = reinterpret_cast<const NacpLanguageEntry*>(decompressed.data());
    int idx = GetIndex(sys_lang);

    // If preferred language entry is empty, fall back to English
    if (idx >= (int)kEntryCount || entries[idx].name[0] == '\0') {
        idx = 0; // SetLanguage_ENUS
    }

    if (idx >= (int)kEntryCount || entries[idx].name[0] == '\0') {
        return false;
    }

    std::strncpy(out_name,   entries[idx].name,   sizeof(NacpLanguageEntry::name)   - 1);
    std::strncpy(out_author, entries[idx].author, sizeof(NacpLanguageEntry::author) - 1);
    out_name[sizeof(NacpLanguageEntry::name) - 1]   = '\0';
    out_author[sizeof(NacpLanguageEntry::author) - 1] = '\0';

    return out_name[0] != '\0';
}

#ifdef __SWITCH2__
namespace {

// Switch 2: there are no keys, so the console's own fs opens the Control NCA (the way KaiDump does).
Result ReadFsFile(FsFileSystem& fs, const char* path, std::vector<u8>& out) {
    FsFile file;
    R_TRY(fsFsOpenFile(&fs, path, FsOpenMode_Read, &file));
    ON_SCOPE_EXIT(fsFileClose(&file));
    s64 size{};
    R_TRY(fsFileGetSize(&file, &size));
    out.resize(size);
    u64 read{};
    R_TRY(fsFileRead(&file, 0, out.data(), out.size(), FsReadOption_None, &read));
    out.resize(read);
    R_SUCCEED();
}

// the icon of the first language the title has, American English first.
void ReadFsIcon(FsFileSystem& fs, std::vector<u8>& icon) {
    if (R_SUCCEEDED(ReadFsFile(fs, "/icon_AmericanEnglish.dat", icon)) && !icon.empty()) return;
    FsDir dir;
    if (R_FAILED(fsFsOpenDirectory(&fs, "/", FsDirOpenMode_ReadFiles, &dir))) return;
    ON_SCOPE_EXIT(fsDirClose(&dir));
    std::vector<FsDirectoryEntry> entries(32);
    s64 total{};
    if (R_FAILED(fsDirRead(&dir, &total, entries.size(), entries.data()))) return;
    for (s64 i = 0; i < total; i++) {
        if (!std::strncmp(entries[i].name, "icon_", 5)) {
            char path[FS_MAX_PATH];
            std::snprintf(path, sizeof(path), "/%s", entries[i].name);
            if (R_SUCCEEDED(ReadFsFile(fs, path, icon)) && !icon.empty()) return;
        }
    }
}

// fsp-srv 206 (OpenDataStorageByPath), the path KaiDump uses when OpenFileSystemWithId is refused.
Result OpenDataStorageByPath(FsStorage* out, const char* path, u8 attributes) {
    const struct { u8 attributes; u8 pad[3]; u32 type; } in{attributes, {}, 3};
    char send_path[FS_MAX_PATH]{};
    std::snprintf(send_path, sizeof(send_path), "%s", path);
    auto fsp = fsGetServiceSession();
    return serviceDispatchIn(fsp, 206, in,
        .buffer_attrs = { SfBufferAttr_HipcPointer | SfBufferAttr_In },
        .buffers = { { send_path, sizeof(send_path) } },
        .out_num_objects = 1,
        .out_objects = &out->s,
    );
}

Result ReadRomfsControl(FsStorage storage, NacpStruct& nacp, std::vector<u8>& icon) {
    static Mutex mutex{};
    mutexLock(&mutex);
    ON_SCOPE_EXIT(mutexUnlock(&mutex));
    R_TRY(romfsMountFromStorage(storage, 0, "hubctl"));
    ON_SCOPE_EXIT(romfsUnmount("hubctl"));
    auto f = std::fopen("hubctl:/control.nacp", "rb");
    R_UNLESS(f, Result_GameEmptyMetaEntries);
    const auto read = std::fread(&nacp, 1, sizeof(nacp), f);
    std::fclose(f);
    R_UNLESS(read == sizeof(nacp), Result_GameEmptyMetaEntries);
    for (const char* name : {"hubctl:/icon_AmericanEnglish.dat", "hubctl:/icon_BritishEnglish.dat", "hubctl:/icon_Japanese.dat"}) {
        if (auto fi = std::fopen(name, "rb")) {
            std::fseek(fi, 0, SEEK_END);
            icon.resize(std::max(0L, std::ftell(fi)));
            std::fseek(fi, 0, SEEK_SET);
            icon.resize(std::fread(icon.data(), 1, icon.size(), fi));
            std::fclose(fi);
            if (!icon.empty()) break;
        }
    }
    R_SUCCEED();
}

Result LoadControlFs(u64 program_id, const fs::FsPath& path, u8 attr, NacpStruct& nacp, std::vector<u8>& icon) {
    FsFileSystem fs;
    Result rc = fsOpenFileSystemWithId(&fs, program_id, FsFileSystemType_ContentControl, path, static_cast<FsContentAttributes>(attr));
    if (R_SUCCEEDED(rc)) {
        ON_SCOPE_EXIT(fsFsClose(&fs));
        std::vector<u8> data;
        rc = ReadFsFile(fs, "/control.nacp", data);
        if (R_SUCCEEDED(rc) && data.size() >= sizeof(nacp)) {
            std::memcpy(&nacp, data.data(), sizeof(nacp));
            ReadFsIcon(fs, icon);
            log_write("\t\t[sw2 control] fs ok icon %zu\n", icon.size());
            R_SUCCEED();
        }
    }
    log_write("\t\t[sw2 control] fs rc 0x%X\n", rc);

    FsStorage storage;
    rc = OpenDataStorageByPath(&storage, path, attr);
    if (R_SUCCEEDED(rc)) {
        rc = ReadRomfsControl(storage, nacp, icon); // romfs owns the storage now
    }
    log_write("\t\t[sw2 control] storage rc 0x%X icon %zu\n", rc, icon.size());
    return rc;
}

} // namespace
#endif

Result LoadControlManual(u64 id, NacpStruct& nacp, ThreadResultData* data) {
    TimeStamp ts;

#ifdef __SWITCH2__
    // ns content status fails on Switch 2 (0x9B6EE202): ask ncm on each storage directly.
    Result rc = Result_GameEmptyMetaEntries;
    // every base and update of the game on each storage, as the Content tab lists them: the update has its
    // own control, so it also covers a card game with the card out. Its id is not always <id>|0x800 on Switch 2.
    MetaEntries metas;
    GetMetaEntries(id, metas, ContentFlag_Nacp);
    for (const auto& m : metas) {
        if (m.meta_type != NcmContentMetaType_Application && m.meta_type != NcmContentMetaType_Patch) continue;
        const auto storage = static_cast<NcmStorageId>(m.storageID);
        auto& db = GetNcmDb(storage);
        auto& cs = GetNcmCs(storage);
        NcmContentMetaKey key{};
        key.id = m.application_id; // the meta's own id (GetMetaEntries)
        key.version = m.version;
        key.type = m.meta_type;
        key.install_type = NcmContentInstallType_Full;
        NcmContentId content_id;
        rc = ncmContentMetaDatabaseGetContentIdByType(&db, &content_id, &key, NcmContentType_Control);
        log_write("\t\t[sw2 control] %016lX storage %u type %u ver %u control id rc 0x%X\n", id, storage, key.type, key.version, rc);
        if (R_FAILED(rc)) continue;
        // fs wants the content's own attributes: the All mask gives InvalidArgument (0x2EE202) there.
        u8 attr = 0;
        NcmContentInfo infos[16];
        s32 count = 0;
        if (R_SUCCEEDED(ncmContentMetaDatabaseListContentInfo(&db, &count, infos, 16, &key, 0))) {
            for (s32 i = 0; i < count; i++) {
                if (!std::memcmp(&infos[i].content_id, &content_id, sizeof(content_id))) {
                    attr = infos[i].attr & 0x0F;
                }
            }
        }
        // the program id is optional: the fs open below works without it (KaiDump passes none to cmd 206).
        u64 program_id = id;
        const Result prc = ncmContentStorageGetProgramId(&cs, &program_id, &content_id, static_cast<FsContentAttributes>(attr));
        fs::FsPath path;
        rc = ncmContentStorageGetPath(&cs, path.s, sizeof(path), &content_id);
        log_write("\t\t[sw2 control] attr %u infos %d program id rc 0x%X path rc 0x%X %s\n", attr, count, prc, rc, R_SUCCEEDED(rc) ? path.s : "");
        if (R_FAILED(rc)) continue;
        if (R_SUCCEEDED(rc = LoadControlFs(program_id, path, attr, nacp, data->icon))) {
            log_write("\t\t[manual control] time taken: %.2fs %zums\n", ts.GetSecondsD(), ts.GetMs());
            R_SUCCEED();
        }
    }
    log_write("\t\t[sw2 control] %016lX failed rc 0x%X\n", id, rc);
    return rc;
#endif

    MetaEntries entries;
    R_TRY(GetMetaEntries(id, entries, ContentFlag_Nacp));
    R_UNLESS(!entries.empty(), Result_GameEmptyMetaEntries);

    u64 program_id;
    fs::FsPath path;
    R_TRY(GetControlPathFromStatus(entries.back(), &program_id, &path));
    R_TRY(nca::ParseControl(path, program_id, &nacp, sizeof(nacp), &data->icon));

    log_write("\t\t[manual control] time taken: %.2fs %zums\n", ts.GetSecondsD(), ts.GetMs());
    R_SUCCEED();
}

Result LoadNacp(u64 app_id, NacpStruct& out) {
    ThreadResultData scratch{};
    return LoadControlManual(app_id, out, &scratch);
}

} // namespace sphaira::title
