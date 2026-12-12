#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>

namespace sphaira {

// hekate lists a folder of /emuMMC for the user only when it has `raw_based` (4 bytes: the first sector) or
// `file_based` (empty). An emuMMC made by another tool may have neither: it runs from emummc.ini but cannot be
// turned on again in Nyx. The kind is told by what the folder holds, and for a raw one by emummc.ini.
enum class EmummcMarker { None, FileBased, RawBased };

struct EmummcIni {
    std::string path; // the key `path`, normalised: "emummc/name", lower case
    std::uint32_t sector{}; // the key `sector` (hex)
};

inline auto NormalisePath(std::string_view p) -> std::string {
    std::string out;
    for (const char c : p) {
        out += c == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    while (!out.empty() && (out.back() == '/' || out.back() == ' ')) {
        out.pop_back();
    }
    while (!out.empty() && (out.front() == '/' || out.front() == ' ')) {
        out.erase(out.begin());
    }
    return out;
}

// the [emummc] section of emuMMC/emummc.ini; a missing key stays empty / 0
inline auto ParseEmummcIni(std::string_view text) -> EmummcIni {
    EmummcIni out;
    bool in_section = false;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) {
            line.remove_suffix(1);
        }
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.front()))) {
            line.remove_prefix(1);
        }
        if (line.starts_with('[')) {
            in_section = NormalisePath(line) == "[emummc]";
            continue;
        }
        const auto eq = line.find('=');
        if (!in_section || eq == std::string_view::npos) {
            continue;
        }
        const auto key = NormalisePath(line.substr(0, eq));
        auto val = line.substr(eq + 1);
        if (key == "path") {
            out.path = NormalisePath(val);
        } else if (key == "sector") {
            while (!val.empty() && val.front() == ' ') {
                val.remove_prefix(1);
            }
            if (val.starts_with("0x") || val.starts_with("0X")) {
                val.remove_prefix(2);
            }
            std::uint32_t s{};
            const auto r = std::from_chars(val.data(), val.data() + val.size(), s, 16);
            out.sector = r.ec == std::errc{} ? s : 0;
        }
    }
    return out;
}

// What a folder of /emuMMC needs. `folder` is its name, `ini` is emuMMC/emummc.ini. The folder emummc.ini points
// at with a sector is a raw one; a folder that holds a NAND file (eMMC/00) is a file based one.
inline auto NeededEmummcMarker(std::string_view folder, bool has_raw_based, bool has_file_based, bool has_emmc_00,
                               const EmummcIni& ini) -> EmummcMarker {
    if (has_raw_based || has_file_based) {
        return EmummcMarker::None;
    }
    if (ini.sector != 0 && ini.path == "emummc/" + NormalisePath(folder)) {
        return EmummcMarker::RawBased;
    }
    return has_emmc_00 ? EmummcMarker::FileBased : EmummcMarker::None;
}

// At every start: add the missing marker to each /emuMMC/<name> folder that needs one.
// Returns the number of markers added (a quiet no-op without /emuMMC).
auto RepairEmummcMarkers() -> int;

} // namespace sphaira
