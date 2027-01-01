#include "sd_sleep_driver.hpp"

#include <cassert>
#include <string>

static auto Has(const std::string& data) -> bool {
    auto f = std::tmpfile();
    std::fwrite(data.data(), 1, data.size(), f);
    std::rewind(f);
    const auto found = sphaira::HasSdSleepMarker(f);
    std::fclose(f);
    return found;
}

int main() {
    const std::string marker{sphaira::SD_SLEEP_MARKER};
    assert(!Has(""));
    assert(!Has(std::string(200000, 'x') + marker.substr(1)));
    assert(Has(marker));
    // across a block end, at every cut
    for (std::size_t at = 0x10000 - marker.size(); at <= 0x10000; at++) {
        assert(Has(std::string(at, 'x') + marker + std::string(100, 'y')));
    }
}
