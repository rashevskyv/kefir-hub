#pragma once

#include <functional>
#include <memory>
#include <string>
#include "fs.hpp"

namespace sphaira::haze {

bool Init();
void Exit(bool reinit_usb_host = true);
bool IsRunning();
bool IsRecovering();
void ClearRecovering();

// an arbitrary fs exposed as an extra, "pinned" MTP storage. fs_factory
// produces the fs on demand (so it can be recreated across MTP restarts);
// base_path roots the storage at a subfolder ("" = whole fs). Works for a plain
// folder (FsNativeSd + base_path) and for virtual mounts (FsNcm / FsZip),
// because MTP serves through the fs::Fs abstraction.
struct PinnedMount {
    std::function<std::unique_ptr<fs::Fs>()> fs_factory{};
    std::string display_name{};
    std::string base_path{};
    // unique devoptab id, assigned by MountFs.
    std::string internal{};
};

// replace the pinned storages and (re)start MTP so a PC re-enumerates.
bool MountFs(std::vector<PinnedMount> mounts);
// clear the pinned storages and restart MTP (or stop it if nothing else remains).
void UnmountPinned();
// true if any pinned storage is currently mounted.
bool HasPinned();
// display names of the pinned storages, comma separated. empty if none.
std::string GetPinnedName();

using OnInstallStart = std::function<bool(const char* path)>;
using OnInstallWrite = std::function<bool(const void* buf, size_t size)>;
using OnInstallClose = std::function<void()>;

void InitInstallMode(OnInstallStart on_start, OnInstallWrite on_write, OnInstallClose on_close);
void DisableInstallMode();
bool HasActiveTransfer();
void CancelTransfer();

// the MTP "Saves" storage keeps the saves a PC browsed mounted, and a mounted save cannot be
// opened again for a restore. Closes those mounts; false if the PC has one of them open right now.
// (MTP itself keeps running; true as well when MTP or that storage is off.)
// also false while FTP or the web server has a save open (the "saves:" device).
bool ReleaseSaveMounts();
// the MTP part of the above only, for the "saves:" device itself.
bool ReleaseMtpSaveMounts();

// the installed contents folders (microSD, NAND user, NAND system) as drives.
// off by default; changing it restarts a running MTP.
bool GetShowContents();
void SetShowContents(bool enable);

// the NAND partitions as read-only files in one drive, to make a backup of them.
// off by default; changing it restarts a running MTP.
bool GetShowNand();
void SetShowNand(bool enable);

} // namespace sphaira::haze
