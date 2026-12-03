#pragma once

// FsGameProxy: the MTP "Games" drive. Filesystem ops live in haze_game_proxy.cpp,
// the game scan and nsp caches in haze_game_proxy_catalog.cpp.

#include "haze/haze_internal.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "gamecard_watch.hpp"
#include "log.hpp"
#include "evman.hpp"
#include "i18n.hpp"
#include "title_info.hpp"
#include "title_export_name.hpp"
#include "title_nsp.hpp"
#include "mtp_games_path.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/progress_box.hpp"
#include <usbhsfs.h>
#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <functional>
#include <haze.h>
#ifdef __SWITCH2__
#include "sw2_dump.hpp"
#endif

namespace sphaira::haze {

struct FsGameProxy final : FsProxyBase {
    FsGameProxy(const char* name, const char* display_name) : FsProxyBase{name, display_name} {
        // holds the ncm storages (and the control loader) open for our
        // lifetime - every listing and every read goes through them.
        m_has_title = R_SUCCEEDED(title::Init());
        m_is_file_based_emummc = App::IsFileBaseEmummc();
        m_layout = static_cast<sphaira::mtp::GamesLayout>(App::GetMtpGamesLayout());
        m_names.merged = "Merged"_i18n;
        m_names.separate = "Separate"_i18n;
        m_names.forwarders = "Forwarders"_i18n;
        m_names.readme = "Readme.txt"_i18n;
        m_names.mods = "Mods"_i18n;
        m_names.install_sd = "Install to SD"_i18n;
        m_names.install_nand = "Install to NAND"_i18n;
        m_install_folders = INSTALL_FOLDERS && App::GetMtpInstallInGames();
        ScanGames();
        log_write("[MTP-GAMES] layout=%d scanned %zu games, %zu forwarders\n",
            static_cast<int>(m_layout), m_games.size(), m_forwarders.size());
    }

    ~FsGameProxy() {
        if (m_has_title) {
            title::Exit();
        }
    }

    Result GetTotalSpace(const char *path, s64 *out) override;
    Result GetFreeSpace(const char *path, s64 *out) override;
    Result GetEntryType(const char *path, FsDirEntryType *out_entry_type) override;

    // the drive is a view of installed content: deleting a game removes it (DeleteGame),
    // a game's mods folder is a real SD folder, a file dropped into "Install to SD/NAND"
    // streams to the installer; every other write is rejected.
    Result CreateFile(const char* path, s64 size, u32 option) override;
    Result DeleteFile(const char* path) override;
    Result RenameFile(const char *old_path, const char *new_path) override;
    Result CreateDirectory(const char* path) override;
    Result DeleteDirectoryRecursively(const char* path) override;
    Result RenameDirectory(const char *old_path, const char *new_path) override;
    Result SetFileSize(FsFile *file, s64 size) override;
    Result WriteFile(FsFile *file, s64 off, const void *buf, u64 write_size, u32 option) override;
    Result OpenFile(const char *path, u32 mode, FsFile *out_file) override;
    Result GetFileSize(FsFile *file, s64 *out_size) override;
    Result ReadFile(FsFile *file, s64 off, void *buf, u64 read_size, u32 option, u64 *out_bytes_read) override;
    void CloseFile(FsFile *file) override;
    Result OpenDirectory(const char *path, u32 mode, FsDir *out_dir) override;
    Result ReadDirectory(FsDir *d, s64 *out_total_entries, size_t max_entries, FsDirectoryEntry *buf) override;
    Result GetDirectoryEntryCount(FsDir *d, s64 *out_count) override;
    void CloseDirectory(FsDir *d) override;

    // ncm reads are not safe to issue concurrently, one reader thread only.
    bool MultiThreadTransfer(s64 size, bool read) override;

private:
    // how many games keep their built nsp headers around.
    static constexpr size_t CACHE_MAX = 8;

    struct GameRec {
        u64 app_id{};
        // display name as it comes from the control data, may be empty.
        std::string name{};
    };

    // every installed component of one game, plus the directory listing that
    // describes them.
    struct GameNsp {
        u64 app_id{};
        std::vector<title::NspEntry> entries{};
        std::vector<FsDirectoryEntry> listing{};
#ifdef __SWITCH2__
        // a .nup in Merged (listing[0]): served from the NUP hash cache, opened on the first read.
        bool is_nup{};
        std::shared_ptr<sw2dump::NupFile> nup{};
#endif
    };

    // open handles hold their own reference, so a cache flush never pulls the
    // nsp out from under a transfer in progress. `info` is a virtual readme.
    struct FileHandle {
        std::shared_ptr<GameNsp> nsp{};
        size_t index{};
        std::string info{};
        // a real file in the game's mods folder on the SD card.
        fs::File sd{};
        bool is_sd{};
        // a file being dropped into an install folder; nothing is stored.
        bool install{};
        // a non-game file inside a folder dropped there: accepted and discarded.
        bool skip{};
        u32 mode{};
        s64 install_size{};
        std::string install_name{};
    };

