#include "swkbd.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "demo/demo_input.hpp"
#include <atomic>
#include <cstdlib>
#include <string>

namespace sphaira::swkbd {
namespace {

std::atomic_bool g_cancelled{};

Result ShowInternal(bool numpad, std::string& out, const char* guide, const char* initial, s64 len_min, s64 len_max, bool password = false) {
    // scripted input: a "text <string>" line answers the keyboard (tools/dev/hub-input.ps1).
    if (sphaira::demo::TakeText(out)) {
        R_SUCCEED();
    }
    SwkbdConfig c;
    R_TRY(swkbdCreate(&c, 0));
    ON_SCOPE_EXIT(swkbdClose(&c));

    swkbdConfigMakePresetDefault(&c);
    swkbdConfigSetInitialCursorPos(&c, 1);

    if (numpad) {
        swkbdConfigSetType(&c, SwkbdType_NumPad);
    }

    if (password) {
        swkbdConfigSetPasswordFlag(&c, true);
    }

    if (guide) {
        swkbdConfigSetGuideText(&c, guide);
    }

    if (initial) {
        swkbdConfigSetInitialText(&c, initial);
    }

    if (len_min >= 0) {
        swkbdConfigSetStringLenMin(&c, len_min);
    }

    s64 max_len = len_max >= 0 ? len_max : (FS_MAX_PATH - 1);
    if (max_len < 1) {
        max_len = 1;
    }
    if (max_len > 0x8000) {
        max_len = 0x8000;
    }
    swkbdConfigSetStringLenMax(&c, max_len);

    std::string buf(static_cast<size_t>(max_len) + 1, '\0');
    const auto rc = swkbdShow(&c, buf.data(), buf.size());
    App::ResetTouchAfterApplet();
    g_cancelled = R_FAILED(rc);
    R_TRY(rc);
    out = buf.c_str();
    R_SUCCEED();
}

} // namespace

Result ShowText(std::string& out, const char* guide, const char* initial, s64 len_min, s64 len_max) {
    return ShowInternal(false, out, guide, initial, len_min, len_max);
}

Result ShowPassword(std::string& out, const char* guide, s64 len_min, s64 len_max) {
    return ShowInternal(false, out, guide, nullptr, len_min, len_max, true);
}

Result ShowNumPad(s64& out, const char* guide, const char* initial, s64 len_min, s64 len_max) {
    std::string text;
    R_TRY(ShowInternal(true, text, guide, initial, len_min, len_max));
    out = std::atoll(text.c_str());
    R_SUCCEED();
}

bool TakeCancelled() {
    return g_cancelled.exchange(false);
}

} // namespace sphaira::swkbd
