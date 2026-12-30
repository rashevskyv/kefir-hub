#pragma once

#include "ui/menus/filebrowser.hpp"

#include <functional>
#include <string>
#include <string_view>
#include <switch.h>

namespace sphaira::ui::menu::filebrowser {

extern UEvent g_change_uevent;

inline constexpr FsEntry FS_ENTRY_DEFAULT{
    "microSD card", "/", FsType::Sd, FsEntryFlag_Assoc,
};

inline constexpr FsEntry FS_ENTRIES[]{
    FS_ENTRY_DEFAULT,
    { "Image System memory", "/", FsType::ImageNand },
    { "Image microSD card", "/", FsType::ImageSd},
};

auto MakeNetworkDeviceName(std::string_view url) -> std::string;
auto MakeNetworkRoot(std::string_view url) -> std::string;
// the path for the title: a network mount point (net_1a2b3c4d:/) is shown as the name of the source.
auto DisplayPath(const FsEntry& entry, const std::string& path) -> std::string;

// opens the file system of a source; null for an archive that cannot be read.
auto OpenFs(const FsEntry& entry, bool ignore_read_only) -> std::unique_ptr<fs::Fs>;
// the one SMB share stays open while anybody holds it, the last one closes it. null for any other
// source. ui thread only.
auto HoldSmbShare(const FsEntry& entry) -> std::shared_ptr<void>;

#ifdef BUILD_SMB2
void ParseSmbUrl(const std::string& url, std::string& server, std::string& share);
auto UrlEncode(const std::string& value, bool keep_slash = false) -> std::string;
#endif

auto IsSameNetworkLocation(const FsEntry& lhs, const FsEntry& rhs) -> bool;
// opens a network source behind a progress box; a failure is told to the user.
void ConnectToNetwork(const FsEntry& entry, std::function<void()> on_connected);
// there is one SMB connection: true while somebody holds another share than this one.
auto IsOtherSmbShareOpen(const FsEntry& entry) -> bool;
void metadata_thread_func(void* user);
auto NetworkFsEntry(const location::Entry& e) -> FsEntry; // for a saved network source
// everything there is to choose from. take_port: bring the USB host up for drives and phones, which
// ends an MTP server without a PC; else list them only when it is up. images: the album storages too.
// ui thread only.
auto LoadSources(bool take_port, bool images) -> std::vector<FsEntry>;
// the scanned folders, then the selected files and folders themselves.
Result DeleteAllCollectionsWithSelected(ProgressBox* pbox, fs::Fs* fs, const SelectedStash& selected, const FsDirCollections& collections, u32 mode = FsDirOpenMode_ReadDirs|FsDirOpenMode_ReadFiles);
// USB drives and phones (FsType::Stdio): the folder last entered on this device, kept by its
// name in config.ini. Last returns the root when nothing is saved or the folder is gone.
void RememberDevicePath(const FsEntry& entry, const fs::FsPath& path);
auto LastDevicePath(const FsEntry& entry) -> fs::FsPath;
auto IdentifyPayload(fs::Fs* fs, const fs::FsPath& file_path) -> std::string;
auto MakeLauncherLabel(const FileAssocEntry& assoc) -> std::string;
// the emulators and players that can open a file of this extension in this folder, best first (the rom lists use them too)
auto LoadAssocList() -> std::vector<FileAssocEntry>;
auto FindAssocFor(const std::vector<FileAssocEntry>& all, std::string_view folder_path, std::string_view extension, std::string_view internal_extension) -> std::vector<FileAssocEntry>;
// an unpacked Wii U game is a folder, so it has no file to open: Cachalote takes the folder itself
auto IsWiiUFolder(const fs::FsPath& folder) -> bool; // on the SD card
void LaunchWiiUFolder(const std::vector<FileAssocEntry>& all, const fs::FsPath& folder);

} // namespace sphaira::ui::menu::filebrowser
