#pragma once

#include "ui/menus/menu_base.hpp"
#include "fs.hpp"

#include <atomic>
#include <deque>
#include <string>
#include <vector>

namespace sphaira::ui::menu::video {

inline constexpr std::string_view EXTENSIONS[] = {"mp4", "mkv", "avi", "mov", "m4v", "webm", "ts", "m2ts", "mts", "mpg", "mpeg", "m2v", "vob", "flv", "wmv"};

// full screen player: FFmpeg decodes on the CPU, audout plays the sound.
struct Menu final : MenuBase {
    Menu(const fs::FsPath& path);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Video"; }
    auto WantsChrome() const -> bool override { return false; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

private:
    struct Frame {
        double time;
        std::vector<u8> rgba;
    };

    void ThreadLoop();
    void Decode();

    const fs::FsPath m_path;
    Thread m_thread{};
    bool m_thread_running{};

    Mutex m_mutex{};
    std::deque<Frame> m_frames{}; // under m_mutex
    int m_width{}, m_height{};    // under m_mutex, of the frames
    bool m_resync{true};          // under m_mutex: the clock jumps to the next frame
    std::string m_error{};        // under m_mutex

    std::atomic<bool> m_quit{};
    std::atomic<bool> m_paused{};
    std::atomic<bool> m_eof{};
    std::atomic<int> m_seek{};    // seconds to jump by, taken by the thread
    std::atomic<double> m_clock{};
    std::atomic<double> m_duration{};

    u64 m_tick{};
    u64 m_osd_until{};
    int m_image{};
    int m_image_w{}, m_image_h{};
};

} // namespace sphaira::ui::menu::video
