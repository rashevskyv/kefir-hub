// Host test for sphaira/include/emummc_marker.hpp

#include "emummc_marker.hpp"

#include <cassert>

using namespace sphaira;

int main() {
    const auto none = ParseEmummcIni("");
    const auto file_ini = ParseEmummcIni("[emummc]\r\nenabled=1\r\nsector=0x0\r\npath=emuMMC/SD00\r\nnintendo_path=emuMMC/SD00/Nintendo\r\n");
    const auto raw_ini = ParseEmummcIni("; note\n[emummc]\nenabled=1\nsector=0x238000\npath=emuMMC/RAW1/\n[other]\nsector=0x5\n");
    assert(file_ini.path == "emummc/sd00" && file_ini.sector == 0);
    assert(raw_ini.path == "emummc/raw1" && raw_ini.sector == 0x238000);

    // a file based NAND without any marker gets file_based
    assert(NeededEmummcMarker("SD00", false, false, true, file_ini) == EmummcMarker::FileBased);
    assert(NeededEmummcMarker("SD01", false, false, true, none) == EmummcMarker::FileBased);
    // the folder emummc.ini points at with a sector gets raw_based, in any letter case
    assert(NeededEmummcMarker("RAW1", false, false, false, raw_ini) == EmummcMarker::RawBased);
    assert(NeededEmummcMarker("raw1", false, false, false, raw_ini) == EmummcMarker::RawBased);
    // another folder without a NAND file is not guessed
    assert(NeededEmummcMarker("RAW2", false, false, false, raw_ini) == EmummcMarker::None);
    assert(NeededEmummcMarker("empty", false, false, false, none) == EmummcMarker::None);
    // a marker is already there (either kind): nothing to add
    assert(NeededEmummcMarker("RAW1", true, false, false, raw_ini) == EmummcMarker::None);
    assert(NeededEmummcMarker("SD00", false, true, true, file_ini) == EmummcMarker::None);
    return 0;
}
