#include "app.hpp"
#include "content_changes.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "fs_diag.hpp"
#include "path_util.hpp"
#include "ui/menus/homebrew.hpp"
#include "ui/menus/homebrew_internal.hpp"
#include "ui/menus/install_share.hpp"
#include "ui/sidebar.hpp"
#include "ui/error_box.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/forwarder_editor.hpp"
#include "nacp_util.hpp"
#include "owo.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "image.hpp"

#include <minIni.h>
#include <cstdio>
#include <optional>
#include <utility>
#include <algorithm>
#include <functional>

namespace sphaira::ui::menu::homebrew {

namespace {

constexpr const char* SEARCH_PATHS_INI_SECTION = "homebrew_paths";
constexpr const char* DEFAULT_SEARCH_PATH = "/switch";

auto NormalizeSearchPath(std::string_view path) -> std::optional<std::string> {
    const auto normalized = path::NormalizeAbsoluteSdPath(path);
    if (!normalized) {
        return std::nullopt;
    }
    if (*normalized == "/" || path::EqualsIC(*normalized, DEFAULT_SEARCH_PATH)) {
        return std::nullopt;
    }
    if (normalized->size() >= FS_MAX_PATH) {
        return std::nullopt;
    }
    return normalized;
}

auto LoadSearchPaths() -> std::vector<std::string> {
    std::vector<std::string> search_paths;

    ini_browse([](const mTCHAR *Section, const mTCHAR *Key, const mTCHAR *Value, void *UserData) -> int {
        if (Section && Value && path::EqualsIC(Section, SEARCH_PATHS_INI_SECTION)) {
            auto* paths = static_cast<std::vector<std::string>*>(UserData);
            const auto normalized = NormalizeSearchPath(Value);
            if (normalized) {
                const bool duplicate = std::any_of(paths->begin(), paths->end(), [&](const std::string& existing) {
                    return path::EqualsIC(existing, *normalized);
                });
                if (!duplicate) {
                    paths->push_back(*normalized);
                }
            }
        }
        return 1;
    }, &search_paths, App::CONFIG_PATH);

    return search_paths;
}

auto SaveSearchPaths(const std::vector<std::string>& search_paths) -> bool {
    if (!ini_puts(SEARCH_PATHS_INI_SECTION, nullptr, nullptr, App::CONFIG_PATH)) {
        return false;
    }

    char key[32];
    for (size_t i = 0; i < search_paths.size(); i++) {
        std::snprintf(key, sizeof(key), "path_%zu", i);
        if (!ini_puts(SEARCH_PATHS_INI_SECTION, key, search_paths[i].c_str(), App::CONFIG_PATH)) {
            return false;
        }
    }

    return true;
}

void AppendUniqueEntries(std::vector<NroEntry>& dest, std::vector<NroEntry>& src) {
    for (auto& entry : src) {
        bool duplicate = false;
        for (const auto& existing : dest) {
            if (path::EqualsIC(existing.path.s, entry.path.s)) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            dest.push_back(std::move(entry));
        }
    }
}

void FoldNroDir(fs::Fs* fs, const fs::FsPath& path, u32 depth, u64& hash) {
    fs::Dir d;
    if (R_FAILED(fs->OpenDirectory(path, FsDirOpenMode_ReadFiles | (depth ? u32{FsDirOpenMode_ReadDirs} : 0u), &d))) {
        return;
    }
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(d.ReadAll(entries))) {
        return;
    }
    for (const auto& e : entries) {
        if ('.' == e.name[0]) {
            continue;
        }
        fs::FsPath full;
        std::snprintf(full, sizeof(full), "%s/%s", path.s, e.name);
        if (e.type == FsDirEntryType_Dir) {
            FoldNroDir(fs, full, depth - 1, hash);
        } else if (path::EndsWithIC(e.name, ".nro")) {
            hash = path::FoldNroListing(hash, full.s, e.file_size);
        }
    }
}

} // namespace

auto FingerprintInstalledNros(const std::vector<std::string>& search_paths) -> u64 {
    fs::FsNativeSd fs;
    u64 hash = 0xcbf29ce484222325ULL;
    FoldNroDir(&fs, DEFAULT_SEARCH_PATH, 1, hash); // nro_scan reads /switch and one level of folders
    for (const auto& path : search_paths) {
        FoldNroDir(&fs, fs::FsPath{path}, 2, hash); // custom paths: nro_scan_depth(path, 2)
    }
    return hash;
}

