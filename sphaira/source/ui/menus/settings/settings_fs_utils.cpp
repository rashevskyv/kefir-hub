#include "ui/menus/settings/settings_fs_utils.hpp"
#include "fs.hpp"
#include "fs_diag.hpp"
#include "log.hpp"
#include "safe_swap.hpp"
#include "utils/utils.hpp"
#include <minIni.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <algorithm>
#include <array>

namespace sphaira::ui::menu::settings::detail {

auto ReadTextFile(const std::string& path) -> std::string {
    std::ifstream file{path};
    if (!file) {
        return {};
    }
    return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

auto ReadLines(const std::string& path) -> std::vector<std::string> {
    std::vector<std::string> lines;
    std::ifstream file{path};
    for (std::string line; std::getline(file, line);) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.emplace_back(std::move(line));
    }
    return lines;
}

auto WriteTextFile(const std::string& path, const std::string& text) -> Result {
    R_TRY(EnsureParentDirectory(path));

    // written next to the target and swapped in: a cut leaves the old file whole (system_settings.ini
    // is read by Atmosphere at boot; a half file loses every setting after the cut)
    const auto next = path + safe_swap::NEW_SUFFIX;
    {
        std::ofstream file{next, std::ios::binary | std::ios::trunc};
        if (!file) {
            R_THROW(Result_FsUnknownStdioError);
        }

        file << text;
        file.close();
        if (!file) {
            DeletePath(next);
            R_THROW(Result_FsUnknownStdioError);
        }
    }

    if (!safe_swap::Swap(path, next, [](const std::string& p) { DeletePath(p); })) {
        const auto rc = fsdevGetLastResult();
        DeletePath(next);
        R_THROW(R_SUCCEEDED(rc) ? Result_FsUnknownStdioError : rc);
    }

    R_SUCCEED();
}

auto WriteLines(const std::string& path, const std::vector<std::string>& lines) -> Result {
    std::string text;
    for (const auto& line : lines) {
        text += line + '\n';
    }
    return WriteTextFile(path, text);
}

auto ExtractBracketName(const std::string& line) -> std::string {
    const auto trimmed = ::sphaira::utils::Trim(line);
    if (trimmed.size() < 3 || trimmed.front() != '[' || trimmed.back() != ']') {
        return {};
    }

    auto name = trimmed.substr(1, trimmed.size() - 2);
    if (!name.empty() && name.front() == '*') {
        name.erase(name.begin());
    }
    return ::sphaira::utils::Trim(name);
}

auto ExtractIniKey(const std::string& line) -> std::string {
    const auto trimmed = ::sphaira::utils::Trim(line);
    if (trimmed.empty() || trimmed.front() == ';' || trimmed.front() == '#') {
        return {};
    }

    const auto pos = trimmed.find_first_of("=:");
    if (pos == std::string::npos) {
        return {};
    }

    return ::sphaira::utils::Trim(trimmed.substr(0, pos));
}

auto StartsWith(const std::string& str, const char* prefix) -> bool {
    return str.rfind(prefix, 0) == 0;
}

auto SplitCommand(const std::string& line) -> std::vector<std::string> {
    std::vector<std::string> out;
    std::string current;
    char quote{};

    for (const auto ch : line) {
        if (quote) {
            if (ch == quote) {
                quote = 0;
            } else {
                current += ch;
            }
            continue;
        }

        if (ch == '\'' || ch == '"') {
            quote = ch;
        } else if (ch == ' ' || ch == '\t') {
            if (!current.empty()) {
                out.emplace_back(std::move(current));
                current.clear();
            }
        } else {
            current += ch;
        }
    }

    if (!current.empty()) {
        out.emplace_back(std::move(current));
    }
    return out;
}

auto ExtractJsonStringField(const std::string& json, const std::string& field) -> std::string {
    const auto key = "\"" + field + "\"";
    const auto key_pos = json.find(key);
    if (key_pos == std::string::npos) {
        return {};
    }

    const auto colon = json.find(':', key_pos + key.size());
    const auto first_quote = json.find('"', colon == std::string::npos ? key_pos : colon);
    if (first_quote == std::string::npos) {
        return {};
    }

    const auto second_quote = json.find('"', first_quote + 1);
    if (second_quote == std::string::npos) {
        return {};
    }

    return json.substr(first_quote + 1, second_quote - first_quote - 1);
}



auto ParentPath(const std::string& path) -> std::string {
    const auto pos = path.find_last_of('/');
    if (pos == std::string::npos || pos == 0) {
        return "/";
    }
    return path.substr(0, pos);
}

auto EnsureParentDirectory(const std::string& path) -> Result {
    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());
    R_TRY(fs.CreateDirectoryRecursively(ParentPath(path)));
    R_SUCCEED();
}

