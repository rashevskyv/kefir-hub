#include "fs_diag.hpp"
#include "app.hpp"
#include "log.hpp"
#include "path_util.hpp"
#include "play_log.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <ctime>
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
    log_write_error("[FS] failed to create 0x%X%s: %s", rc, is_file ? " (a file is in its place one level up)" : "", path.s);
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

auto ListedButMissing(fs::Fs* fs, const fs::FsPath& path) -> bool {
    const std::string_view full = path.s;
    const auto slash = full.rfind('/');
    if (slash == full.npos || fs->FileExists(path) || fs->DirExists(path)) {
        return false;
    }
    fs::Dir dir;
    std::vector<FsDirectoryEntry> entries;
    return R_SUCCEEDED(fs->OpenDirectory(std::string{full.substr(0, slash ? slash : 1)}, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir)) &&
        R_SUCCEEDED(dir.ReadAll(entries)) && std::ranges::any_of(entries, [&](const auto& e) { return full.substr(slash + 1) == e.name; });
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
        return ListedButMissing(fs, path) ? "not there, but its folder lists it" : "not there";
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

// A lock can outlive the Hub: the last starts, exits and sleeps tell what ran before it (report 43).
// It names titles and the Album, not an .nro, and never a sysmodule. Once per run is enough for that.
void LogRecentPrograms() {
    static std::atomic_flag done;
    if (done.test_and_set()) {
        return;
    }
    log_write_error("[FS] console up: %llu min", static_cast<unsigned long long>(armTicksToNs(armGetSystemTick()) / 60'000'000'000ULL));

    if (const auto rc = pdmqryInitialize(); R_FAILED(rc)) {
        log_write_error("[FS] play log: 0x%X", rc);
        return;
    }
    ON_SCOPE_EXIT(pdmqryExit());

    s32 total{}, first{}, last{};
    if (const auto rc = pdmqryGetAvailablePlayEventRange(&total, &first, &last); R_FAILED(rc)) {
        log_write_error("[FS] play log: 0x%X", rc);
        return;
    }

    std::vector<PdmPlayEvent> batch(64);
    std::vector<std::pair<bool, std::string>> lines; // power state?, text
    for (s32 index = std::max(first, last - 511), count = 0; index <= last; index += count) {
        if (const auto rc = pdmqryQueryPlayEvent(index, batch.data(), batch.size(), &count); R_FAILED(rc) || count <= 0) {
            log_write_error("[FS] play log: 0x%X at %d of %d", rc, index, last);
            break;
        }
        for (s32 i = 0; i < count; i++) {
            const auto& e = batch[i];
            const auto& app = e.event_data.applet;
            const auto what = play_log::Describe(e.play_event_type, app.applet_id, app.event_type,
                app.program_id[0], app.program_id[1], e.event_data.power_state_change.value);
            if (what.empty()) {
                continue;
            }
            const std::time_t at = e.timestamp_user;
            struct tm tm{};
            localtime_r(&at, &tm);
            char when[16];
            std::strftime(when, sizeof(when), "%m-%d %H:%M", &tm);
            lines.emplace_back(e.play_event_type == PdmPlayEventType_PowerStateChange, std::string{when} + ' ' + what);
        }
    }
    // two limits: many sleeps must not push the programs out
    const auto powers = std::ranges::count_if(lines, [](const auto& l) { return l.first; });
    auto skip_power = std::max<long>(0, powers - 4);
    auto skip_program = std::max<long>(0, static_cast<long>(lines.size()) - powers - 12);
    for (const auto& [power, text] : lines) {
        if (auto& skip = power ? skip_power : skip_program; skip > 0) {
            skip--;
            continue;
        }
        log_write_error("[FS] before: %s", text.c_str());
    }
}

// A locked homebrew file that no program seems to hold: a PC copy can be marked Read-only, and no console
// call reads that attribute (reports 57 and 34). A rename that works proves that no program holds the file; a
// rename that fails proves nothing. Only .nro files and /switch: no file that the system manages is touched.
void LogRenameTest(fs::Fs* fs, const fs::FsPath& path) {
    const auto name = path.toString() + ".kh-probe";
    const auto homebrew = path::IsNroPath(path.s) || path::StartsWithIC(path.s, "/switch/");
    if (!homebrew || name.size() >= FS_MAX_PATH || !fs->FileExists(path)) {
        return;
    }
    const fs::FsPath probe{name};
    const auto there = fs->RenameFile(path, probe);
    // the names on the card decide, not the answer: a rename can work and still report a failed commit
    const auto moved = !fs->FileExists(path) && fs->FileExists(probe);
    const auto back = moved ? RetryLocked([&] { return fs->RenameFile(probe, path); }) : 0;
    log_write_error("[FS] rename test: 0x%X, back 0x%X%s", there, back,
        moved && !fs->FileExists(path) ? ", the file keeps the .kh-probe name" : "");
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
        // the user wants the file gone or replaced: a short rename is harmless (reports 43 and 57)
        if (const std::string_view name{job}; name == "delete" || name == "unzip") {
            LogRenameTest(fs, path);
        }
        LogRecentPrograms();
    }
}

auto ExplainLocked(const fs::FsPath& path, Result rc) -> Result {
    return rc == FsError_TargetLocked && path::IsHeldByModules(path.s) ? static_cast<Result>(Result_FsHeldByModules) : rc;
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
