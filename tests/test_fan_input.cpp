// The temperature the fan module looks up in the curve.
#include "../sysmodule/source/fan_input.h"

#include <cassert>
#include <cstdio>

int main() {
    assert(fan_input_milli_c(28000, 55000, 0) == 28000); // the curve is for tskin, not the hotter SoC
    assert(fan_input_milli_c(40000, 85000, 0) == 85000); // a hot SoC forces full speed
    assert(fan_input_milli_c(0, 55000, 0) == 0);         // tskin silent for a moment (wake): keep the speed
    assert(fan_input_milli_c(0, 85000, 0) == 85000);     // ... unless the SoC is hot
    assert(fan_input_milli_c(0, 55000, 1) == 55000);     // tskin silent for long: the SoC, the louder side
    assert(fan_input_milli_c(28000, 0, 0) == 28000);
    assert(fan_input_milli_c(0, 0, 1) == 0);             // nothing to go by
    std::puts("test_fan_input: ok");
}
