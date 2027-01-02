#include "rom_files.hpp"
#include "rom_library.hpp"
#include "nro.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "fs_diag.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "smdh_icon.hpp"
#include "threaded_file_transfer.hpp"
#include "ui/folder_icon.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/menus/filebrowser/filebrowser_internal.hpp"

#include <algorithm>
#include <strings.h>

namespace sphaira::rom {
namespace {

auto FolderPath(const std::string& folder) -> fs::FsPath {
    return fs::FsPath{RomsFolder(folder).c_str()};
}

void Delete(const std::string& folder, const std::vector<Game>& targets, std::function<void()> done) {
    App::Push<ui::ProgressBox>(0, "Deleting"_i18n, "", [folder, targets](auto pbox) -> Result {
        fs::FsNativeSd sd;
        const auto root = FolderPath(folder);
        for (size_t i = 0; i < targets.size(); i++) {
            R_TRY(pbox->ShouldExitResult());
            const auto& game = targets[i];
            pbox->SetTitle(game.name);
            pbox->UpdateTransfer(static_cast<s64>(i + 1), static_cast<s64>(targets.size()));
            for (const auto& file : game.files) {
                const auto path = fs::AppendPath(root, file.c_str());
                log_write("[roms] delete %s\n", path.s);
                // the list can be older than the card: a file that is gone already is no failure (report 98).
                // The console also answers "not found" for a name it lists and cannot open: that one still fails.
                const auto rc = game.dir ? sd.DeleteDirectoryRecursively(path) : sd.DeleteFile(path);
                const bool gone = rc == FsError_PathNotFound && !sd.FileExists(path) && !sd.DirExists(path) &&
                    !fs_diag::ListedButMissing(&sd, path);
                R_UNLESS(R_SUCCEEDED(rc) || gone, rc);
            }
        }
        R_SUCCEED();
    }, [folder, targets, done](Result rc) {
        if (rc != Result_TransferCancelled) {
            App::PushErrorBox(rc, "Delete failed!"_i18n);
            if (R_SUCCEEDED(rc)) App::Notify("Deleted"_i18n);
        }
        if (R_SUCCEEDED(rc)) {
            for (const auto& game : targets) {
                if (game.dir) ui::folder_icon::Deleted(ui::folder_icon::SdKey(RomsDir(folder) + game.name));
            }
        }
        done();
    });
}

// copies [offset, offset + size) of `from` into the file `to`, which exists only when the copy is whole
auto CopyPart(ui::ProgressBox* pbox, const fs::FsPath& from, u64 offset, u64 size, const fs::FsPath& temp, const fs::FsPath& to) -> Result {
    fs::FsNativeSd sd;
    fs::File in;
    R_TRY(sd.OpenFile(from, FsOpenMode_Read, &in));
    sd.DeleteFile(temp); // a copy that a power-off cut
    // ponytail: one plain file, so at most 4 GiB on FAT32; no 3DS game in a .cia is known to be larger
    R_TRY(sd.CreateFile(temp, size));
    ON_SCOPE_EXIT(sd.DeleteFile(temp)); // after the rename there is nothing to delete
    {
        fs::File out;
        R_TRY(sd.OpenFile(temp, FsOpenMode_Write, &out));
        R_TRY(thread::Transfer(pbox, size,
            [&](void* data, s64 off, s64 n, u64* got) { return in.Read(offset + off, data, n, FsReadOption_None, got); },
            [&](const void* data, s64 off, s64 n) { return out.Write(off, data, n, FsWriteOption_None); }));
    }
    return sd.RenameFile(temp, to);
}

// a .cia is the install file of the 3DS. A game in it is a .cxi as it stands: the Hub takes that part out and starts it.
void LaunchCia(const std::string& folder, const std::string& name) {
    const auto cia = fs::AppendPath(FolderPath(folder), name.c_str());
    fs::FsNativeSd sd;
    smdh::Cia info;
    {
        fs::File file;
        if (R_SUCCEEDED(sd.OpenFile(cia, FsOpenMode_Read, &file))) {
            info = smdh::ReadCia([&file](u64 off, void* out, u64 size) {
                u64 got{};
                return R_SUCCEEDED(file.Read(off, out, size, FsReadOption_None, &got)) && got == size;
            });
        }
    }
    if (info.kind == smdh::CiaKind::Bad) {
        App::Notify("No emulator found for this file"_i18n);
    } else if (info.kind == smdh::CiaKind::Encrypted) {
        App::Push<ui::OptionBox>("This .cia is encrypted, so Toronja cannot open it. Get a decrypted copy of the game."_i18n, "OK"_i18n);
    } else if (info.kind == smdh::CiaKind::Other) {
        // an update or an add-on goes into Toronja's own storage: only its menu does that
        App::Push<ui::OptionBox>("This .cia is an update or an add-on. In Toronja, choose Install Titles and pick the file in:"_i18n + "\n" + RomsDir(folder),
            "Back"_i18n, "Open Toronja"_i18n, 1, [](auto op) {
                if (op && *op == 1) nro_launch("/switch/toronja.nro", "");
            });
    } else {
        const auto cxi = name.substr(0, name.rfind('.')) + ".cxi";
        const Game game{cxi, false, info.size, {cxi}};
        const auto target = fs::AppendPath(FolderPath(folder), cxi.c_str());
        if (sd.FileExists(target)) {
            Launch(folder, game);
            return;
        }
        const auto temp = fs::AppendPath(FolderPath(folder), ("." + cxi + ".part").c_str());
        App::Push<ui::ProgressBox>(0, "Unpacking"_i18n, name, [cia, temp, target, info](auto pbox) -> Result {
            return CopyPart(pbox, cia, info.offset, info.size, temp, target);
        }, [folder, game](Result rc) {
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Failed to extract"_i18n);
            } else {
                Launch(folder, game);
            }
        });
    }
}

} // namespace

