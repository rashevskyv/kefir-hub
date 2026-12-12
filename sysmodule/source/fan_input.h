#pragma once

// The temperature the fan module looks up in the curve, in milli-C; 0 = that sensor gave nothing.
// The curve is written for the skin temperature (tskin): the system reads it after a reboot.
// The SoC runs well above the skin, so it counts only when it is hot enough for full speed,
// or when tskin has been silent for long (skin_silent_long). A short tskin silence (after a
// wake) gives 0: the caller keeps the fan speed instead of jumping to the SoC value.
#define FAN_HOT_SOC_MILLI_C 80000

static inline int fan_input_milli_c(int skin_milli_c, int soc_milli_c, int skin_silent_long) {
    if (soc_milli_c >= FAN_HOT_SOC_MILLI_C) {
        return soc_milli_c;
    }
    if (skin_milli_c > 0) {
        return skin_milli_c;
    }
    return skin_silent_long ? soc_milli_c : 0;
}
