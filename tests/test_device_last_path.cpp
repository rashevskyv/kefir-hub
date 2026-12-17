// host test for device_last_path.hpp (last folder on a USB drive or a phone). Run by tests/run.sh.
#include "device_last_path.hpp"
#include <cassert>
#include <cstdio>

using namespace device_last_path;

int main() {
    assert(Key("MTP: Internal shared storage") == "dev_MTP__Internal_shared_storage");
    assert(Key("a=b:c") == "dev_a_b_c");
    assert(Key("") == "dev_");

    assert(Relative("mtp0:/", "mtp0:/Download/Games") == "Download/Games");
    assert(Relative("mtp0:/", "mtp0:/Download/Games/") == "Download/Games");
    assert(Relative("mtp0:/", "mtp0:/").empty());
    assert(Relative("mtp0:/", "ums0:/NSP").empty());

    // a phone back on another mount name lands in the same folder
    assert(Join("mtp1:/", Relative("mtp0:/", "mtp0:/Download/Games")) == "mtp1:/Download/Games");
    assert(Join("mtp1:/", "") == "mtp1:/");
    assert(Join("ums0:", "NSP") == "ums0:/NSP");

    std::puts("test_device_last_path: ok");
    return 0;
}
