#pragma once

#include "ui/menus/menu_base.hpp"
#include "fs.hpp"
#include "video/video_engine.hpp"

namespace sphaira::ui::menu::video {

inline constexpr std::string_view EXTENSIONS[] = {"mp4", "mkv", "avi", "mov", "m4v", "webm", "ts", "m2ts", "mts", "mpg", "mpeg", "m2v", "vob", "flv", "wmv"};

// full screen player: FFmpeg decodes on the CPU (video/video_engine.hpp), audout plays the sound.
struct Menu final : MenuBase {
    Menu(const fs::FsPath& path);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Video"; }
    auto WantsChrome() const -> bool override { return false; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

private:
    const fs::FsPath m_path;
    sphaira::video::Engine m_engine;
    u64 m_osd_until{};
    int m_image{};
    int m_image_w{}, m_image_h{};
};

} // namespace sphaira::ui::menu::video
