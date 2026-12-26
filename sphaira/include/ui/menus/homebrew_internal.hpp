#pragma once

#include "ui/menus/homebrew.hpp"
#include "option.hpp"

#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <switch.h>

namespace sphaira::ui::menu::homebrew {

extern UEvent g_change_uevent;
inline constexpr const char* KEFIR_UPDATER_STUB_PATH = "/switch/kefir-updater/kefir-updater.nro";

inline auto GenerateStarPath(const fs::FsPath& nro_path) -> fs::FsPath {
    fs::FsPath out{};
    const auto dilem = std::strrchr(nro_path.s, '/');
    std::snprintf(out, sizeof(out), "%.*s.%s.star", int(dilem - nro_path.s + 1), nro_path.s, dilem + 1);
    return out;
}

inline void FreeEntry(NVGcontext* vg, NroEntry& e) {
    nvgDeleteImage(vg, e.image);
    e.image = 0;
}

// A new list of the same rows takes over the loaded pictures, so it does not blink. The others are freed.
void KeepPictures(std::vector<NroEntry>& from, std::vector<NroEntry>& to);

inline auto GetNroFilename(const NroEntry& e) -> std::string {
    std::string filename;
    if (const auto dilem = std::strrchr(e.path.s, '/')) {
        filename = dilem + 1;
    } else {
        filename = e.path.s;
    }
    return filename;
}

// The stub is the "Kefir Updater" tile the scan adds when there is no Kefir Updater; A on it opens
// the Hub's updater page. It has no file. A real Kefir Updater lives at the same path, so the path
// alone does not tell them apart: only the stub carries the version text "Removed" (set in homebrew_scan.cpp).
inline auto IsKefirUpdaterStub(const NroEntry& e) -> bool {
    return e.path == KEFIR_UPDATER_STUB_PATH &&
        !std::strcmp(e.nacp.display_version, "Removed");
}

inline auto IsKefirUpdaterEntry(const NroEntry& e) -> bool {
    return IsKefirUpdaterStub(e) ||
        !strcasecmp(e.GetName(), "Kefir Updater") ||
        !strcasecmp(e.path, KEFIR_UPDATER_STUB_PATH);
}

// The text of a small file that settings::detail::WriteTextFile writes. A missing file is empty text;
// nullopt = the file is there but cannot be read, so nothing may be written over it by itself.
auto LoadText(const std::string& path) -> std::optional<std::string>;

// the picture of a (virtual) folder row: /config/kefir/homebrew_folders/<id>.jpg
auto FolderIconPath(u32 id) -> fs::FsPath;

// reads the icon file into e.image; tries once (icon_size is cleared)
void LoadFolderIcon(NVGcontext* vg, NroEntry& e);

} // namespace sphaira::ui::menu::homebrew
