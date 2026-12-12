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

    int added = 0;
    for (const auto& e : entries) {
        if (e.type != FsDirEntryType_Dir) {
            continue;
        }
        const std::string base = std::string("/emuMMC/") + e.name;
        if (!EmummcNeedsFileBasedMarker(sd.FileExists((base + "/raw_based").c_str()),
                                        sd.FileExists((base + "/file_based").c_str()),
                                        sd.FileExists((base + "/eMMC/00").c_str()))) {
            continue;
        }
        const auto rc = sd.CreateFile((base + "/file_based").c_str());
        log_write("[emummc] added the file_based marker to %s rc=0x%X\n", base.c_str(), rc);
        added += R_SUCCEEDED(rc);
    }
    if (added) {
        sd.Commit();
    }
    return added;
}

} // namespace sphaira
