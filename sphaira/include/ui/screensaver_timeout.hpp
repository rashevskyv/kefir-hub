#pragma once

#include <cstdint>
#include <algorithm>
#include <cmath>
#include <iterator>

namespace sphaira::ui {

struct TimeoutInput {
    uint64_t kdown{0};
    uint64_t kheld{0};
    int32_t stick_l_x{0};
    int32_t stick_l_y{0};
    int32_t stick_r_x{0};
    int32_t stick_r_y{0};
    bool is_touching{false};
    bool is_clicked{false};
};

inline bool HasUserActivity(const TimeoutInput& input, int32_t deadzone = 4000) {
    if (input.kdown != 0 || input.kheld != 0) return true;
    if (input.is_touching || input.is_clicked) return true;
    if (std::abs(input.stick_l_x) > deadzone || std::abs(input.stick_l_y) > deadzone) return true;
    if (std::abs(input.stick_r_x) > deadzone || std::abs(input.stick_r_y) > deadzone) return true;
    return false;
}

// When to blank the screen by itself.
enum BlankPhase : int {
    BlankPhase_None = 0,      // nothing running: never blank
    BlankPhase_Installing = 1, // queue running: after the user's inactivity timeout
    BlankPhase_Finished = 2,   // queue finished: after a fixed minute without input
};

inline constexpr long kFinishedBlankTimeoutSec = 60;

// The "off after" choices in seconds (0 = off) and their labels. One table for the settings page and the
// queue panel: a value set in one place must have a name in the other.
inline constexpr long kTimeoutSteps[] = { 0, 30, 60, 120, 180, 300, 600 };
inline constexpr const char* kTimeoutLabels[] = { "Off", "30 s", "1 min", "2 min", "3 min", "5 min", "10 min" };
static_assert(std::size(kTimeoutSteps) == std::size(kTimeoutLabels));

class InactivityTracker {
public:
    void Reset(double current_time_sec) {
        m_last_activity_sec = current_time_sec;
    }

    // Entering a blanking phase restarts the idle clock, so a queue that ends after a
    // long untouched install still waits the full finished timeout.
    void OnStateChange(int phase, double current_time_sec) {
        if (phase != BlankPhase_None && phase != m_phase) {
            m_last_activity_sec = current_time_sec;
        }
        m_phase = phase;
    }

    bool Update(int phase, bool is_saver_active, long timeout_sec, const TimeoutInput& input, double current_time_sec, int32_t deadzone = 4000) {
        OnStateChange(phase, current_time_sec);

        if (phase == BlankPhase_None) {
            return false;
        }

        if (is_saver_active) {
            m_last_activity_sec = current_time_sec;
            return false;
        }

        if (HasUserActivity(input, deadzone)) {
            m_last_activity_sec = current_time_sec;
            return false;
        }

        if (timeout_sec <= 0) {
            return false;
        }

        const double idle_time = current_time_sec - m_last_activity_sec;
        if (idle_time >= static_cast<double>(timeout_sec)) {
            return true;
        }

        return false;
    }

private:
    double m_last_activity_sec{0.0};
    int m_phase{BlankPhase_None};
};

} // namespace sphaira::ui
