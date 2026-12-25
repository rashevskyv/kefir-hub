// Every path that goes to the SD card passes here: the linker sends libnx's fsFs* calls to these __wrap_ functions
// (-Wl,--wrap in sphaira/CMakeLists.txt), so zip extraction, MTP, FTP, web upload, downloads and stdio follow one rule.
// Save data, NAND and game file systems are left alone.
#include "sd_name.hpp"

#include <switch.h>

#include <algorithm>
#include <array>

namespace {

// every open file system of the SD card. The FTP server opens its own (ftpsrv utils.c), next to the one of libnx.
// ponytail: 8 slots, two are in use; one more would keep the console's own rule for names.
struct Card {
    Handle session;
    u32 object_id;
    bool used;

    // two objects of one service share the session: the object id tells the card from a save
    auto Is(const FsFileSystem* fs) const -> bool {
        return used && session == fs->s.session && object_id == fs->s.object_id;
    }
};
std::array<Card, 8> g_cards{};
Mutex g_cards_mutex{};

// one path for a libnx call. ASCII paths cost one scan; only a non-Latin name asks the card.
struct Path {
    Path(FsFileSystem* fs, const char* path);
    operator const char*() const { return m_path; }

    const char* m_path;
    std::string m_latin;
};

} // namespace

extern "C" {

#define SD_WRAP(name, ...) \
    Result __real_##name(FsFileSystem* fs, const char* path __VA_OPT__(,) __VA_ARGS__); \
    Result __wrap_##name(FsFileSystem* fs, const char* path __VA_OPT__(,) __VA_ARGS__)

Result __real_fsOpenSdCardFileSystem(FsFileSystem* out);
void __real_fsFsClose(FsFileSystem* fs);

Result __wrap_fsOpenSdCardFileSystem(FsFileSystem* out) {
    const auto rc = __real_fsOpenSdCardFileSystem(out);
    if (R_SUCCEEDED(rc)) {
        mutexLock(&g_cards_mutex);
        const auto slot = std::ranges::find(g_cards, false, &Card::used);
        if (slot != g_cards.end()) {
            *slot = {out->s.session, out->s.object_id, true};
        }
        mutexUnlock(&g_cards_mutex);
    }
    return rc;
}

void __wrap_fsFsClose(FsFileSystem* fs) {
    // the console gives the id to the next file system it opens
    mutexLock(&g_cards_mutex);
    for (auto& card : g_cards) {
        if (card.Is(fs)) {
            card.used = false;
        }
    }
    mutexUnlock(&g_cards_mutex);
    __real_fsFsClose(fs);
}

Result __real_fsFsGetEntryType(FsFileSystem* fs, const char* path, FsDirEntryType* out);

SD_WRAP(fsFsCreateFile, s64 size, u32 option) { return __real_fsFsCreateFile(fs, Path{fs, path}, size, option); }
SD_WRAP(fsFsDeleteFile) { return __real_fsFsDeleteFile(fs, Path{fs, path}); }
SD_WRAP(fsFsCreateDirectory) { return __real_fsFsCreateDirectory(fs, Path{fs, path}); }
SD_WRAP(fsFsDeleteDirectory) { return __real_fsFsDeleteDirectory(fs, Path{fs, path}); }
SD_WRAP(fsFsDeleteDirectoryRecursively) { return __real_fsFsDeleteDirectoryRecursively(fs, Path{fs, path}); }
SD_WRAP(fsFsCleanDirectoryRecursively) { return __real_fsFsCleanDirectoryRecursively(fs, Path{fs, path}); }
SD_WRAP(fsFsRenameFile, const char* to) { return __real_fsFsRenameFile(fs, Path{fs, path}, Path{fs, to}); }
SD_WRAP(fsFsRenameDirectory, const char* to) { return __real_fsFsRenameDirectory(fs, Path{fs, path}, Path{fs, to}); }
SD_WRAP(fsFsGetEntryType, FsDirEntryType* out) { return __real_fsFsGetEntryType(fs, Path{fs, path}, out); }
SD_WRAP(fsFsGetFileTimeStampRaw, FsTimeStampRaw* out) { return __real_fsFsGetFileTimeStampRaw(fs, Path{fs, path}, out); }
SD_WRAP(fsFsSetConcatenationFileAttribute) { return __real_fsFsSetConcatenationFileAttribute(fs, Path{fs, path}); }
SD_WRAP(fsFsOpenFile, u32 mode, FsFile* out) { return __real_fsFsOpenFile(fs, Path{fs, path}, mode, out); }
SD_WRAP(fsFsOpenDirectory, u32 mode, FsDir* out) { return __real_fsFsOpenDirectory(fs, Path{fs, path}, mode, out); }

#undef SD_WRAP

} // extern "C"

namespace {

Path::Path(FsFileSystem* fs, const char* path) : m_path{path} {
    if (!path || sphaira::sd_name::IsAscii(path)) {
        return;
    }
    mutexLock(&g_cards_mutex);
    const auto is_card = std::ranges::any_of(g_cards, [fs](const auto& card) { return card.Is(fs); });
    mutexUnlock(&g_cards_mutex);
    if (!is_card) {
        return;
    }
    m_latin = sphaira::sd_name::CardPath(path, [fs](const std::string& at) {
        FsDirEntryType type;
        return at.size() < FS_MAX_PATH && R_SUCCEEDED(__real_fsFsGetEntryType(fs, at.c_str(), &type));
    });
    if (m_latin.size() < FS_MAX_PATH) {
        m_path = m_latin.c_str();
    }
}

} // namespace
