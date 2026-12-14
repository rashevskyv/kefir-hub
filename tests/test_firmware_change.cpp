#include "firmware_change.hpp"

#include <cassert>

int main() {
    using sphaira::FirmwareRaised;
    assert(!FirmwareRaised(0, 0x130000));        // first run: only remembered
    assert(!FirmwareRaised(0x130000, 0x130000)); // same
    assert(FirmwareRaised(0x130000, 0x130100));
    assert(FirmwareRaised(0x120100, 0x130000));
    assert(!FirmwareRaised(0x130000, 0x120100)); // downgrade
}