    struct DirHandle {
        std::vector<FsDirectoryEntry> entries{};
        s64 index{};
    };

    // one folder per installed title. archived titles (a record with no
    // content) are skipped - there would be nothing to dump.
    void ScanGames();
    // a game card put in or taken out since the last listing: reopen the card and scan again.
    void RescanIfCardChanged();
    Result GetNsp(const std::string& game, std::shared_ptr<GameNsp>& out);
    Result BuildMergedCacheIfNeeded();
    Result FindMergedFile(const std::string& filename, std::shared_ptr<GameNsp>& nsp, size_t& index);
    Result BuildForwarderCacheIfNeeded();
    Result FindForwarderFile(const std::string& filename, std::shared_ptr<GameNsp>& nsp, size_t& index);
    Result FindFile(const std::string& game, const std::string& file, std::shared_ptr<GameNsp>& nsp, size_t& index);
    auto Parse(const char* path) const -> sphaira::mtp::ParsedPath;
    auto InfoText(std::string_view which) const -> std::string;
    auto InfoDirEntry(std::string_view which) const -> FsDirectoryEntry;
    // <game>/Mods/<sub> -> /atmosphere/contents/<tid>/<sub> on the SD card.
    Result ModsSdPath(const sphaira::mtp::ParsedPath& pp, fs::FsPath& out) const;
    // same, for an item inside a mods folder; anything else is not writable.
    Result ModsSdItem(const char* path, fs::FsPath& out) const;
    // deleting a game's file (Merged, Forwarders) or folder (Separate) removes the game
    // from the console like the Games menu does (saves stay), then drops it from the drive.
    Result DeleteGame(u64 app_id);
    // deleting one nsp in a Separate game folder removes only that component (base, update or dlc).
    Result DeleteComponent(const std::string& game, const std::shared_ptr<GameNsp>& nsp, size_t index);
    // builds the Merged nsp of one game into m_merged_cache; the caller holds m_cache_mutex.
    void AddMergedEntry(const std::string& dir_name, const GameRec& rec);
    // the install folders: Explorer creates the file, then opens it for writing. A dropped
    // folder works as on the Install drive (mtp::ClassifyInstallDrop): games install, a game's
    // mods folder goes to the SD card, other files are skipped.
    Result InstallEntryType(const sphaira::mtp::ParsedPath& pp, FsDirEntryType* out);
    Result InstallMkdir(const sphaira::mtp::ParsedPath& pp);
    Result InstallDelete(const sphaira::mtp::ParsedPath& pp);
    Result InstallCreate(const sphaira::mtp::ParsedPath& pp, s64 size);
    auto FindInstallEntry(const std::string& name) -> FsDirectoryEntry*;
    Result InstallOpen(const sphaira::mtp::ParsedPath& pp, u32 mode, FileHandle& h);
    Result InstallWrite(FileHandle& h, s64 off, const void* buf, u64 size);
    void InstallClose(FileHandle& h);
    // true when the build streams MTP files to the installer (the install folders exist).
    static constexpr bool INSTALL_FOLDERS = ENABLE_NETWORK_INSTALL;
    // Settings → MTP put the install folders here (off: the Install drive has them).
    bool m_install_folders{};

    // game folder name -> title. built once at registration; DeleteGame() erases
    // entries. forwarders live in m_forwarders.
    // ponytail: read without the lock on the haze command thread, which is also where
    // DeleteGame() runs; lock the readers if commands ever run on several threads.
    std::map<std::string, GameRec, CaseInsensitiveLess> m_games{};
    std::map<std::string, GameRec, CaseInsensitiveLess> m_forwarders{};

    // built on demand, see GetNsp().
    std::map<std::string, std::shared_ptr<GameNsp>, CaseInsensitiveLess> m_cache{};
    std::map<std::string, std::shared_ptr<GameNsp>, CaseInsensitiveLess> m_merged_cache{};
    std::map<std::string, std::shared_ptr<GameNsp>, CaseInsensitiveLess> m_forwarder_cache{};
    bool m_merged_built{false};
    bool m_forwarder_built{false};
    Mutex m_cache_mutex{};

    GameCardWatch m_card_watch{};
    bool m_has_title{};
    bool m_is_file_based_emummc{};
    sphaira::mtp::GamesLayout m_layout{sphaira::mtp::GamesLayout::Both};
    sphaira::mtp::GamesFolderNames m_names{};
    // backs the mods folders; open sd files keep a pointer to it.
    fs::FsNativeSd m_sd{};
    // the file last created in an install folder, so Explorer finds it after CreateFile.
    std::vector<FsDirectoryEntry> m_install_entries{};
    // folders created inside an install folder (path inside it), so the files in them can arrive.
    std::set<std::string, CaseInsensitiveLess> m_install_dirs{};
};

} // namespace sphaira::haze
