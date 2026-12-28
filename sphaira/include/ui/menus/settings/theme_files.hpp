#pragma once

#include <cstddef>
#include <iterator>
#include <string>

// The files that NXThemes Installer (Theme Patcher) writes for a theme, and their removal.
// `Fs` is fs::Fs on the console and a folder on the PC in tests/test_theme_files.cpp.
namespace sphaira::ui::menu::settings::theme_files {

struct Item {
    const char* title; // folder in /atmosphere/contents
    const char* path;  // in its romfs
    bool dir;
};

// Only these: the same title folders also hold the system translations (romfs/message).
inline constexpr Item ITEMS[]{
    {"0100000000001000", "lyt", true}, // HOME menu, lock screen, all apps, settings, news
    {"0100000000001013", "lyt", true}, // user page
    {"0100000000001007", "lyt", true}, // player select
    // the font of a theme. The installer writes the second file with it, and a translation does not: it comes last
    // here, so that the font is still known as the font of a theme when the removal is repeated.
    {"0100000000000811", "nintendo_udsg-r_std_003.bfttf", false},
    {"0100000000000039", "dummy.bin", false},
};

inline auto TitleDir(const Item& item) -> std::string {
    return std::string{"/atmosphere/contents/"} + item.title;
}

inline auto FullPath(const Item& item) -> std::string {
    return TitleDir(item) + "/romfs/" + item.path;
}

// where an item waits for its deletion, out of reach of the system.
inline auto AsidePath(std::size_t index) -> std::string {
    return "/.khub_theme" + std::to_string(index);
}

template<typename Fs>
auto IsInstalled(Fs& fs, const Item& item) -> bool {
    if (item.dir) {
        return fs.DirExists(FullPath(item));
    }
    return fs.FileExists(FullPath(item)) && fs.FileExists(FullPath(std::end(ITEMS)[-1]));
}

template<typename Fs>
auto AnyInstalled(Fs& fs) -> bool {
    for (const auto& item : ITEMS) {
        if (IsInstalled(fs, item)) {
            return true;
        }
    }
    return false;
}

template<typename Fs>
auto Move(Fs& fs, const Item& item, const std::string& from, const std::string& to) {
    return item.dir ? fs.RenameDirectory(from, to) : fs.RenameFile(from, to);
}

template<typename Fs>
void DeleteAside(Fs& fs) {
    for (std::size_t i = 0; i < std::size(ITEMS); i++) {
        if (ITEMS[i].dir) {
            (void)fs.DeleteDirectoryRecursively(AsidePath(i));
        } else {
            (void)fs.DeleteFile(AsidePath(i));
        }
    }
}

// Removes the whole theme or nothing. Every item moves aside first; when one cannot move, those before it go back
// and `failed` names it. The result is the error of that move, 0 when the theme is gone.
// Atmosphère remembers the file list of the HOME menu until a restart and stops the console (R_ABORT_UNLESS in
// LayeredRomfsStorageImpl::Read) when a listed file is missing: restart the console right after this.
template<typename Fs>
auto Remove(Fs& fs, std::string& failed) {
    DeleteAside(fs); // left by a removal that was cut off

    bool moved[std::size(ITEMS)]{};
    decltype(fs.DeleteFile(std::string{})) rc{};
    for (std::size_t i = 0; i < std::size(ITEMS); i++) {
        const auto path = FullPath(ITEMS[i]);
        if (!IsInstalled(fs, ITEMS[i])) {
            continue;
        }
        if (rc = Move(fs, ITEMS[i], path, AsidePath(i)); rc != 0) {
            failed = path;
            while (i-- > 0) {
                if (moved[i]) {
                    (void)Move(fs, ITEMS[i], AsidePath(i), FullPath(ITEMS[i]));
                }
            }
            return rc;
        }
        moved[i] = true;
    }

    DeleteAside(fs);
    for (std::size_t i = 0; i < std::size(ITEMS); i++) {
        // DeleteDirectory takes empty folders only: a translation or a mod in the same title keeps all of this
        if (moved[i] && fs.DeleteDirectory(TitleDir(ITEMS[i]) + "/romfs") == 0) {
            (void)fs.DeleteFile(TitleDir(ITEMS[i]) + "/fsmitm.flag");
            (void)fs.DeleteDirectory(TitleDir(ITEMS[i]));
        }
    }
    return rc;
}

} // namespace sphaira::ui::menu::settings::theme_files
