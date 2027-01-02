#include "ui/menus/sd_inbox.hpp"
#include "ui/menus/filebrowser.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/menus/dbi_menu.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"
#include "archive_extract.hpp"
#include "sd_bundle.hpp"
#include "sd_inbox_plan.hpp"
#include "app.hpp"
#include "content_changes.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"

#include <memory>
#include <string>
#include <vector>

namespace sphaira::sd_inbox {
namespace {

Mutex g_mutex;
std::vector<std::string> g_written; // microSD paths MTP wrote since the last offer; guarded by g_mutex

auto Name(const std::string& path) -> std::string {
    return std::string{path::ExtractBasename(path)};
}

auto Parent(const std::string& path) -> std::string {
    const auto slash = path.rfind('/');
    return slash ? path.substr(0, slash) : "/";
}

// every file of a split archive (just the file itself otherwise).
void DeleteArchive(fs::FsNativeSd& fs, const std::string& path) {
    std::vector<std::string> siblings;
    fs::Dir dir;
    if (R_SUCCEEDED(fs.OpenDirectory(fs::FsPath{Parent(path).c_str()}, FsDirOpenMode_ReadFiles, &dir))) {
        std::vector<FsDirectoryEntry> entries;
        dir.ReadAll(entries);
        for (const auto& e : entries) {
            siblings.emplace_back(e.name);
        }
    }
    const auto base = path.substr(0, path.rfind('/') + 1);
    for (const auto& v : archive::Volumes(Name(path), siblings)) {
        fs.DeleteFile(fs::FsPath{(base + v).c_str()});
    }
}

} // namespace

auto RefusedText() -> std::string {
#ifdef __SWITCH2__
    return "Files not installed (only switch/, kaihen/contents and kaihen/exefs_patches are allowed):"_i18n;
#else
    return "Files not installed (only switch/, atmosphere/contents and atmosphere/exefs_patches are allowed):"_i18n;
#endif
}

// after the install: delete the bundles, or keep them and remember them (KEPT_FILE) so the
// next start does not install them again. B keeps. When `refused` files were not written (a mod
// archive may only write into a few folders), the choice starts on Keep: the archive is the only copy.
void AskDelete(std::vector<std::string> paths, u32 refused) {
    std::string list;
    for (const auto& p : paths) {
        list += "\n" + Name(p);
    }
    if (refused) {
        list += "\n\n" + RefusedText() + " " + std::to_string(refused);
    }
    App::Push<ui::OptionBox>("Delete the installed file?"_i18n + list, "Keep"_i18n, "Delete"_i18n, refused ? 0 : 1, [paths](auto op) {
        fs::FsNativeSd fs;
        if (op && *op) {
            for (const auto& p : paths) {
                DeleteArchive(fs, p);
            }
            return;
        }
        std::vector<u8> kept;
        fs.read_entire_file(KEPT_FILE, kept); // missing on the first keep
        for (const auto& p : paths) {
            s64 size{};
            fs::File f;
            if (R_SUCCEEDED(fs.OpenFile(fs::FsPath{p.c_str()}, FsOpenMode_Read, &f))) {
                f.GetSize(&size);
            }
            const auto line = KeptLine(Name(p), size);
            kept.insert(kept.end(), line.begin(), line.end());
        }
        fs.CreateDirectoryRecursivelyWithPath(KEPT_FILE);
        log_write("[INBOX] kept %zu bundle(s): 0x%X\n", paths.size(), fs.write_entire_file(KEPT_FILE, kept));
    });
}

namespace {

// installs the bundles one after another; the first failure stops the run and its bundle stays
// for the next try. Then it asks whether to delete the installed ones.
void RunBundles(std::vector<std::string> paths) {
    auto installed = std::make_shared<std::vector<std::string>>();
    auto refused = std::make_shared<u32>(0);
    App::Push<ui::ProgressBox>(0, "Installing "_i18n, Name(paths.front()), [paths, installed, refused](auto pbox) -> Result {
        for (const auto& p : paths) {
            pbox->SetTitle(Name(p));
            const auto rc = sd_bundle::ReceiveLocal(pbox, fs::FsPath{p.c_str()}, refused.get());
            log_write("[INBOX] %s: 0x%X\n", p.c_str(), rc);
            R_TRY(rc);
            installed->push_back(p);
            App::Notify("Installed "_i18n + Name(p));
        }
        R_SUCCEED();
    }, [installed, refused](Result rc) {
        if (rc == Result_TransferCancelled) {
            App::Notify("Install cancelled"_i18n);
        } else {
            App::PushErrorBox(rc, "File install failed!"_i18n);
        }
        if (!installed->empty()) {
            AskDelete(*installed, *refused);
        }
    });
}

void Extract(std::string archive, std::string dest, bool replace) {
    App::Push<ui::ProgressBox>(0, "Extracting "_i18n, Name(archive), [archive, dest, replace](auto pbox) -> Result {
        fs::FsNativeSd fs;
        fs.CreateDirectoryRecursively(fs::FsPath{dest.c_str()});
        if (replace) {
            return archive::Extract(pbox, &fs, fs::FsPath{archive.c_str()}, fs::FsPath{dest.c_str()}, {}, true);
        }
        // without replace: a file that is already there is skipped.
        return archive::ExtractMapped(pbox, &fs, fs::FsPath{archive.c_str()},
            [&dest](std::string_view e) { return Destination(dest, e); },
            true, [&fs](std::string_view path) { return !fs.FileExists(fs::FsPath{path}); });
    }, [](Result rc) {
        NoteContentChange(); // mods may be on the card now
        if (rc == Result_TransferCancelled) {
            App::Notify("Extraction cancelled."_i18n);
            return;
        }
        App::PushErrorBox(rc, "Extract failed!"_i18n);
        if (R_SUCCEEDED(rc)) {
            App::Notify("Extract success!"_i18n);
        }
    });
}

void ShowContents(std::string archive) {
    auto names = std::make_shared<std::vector<std::string>>();
    App::Push<ui::ProgressBox>(0, "Show contents"_i18n, Name(archive), [archive, names](auto pbox) -> Result {
        fs::FsNativeSd fs;
        return archive::List(pbox, &fs, fs::FsPath{archive.c_str()}, *names);
    }, [archive, names](Result rc) {
        if (R_SUCCEEDED(App::PushErrorBox(rc, "Extract failed!"_i18n))) {
            App::Push<ui::PopupList>(Name(archive), std::move(*names), [](auto) {});
        }
    });
}

// the Extract choices of the file browser, for one archive.
void ShowOptions(std::string archive) {
    const auto dir = Parent(archive);
    auto replace = std::make_shared<bool>(true);
    auto sb = std::make_unique<ui::Sidebar>(Name(archive), ui::Sidebar::Side::RIGHT);

    sb->Add<ui::SidebarEntryCallback>("Show contents"_i18n, [archive]() { ShowContents(archive); });
    sb->Add<ui::SidebarEntryCheckbox>("Replace existing files"_i18n,
        [replace]() { return *replace; }, [replace](bool on) { *replace = on; },
        "Off: files that are already there are kept."_i18n);
    sb->Add<ui::SidebarEntryCallback>("Extract here"_i18n, [archive, dir, replace]() {
        Extract(archive, dir, *replace);
    }, "Extract the archive contents into the current folder."_i18n);
    const auto named = zip_extract::NewFolderDest(dir, Name(archive));
    sb->Add<ui::SidebarEntryCallback>("Extract to "_i18n + zip_extract::FileStem(Name(archive)) + "/", [archive, named, replace]() {
        Extract(archive, named, *replace);
    }, "Extract the archive into a new folder with its name, in the current folder."_i18n);
    sb->Add<ui::SidebarEntryCallback>("Extract to root"_i18n, [archive, replace]() {
        App::Push<ui::OptionBox>("Are you sure you want to extract to root?"_i18n, "No"_i18n, "Yes"_i18n, 0, [archive, replace](auto op) {
            if (op && *op) {
                Extract(archive, "/", *replace);
            }
        });
    }, "Extract the archive contents to the root of this storage."_i18n);
    sb->Add<ui::SidebarEntryCallback>("Extract to..."_i18n, [archive, replace]() {
        auto browser = std::make_unique<ui::menu::filebrowser::Menu>(ui::menu::MenuFlag_None);
        browser->SetFolderPicker([archive, replace](const fs::FsPath& folder) {
            Extract(archive, folder.toString(), *replace);
        }, "Select folder"_i18n, "Extract to this folder?"_i18n, zip_extract::SafeFolderName(zip_extract::FileStem(Name(archive))));
        App::Push(std::move(browser));
    }, "Choose the folder in the file browser."_i18n);
    App::Push(std::move(sb));
}

void OfferArchives(std::vector<std::string> archives) {
    if (archives.size() == 1) {
        const auto a = archives.front();
        App::Push<ui::OptionBox>("Extract the archive copied over MTP?"_i18n + "\n" + Name(a), "No"_i18n, "Extract"_i18n, 1, [a](auto op) {
            if (op && *op) {
                ShowOptions(a);
            }
        });
        return;
    }
    auto sb = std::make_unique<ui::Sidebar>("Archives copied over MTP"_i18n, ui::Sidebar::Side::RIGHT);
    for (const auto& a : archives) {
        auto e = sb->Add<ui::SidebarEntryCallback>(Name(a), [a]() { ShowOptions(a); }, Parent(a));
        e->SetHasSubmenu(true);
    }
    App::Push(std::move(sb));
}

#if defined(__SWITCH2__) && ENABLE_NETWORK_INSTALL
// Switch 2 has no Install drive (no keys), so an update from the PC lands on the microSD.
void OfferUpdates(const std::vector<std::string>& packages) {
    std::string list;
    for (const auto& p : packages) {
        list += "\n" + Name(p);
    }
    App::Push<ui::OptionBox>("Install the game update copied over MTP?"_i18n + "\n" + list, "No"_i18n, "Install"_i18n, 1, [packages](auto op) {
        if (!op || !*op) {
            return;
        }
        App::ConfirmInstall([packages]() {
            static fs::FsNativeSd sd; // the queue keeps the pointer
            std::vector<fs::FsPath> paths;
            for (const auto& p : packages) {
                paths.emplace_back(p.c_str());
            }
            App::Push<ui::menu::dbi::Menu>(ui::menu::MenuFlag_None, &sd, std::move(paths));
        }, true);
    });
}
#endif

} // namespace

void NoteMtpWrite(const char* mtp_name) {
    if (auto p = SdPath(mtp_name)) {
        SCOPED_MUTEX(&g_mutex);
        g_written.push_back(std::move(*p));
    }
}

void OfferMtpDrops() {
    std::vector<std::string> written;
    {
        SCOPED_MUTEX(&g_mutex);
        written.swap(g_written);
    }
    // a root-drop rule may have moved a file elsewhere: offer only what is there.
    fs::FsNativeSd fs;
    std::erase_if(written, [&fs](const std::string& p) { return !fs.FileExists(fs::FsPath{p.c_str()}); });
    auto drops = Split(written);
#if defined(__SWITCH2__) && ENABLE_NETWORK_INSTALL
    if (!drops.packages.empty()) {
        OfferUpdates(drops.packages);
    }
#endif
    if (!drops.archives.empty()) {
        OfferArchives(std::move(drops.archives));
    }
    if (!drops.bundles.empty()) {
        log_write("[INBOX] %zu bundle(s) copied over MTP\n", drops.bundles.size());
        RunBundles(std::move(drops.bundles)); // on top: runs first, the archive offer waits under it
    }
}

void OfferAtStartup() {
    fs::FsNativeSd fs;
    fs::Dir dir;
    if (R_FAILED(fs.OpenDirectory(sd_bundle::INBOX_DIR, FsDirOpenMode_ReadFiles, &dir))) {
        return;
    }
    std::vector<FsDirectoryEntry> entries;
    dir.ReadAll(entries);
    std::vector<u8> kept_raw;
    fs.read_entire_file(KEPT_FILE, kept_raw);
    const std::string kept(kept_raw.begin(), kept_raw.end());
    const auto prefix = std::string{sd_bundle::INBOX_DIR} + "/";
    std::vector<std::string> paths;
    for (const auto& e : entries) {
        paths.push_back(prefix + e.name);
    }
    auto bundles = Split(paths).bundles;
    std::erase_if(bundles, [&](const std::string& p) { // kept after an install: not again
        return std::ranges::any_of(entries, [&](const auto& e) {
            return Name(p) == e.name && IsKept(kept, e.name, e.file_size);
        });
    });
    if (!bundles.empty()) {
        RunBundles(std::move(bundles));
    }
}

} // namespace sphaira::sd_inbox
