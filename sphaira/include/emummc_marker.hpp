#pragma once

namespace sphaira {

// hekate lists a folder of /emuMMC for the user only when it has `raw_based` or `file_based`. An emuMMC made
// by another tool may have neither, and it then runs from emummc.ini but cannot be turned on again in Nyx.
// The marker is empty, so it is safe to add: only when the folder holds a file based NAND (eMMC/00).
inline auto EmummcNeedsFileBasedMarker(bool has_raw_based, bool has_file_based, bool has_emmc_00) -> bool {
    return !has_raw_based && !has_file_based && has_emmc_00;
}

// At every start: add the missing `file_based` marker to each /emuMMC/<name> folder that needs it.
// Returns the number of markers added (a quiet no-op without /emuMMC).
auto RepairEmummcMarkers() -> int;

} // namespace sphaira
