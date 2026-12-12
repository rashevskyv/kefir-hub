#include "emummc_marker.hpp"
#include "fs.hpp"
#include "log.hpp"

#include <switch.h>
#include <string>
#include <vector>

namespace sphaira {

auto RepairEmummcMarkers() -> int {
    fs::FsNativeSd sd;
    if (R_FAILED(sd.GetFsOpenResult()) || !sd.DirExists("/emuMMC")) {
        return 0;
    }

    fs::Dir d;
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(sd.OpenDirectory("/emuMMC", FsDirOpenMode_ReadDirs, &d)) || R_FAILED(d.ReadAll(entries))) {
        return 0;
    }

    EmummcIni ini;
    std::vector<u8> ini_data;
    if (R_SUCCEEDED(sd.read_entire_file("/emuMMC/emummc.ini", ini_data))) {
        ini = ParseEmummcIni({reinterpret_cast<const char*>(ini_data.data()), ini_data.size()});
    }

    int added = 0;
    for (const auto& e : entries) {
        if (e.type != FsDirEntryType_Dir) {
            continue;
        }
        const std::string base = std::string("/emuMMC/") + e.name;
        const auto need = NeededEmummcMarker(e.name, sd.FileExists((base + "/raw_based").c_str()),
                                             sd.FileExists((base + "/file_based").c_str()),
                                             sd.FileExists((base + "/eMMC/00").c_str()), ini);
        if (need == EmummcMarker::None) {
            continue;
        }
        // raw_based holds the first sector as 4 bytes, little endian; file_based is empty
        std::vector<u8> data;
        if (need == EmummcMarker::RawBased) {
            for (int i = 0; i < 4; i++) {
                data.push_back(static_cast<u8>(ini.sector >> (8 * i)));
            }
        }
        const auto file = base + (need == EmummcMarker::RawBased ? "/raw_based" : "/file_based");
        const auto rc = sd.write_entire_file(file.c_str(), data);
        log_write("[emummc] added %s rc=0x%X\n", file.c_str(), rc);
        if (R_FAILED(rc)) {
            sd.DeleteFile(file.c_str()); // a half written raw_based would read as sector 0 and stay for good
            continue;
        }
        added++;
    }
    if (added) {
        sd.Commit();
    }
    return added;
}

} // namespace sphaira