static bool SameFileContents(const std::string& a, const std::string& b) {
    FILE* fa = std::fopen(a.c_str(), "rb");
    FILE* fb = fa ? std::fopen(b.c_str(), "rb") : nullptr;
    bool same = fa && fb;
    std::array<char, 16 * 1024> ba{}, bb{};
    while (same) {
        const auto na = std::fread(ba.data(), 1, ba.size(), fa);
        const auto nb = std::fread(bb.data(), 1, bb.size(), fb);
        same = na == nb && !std::memcmp(ba.data(), bb.data(), na);
        if (!na) {
            break;
        }
    }
    if (fa) std::fclose(fa);
    if (fb) std::fclose(fb);
    return same;
}

auto CopyFileSimple(const std::string& src, const std::string& dst) -> Result {
    R_TRY(EnsureParentDirectory(dst));

    FILE* in = std::fopen(src.c_str(), "rb");
    if (!in) {
        R_THROW(fsdevGetLastResult());
    }

    FILE* out = std::fopen(dst.c_str(), "wb");
    if (!out) {
        const auto rc = fsdevGetLastResult();
        std::fclose(in);
        // The system keeps some files open (the romfs of a running applet, a shared font); such a file cannot
        // be rewritten, but when it already holds the same bytes the copy is done.
        if (rc == FsError_TargetLocked && SameFileContents(src, dst)) {
            R_SUCCEED();
        }
        fs::FsNativeSd fs;
        fs_diag::LogFailure("copy", "open for writing", &fs, dst, rc);
        R_THROW(rc);
    }

    std::array<char, 64 * 1024> buf{};
    while (const auto read = std::fread(buf.data(), 1, buf.size(), in)) {
        if (std::fwrite(buf.data(), 1, read, out) != read) {
            std::fclose(out);
            std::fclose(in);
            R_THROW(fsdevGetLastResult());
        }
    }

    std::fclose(out);
    std::fclose(in);
    R_SUCCEED();
}

auto DeletePath(const std::string& path) -> Result {
    // strip trailing slashes so the native fs calls get a canonical path.
    auto clean = path;
    while (clean.size() > 1 && clean.back() == '/') {
        clean.pop_back();
    }

    // deleting entries while iterating readdir() skips neighbouring entries
    // on fat32, leaving the directory non-empty (2002-0008). let the fs
    // service do the recursion server-side instead.
    if (fs::DirExists(clean)) {
        fs::FsNativeSd fs;
        R_TRY(fs.GetFsOpenResult());
        R_TRY(fs.DeleteDirectoryRecursively(clean));
    } else if (fs::FileExists(clean)) {
        fs::FsNativeSd fs;
        R_TRY(fs.GetFsOpenResult());
        R_TRY(fs.DeleteFile(clean));
    }

    R_SUCCEED();
}

auto CopyDirectoryContents(const std::string& src, const std::string& dst) -> Result {
    DIR* dir = opendir(src.c_str());
    if (!dir) {
        R_THROW(fsdevGetLastResult());
    }

    while (auto* ent = readdir(dir)) {
        if (!std::strcmp(ent->d_name, ".") || !std::strcmp(ent->d_name, "..")) {
            continue;
        }

        const auto src_path = src + "/" + ent->d_name;
        const auto dst_path = dst == "/" ? "/" + std::string{ent->d_name} : dst + "/" + ent->d_name;
        if (fs::DirExists(src_path)) {
            fs::FsNativeSd fs;
            R_TRY(fs.CreateDirectoryRecursively(dst_path));
            R_TRY(CopyDirectoryContents(src_path, dst_path));
        } else {
            R_TRY(CopyFileSimple(src_path, dst_path));
        }
    }
    closedir(dir);
    R_SUCCEED();
}

