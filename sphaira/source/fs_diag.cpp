#include "fs_diag.hpp"
#include "app.hpp"
#include "log.hpp"
#include "path_util.hpp"

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>
#include <sys/stat.h>

namespace sphaira::fs_diag {
namespace {

struct Open {
    const fs::File* file;
    std::string path;
    u32 mode;
};

// ponytail: a File that is copied and never closed leaves its line here, so the list has an upper limit
constexpr size_t MAX_OPEN = 64;
std::mutex g_mutex;
std::vector<Open> g_open;
std::string g_blocking_file; // under g_mutex

auto OpenInHub() -> std::string {
    std::string out;
    std::scoped_lock lock{g_mutex};
    for (const auto& e : g_open) {
        out += out.empty() ? "" : ", ";
        out += e.path + ((e.mode & FsOpenMode_Write) ? " (write)" : " (read)");
    }
    return out.empty() ? "none" : out;
}

} // namespace

auto ExplainMakeFolder(FsFileSystem* fs, const fs::FsPath& path, Result rc) -> Result {
    // "already exists" one level up is also the answer for a FILE with the folder's name
    fs::FsPath parent{path};
    if (auto slash = std::strrchr(parent.s, '/')) {
        *slash = '\0';
    }
    bool is_file{};
    if (fs) {
        FsDirEntryType type{};
        is_file = R_SUCCEEDED(fsFsGetEntryType(fs, parent, &type)) && type == FsDirEntryType_File;
    } else {
        struct stat st{};
        is_file = !stat(parent, &st) && S_ISREG(st.st_mode);
    }
    log_write_error("[FS] failed to create folder 0x%X%s: %s", rc, is_file ? " (a file is in its place one level up)" : "", path.s);
    if (!is_file) {
        return rc;
    }
    std::scoped_lock lock{g_mutex};
    g_blocking_file = parent.s;
    return Result_FsFileInFolderPath;
}

auto BlockingFile() -> std::string {
    std::scoped_lock lock{g_mutex};
    return g_blocking_file;
}

// the ids of the running programs that are not part of the system: sysmodules, a game, an applet
auto RunningPrograms() -> std::string {
    std::string out;
#ifndef __SWITCH2__ // kaiHEN: no pm:dmnt for the Hub
    u64 pids[0x80]{};
    s32 count{};
    if (R_FAILED(svcGetProcessList(&count, pids, std::size(pids))) || R_FAILED(pmdmntInitialize())) {
        return "?";
    }
    ON_SCOPE_EXIT(pmdmntExit());
    for (s32 i = 0; i < count; i++) {
        u64 id{};
        if (R_FAILED(pmdmntGetProgramId(&id, pids[i])) || (id >= 0x0100000000000000 && id < 0x0100000000001000)) {
            continue;
        }
        char text[24];
        std::snprintf(text, sizeof(text), "%s%016lX", out.empty() ? "" : " ", id);
        out += text;
    }
#endif
    return out;
}

namespace {

auto Describe(fs::Fs* fs, const fs::FsPath& path) -> std::string {
    char text[96];
    if (fs->DirExists(path)) {
        fs::Dir dir;
        std::vector<FsDirectoryEntry> entries;
        Result rc = fs->OpenDirectory(path, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir);
        if (R_SUCCEEDED(rc)) {
            rc = dir.ReadAll(entries);
        }
        std::snprintf(text, sizeof(text), "folder, %zu entries, list 0x%X", entries.size(), rc);
        std::string out = text;
        for (size_t i = 0; i < std::min<size_t>(entries.size(), 4); i++) {
            out += i ? ", " : ": ";
            out += entries[i].name;
        }
        return out;
    }
    if (!fs->FileExists(path)) {
        // a name the folder lists but cannot open points at a damaged card (issue 59)
        const std::string_view full = path.s;
        const auto slash = full.rfind('/');
        fs::Dir dir;
        std::vector<FsDirectoryEntry> entries;
        if (slash != full.npos && R_SUCCEEDED(fs->OpenDirectory(std::string{full.substr(0, slash ? slash : 1)}, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir)) &&
            R_SUCCEEDED(dir.ReadAll(entries)) && std::ranges::any_of(entries, [&](const auto& e) { return full.substr(slash + 1) == e.name; })) {
            return "not there, but its folder lists it";
        }
        return "not there";
    }
    // read refused: another program writes the file. Only write refused: another program reads it.
    s64 size = -1;
    Result read{}, write{};
    {
        fs::File f;
        if (R_SUCCEEDED(read = fs->OpenFile(path, FsOpenMode_Read, &f))) {
            f.GetSize(&size);
        }
    }
    {
        fs::File f;
        write = fs->OpenFile(path, FsOpenMode_Write, &f);
    }
    std::snprintf(text, sizeof(text), "file, %ld bytes, open read 0x%X write 0x%X", size, read, write);
    return text;
}

} // namespace

void Opened(const fs::File* file, const fs::FsPath& path, u32 mode) {
    std::scoped_lock lock{g_mutex};
    if (g_open.size() >= MAX_OPEN) {
        g_open.erase(g_open.begin());
    }
    g_open.push_back({file, path.s, mode});
}

void Closed(const fs::File* file) {
    std::scoped_lock lock{g_mutex};
    std::erase_if(g_open, [file](const Open& e) { return e.file == file; });
}

void LogFailure(const char* job, const char* step, fs::Fs* fs, const fs::FsPath& path, Result rc) {
    // a line holds 512 characters: the facts about the holders get their own lines
    log_write_error("[FS] %s: %s failed 0x%X: %s", job, step, rc, path.s);
    if (!fs || !fs->IsNative()) {
        return;
    }
    // the list first: Describe opens files of its own
    const auto open = rc == FsError_TargetLocked ? OpenInHub() : std::string{};
    log_write_error("[FS] now at this path: %s", Describe(fs, path).c_str());
    if (rc == FsError_TargetLocked) {
        log_write_error("[FS] open in the Hub: %s", open.c_str());
        log_write_error("[FS] this Hub: %s, other programs: %s", App::GetExePath().s, RunningPrograms().c_str());
    }
}

void LogMissing(const fs::FsPath& path) {
    fs::FsNativeSd fs;
    const std::string_view full = path.s;
    const auto slash = full.rfind('/');
    if (R_FAILED(fs.GetFsOpenResult()) || slash == full.npos) {
        return;
    }
    const std::string name{full.substr(slash + 1)};
    const fs::FsPath folder = slash ? std::string{full.substr(0, slash)} : std::string{"/"};
    log_write_error("[FS] missing: %s; %s: %s", name.c_str(), folder.s, Describe(&fs, folder).c_str());

    // the same name in /switch or in one of its folders: the app was moved, not deleted
    std::vector<fs::FsPath> places{"/switch"};
    fs::Dir dir;
    std::vector<FsDirectoryEntry> entries;
    if (R_SUCCEEDED(fs.OpenDirectory("/switch", FsDirOpenMode_ReadDirs, &dir)) && R_SUCCEEDED(dir.ReadAll(entries))) {
        for (const auto& e : entries) {
            places.push_back(fs::AppendPath("/switch", e.name));
        }
    }
    for (const auto& place : places) {
        if (const auto other = fs::AppendPath(place, name); fs.FileExists(other)) {
            log_write_error("[FS] the same name is here: %s", other.s);
        }
    }
}

void AppChanged(std::string_view path, std::string_view to) {
    constexpr std::string_view APPS = "/switch/";
    const bool app_folder = path.starts_with(APPS) && path.find('/', APPS.size()) == path.npos;
    if (!app_folder && !path::EndsWithIC(path, ".nro")) {
        return;
    }
    const std::string from{path}, where{to};
    if (where.empty()) {
        log_write_error("[APPS] the Hub deleted %s", from.c_str());
    } else {
        log_write_error("[APPS] the Hub moved %s to %s", from.c_str(), where.c_str());
    }
}

} // namespace sphaira::fs_diag
