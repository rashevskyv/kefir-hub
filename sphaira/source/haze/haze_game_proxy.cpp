#include "haze/haze_game_proxy_internal.hpp"
#include "mod_store.hpp"

namespace sphaira::haze {

Result FsGameProxy::GetTotalSpace(const char *path, s64 *out) {
    *out = 1024ULL * 1024ULL * 1024ULL * 256ULL;
    R_SUCCEED();
}

Result FsGameProxy::GetFreeSpace(const char *path, s64 *out) {
    // the mods folders live on the SD card.
    // ponytail: one value per drive, so Explorer checks a NAND install against SD space too;
    // the installer checks the real target itself.
    return m_sd.GetFreeSpace("/", out);
}

Result FsGameProxy::GetEntryType(const char *path, FsDirEntryType *out_entry_type) {
    const auto pp = Parse(path);

    switch (pp.kind) {
        case sphaira::mtp::PathKind::Root:
        case sphaira::mtp::PathKind::ModsRootDir:
        case sphaira::mtp::PathKind::MergedDir:
        case sphaira::mtp::PathKind::SeparateDir:
        case sphaira::mtp::PathKind::ForwardersDir:
            *out_entry_type = FsDirEntryType_Dir;
            R_SUCCEED();

        case sphaira::mtp::PathKind::SeparateGameDir: {
            R_UNLESS(m_games.count(pp.game), FsError_PathNotFound);
            *out_entry_type = FsDirEntryType_Dir;
            R_SUCCEED();
        }

        case sphaira::mtp::PathKind::InfoFile:
            *out_entry_type = FsDirEntryType_File;
            R_SUCCEED();

        case sphaira::mtp::PathKind::InstallDir:
            R_UNLESS(m_install_folders, FsError_PathNotFound);
            *out_entry_type = FsDirEntryType_Dir;
            R_SUCCEED();

        case sphaira::mtp::PathKind::InstallFile:
            return InstallEntryType(pp, out_entry_type);

        case sphaira::mtp::PathKind::ModsPath: {
            fs::FsPath sd_path;
            R_TRY(ModsSdPath(pp, sd_path));
            if (pp.filename.empty()) {
                // shown even before the folder exists on the SD card.
                *out_entry_type = FsDirEntryType_Dir;
                R_SUCCEED();
            }
            return m_sd.GetEntryType(sd_path, out_entry_type);
        }

        case sphaira::mtp::PathKind::MergedFile: {
            std::shared_ptr<GameNsp> nsp;
            size_t index{};
            R_TRY(FindMergedFile(pp.filename, nsp, index));
            *out_entry_type = FsDirEntryType_File;
            R_SUCCEED();
        }

        case sphaira::mtp::PathKind::ForwardersFile: {
            std::shared_ptr<GameNsp> nsp;
            size_t index{};
            R_TRY(FindForwarderFile(pp.filename, nsp, index));
            *out_entry_type = FsDirEntryType_File;
            R_SUCCEED();
        }

        case sphaira::mtp::PathKind::SeparateFile: {
            std::shared_ptr<GameNsp> nsp;
            size_t index{};
            R_TRY(FindFile(pp.game, pp.filename, nsp, index));
            *out_entry_type = FsDirEntryType_File;
            R_SUCCEED();
        }

        default:
            R_THROW(FsError_PathNotFound);
    }
}

Result FsGameProxy::CreateFile(const char* path, s64 size, u32 option) {
    if (const auto pp = Parse(path); pp.kind == sphaira::mtp::PathKind::InstallFile) {
        return InstallCreate(pp, size);
    }

    fs::FsPath sd_path;
    R_TRY(ModsSdItem(path, sd_path));
    R_TRY(m_sd.CreateDirectoryRecursivelyWithPath(sd_path));
    return m_sd.CreateFile(sd_path, size, option);
}

Result FsGameProxy::DeleteFile(const char* path) {
    const auto pp = Parse(path);
    if (pp.kind == sphaira::mtp::PathKind::MergedFile || pp.kind == sphaira::mtp::PathKind::ForwardersFile) {
        std::shared_ptr<GameNsp> nsp;
        size_t index{};
        if (pp.kind == sphaira::mtp::PathKind::MergedFile) {
            R_TRY(FindMergedFile(pp.filename, nsp, index));
        } else {
            R_TRY(FindForwarderFile(pp.filename, nsp, index));
        }
        return DeleteGame(nsp->app_id);
    }
    if (pp.kind == sphaira::mtp::PathKind::SeparateFile) {
        std::shared_ptr<GameNsp> nsp;
        size_t index{};
        R_TRY(FindFile(pp.game, pp.filename, nsp, index));
        return DeleteComponent(pp.game, nsp, index);
    }
    if (pp.kind == sphaira::mtp::PathKind::InstallFile) {
        return InstallDelete(pp);
    }

    fs::FsPath sd_path;
    R_TRY(ModsSdItem(path, sd_path));
    return m_sd.DeleteFile(sd_path);
}

Result FsGameProxy::RenameFile(const char *old_path, const char *new_path) {
    fs::FsPath sd_old, sd_new;
    R_TRY(ModsSdItem(old_path, sd_old));
    R_TRY(ModsSdItem(new_path, sd_new));
    return m_sd.RenameFile(sd_old, sd_new);
}

Result FsGameProxy::CreateDirectory(const char* path) {
    // the game's own mods folder too: Merged/Mods lists only games that have one.
    const auto pp = Parse(path);
    if (pp.kind == sphaira::mtp::PathKind::InstallFile) {
        return InstallMkdir(pp);
    }
    R_UNLESS(pp.kind == sphaira::mtp::PathKind::ModsPath, FsError_NotImplemented);
    fs::FsPath sd_path;
    R_TRY(ModsSdPath(pp, sd_path));
    R_UNLESS(!sphaira::mods::IsLocked(m_games.at(pp.game).app_id), FsError_TargetLocked);
    return m_sd.CreateDirectoryRecursively(sd_path);
}

Result FsGameProxy::DeleteDirectoryRecursively(const char* path) {
    if (const auto pp = Parse(path); pp.kind == sphaira::mtp::PathKind::SeparateGameDir) {
        const auto it = m_games.find(pp.game);
        R_UNLESS(it != m_games.end(), FsError_PathNotFound);
        return DeleteGame(it->second.app_id);
    }

    fs::FsPath sd_path;
    R_TRY(ModsSdItem(path, sd_path));
    return m_sd.DeleteDirectoryRecursively(sd_path);
}

Result FsGameProxy::RenameDirectory(const char *old_path, const char *new_path) {
    fs::FsPath sd_old, sd_new;
    R_TRY(ModsSdItem(old_path, sd_old));
    R_TRY(ModsSdItem(new_path, sd_new));
    return m_sd.RenameDirectory(sd_old, sd_new);
}

Result FsGameProxy::SetFileSize(FsFile *file, s64 size) {
    FileHandle* h;
    std::memcpy(&h, &file->s, sizeof(h));
    if (h->install) {
        h->install_size = size;
        R_SUCCEED();
    }
    if (h->skip) {
        R_SUCCEED();
    }
    R_UNLESS(h->is_sd, FsError_NotImplemented);
    return h->sd.SetSize(size);
}

Result FsGameProxy::WriteFile(FsFile *file, s64 off, const void *buf, u64 write_size, u32 option) {
    FileHandle* h;
    std::memcpy(&h, &file->s, sizeof(h));
    if (h->install) {
        return InstallWrite(*h, off, buf, write_size);
    }
    if (h->skip) {
        R_SUCCEED();
    }
    R_UNLESS(h->is_sd, FsError_NotImplemented);
    return h->sd.Write(off, buf, write_size, option);
}

Result FsGameProxy::OpenFile(const char *path, u32 mode, FsFile *out_file) {
    log_write("[MTP-GAMES] OpenFile(%s)\n", path);
    const auto pp = Parse(path);
    auto handle = std::make_unique<FileHandle>();

    if (pp.kind == sphaira::mtp::PathKind::ModsPath) {
        fs::FsPath sd_path;
        R_TRY(ModsSdPath(pp, sd_path));
        R_UNLESS(!pp.filename.empty(), FsError_PathNotFound);
        if (mode & (FsOpenMode_Write | FsOpenMode_Append)) {
            R_UNLESS(!sphaira::mods::IsLocked(m_games.at(pp.game).app_id), FsError_TargetLocked);
        }
        R_TRY(m_sd.OpenFile(sd_path, mode, &handle->sd));
        handle->is_sd = true;
        auto raw = handle.release();
        std::memcpy(&out_file->s, &raw, sizeof(raw));
        R_SUCCEED();
    }

    if (pp.kind == sphaira::mtp::PathKind::InstallFile) {
        R_TRY(InstallOpen(pp, mode, *handle));
        auto raw = handle.release();
        std::memcpy(&out_file->s, &raw, sizeof(raw));
        R_SUCCEED();
    }

    R_UNLESS(!(mode & (FsOpenMode_Write | FsOpenMode_Append)), FsError_NotImplemented);
    if (pp.kind == sphaira::mtp::PathKind::InfoFile) {
        handle->info = InfoText(pp.game);
    } else if (pp.kind == sphaira::mtp::PathKind::MergedFile) {
        R_TRY(FindMergedFile(pp.filename, handle->nsp, handle->index));
    } else if (pp.kind == sphaira::mtp::PathKind::ForwardersFile) {
        R_TRY(FindForwarderFile(pp.filename, handle->nsp, handle->index));
    } else if (pp.kind == sphaira::mtp::PathKind::SeparateFile) {
        R_TRY(FindFile(pp.game, pp.filename, handle->nsp, handle->index));
    } else {
        R_THROW(FsError_PathNotFound);
    }

    auto raw = handle.release();
    std::memcpy(&out_file->s, &raw, sizeof(raw));
    R_SUCCEED();
}

Result FsGameProxy::GetFileSize(FsFile *file, s64 *out_size) {
    FileHandle* h;
    std::memcpy(&h, &file->s, sizeof(h));
    if (h->is_sd) {
        return h->sd.GetSize(out_size);
    }
    if (h->install || h->skip) {
        *out_size = h->install_size;
        R_SUCCEED();
    }
    if (!h->info.empty()) {
        *out_size = static_cast<s64>(h->info.size());
        R_SUCCEED();
    }
#ifdef __SWITCH2__
    if (h->nsp->is_nup) {
        *out_size = h->nsp->listing[0].file_size;
        R_SUCCEED();
    }
#endif
    *out_size = h->nsp->entries[h->index].nsp_size;
    R_SUCCEED();
}

Result FsGameProxy::ReadFile(FsFile *file, s64 off, void *buf, u64 read_size, u32 option, u64 *out_bytes_read) {
    FileHandle* h;
    std::memcpy(&h, &file->s, sizeof(h));

    if (h->is_sd) {
        return h->sd.Read(off, buf, read_size, option, out_bytes_read);
    }
    R_UNLESS(!h->install && !h->skip, FsError_NotImplemented);
    if (!h->info.empty()) {
        *out_bytes_read = 0;
        if (off < 0 || off >= static_cast<s64>(h->info.size())) {
            R_SUCCEED();
        }
        const auto n = std::min<u64>(read_size, static_cast<u64>(h->info.size() - off));
        std::memcpy(buf, h->info.data() + off, n);
        *out_bytes_read = n;
        R_SUCCEED();
    }

#ifdef __SWITCH2__
    if (h->nsp->is_nup) {
        // one NupFile per game for the session: the drive opens and closes the file per request.
        std::shared_ptr<sw2dump::NupFile> nup;
        {
            SCOPED_MUTEX(&m_cache_mutex);
            if (!h->nsp->nup) {
                h->nsp->nup = sw2dump::OpenNup(h->nsp->app_id);
            }
            nup = h->nsp->nup;
        }
        R_UNLESS(nup, FsError_PathNotFound);
        return sw2dump::NupRead(*nup, off, buf, read_size, out_bytes_read);
    }
#endif
    const auto rc = h->nsp->entries[h->index].Read(buf, off, read_size, out_bytes_read);
    if (m_is_file_based_emummc) {
        svcSleepThread(2e+6); // 2ms, same throttle the sd card dump uses.
    }
    return rc;
}

void FsGameProxy::CloseFile(FsFile *file) {
    FileHandle* h;
    std::memcpy(&h, &file->s, sizeof(h));
    if (h->install) {
        InstallClose(*h);
    }
    delete h;
    std::memset(file, 0, sizeof(*file));
}

Result FsGameProxy::OpenDirectory(const char *path, u32 mode, FsDir *out_dir) {
    RescanIfCardChanged();
    const auto pp = Parse(path);
    auto handle = std::make_unique<DirHandle>();

    switch (pp.kind) {
        case sphaira::mtp::PathKind::Root: {
            if (m_layout == sphaira::mtp::GamesLayout::Compatible) {
                if (mode & FsDirOpenMode_ReadFiles) {
                    R_TRY(BuildMergedCacheIfNeeded());
                    SCOPED_MUTEX(&m_cache_mutex);
                    for (const auto& [name, nsp] : m_merged_cache) {
                        if (!nsp->listing.empty()) {
                            handle->entries.emplace_back(nsp->listing[0]);
                        }
                    }
                    handle->entries.emplace_back(InfoDirEntry(""));
                }
                if (mode & FsDirOpenMode_ReadDirs) {
#ifndef __SWITCH2__ // forwarders are NSP dumps only
                    handle->entries.emplace_back(MakeVirtualDirEntry(m_names.forwarders));
#endif
                    handle->entries.emplace_back(MakeVirtualDirEntry(m_names.mods));
                }
            } else if (m_layout == sphaira::mtp::GamesLayout::Separate) {
                if (mode & FsDirOpenMode_ReadDirs) {
                    for (const auto& [name, game] : m_games) {
                        handle->entries.emplace_back(MakeVirtualDirEntry(name));
                    }
                    handle->entries.emplace_back(MakeVirtualDirEntry(m_names.forwarders));
                }
                if (mode & FsDirOpenMode_ReadFiles) {
                    handle->entries.emplace_back(InfoDirEntry(""));
                }
            } else {
                if (mode & FsDirOpenMode_ReadDirs) {
                    handle->entries.emplace_back(MakeVirtualDirEntry(m_names.merged));
                    handle->entries.emplace_back(MakeVirtualDirEntry(m_names.separate));
                    handle->entries.emplace_back(MakeVirtualDirEntry(m_names.forwarders));
                }
                if (mode & FsDirOpenMode_ReadFiles) {
                    handle->entries.emplace_back(InfoDirEntry(""));
                }
            }
            if (m_install_folders && (mode & FsDirOpenMode_ReadDirs)) {
                handle->entries.emplace_back(MakeVirtualDirEntry(m_names.install_sd));
                handle->entries.emplace_back(MakeVirtualDirEntry(m_names.install_nand));
            }
            break;
        }

        case sphaira::mtp::PathKind::InstallDir:
            // empty: a dropped file is installed, never stored.
            R_UNLESS(m_install_folders, FsError_PathNotFound);
            break;

        case sphaira::mtp::PathKind::MergedDir: {
            if (mode & FsDirOpenMode_ReadFiles) {
                R_TRY(BuildMergedCacheIfNeeded());
                SCOPED_MUTEX(&m_cache_mutex);
                for (const auto& [name, nsp] : m_merged_cache) {
                    if (!nsp->listing.empty()) {
                        handle->entries.emplace_back(nsp->listing[0]);
                    }
                }
                handle->entries.emplace_back(InfoDirEntry("merged"));
            }
            if (mode & FsDirOpenMode_ReadDirs) {
                handle->entries.emplace_back(MakeVirtualDirEntry(m_names.mods));
            }
            break;
        }

        case sphaira::mtp::PathKind::ModsRootDir: {
            // only games with a /atmosphere/contents/<tid> folder: a copy to the PC
            // should not bring hundreds of empty folders.
            if (mode & FsDirOpenMode_ReadDirs) {
                for (const auto& [name, game] : m_games) {
                    if (m_sd.DirExists(title::GetContentsPath(game.app_id))) {
                        handle->entries.emplace_back(MakeVirtualDirEntry(name));
                    }
                }
            }
            break;
        }

        case sphaira::mtp::PathKind::ForwardersDir: {
            if (mode & FsDirOpenMode_ReadFiles) {
                R_TRY(BuildForwarderCacheIfNeeded());
                SCOPED_MUTEX(&m_cache_mutex);
                for (const auto& [name, nsp] : m_forwarder_cache) {
                    if (!nsp->listing.empty()) {
                        handle->entries.emplace_back(nsp->listing[0]);
                    }
                }
                handle->entries.emplace_back(InfoDirEntry("forwarders"));
            }
            break;
        }

        case sphaira::mtp::PathKind::SeparateDir: {
            if (mode & FsDirOpenMode_ReadDirs) {
                for (const auto& [name, game] : m_games) {
                    handle->entries.emplace_back(MakeVirtualDirEntry(name));
                }
            }
            if (mode & FsDirOpenMode_ReadFiles) {
                handle->entries.emplace_back(InfoDirEntry("separate"));
            }
            break;
        }

        case sphaira::mtp::PathKind::SeparateGameDir: {
            std::shared_ptr<GameNsp> nsp;
            R_TRY(GetNsp(pp.game, nsp));
            if (mode & FsDirOpenMode_ReadFiles) {
                handle->entries = nsp->listing;
            }
            if (mode & FsDirOpenMode_ReadDirs) {
                handle->entries.emplace_back(MakeVirtualDirEntry(m_names.mods));
            }
            break;
        }

        case sphaira::mtp::PathKind::ModsPath: {
            fs::FsPath sd_path;
            R_TRY(ModsSdPath(pp, sd_path));
            fs::Dir dir;
            if (const auto rc = m_sd.OpenDirectory(sd_path, mode, &dir); R_SUCCEEDED(rc)) {
                R_TRY(dir.ReadAll(handle->entries));
            } else if (!pp.filename.empty()) {
                return rc;
            }
            break;
        }

        default:
            R_THROW(FsError_PathNotFound);
    }

    auto raw = handle.release();
    std::memcpy(&out_dir->s, &raw, sizeof(raw));
    log_write("[MTP-GAMES] OpenDirectory(%s) kind=%d\n", path, static_cast<int>(pp.kind));
    R_SUCCEED();
}

Result FsGameProxy::ReadDirectory(FsDir *d, s64 *out_total_entries, size_t max_entries, FsDirectoryEntry *buf) {
    DirHandle* h;
    std::memcpy(&h, &d->s, sizeof(h));

    max_entries = std::min<s64>(h->entries.size() - h->index, max_entries);
    std::memcpy(buf, h->entries.data() + h->index, max_entries * sizeof(*buf));
    h->index += max_entries;
    *out_total_entries = max_entries;
    R_SUCCEED();
}

Result FsGameProxy::GetDirectoryEntryCount(FsDir *d, s64 *out_count) {
    DirHandle* h;
    std::memcpy(&h, &d->s, sizeof(h));
    *out_count = h->entries.size();
    R_SUCCEED();
}

void FsGameProxy::CloseDirectory(FsDir *d) {
    DirHandle* h;
    std::memcpy(&h, &d->s, sizeof(h));
    delete h;
    std::memset(d, 0, sizeof(*d));
}

bool FsGameProxy::MultiThreadTransfer(s64 size, bool read) {
    return false;
}

std::shared_ptr<::haze::FileSystemProxyImpl> MakeFsGameProxy(const char* name, const char* display_name) {
    return std::make_shared<FsGameProxy>(name, display_name);
}

} // namespace sphaira::haze