auto MovePath(const std::string& src, const std::string& dst) -> Result {
    // fs::FileExists() is false for directories, so both checks are needed
    // to keep the old stat()-based "path exists" semantics.
    if (!fs::FileExists(src) && !fs::DirExists(src)) {
        R_SUCCEED();
    }

    R_TRY(EnsureParentDirectory(dst));
    // the old target is renamed aside, not deleted first: a failed move leaves it as it was
    if (safe_swap::Swap(dst, src, [](const std::string& p) { DeletePath(p); })) {
        R_SUCCEED();
    }

    // rename failed (another device?): copy next to the target, then swap
    const auto next = dst + safe_swap::NEW_SUFFIX;
    R_TRY(DeletePath(next));
    if (fs::DirExists(src)) {
        fs::FsNativeSd fs;
        R_TRY(fs.CreateDirectoryRecursively(next));
        R_TRY(CopyDirectoryContents(src, next));
    } else {
        R_TRY(CopyFileSimple(src, next));
    }
    if (!safe_swap::Swap(dst, next, [](const std::string& p) { DeletePath(p); })) {
        const auto rc = fsdevGetLastResult();
        fs::FsNativeSd fs;
        fs_diag::LogFailure("move", "put in place", &fs, dst, rc);
        // a copy set aside earlier that cannot be deleted blocks the move (issue 64)
        if (const auto old = dst + safe_swap::OLD_SUFFIX; fs::FileExists(old) || fs::DirExists(old)) {
            fs_diag::LogFailure("move", "old copy still there, put in place", &fs, old, rc);
        }
        R_THROW(rc);
    }
    R_TRY(DeletePath(src));
    R_SUCCEED();
}

void SweepInterruptedFiles() {
    const auto discard = [](const std::string& p) { DeletePath(p); };
    std::size_t n = safe_swap::Sweep("/", 0, discard);
    n += safe_swap::Sweep("/switch", 2, discard);
    n += safe_swap::Sweep("/config", 3, discard);
#ifndef __SWITCH2__ // Switch 2: no hekate, no Atmosphère, no Kefir package
    n += safe_swap::Sweep("/bootloader", 3, discard);
    n += safe_swap::Sweep("/atmosphere/config", 1, discard); // system_settings.ini, written by WriteLines

    // the Kefir update unpacks to /kefir.new and swaps; a cut leaves the folder and the zip behind
    for (const char* leftover : {"/kefir.new", "/config/kefir-updater/atmo.zip"}) {
        if (fs::DirExists(leftover) || fs::FileExists(leftover)) {
            DeletePath(leftover);
            n++;
        }
    }
#endif
    if (n) {
        log_write("[SWEEP] cleaned %zu leftovers of an interrupted write\n", n);
    }
}

auto IniValueEquals(const char* path, const char* section, const char* key, const char* value) -> bool {
    char buf[64]{};
    return ini_gets(section, key, "", buf, sizeof(buf), path) && !std::strcmp(buf, value);
}

auto SetIniValue(const char* path, const char* section, const char* key, const char* value) -> Result {
    R_TRY(EnsureParentDirectory(path));
    if (!ini_puts(section, key, value, path)) {
        R_THROW(fsdevGetLastResult());
    }
    R_SUCCEED();
}

auto ReadIniRawValue(const std::string& path, const std::string& section, const std::string& key) -> std::string {
    const auto lines = ReadLines(path);
    bool in_section{};

    for (const auto& line : lines) {
        const auto section_name = ExtractBracketName(line);
        if (!section_name.empty()) {
            in_section = section_name == section;
            continue;
        }

        if (!in_section || ExtractIniKey(line) != key) {
            continue;
        }

        const auto pos = line.find_first_of("=:");
        if (pos == std::string::npos) {
            return {};
        }

        return ::sphaira::utils::Trim(line.substr(pos + 1));
    }

    return {};
}

auto SetIniRawValue(const std::string& path, const std::string& section, const std::string& key, const std::string& value) -> Result {
    auto lines = ReadLines(path);
    const auto new_line = key + " = " + value;

    auto section_begin = lines.end();
    auto section_end = lines.end();

    for (auto it = lines.begin(); it != lines.end(); ++it) {
        const auto section_name = ExtractBracketName(*it);
        if (section_name.empty()) {
            continue;
        }

        if (section_begin == lines.end()) {
            if (section_name == section) {
                section_begin = it;
            }
        } else {
            section_end = it;
            break;
        }
    }

    if (section_begin == lines.end()) {
        if (!lines.empty() && !::sphaira::utils::Trim(lines.back()).empty()) {
            lines.emplace_back();
        }
        lines.emplace_back("[" + section + "]");
        lines.emplace_back(new_line);
        return WriteLines(path, lines);
    }

    if (section_end == lines.end()) {
        section_end = lines.end();
    }

    for (auto it = std::next(section_begin); it != section_end; ++it) {
        if (ExtractIniKey(*it) == key) {
            *it = new_line;
            return WriteLines(path, lines);
        }
    }

    lines.insert(section_end, new_line);
    return WriteLines(path, lines);
}

} // namespace sphaira::ui::menu::settings::detail