// The file manager, MTP, FTP, HTTP or a launched app may change the folders without a signal: look every 5 s.
// The listing has its own thread: on this one it stops a page slide or a scroll for tens of ms.
void Menu::CheckFolders() {
    if (m_fp_job) {
        if (!m_fp_done) {
            return;
        }
        m_fp_job.reset();
        // a scan during the listing made its own fingerprint: this result is old then
        if (!m_entries.empty() && m_fp_base == m_scan_fp && (m_fp != m_scan_fp || ArrangementChanged())) {
            m_dirty = true;
        }
    }

    if (armGetSystemTick() < m_next_check || m_entries.empty()) {
        return;
    }
    m_next_check = armGetSystemTick() + armNsToTicks(5'000'000'000ULL);
    m_fp_base = m_scan_fp;
    m_fp_done = false;
    // the paths are read from the config file here: the thread must not hold that file
    m_fp_job = std::make_unique<utils::Async>([this, paths = LoadSearchPaths()]() {
        m_fp = FingerprintInstalledNros(paths);
        m_fp_done = true;
    });
    if (!m_fp_job->Started()) {
        m_fp_job.reset();
    }
}

auto ShouldSignalChange(std::string_view path, bool is_directory) -> bool {
    const auto search_paths = LoadSearchPaths();
    return path::PathAffectsHomebrew(path, search_paths, is_directory);
}

// The five below are what a computer did to the card (FTP, the web page, MTP), in any folder.
void NotifyFileCreated(std::string_view path) {
    NoteContentChange();
    if (ShouldSignalChange(path, false)) {
        SignalChange();
    }
}

void NotifyFileDeleted(std::string_view path) {
    NoteContentChange();
    fs_diag::AppChanged(path);
    if (ShouldSignalChange(path, false)) {
        SignalChange();
    }
}

void NotifyDirectoryCreated(std::string_view path) {
    NoteContentChange();
    if (ShouldSignalChange(path, true)) {
        SignalChange();
    }
}

void NotifyDirectoryDeleted(std::string_view path) {
    NoteContentChange();
    fs_diag::AppChanged(path);
    if (ShouldSignalChange(path, true)) {
        SignalChange();
    }
}

void NotifyRename(std::string_view old_path, std::string_view new_path, bool is_directory) {
    NoteContentChange();
    fs_diag::AppChanged(old_path, new_path);
    if (ShouldSignalChange(old_path, is_directory) || ShouldSignalChange(new_path, is_directory)) {
        SignalChange();
    }
}

void NotifyPathChanged(std::string_view path, bool is_directory) {
    NoteContentChange();
    if (ShouldSignalChange(path, is_directory)) {
        SignalChange();
    }
}


auto GetSearchPaths() -> std::vector<std::string> {
    return LoadSearchPaths();
}

auto ScanInstalledNros() -> std::vector<NroEntry> {
    std::vector<NroEntry> entries;
    nro_scan(DEFAULT_SEARCH_PATH, entries);

    for (const auto& path_str : LoadSearchPaths()) {
        const fs::FsPath path{path_str};
        if (!fs::DirExists(path)) {
            continue;
        }

        std::vector<NroEntry> custom_entries;
        if (R_SUCCEEDED(nro_scan_depth(path, custom_entries, 2))) {
            AppendUniqueEntries(entries, custom_entries);
        }
    }
    return entries;
}

auto GetShareableHomebrewRoots() -> std::vector<std::string> {
    std::vector<std::string> roots;
    auto add_unique = [&](const std::string& p) {
        if (p.empty()) {
            return;
        }
        for (const auto& existing : roots) {
            if (path::EqualsIC(existing, p)) {
                return;
            }
        }
        roots.push_back(p);
    };

    add_unique(DEFAULT_SEARCH_PATH);
    for (const auto& extra : LoadSearchPaths()) {
        add_unique(extra);
    }
    return roots;
}

auto IsSearchPath(const fs::FsPath& path) -> bool {
    const auto normalized = NormalizeSearchPath(path.s);
    if (!normalized) {
        return false;
    }

    const auto paths = LoadSearchPaths();
    return std::any_of(paths.begin(), paths.end(), [&](const std::string& existing) {
        return path::EqualsIC(existing, *normalized);
    });
}

auto AddSearchPath(const fs::FsPath& path) -> bool {
    const auto normalized = NormalizeSearchPath(path.s);
    if (!normalized) {
        return false;
    }

    const fs::FsPath norm_path{*normalized};
    if (!fs::DirExists(norm_path)) {
        return false;
    }

    auto paths = LoadSearchPaths();
    const bool duplicate = std::any_of(paths.begin(), paths.end(), [&](const std::string& existing) {
        return path::EqualsIC(existing, *normalized);
    });
    if (duplicate) {
        return false;
    }

    paths.push_back(*normalized);
    if (!SaveSearchPaths(paths)) {
        return false;
    }

    SignalChange();
    return true;
}

auto RemoveSearchPath(const fs::FsPath& path) -> bool {
    const auto normalized = NormalizeSearchPath(path.s);
    if (!normalized) {
        return false;
    }

    auto paths = LoadSearchPaths();
    const auto it = std::find_if(paths.begin(), paths.end(), [&](const std::string& existing) {
        return path::EqualsIC(existing, *normalized);
    });
    if (it == paths.end()) {
        return false;
    }

    paths.erase(it);
    if (!SaveSearchPaths(paths)) {
        return false;
    }

    SignalChange();
    return true;
}


void KeepPictures(std::vector<NroEntry>& from, std::vector<NroEntry>& to) {
    const auto vg = App::GetVg();
    for (auto& e : from) {
        const auto it = !e.image ? to.end() : std::ranges::find_if(to, [&e](const NroEntry& n) {
            return e.is_dir ? n.folder_id == e.folder_id && n.icon_size
                : n.path == e.path && n.size == e.size && n.timestamp.modified == e.timestamp.modified;
        });
        if (it != to.end() && !it->image) {
            std::swap(it->image, e.image);
        }
        FreeEntry(vg, e);
    }
}

void Menu::ScanHomebrew() {
    TimeStamp ts;
    auto old_entries = std::exchange(m_entries, {});
    auto old_folders = std::exchange(m_folders, {});
    FreeEntries();
    m_scan_fp = FingerprintInstalledNros(LoadSearchPaths()); // before the scan: a change during the scan shows at the next check
    m_entries = ScanInstalledNros();

    // Kefir no longer ships Kefir Updater: keep its tile, A shows the way to the Hub's own updater page.
    // Gone after that guide ran once or after "Remove" in its options.
    // Switch 2: no Kefir there, so no tile and no guide.
#ifdef __SWITCH2__
    constexpr bool updater_stub = false;
#else
    constexpr bool updater_stub = true;
#endif
    if (updater_stub && !m_updater_stub_hidden.Get() && std::ranges::none_of(m_entries, [](const auto& entry) {
        return IsKefirUpdaterEntry(entry);
    })) {
        NroEntry entry{};
        entry.path = KEFIR_UPDATER_STUB_PATH;
        std::strncpy(entry.nacp.lang.name, "Kefir Updater", sizeof(entry.nacp.lang.name) - 1);
        std::strncpy(entry.nacp.lang.author, "rashevskyv", sizeof(entry.nacp.lang.author) - 1);
        std::strncpy(entry.nacp.display_version, "Removed", sizeof(entry.nacp.display_version) - 1); // the stub's marker, never shown
        entry.is_tile = true;
        entry.icon_size = 1; // the icon is not loaded yet (LoadAppIcon reads it from the romfs)
        m_entries.emplace_back(entry);
    }
    m_tiles.AddRows(m_entries);
    KeepPictures(old_entries, m_entries);

    log_write("nros found: %zu time_taken: %.2f\n", m_entries.size(), ts.GetSecondsD());

    struct IniUser {
        std::vector<NroEntry>& entires;
        Hbini* ini{};
        std::string last_section{};
    } ini_user{ m_entries };

    ini_browse([](const mTCHAR *Section, const mTCHAR *Key, const mTCHAR *Value, void *UserData) -> int {
        auto user = static_cast<IniUser*>(UserData);

        if (user->last_section != Section) {
            user->last_section = Section;
            user->ini = nullptr;

            for (auto& e : user->entires) {
                if (e.path == Section) {
                    user->ini = &e.hbini;
                    break;
                }
            }
        }

        if (user->ini) {
            if (!strcmp(Key, "timestamp")) {
                user->ini->timestamp = ini_parse_getl(Value, 0);
            } else if (!strcmp(Key, "hidden")) {
                user->ini->hidden = ini_parse_getbool(Value, false);
            }
        }

        // log_write("found: %s %s %s\n", Section, Key, Value);
        return 1;
    }, &ini_user, App::PLAYLOG_PATH);

    // first tidy or new apps, from Update (homebrew_autosort.cpp); not over folders that could not be read
    m_sort_check = this->LoadFolders();
    this->BuildView();
    KeepPictures(old_folders, m_folders);
    this->Sort();
    if (!old_entries.empty()) {
        std::vector<Flight::Key> added; // a new app on the SD card fades in
        for (u32 i = 0; i < m_entries.size(); i++) {
            if (std::ranges::none_of(old_entries, [&](const NroEntry& e) { return e.path == m_entries[i].path; })) {
                added.push_back({false, i});
            }
        }
        m_flight.Appear(std::move(added));
    }
    SetIndex(0);
    m_dirty = false;
}


void Menu::Sort(bool stars) {
    if (IsStarEnabled()) {
        fs::FsNativeSd fs;
        for (auto& p : m_entries) {
            if (stars || !p.has_star.has_value()) {
                p.has_star = !p.is_tile && fs.FileExists(GenerateStarPath(p.path));
            }
        }
    }

    m_flight.Clear(); // the rows change their places

    // returns true if lhs should be before rhs
    const auto sort = m_sort.Get();
    const auto order = m_order.Get();

    const auto sorter = [this, sort, order](u32 _lhs, u32 _rhs) -> bool {
        const auto& lhs = Entry(_lhs);
        const auto& rhs = Entry(_rhs);

        // folders first, by name, whatever the sort
        if (lhs.is_dir || rhs.is_dir) {
            if (lhs.is_dir != rhs.is_dir) {
                return lhs.is_dir;
            }
            return strcasecmp(lhs.GetName(), rhs.GetName()) < 0;
        }

        const auto name_cmp = [order](const NroEntry& lhs, const NroEntry& rhs) -> bool {
            auto r = strcasecmp(lhs.GetName(), rhs.GetName());
            if (!r) {
                r = strcasecmp(lhs.GetAuthor(), rhs.GetAuthor());
                if (!r) {
                    r = strcasecmp(lhs.path, rhs.path);
                }
            }

            if (order == OrderType_Descending) {
                return r < 0;
            } else {
                return r > 0;
            }
        };

        switch (sort) {
            case SortType_UpdatedStar:
                if (lhs.has_star.value() && !rhs.has_star.value()) {
                    return true;
                } else if (!lhs.has_star.value() && rhs.has_star.value()) {
                    return false;
                }
                [[fallthrough]];
            case SortType_Updated: {
                auto lhs_timestamp = lhs.hbini.timestamp;
                auto rhs_timestamp = rhs.hbini.timestamp;
                if (lhs.timestamp.is_valid && lhs_timestamp < lhs.timestamp.modified) {
                    lhs_timestamp = lhs.timestamp.modified;
                }
                if (rhs.timestamp.is_valid && rhs_timestamp < rhs.timestamp.modified) {
                    rhs_timestamp = rhs.timestamp.modified;
                }

                if (lhs_timestamp == rhs_timestamp) {
                    return name_cmp(lhs, rhs);
                } else if (order == OrderType_Descending) {
                    return lhs_timestamp > rhs_timestamp;
                } else {
                    return lhs_timestamp < rhs_timestamp;
                }
            } break;

            case SortType_SizeStar:
                if (lhs.has_star.value() && !rhs.has_star.value()) {
                    return true;
                } else if (!lhs.has_star.value() && rhs.has_star.value()) {
                    return false;
                }
                [[fallthrough]];
            case SortType_Size: {
                if (lhs.size == rhs.size) {
                    return name_cmp(lhs, rhs);
                } else if (order == OrderType_Descending) {
                    return lhs.size > rhs.size;
                } else {
                    return lhs.size < rhs.size;
                }
            } break;

            case SortType_AlphabeticalStar:
                if (lhs.has_star.value() && !rhs.has_star.value()) {
                    return true;
                } else if (!lhs.has_star.value() && rhs.has_star.value()) {
                    return false;
                }
                [[fallthrough]];
            case SortType_Alphabetical: {
                return name_cmp(lhs, rhs);
            } break;
        }

        std::unreachable();
    };

    if (m_show_hidden.Get()) {
        m_entries_current = m_entries_index[Filter_All];
    } else {
        m_entries_current = m_entries_index[Filter_HideHidden];
    }

    std::sort(m_entries_current.begin(), m_entries_current.end(), sorter);
}


void Menu::HideUpdaterStub() {
    m_updater_stub_hidden.Set(true);
    SortAndFindLastFile(true);
}

void Menu::SortAndFindLastFile(bool scan) {
    fs::FsPath path;
    if (!m_entries_current.empty()) {
        path = GetEntry().path;
    }

    if (scan) {
        ScanHomebrew();
    } else {
        Sort();
    }
    SetIndex(0);

    if (path.empty()) {
        return;
    }

    s64 index = -1;
    for (u64 i = 0; i < m_entries_current.size(); i++) {
        if (path == GetEntry(i).path) {
            index = i;
            break;
        }
    }

    if (index >= 0) {
        m_list->SetYoff(0);
        m_list->EnsureVisible(index, m_entries_current.size());
        SetIndex(index);
    }
}


void Menu::FreeEntries() {
    auto vg = App::GetVg();
    m_flight.Clear(); // its icons are the entries' images
    DropBehind(); // ponytail: a new theme after a scan with a folder open makes the glass empty until the folder closes

    for (auto&p : m_entries) {
        FreeEntry(vg, p);
    }

    for (auto& p : m_folders) {
        FreeEntry(vg, p);
    }

    m_entries.clear();
    m_folders.clear();
    for (auto& e : m_entries_index) {
        e.clear();
    }
    m_selected_count = 0;
}


} // namespace sphaira::ui::menu::homebrew
