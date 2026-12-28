// What sd_name.cpp hands to libnx. The kernel sends FS_MAX_PATH bytes from the pointer, so all of them must belong to
// the path's buffer: a std::string behind a non-Latin name was shorter, and creating the folder of a theme by
// "trường-bùi" failed with 0xD401 (KH-DB3G2). The address sanitizer stops this test when a call reads past the buffer.
// FLAGS: -D__SWITCH__ -Itests/libnx_stub -fsanitize=address
// LINK: sphaira/source/sd_name.cpp
#include "sd_name.hpp"

#include <switch.h>

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

static FsFileSystem g_sd{{7, 1}};
static FsFileSystem g_save{{7, 2}};
static std::set<std::string> g_card; // what is on the card
static std::string g_from, g_to;     // the paths of the last call

// reads what the kernel would send
static auto Sent(const char* path) -> std::string {
    char message[FS_MAX_PATH];
    std::memcpy(message, path, sizeof(message));
    assert(std::memchr(message, 0, sizeof(message)));
    return message;
}

FsFileSystem* fsdevGetDeviceFileSystem(const char*) { return &g_sd; }

extern "C" {

Result __real_fsOpenSdCardFileSystem(FsFileSystem* out) { *out = g_sd; return 0; }
void __real_fsFsClose(FsFileSystem*) {}
Result __real_fsFsGetEntryType(FsFileSystem*, const char* path, FsDirEntryType* out) {
    g_from = Sent(path);
    *out = FsDirEntryType_Dir;
    return g_card.contains(g_from) ? 0 : 0x202;
}

#define ONE(name, ...) Result __real_##name(FsFileSystem*, const char* path __VA_OPT__(,) __VA_ARGS__) { g_from = Sent(path); return 0; }
ONE(fsFsCreateFile, s64, u32)
ONE(fsFsDeleteFile)
ONE(fsFsCreateDirectory)
ONE(fsFsDeleteDirectory)
ONE(fsFsDeleteDirectoryRecursively)
ONE(fsFsCleanDirectoryRecursively)
ONE(fsFsGetFileTimeStampRaw, FsTimeStampRaw*)
ONE(fsFsSetConcatenationFileAttribute)
ONE(fsFsOpenFile, u32, FsFile*)
ONE(fsFsOpenDirectory, u32, FsDir*)

#define TWO(name) Result __real_##name(FsFileSystem*, const char* path, const char* to) { g_from = Sent(path); g_to = Sent(to); return 0; }
TWO(fsFsRenameFile)
TWO(fsFsRenameDirectory)

Result __wrap_fsOpenSdCardFileSystem(FsFileSystem* out);
Result __wrap_fsFsCreateDirectory(FsFileSystem* fs, const char* path);
Result __wrap_fsFsCreateFile(FsFileSystem* fs, const char* path, s64 size, u32 option);
Result __wrap_fsFsRenameFile(FsFileSystem* fs, const char* path, const char* to);

} // extern "C"

int main() {
    FsFileSystem sd;
    __wrap_fsOpenSdCardFileSystem(&sd);

    // every path comes from the heap, as short as its text
    __wrap_fsFsCreateDirectory(&sd, std::string{"/themes/sphaira/cat - By trường-bùi"}.c_str());
    assert(g_from == "/themes/sphaira/cat - By truong-bui");
    __wrap_fsFsCreateDirectory(&sd, std::string{"/themes/sphaira/a folder with a long name"}.c_str());
    assert(g_from == "/themes/sphaira/a folder with a long name");

    // a name that is on the card stays, and what is below it follows
    g_card = {"/themes/Тема з довгою назвою"};
    __wrap_fsFsRenameFile(&sd, std::string{"/themes/Тема з довгою назвою/новий файл"}.c_str(), std::string{"/themes/Інша тема з назвою"}.c_str());
    assert(g_from == "/themes/Тема з довгою назвою/novyi fail");
    assert(g_to == "/themes/Insha tema z nazvoiu");
    assert(sphaira::sd_name::OnCard("/themes/Тема з довгою назвою") == "/themes/Тема з довгою назвою");
    assert(sphaira::sd_name::OnCard("/themes/テーマ.nxtheme") == "/themes/u30c6u30fcu30de.nxtheme");

    // a save keeps its own names
    __wrap_fsFsCreateFile(&g_save, std::string{"/збереження гравця номер один"}.c_str(), 0, 0);
    assert(g_from == "/збереження гравця номер один");

    std::puts("sd_name_wrap: ok");
}
