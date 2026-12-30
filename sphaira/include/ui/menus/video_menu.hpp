#pragma once

#include "ui/menus/menu_base.hpp"
#include "ui/menus/video_brightness.hpp"
#include "ui/menus/video_osd.hpp"
#include "fs.hpp"
#include "video/video_engine.hpp"

#include <functional>
#include <memory>

#ifndef __SWITCH2__
namespace sphaira::video { struct Renderer; }
#else
namespace sphaira::video { class Nv12Picture; }
#endif

namespace sphaira::ui::menu::video {

inline constexpr std::string_view EXTENSIONS[] = {"mp4", "mkv", "avi", "mov", "m4v", "webm", "ts", "m2ts", "mts", "mpg", "mpeg", "m2v", "vob", "flv", "wmv", "3gp", "ogv"};

// full screen player (video/video_engine.hpp), audout plays the sound. Switch 2: the hardware decodes where it can and
// GLES draws the picture below nanovg, else FFmpeg decodes on the CPU and the picture goes through nanovg.
// Switch 1: the hardware decodes where it can and the GPU draws the picture below nanovg.
// The controls and the look follow KaiVideo (MIT, github.com/mizuiroame/kaivideo).
struct Menu final : MenuBase {
    // pick: the film only gives a picture. It gets the time of the frame in sight at each A (video_pick.cpp).
    explicit Menu(const fs::FsPath& path, std::function<void(double)> pick = {});
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Video"; }
    auto WantsChrome() const -> bool override { return false; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

private:
    // a press counts at once, then again while it is held. The pad's own repeat is not used.
    struct Repeat {
        int dir{};
        double wait{};
        auto Fire(int held, double dt, double next) -> bool; // held: -1, 0, 1
    };

    void Buttons(Controller* controller, double dt);
    void Jumps(Controller* controller, double dt); // 5 s and 1 min
    void Pick(Controller* controller, TouchInfo* touch, double dt);
    void Step(int dir);                            // one frame
    void Panel(Controller* controller);
    void Touch(TouchInfo* touch);
    void Sticks(Controller* controller, double dt);
    void Fill();                                   // m_osd from the state
    auto BuildRows() -> std::vector<Row>;
    void OpenPanel(PanelKind kind);
    void TogglePanel(PanelKind kind);
    void MoveCursor(int dir);
    void Activate();
    void Adjust(int dir);
    void ChangeVolume(int delta);
    void ShowBar();
    auto BarVisible() const -> bool;

    const fs::FsPath m_path;
    sphaira::video::Engine m_engine;
    Osd m_osd;
    Brightness m_brightness;

    void SavePosition(bool ended);

    u64 m_last_tick{};
    u64 m_save_tick{};
    u64 m_bar_until{};
    bool m_bar_hidden{};
    bool m_ended{};
    PanelKind m_panel{PanelKind::None};
    int m_cursor{};
    int m_picture{};               // 0 fit, 1 fill, 2 original
    double m_scrub{-1};
    Repeat m_repeat{};      // the D-pad: 5 s
    Repeat m_big{};         // L / R: 1 min
    u64 m_volume_until{};
    u64 m_brightness_until{};
    u64 m_dry_since{};
    std::vector<double> m_chapter_times;
    bool m_chapters_loaded{};

    const std::function<void(double)> m_pick;
    Repeat m_step{};        // ZL / ZR: one frame
    double m_shown{-1};     // the time of the frame in sight
    bool m_pick_ready{};
    bool m_stepped{};       // the sound did not follow the steps

#ifdef __SWITCH2__
    int m_image{};
    int m_image_w{}, m_image_h{}, m_rotation{};
    std::unique_ptr<sphaira::video::Nv12Picture> m_nv12; // pictures of the hardware decoder, in place of m_image
#else
    std::unique_ptr<sphaira::video::Renderer> m_renderer; // made at the first frame
#endif
};

} // namespace sphaira::ui::menu::video