auto ListGames(const std::string& folder) -> std::vector<Game> {
    fs::FsNativeSd sd;
    fs::Dir dir;
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(sd.OpenDirectory(FolderPath(folder), FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &dir)) || R_FAILED(dir.ReadAll(entries))) {
        return {};
    }
    std::vector<DiskFile> files;
    files.reserve(entries.size());
    for (const auto& e : entries) {
        const bool is_dir = e.type == FsDirEntryType_Dir;
        files.push_back({e.name, is_dir, is_dir ? 0 : static_cast<std::uint64_t>(e.file_size)});
    }
    return GroupGames(files);
}

auto Describe(const std::vector<Game>& games) -> std::string {
    std::uint64_t bytes{};
    for (const auto& g : games) bytes += g.bytes;
    return "Games: "_i18n + std::to_string(games.size()) + (bytes ? ", " + ui::menu::grid::FormatBytes(bytes) : std::string{});
}

// the question before a delete: one game is named, several are counted. A folder can hold many games and their saves: it is named as one
void ConfirmDelete(const std::string& folder, const std::vector<Game>& targets, std::function<void()> done) {
    auto question = targets.size() == 1 ? "Delete "_i18n + targets.front().name + "?" : "Delete the selected games?"_i18n + "\n" + Describe(targets);
    if (const auto dirs = std::ranges::count_if(targets, &Game::dir)) {
        question += "\n" + (targets.size() == 1 ? "Folder: "_i18n + RomsDir(folder) + targets.front().name + "/" : "Folders"_i18n + ": " + std::to_string(dirs));
    }
    App::Push<ui::OptionBox>(question + "\n" + "This cannot be undone."_i18n, "Back"_i18n, "Delete"_i18n, 0,
        [folder, targets, done](auto op) {
            if (op && *op == 1) Delete(folder, targets, done);
        });
}

void Launch(const std::string& folder, const Game& game) {
    using namespace ui::menu::filebrowser;
    const auto rom = fs::AppendPath(FolderPath(folder), game.name.c_str());
    if (game.dir) {
        if (IsWiiUFolder(rom)) {
            LaunchWiiUFolder(LoadAssocList(), rom);
        } else {
            const FsEntry sd{"microSD card", "/", FsType::Sd};
            App::Push<Menu>(ui::menu::MenuFlag_None, sd, rom);
        }
        return;
    }
    const auto dot = game.name.rfind('.');
    const std::string ext = dot == std::string::npos ? "" : game.name.substr(dot + 1);
    const auto list = FindAssocFor(LoadAssocList(), RomsFolder(folder), ext, ext);
    if (list.empty() && !strcasecmp(ext.c_str(), "cia")) {
        LaunchCia(folder, game.name);
        return;
    }
    if (list.empty()) {
        App::Notify("No emulator found for this file"_i18n);
        return;
    }
    const auto run = [rom](const FileAssocEntry& assoc) { nro_launch(assoc.path, assoc.GetRomArgs(rom)); };
    if (list.size() == 1) {
        run(list.front());
        return;
    }
    ui::PopupList::Items items;
    for (const auto& assoc : list) items.emplace_back(MakeLauncherLabel(assoc));
    App::Push<ui::PopupList>("Launch option for: "_i18n + game.name, items, [list, run](auto op) {
        if (op) run(list[*op]);
    });
}

} // namespace sphaira::rom
