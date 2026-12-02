#include "battery_charge.hpp"
#include "app.hpp"
#include "auto_update.hpp"
#include "log.hpp"
#include "ntp.hpp"
#include "haze_helper.hpp"
#include "ftpsrv_helper.hpp"
#include "web.hpp"
#include "hats_version.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"
#include "ui/menus/settings/settings_internal.hpp"
#include "ui/menus/menu_base.hpp"
#include "ui/layout.hpp"
#include "ui/nvg_util.hpp"
#include "i18n.hpp"
#include "utils/utils.hpp"
#if DOCS_DEMO
#include "demo/demo_data.hpp"
#endif

#include <switch.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <sys/statvfs.h>

namespace {
// newlib's localtime_r reads the zone once at process start. The clock in the header must follow
// a zone changed in System Settings while the Hub is open, so ask the time service every refresh.
// The rule (16 KiB) is reloaded only when the location name changes.
void LocalTime(time_t t, tm& out) {
    static TimeZoneRule rule;
    static TimeLocationName loaded_name;
    static bool loaded = false;

    TimeLocationName name{};
    if (R_SUCCEEDED(timeGetDeviceLocationName(&name)) &&
        (!loaded || std::memcmp(&name, &loaded_name, sizeof(name)))) {
        if (R_SUCCEEDED(timeLoadTimeZoneRule(&name, &rule))) {
            loaded_name = name;
            loaded = true;
        }
    }

    TimeCalendarTime cal{};
    TimeCalendarAdditionalInfo info{};
    if (!loaded || R_FAILED(timeToCalendarTime(&rule, static_cast<u64>(t), &cal, &info))) {
        localtime_r(&t, &out);
        return;
    }
    out = {};
    out.tm_year = cal.year - 1900;
    out.tm_mon = cal.month - 1;
    out.tm_mday = cal.day;
    out.tm_hour = cal.hour;
    out.tm_min = cal.minute;
    out.tm_sec = cal.second;
    out.tm_wday = static_cast<int>(info.wday);
    out.tm_yday = static_cast<int>(info.yday);
    out.tm_isdst = static_cast<int>(info.DST);
}

NVGcolor ParseColor(const std::string& str, NVGcolor fallback) {
    if (str.empty()) return fallback;
    std::string_view val = str;
    if (val.starts_with("0x")) {
        val = val.substr(2);
    } else {
        return fallback;
    }
    char* end;
    u32 c = std::strtoul(val.data(), &end, 16);
    if (!c && val.data() == end) {
        return fallback;
    }
    if (val.length() <= 6) {
        c <<= 8;
        c |= 0xFF;
    }
    return nvgRGBA((c >> 24) & 0xFF, (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
}
}

namespace sphaira::ui::menu {

auto MenuBase::GetPolledData(bool force_refresh) -> PolledData {
    static PolledData data{};
    static TimeStamp timestamp{};
    static TimeStamp storage_timestamp{};
    static bool has_init = false;

    if (!has_init) {
        has_init = true;
        force_refresh = true;
    }

    // update every second, do this in Draw because Update() isn't called if it
    // doesn't have focus.
    if (force_refresh || timestamp.GetSeconds() >= 1) {
        data.tm = {};
        data.battery_percetange = {};
        data.charger_type = {};
        data.type = {};
        data.status = {};
        data.strength = {};
        data.ip = {};
        data.mtp_running = haze::IsRunning() || App::IsMtpWaitingForPc();
        data.mtp_waiting = App::IsMtpWaitingForPc();
        data.ftp_running = ftpsrv::IsRunning();
        data.web_running = WebShareIsRunning();

        static std::string s_cached_sys_version{};
        static bool s_sys_version_loaded = false;
        if (!s_sys_version_loaded) {
            s_cached_sys_version = hats::getSystemVersionString();
            s_sys_version_loaded = true;
        }
        data.sys_version = s_cached_sys_version;

        static bool s_cached_usb3_enabled = false;
        static bool s_usb3_loaded = false;
        if (!s_usb3_loaded || force_refresh) {
#ifdef __SWITCH2__ // no Atmosphère: the same flag as the USB 3.0 row in Settings → Network
            s_cached_usb3_enabled = settings::Usb30DeviceEnabled();
#else
            s_cached_usb3_enabled = !settings::detail::IniValueEquals("/atmosphere/config/system_settings.ini", "usb", "usb30_force_enabled", "u8!0x0");
#endif
            s_usb3_loaded = true;
        }
        data.usb3_enabled = s_cached_usb3_enabled;
        data.is_emummc = App::IsEmummc();
#if DOCS_DEMO
        data.is_emummc = data.is_emummc || demo::EmuNand();
#endif

        const auto t = std::time(NULL) + ntp::GetDisplayOffset();
        LocalTime(t, data.tm);
        psmGetBatteryChargePercentage(&data.battery_percetange);
        psmGetChargerType(&data.charger_type);
        if (battery::charge::HizActive()) {
            data.charger_type = PsmChargerType_Unconnected; // the calibration's drain cut the charger's input: the indicator says so
        }
        nifmGetInternetConnectionStatus(&data.type, &data.strength, &data.status);
        nifmGetCurrentIpAddress(&data.ip);

        timestamp.Update();
    }

    // the access point name changes rarely and the profile fetch is a heavier
    // ipc than the ones above, poll it on its own slower cadence.
    static TimeStamp ssid_timestamp{};
    if (force_refresh || ssid_timestamp.GetSeconds() >= 5) {
        data.ssid.clear();
        if (data.ip && data.type == NifmInternetConnectionType_WiFi) {
            NifmNetworkProfileData profile{};
            if (R_SUCCEEDED(nifmGetCurrentNetworkProfile(&profile))) {
                auto& wireless = profile.wireless_setting_data;
                const auto len = std::min<size_t>(wireless.ssid_len, sizeof(wireless.ssid) - 1);
                wireless.ssid[len] = '\0';
                data.ssid = wireless.ssid;
            }
        }
        ssid_timestamp.Update();
    }

    // a running job may hold the card for seconds per call (a slow card filling with zeros); the UI
    // thread must not wait on it then, or buttons, HOME and sleep stop working. Keep the last values.
    if (force_refresh || (!App::GetProgressActive() && storage_timestamp.GetSeconds() >= 15)) {
        fs::GetStorageSpaces(&data.nand_free, &data.nand_total, &data.sd_free, &data.sd_total);
        storage_timestamp.Update();
    }

    return data;
}

MenuBase::MenuBase(const std::string& title, u32 flags) : m_title{title}, m_flags{flags} {
    // this->SetParent(this);
    this->SetPos(30, 87, 1220 - 30, 646 - 87);
    SetAction(Button::SELECT, Action{App::HandleMinus});
}

MenuBase::~MenuBase() {
}

void MenuBase::Update(Controller* controller, TouchInfo* touch) {
    Widget::Update(controller, touch);
    if (m_on_tab && touch->is_clicked) {
        if (const auto tab = tab_bar::Hit(touch, m_tabs.size()); tab >= 0 && tab != m_tab) {
            m_on_tab(tab);
        }
    }
}

void MenuBase::SetTabBar(std::vector<std::string> names, s64 selected, std::function<void(s64)> on_select) {
    m_tabs = std::move(names);
    m_tab = selected;
    m_on_tab = std::move(on_select);
    if (m_tab > 0) {
        SetAction(Button::L, Action{"Previous tab"_i18n, [this]() { m_on_tab(m_tab - 1); }});
    }
    if (m_tab + 1 < static_cast<s64>(m_tabs.size())) {
        SetAction(Button::R, Action{"Next tab"_i18n, [this]() { m_on_tab(m_tab + 1); }});
    }
}

namespace tab_bar {

void Draw(NVGcontext* vg, Theme* theme, std::span<const std::string> names, s64 selected) {
    const float item_w = (W - GAP * (names.size() - 1)) / names.size();
    const float body_top = BOTTOM;
    const float radius = 8.f;

    for (size_t i = 0; i < names.size(); i++) {
        if (static_cast<s64>(i) == selected) {
            continue;
        }
        const float x = X + i * (item_w + GAP);
        const float y = TOP + 5.f;
        gfx::drawRectVarying(vg, Vec4{x, y, item_w, body_top - y}, theme->GetColour(ThemeEntryID_GRID), radius, radius, 0.f, 0.f);
        gfx::drawText(vg, x + item_w * 0.5f, (y + body_top) * 0.5f, 20.f, theme->GetColour(ThemeEntryID_TEXT_INFO), names[i].c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }

    gfx::drawRect(vg, X, body_top, W, 1.f, theme->GetColour(ThemeEntryID_LINE));

    if (selected >= 0 && selected < static_cast<s64>(names.size())) {
        const float x = X + selected * (item_w + GAP);
        gfx::drawRectVarying(vg, Vec4{x, TOP, item_w, body_top - TOP + 1.f}, theme->GetColour(ThemeEntryID_POPUP), radius, radius, 0.f, 0.f);
        gfx::drawRectVarying(vg, Vec4{x, TOP, item_w, 3.f}, theme->GetColour(ThemeEntryID_HIGHLIGHT_1), radius, radius, 0.f, 0.f);
        gfx::drawTextBold(vg, x + item_w * 0.5f, (TOP + body_top) * 0.5f, 20.f, theme->GetColour(ThemeEntryID_TEXT), names[selected].c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
}

auto Hit(const TouchInfo* touch, size_t count) -> s64 {
    if (!count || !touch->in_range(Vec4{X, TOP, W, H})) {
        return -1;
    }
    const float item_w = (W - GAP * (count - 1)) / count;
    return std::clamp<s64>((touch->cur.x - X) / (item_w + GAP), 0, count - 1);
}

} // namespace tab_bar

void MenuBase::Draw(NVGcontext* vg, Theme* theme) {
    DrawElement(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, ThemeEntryID_BACKGROUND);

    if (App::GetAnimatedWavesEnable()) {
        // Draw animated waves at the bottom of the screen
        const float time = static_cast<float>(armTicksToNs(armGetSystemTick())) / 1'000'000'000.f;

        // Determine if light theme or dark theme based on background color brightness
        auto bg_color = theme->GetColour(ThemeEntryID_BACKGROUND);
        float brightness = 0.299f * bg_color.r + 0.587f * bg_color.g + 0.114f * bg_color.b;
        bool is_light = brightness > 0.5f;

        NVGcolor col1, col2;
        if (is_light) {
            std::string custom_color_str = App::GetWaveColorLight();
            if (!custom_color_str.empty()) {
                col1 = ParseColor(custom_color_str, theme->GetColour(ThemeEntryID_HIGHLIGHT_1));
                col2 = col1;
            } else {
                col1 = theme->GetColour(ThemeEntryID_HIGHLIGHT_1);
                col2 = theme->GetColour(ThemeEntryID_HIGHLIGHT_2);
            }
        } else {
            std::string custom_color_str = App::GetWaveColorDark();
            if (!custom_color_str.empty()) {
                col1 = ParseColor(custom_color_str, theme->GetColour(ThemeEntryID_HIGHLIGHT_1));
                col2 = col1;
            } else {
                col1 = theme->GetColour(ThemeEntryID_HIGHLIGHT_1);
                col2 = theme->GetColour(ThemeEntryID_HIGHLIGHT_2);
            }
        }

        auto draw_wave = [&](float base_y, float amp, float freq, float speed, NVGcolor color) {
            nvgBeginPath(vg);
            nvgMoveTo(vg, 0.f, SCREEN_HEIGHT);
            const float phase = time * speed;
            for (float x = 0.f; x <= SCREEN_WIDTH; x += 15.f) {
                float y = base_y + amp * std::sin(x * freq + phase);
                nvgLineTo(vg, x, y);
            }
            nvgLineTo(vg, SCREEN_WIDTH, SCREEN_HEIGHT);
            nvgClosePath(vg);
            nvgFillColor(vg, color);
            nvgFill(vg);
        };

        // Layer 1 (Back wave)
        col1.a = 0.15f;
        draw_wave(670.f, 15.f, 0.004f, 1.2f, col1);

        // Layer 2 (Middle wave)
        col2.a = 0.20f;
        draw_wave(685.f, 10.f, 0.007f, -0.8f, col2);

        // Layer 3 (Front wave)
        col1.a = 0.30f;
        draw_wave(695.f, 8.f, 0.005f, 1.6f, col1);
    }

    if (!m_tabs.empty()) {
        tab_bar::Draw(vg, theme, m_tabs, m_tab);
    }
}



void MenuBase::SetTitle(std::string title) {
    if (m_title != title) {
        m_scroll_title.Reset(title);
    }
    m_title = std::move(title);
}

void MenuBase::SetTitleStats(std::string top, std::string bottom) {
    m_title_stat_top = std::move(top);
    m_title_stat_bottom = std::move(bottom);
}

void MenuBase::SetTitleSubHeading(std::string sub_heading, bool top_row) {
    if (m_title_sub_heading_top_row != top_row || sub_heading.empty()) {
        m_scroll_title_sub_heading.Reset(sub_heading);
    }
    m_title_sub_heading = std::move(sub_heading);
    m_title_sub_heading_top_row = top_row;
}

void MenuBase::SetSubHeading(std::string sub_heading) {
    m_sub_heading = sub_heading;
}

void MenuBase::SetStorageHighlight(u64 nand_bytes, u64 sd_bytes) {
    m_nand_highlight = nand_bytes;
    m_sd_highlight = sd_bytes;
    m_nand_focus = 0;
    m_sd_focus = 0;
    m_storage_highlight_active = true;
    m_storage_projection = false;
    m_storage_install_progress = false;
}

void MenuBase::SetStorageProjection(u64 nand_bytes, u64 sd_bytes, u64 nand_focus, u64 sd_focus) {
    m_nand_highlight = nand_bytes;
    m_sd_highlight = sd_bytes;
    m_nand_focus = std::min(nand_focus, nand_bytes);
    m_sd_focus = std::min(sd_focus, sd_bytes);
    m_storage_highlight_active = true;
    m_storage_projection = true;
    m_storage_install_progress = false;
}

void MenuBase::SetStorageInstallProgress(u64 nand_written, u64 nand_total, u64 sd_written, u64 sd_total) {
    m_nand_highlight = nand_total;
    m_sd_highlight = sd_total;
    m_nand_focus = std::min(nand_written, nand_total);
    m_sd_focus = std::min(sd_written, sd_total);
    m_storage_highlight_active = (nand_total > 0 || sd_total > 0);
    m_storage_projection = false;
    m_storage_install_progress = (nand_total > 0 || sd_total > 0);
}

void MenuBase::ClearStorageHighlight() {
    m_nand_highlight = 0;
    m_sd_highlight = 0;
    m_nand_focus = 0;
    m_sd_focus = 0;
    m_storage_highlight_active = false;
    m_storage_projection = false;
    m_storage_install_progress = false;
}

} // namespace sphaira::ui::menu
