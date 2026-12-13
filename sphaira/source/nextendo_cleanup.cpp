// Removal of what Nextendo left on the card. Rules: nextendo_hosts.hpp. Nothing goes without a yes, except the old
// browser check hosts line.
#include "nextendo_cleanup.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "nextendo_hosts.hpp"
#include "openpak_apply.hpp"
#include "option.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <mutex>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace sphaira::nextendo {

namespace {

using namespace ui::menu::settings::detail;

constexpr const char* HOSTS_EMU = "/atmosphere/hosts/emummc.txt";
constexpr const char* HOSTS_SYS = "/atmosphere/hosts/sysmmc.txt";
constexpr const char* HOSTS_DEFAULT = "/atmosphere/hosts/default.txt"; // dns_mitm reads it when emummc.txt is absent
constexpr const char* BACKUP_EMU = "/switch/prelude_hosts_backup/emummc.txt"; // same place Prelude uses
constexpr const char* BACKUP_SYS = "/switch/prelude_hosts_backup/sysmmc.txt";
constexpr const char* SETTINGS_INI = "/atmosphere/config/system_settings.ini";
constexpr const char* EXOSPHERE_INI = "/exosphere.ini";
constexpr const char* PATCH_ROOTS[] = {"atmosphere/exefs_patches/", "atmosphere/nro_patches/"};
constexpr const char* STASH = "/config/semistock/nextendo"; // where the Semi-stock package puts them
constexpr std::size_t MAX_HOSTS_SIZE = 64 * 1024; // a hosts file bigger than this is surely not ours
constexpr const char* OVERSIZED_HOSTS = "# oversized file, not ours\n"; // what ReadHosts says about such a file

struct HostsFile {
    const char* path;
    const char* backup; // where the user's own file went when Nextendo took its place
};
constexpr HostsFile HOSTS_FILES[] = {{HOSTS_EMU, BACKUP_EMU}, {HOSTS_SYS, BACKUP_SYS}, {HOSTS_DEFAULT, nullptr}};

// the last address the Hub learned from a release, kept in the config of older versions
option::OptionString g_ip_main{"nextendo", "server_ip", ""};
option::OptionString g_ip_nncs2{"nextendo", "server_ip_nncs2", ""};
std::mutex g_mutex;

auto ReadHosts(const char* path) -> std::optional<std::string> {
    if (!fs::FileExists(path)) {
        return std::nullopt;
    }
    auto text = ReadTextFile(path);
    if (text.size() > MAX_HOSTS_SIZE) {
        return std::string{OVERSIZED_HOSTS}; // reads as a user file, which is backed up before any write
    }
    return text;
}

auto WriteText(const char* path, const std::string& text) -> Result {
    R_TRY(EnsureParentDirectory(path));
    FILE* f = std::fopen(path, "wb");
    if (!f) {
        R_THROW(fsdevGetLastResult());
    }
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    const auto rc = fsdevGetLastResult();
    std::fclose(f);
    if (!ok) {
        R_THROW(R_SUCCEEDED(rc) ? MAKERESULT(Module_Libnx, LibnxError_IoError) : rc);
    }
    R_SUCCEED();
}

// An ini key as `value` text; writes only when it differs.
auto EnsureIni(const char* path, const char* section, const char* key, const char* value, bool& changed) -> Result {
    if (IniValueEquals(path, section, key, value)) {
        R_SUCCEED();
    }
    R_TRY(SetIniValue(path, section, key, value));
    changed = true;
    R_SUCCEED();
}

auto ListDir(const char* path) -> std::vector<std::string> {
    std::vector<std::string> names;
    if (auto* d = opendir(path)) {
        while (const auto* e = readdir(d)) {
            const std::string name = e->d_name;
            if (name != "." && name != "..") {
                names.push_back(name);
            }
        }
        closedir(d);
    }
    return names;
}

// nextendo_* folders on the card under one patch root.
auto OurFolders(const char* root) -> std::vector<std::string> {
    std::vector<std::string> out;
    for (auto& name : ListDir(("/" + std::string{root}).c_str())) {
        if (name.rfind(kPatchPrefix, 0) == 0) {
            out.push_back(std::move(name));
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

auto FileSizeIs(const std::string& path, unsigned size) -> bool {
    struct stat st{};
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode) && static_cast<unsigned>(st.st_size) == size;
}

// Live Nextendo patch files and browser certificates.
auto LivePaths() -> std::vector<std::string> {
    std::vector<std::string> out;
    for (const auto* root : PATCH_ROOTS) {
        for (const auto& name : OurFolders(root)) {
            out.push_back("/" + std::string{root} + name);
        }
    }
    for (const auto& f : kCertFiles) {
        if (const auto path = "/" + std::string{f.path}; FileSizeIs(path, f.size)) {
            out.push_back(path);
        }
    }
    return out;
}

// Nextendo files in the Semi-stock stash (the same layout below "atmosphere/"). The package makes that folder also
// when there is no Nextendo, so only nextendo_* folders and the certificates count.
auto StashLeftovers() -> std::vector<std::string> {
    constexpr std::size_t kLive = sizeof("atmosphere/") - 1;
    std::vector<std::string> out;
    for (const auto* root : PATCH_ROOTS) {
        const std::string dir = std::string{STASH} + "/" + (root + kLive);
        for (const auto& name : ListDir(dir.c_str())) {
            if (name.rfind(kPatchPrefix, 0) == 0) {
                out.push_back(dir + name);
            }
        }
    }
    for (const auto& f : kCertFiles) {
        if (const auto path = std::string{STASH} + "/" + (f.path + kLive); FileSizeIs(path, f.size)) {
            out.push_back(path);
        }
    }
    return out;
}

// Every address Nextendo used.
auto NextendoIps() -> std::vector<std::string> {
    std::vector<std::string> out{kServerIp, kServerIpNncs2};
    for (const auto& ip : {g_ip_main.Get(), g_ip_nncs2.Get()}) {
        if (!ip.empty()) {
            out.push_back(ip);
        }
    }
    return out;
}

auto IsNextendoHosts(const std::string& text) -> bool {
    return HasMark(text) || SplitServerLines(text, NextendoIps()).nextendo;
}

auto RestoreBackup(const char* hosts, const char* backup) -> Result {
    if (fs::FileExists(hosts) || !fs::FileExists(backup)) {
        R_SUCCEED();
    }
    R_TRY(CopyFileSimple(backup, hosts));
    R_TRY(DeletePath(backup));
    R_SUCCEED();
}

} // namespace

// The browser check is answered by Kefir's nim patch now. Drop the hosts line an older Kefir or Hub wrote for it
// (the dead Nextendo server, or GitHub Pages). A Nextendo file is left alone, and so is a file too big to rewrite.
auto DropBrowserCheckLine() -> Result {
    auto ips = NextendoIps();
    ips.emplace_back(kBrowserCheckIp);
    for (const auto& f : HOSTS_FILES) {
        const auto text = ReadHosts(f.path).value_or("");
        if (HasMark(text) || text == OVERSIZED_HOSTS) {
            continue;
        }
        const auto rest = WithoutBrowserCheckLine(text, ips);
        if (rest != text) {
            R_TRY(WriteText(f.path, rest));
            log_write("[nextendo] %s: old browser check line removed\n", f.path);
        }
    }
    R_SUCCEED();
}

auto HasLeftovers() -> bool {
    std::scoped_lock lock{g_mutex};
    for (const auto& f : HOSTS_FILES) {
        if (IsNextendoHosts(ReadHosts(f.path).value_or(""))) {
            return true;
        }
    }
    return !LivePaths().empty() || !StashLeftovers().empty();
}

auto RemoveLeftovers() -> Result {
    std::unique_lock lock{g_mutex};
    bool changed{};
    for (const auto& f : HOSTS_FILES) {
        const auto text = ReadHosts(f.path).value_or("");
        if (!IsNextendoHosts(text)) {
            continue;
        }
        // Nextendo switched the default blocks off and gave the emuMMC the real PRODINFO: undo that first
        R_TRY(EnsureIni(SETTINGS_INI, "atmosphere", "add_defaults_to_dns_hosts", "u8!0x1", changed));
        if (std::strcmp(f.path, HOSTS_SYS)) { // Semi-stock owns the sysMMC key
            R_TRY(EnsureIni(EXOSPHERE_INI, "exosphere", "blank_prodinfo_emummc", "1", changed));
        }
        if (HasMark(text)) {
            R_TRY(DeletePath(f.path));
            if (f.backup) {
                R_TRY(RestoreBackup(f.path, f.backup));
            }
        }
        log_write("[nextendo] %s: Nextendo removed\n", f.path);
    }
    // lines Nextendo left in a user's own file, a restored backup included
    for (const auto& f : HOSTS_FILES) {
        const auto text = ReadHosts(f.path).value_or("");
        if (!IsNextendoHosts(text)) {
            continue;
        }
        const auto rest = SplitServerLines(text, NextendoIps()).rest;
        if (HasMark(text) || rest.find_first_not_of(" \t\r\n") == std::string::npos) {
            R_TRY(DeletePath(f.path));
        } else {
            R_TRY(WriteText(f.path, rest));
        }
    }
    for (const auto& path : LivePaths()) {
        R_TRY(DeletePath(path));
        // the folders of a removed file, while they are empty
        for (auto d = ParentPath(path); d.size() > std::strlen("/atmosphere/contents/"); d = ParentPath(d)) {
            if (rmdir(d.c_str())) {
                break;
            }
        }
    }
    for (const auto& path : StashLeftovers()) {
        R_TRY(DeletePath(path));
    }
    R_TRY(DropBrowserCheckLine());
    fsdevCommitDevice("sdmc");
    log_write("[nextendo] leftovers removed\n");
    lock.unlock();
    // OpenPak, when it is on, puts back its own lines and keys that went with the old file
    R_TRY(openpak::Reconcile(changed));
    R_SUCCEED();
}

} // namespace sphaira::nextendo
