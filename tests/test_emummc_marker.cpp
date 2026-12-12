// Host test for sphaira/include/emummc_marker.hpp

#include "emummc_marker.hpp"

#include <cassert>

using sphaira::EmummcNeedsFileBasedMarker;

int main() {
    // a file based NAND without any marker needs one
    assert(EmummcNeedsFileBasedMarker(false, false, true));
    // a marker is already there (either kind): nothing to add
    assert(!EmummcNeedsFileBasedMarker(true, false, true));
    assert(!EmummcNeedsFileBasedMarker(false, true, true));
    assert(!EmummcNeedsFileBasedMarker(true, false, false));
    // a folder without a NAND is not an emuMMC
    assert(!EmummcNeedsFileBasedMarker(false, false, false));
    return 0;
}
