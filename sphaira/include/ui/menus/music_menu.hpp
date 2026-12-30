#pragma once

#include "ui/menus/menu_base.hpp"
#include "fs.hpp"
#include "media_picture.hpp"

#include <atomic>
#include <vector>

namespace sphaira::ui::menu::music {

// the formats the built-in decoders (KaiPlayer's, with FFmpeg) play.
inline constexpr std::string_view EXTENSIONS[] = {"mp3", "flac", "wav", "ogg", "oga", "dsf", "dff", "m4a", "m4b", "aac", "opus"};

// plays one song; the other songs of the folder are on L / R.
struct Menu final : MenuBase {
    Menu(std::vector<fs::FsPath> paths, s64 index);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Music"; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

private:
    void Start(s64 index);
    void Stop();
    void ThreadLoop();
    void TakeCover();

    const std::vector<fs::FsPath> m_paths;
    s64 m_index{};
    Thread m_thread{};
    bool m_thread_running{};
    void* m_decoder{}; // Decoder*, owned; the thread alone reads it while it runs.
    double m_duration{};

    media::Thumbs m_covers{640}; // larger than on the screen: a dock has 1080 lines
    int m_cover{};               // the texture; the one before stays until the next is known
    s64 m_cover_of{-1};          // the song it was read for
    bool m_no_cover{};

    std::atomic<bool> m_quit{};
    std::atomic<bool> m_paused{};
    std::atomic<bool> m_ended{};
    std::atomic<bool> m_failed{}; // no sound output
    std::atomic<double> m_position{};
    std::atomic<int> m_seek{}; // seconds to jump by, taken by the thread
};

} // namespace sphaira::ui::menu::music
