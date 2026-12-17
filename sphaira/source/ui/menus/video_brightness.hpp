#pragma once

// Screen brightness for the video player (right stick). The console's own backlight (lbl) when it
// answers; if not, a black overlay that only darkens. The player restores the setting when it closes.

#include <switch.h>

#include <algorithm>

namespace sphaira::ui::menu::video {

struct Brightness {
    bool tried{};
    bool lbl{};
    bool saved_auto{};
    float saved{1.f};
    float value{1.f};

    // nothing is touched until the first call.
    void Change(float delta) {
        if (!tried) {
            tried = true;
            float now{};
            if (R_SUCCEEDED(lblInitialize())) {
                if (R_SUCCEEDED(lblGetCurrentBrightnessSetting(&now))) {
                    lbl = true;
                    saved = value = now;
                    lblIsAutoBrightnessControlEnabled(&saved_auto);
                    if (saved_auto) {
                        lblDisableAutoBrightnessControl(); // or the sensor takes the setting back
                    }
                } else {
                    lblExit();
                }
            }
        }
        value = std::clamp(value + delta, 0.03f, 1.f);
        if (lbl) {
            lblSetCurrentBrightnessSetting(value);
        }
    }

    void Restore() {
        if (lbl) {
            lblSetCurrentBrightnessSetting(saved);
            if (saved_auto) {
                lblEnableAutoBrightnessControl();
            }
            lblExit();
            lbl = false;
        }
    }

    // the overlay, when the backlight cannot be set.
    float Dim() const { return tried && !lbl ? (1.f - value) * 0.9f : 0.f; }
};

} // namespace sphaira::ui::menu::video
