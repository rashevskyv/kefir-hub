#pragma once

#include "ui/widget.hpp"
#include "ui/scrolling_text.hpp"
#include <functional>
#include <span>
#include <string>
#include <vector>

namespace sphaira::ui::menu {

enum MenuFlag {
    MenuFlag_None = 0,
    MenuFlag_Tab = 1 << 1,
    // a row of tabs under the header (SetTabBar); the grid layouts move down to make room.
    MenuFlag_TabBar = 1 << 2,
};

// the tab row the saves screen and the Switch 2 games screen share
namespace tab_bar {
inline constexpr float X = 40.f;
inline constexpr float W = 1200.f;
inline constexpr float TOP = 94.f;
inline constexpr float H = 44.f;
inline constexpr float GAP = 4.f;
inline constexpr float BOTTOM = TOP + H;
void Draw(NVGcontext* vg, Theme* theme, std::span<const std::string> names, s64 selected);
// the tab under a tap, -1 when the tap is not on the row
auto Hit(const TouchInfo* touch, size_t count) -> s64;
} // namespace tab_bar

struct PolledData {
    struct tm tm{};
    u32 battery_percetange{};
    PsmChargerType charger_type{};
    NifmInternetConnectionType type{};
    NifmInternetConnectionStatus status{};
    u32 strength{};
    u32 ip{};
    // SSID of the connected access point, empty for ethernet / no connection.
    std::string ssid{};
    // Storage info (NAND built-in + SD card)
    s64 nand_free{};
    s64 nand_total{};
    s64 sd_free{};
    s64 sd_total{};
    // Background service status
    bool mtp_running{};
    bool mtp_waiting{}; // started, but no computer has answered yet
    bool ftp_running{};
    bool web_running{};
    bool usb3_enabled{};
    bool is_emummc{};
    // Full system version string (Kefir, firmware, AMS)
    std::string sys_version{};
};

struct MenuBase : Widget {
    MenuBase(const std::string& title, u32 flags);
    virtual ~MenuBase();

    virtual auto GetShortTitle() const -> const char* = 0;
    virtual void Update(Controller* controller, TouchInfo* touch);
    // draws the menu body only (background + waves). Subclasses call this
    // first, then draw their content on top.
    virtual void Draw(NVGcontext* vg, Theme* theme);

    // draws the header and footer. App calls this once the whole menu body is
    // down, so the chrome always wins over content that overflows its band.
    // Parts of the header covered by a panel stacked above are skipped rather
    // than drawn underneath it - see ui/layout.hpp.
    void DrawChrome(NVGcontext* vg, Theme* theme);

    // menus that replace the standard chrome with their own (the image viewer)
    // opt out here.
    auto WantsChrome() const -> bool override {
        return true;
    }

    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Page; }

    auto IsMenu() const -> bool override {
        return true;
    }

    auto GetChromeOwner() -> MenuBase* override {
        return this;
    }

    void SetTitle(std::string title);
    // two pages slide under one header (MainMenu): `shown` is how much of this page is on screen, `side` where it
    // stands beside `other` (-1 left, 1 right). No other page: at rest.
    void SetTitleSlide(MenuBase* other, float shown = 1.f, float side = 0.f) {
        m_slide_other = other;
        m_slide_shown = shown;
        m_slide_side = side;
    }
    // a folder inside this menu is a level of its own: SetTitle names it, and the path above it ends with this name.
    // Empty at the top level.
    void SetParentTitle(std::string title) { m_parent_title = std::move(title); }
    void SetTitleSubHeading(std::string sub_heading, bool top_row = false);
    // two small stacked lines drawn right after the title (top / bottom).
    // The title sub heading shifts right to make room. Empty strings hide it.
    void SetTitleStats(std::string top, std::string bottom);
    void SetSubHeading(std::string sub_heading);
    void SetStorageHighlight(u64 nand_bytes, u64 sd_bytes);
    // like SetStorageHighlight, but the bytes are *planned* usage: the segment
    // is drawn extending from the used region into the free space (red when it
    // does not fit) and the label shows "+size". Used by the install queue.
    // The optional focus bytes are the part of that projection belonging to the
    // package in focus; they are drawn in a second colour at the head of the
    // segment and shown as "+focus / +total".
    void SetStorageProjection(u64 nand_bytes, u64 sd_bytes, u64 nand_focus = 0, u64 sd_focus = 0);
    // Active package progress during installation: draws remaining bytes
    // (total - written) as a yellow segment on the destination drive,
    // while the label of that drive alternates (slide) between "free / total" and "written / total".
    void SetStorageInstallProgress(u64 nand_written, u64 nand_total, u64 sd_written, u64 sd_total);
    void ClearStorageHighlight();

    void SetShowStorage(bool show) {
        m_show_storage = show;
    }

    auto ShowStorage() const -> bool {
        return m_show_storage;
    }

    auto GetTitle() const {
        return m_title;
    }

    auto IsTab() const -> bool {
        return m_flags & MenuFlag_Tab;
    }

    auto HasTabBar() const -> bool {
        return m_flags & MenuFlag_TabBar;
    }

    // needs MenuFlag_TabBar. L / R and a tap call on_select with the tab to go to.
    void SetTabBar(std::vector<std::string> names, s64 selected, std::function<void(s64)> on_select);

    static auto GetPolledData(bool force_refresh = false) -> PolledData;

    // the background of every page, with its lines or waves
    static void DrawBackdrop(NVGcontext* vg, Theme* theme);

private:
    // the pages under this one, the main screen first
    auto Parents() const -> std::vector<const MenuBase*>;
    // the line above the title: the way back to the main screen ("Tools › Game tools ›"), there the version
    auto PathText() const -> std::string;
    // the left half of the header: the row above the title (version or way back, path, counter), the title, its
    // stats and sub heading. status_left: where the status block begins. alpha and dx: all but the path, which
    // path_row draws or leaves out.
    void DrawTitle(NVGcontext* vg, Theme* theme, float title_x, float start_y, float status_left, bool draw_status, float alpha, float dx, bool path_row);

    MenuBase* m_slide_other{}; // SetTitleSlide
    float m_slide_shown{1.f};
    float m_slide_side{};

    std::string m_title{};
    std::string m_parent_title{};
    std::string m_title_sub_heading{};
    bool m_title_sub_heading_top_row{false};
    std::string m_sub_heading{};
    std::string m_title_stat_top{};
    std::string m_title_stat_bottom{};

    ScrollingText m_scroll_title{};
    ScrollingText m_scroll_title_sub_heading{};
    ScrollingText m_scroll_sub_heading{};
    ScrollingText m_scroll_network{};

    // left edge of the status block (storage bars), measured while drawing it.
    // The sub heading parks against it, so it has to survive the frame.
    float m_status_left_x{SCREEN_WIDTH - 60.f};

    u64 m_nand_highlight{};
    u64 m_sd_highlight{};
    // in projection mode: the share of the projection for the package in focus;
    // in install progress mode: cumulative bytes written so far for this package.
    u64 m_nand_focus{};
    u64 m_sd_focus{};
    bool m_storage_highlight_active{};
    bool m_storage_projection{};
    bool m_storage_install_progress{};
    bool m_show_storage{true};

    u32 m_flags{};

    std::vector<std::string> m_tabs{};
    s64 m_tab{};
    std::function<void(s64)> m_on_tab{};
};

} // namespace sphaira::ui::menu
