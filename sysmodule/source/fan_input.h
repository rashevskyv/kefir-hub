#pragma once

// The temperature the fan module looks up in the curve, in milli-C; 0 = that sensor gave nothing.
// The curve is written for the skin temperature (tskin): the system reads it after a reboot.
// The SoC runs well above the skin, so it counts only without tskin, or when it is
// hot enough for full speed.
#define FAN_HOT_SOC_MILLI_C 80000

static inline int fan_input_milli_c(int skin_milli_c, int soc_milli_c) {
    if (skin_milli_c <= 0 || soc_milli_c >= FAN_HOT_SOC_MILLI_C) {
        return soc_milli_c;
    }
    return skin_milli_c;
}
