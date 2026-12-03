#if defined(__SWITCH2__)

#include "joycon_mouse.hpp"
#include "log.hpp"
#include "ui/types.hpp"

namespace sphaira::joycon_mouse {
namespace {

// how long the cursor shows after the joy-con mouse last moved.
constexpr u64 SHOWN_NS = 2'000'000'000;

PadPointer g_pointer{};
PadState g_pad{};
bool g_open{};
bool g_down{};
u64 g_moved_at{};

// the click of the mouse joy-con.
auto Click(PadPointerSide side) -> u64 {
    switch (side) {
        case PadPointerSide_Left: return HidNpadButton_ZL;
        case PadPointerSide_Right: return HidNpadButton_ZR;
        default: return HidNpadButton_ZL | HidNpadButton_ZR;
    }
}

auto IsShown() -> bool {
    if (!g_open || !g_pointer.active) {
        return false;
    }
    return g_down || (g_moved_at && armTicksToNs(armGetSystemTick()) - g_moved_at < SHOWN_NS);
}

} // namespace

void Init() {
    // read every frame, also while a touch holds the app pad.
    padInitializeAny(&g_pad);
    const auto rc = padPointerInitialize(&g_pointer, static_cast<s32>(SCREEN_WIDTH), static_cast<s32>(SCREEN_HEIGHT));
    if (R_FAILED(rc)) {
        log_write("[HID] padPointerInitialize() failed: 0x%X\n", rc);
    }
    g_open = R_SUCCEEDED(rc);
}

void Exit() {
    // the next homebrew runs in this process, and hid would keep writing
    // to the joy-con mouse memory.
    if (g_open) {
        padPointerExit(&g_pointer);
        g_open = false;
    }
}

// a click counts only while the cursor shows, so a joy-con in hand keeps its triggers.
void Update(HidTouchScreenState& state) {
    if (!g_open) {
        return;
    }

    padUpdate(&g_pad);
    padPointerUpdate(&g_pointer, &g_pad);
    if (!g_pointer.active) {
        g_down = false;
        g_moved_at = 0;
        return;
    }

    if (g_pointer.delta_x || g_pointer.delta_y) {
        g_moved_at = armTicksToNs(armGetSystemTick());
    }

    const auto click = Click(g_pointer.side);
    if (!(padGetButtons(&g_pad) & click)) {
        g_down = false;
    } else if ((padGetButtonsDown(&g_pad) & click) && IsShown()) {
        g_down = true;
    }

    if (g_down && !state.count) {
        state.count = 1;
        state.touches[0].x = g_pointer.x;
        state.touches[0].y = g_pointer.y;
    }
}

auto ClaimedButtons() -> u64 {
    return IsShown() ? Click(g_pointer.side) : 0;
}

void Draw(NVGcontext* vg) {
    if (!IsShown()) {
        return;
    }

    const float x = g_pointer.x;
    const float y = g_pointer.y;
    nvgResetScissor(vg);

    nvgBeginPath(vg);
    nvgMoveTo(vg, x - 1.5f, y - 2.5f);
    nvgLineTo(vg, x - 1.5f, y + 21.f);
    nvgLineTo(vg, x + 16.f, y + 15.5f);
    nvgClosePath(vg);
    nvgFillColor(vg, nvgRGBA(20, 24, 32, 235));
    nvgFill(vg);

    nvgBeginPath(vg);
    nvgMoveTo(vg, x, y);
    nvgLineTo(vg, x, y + 17.f);
    nvgLineTo(vg, x + 12.5f, y + 13.f);
    nvgClosePath(vg);
    nvgFillColor(vg, nvgRGBA(250, 252, 255, 255));
    nvgFill(vg);
}

} // namespace sphaira::joycon_mouse

#endif // __SWITCH2__
