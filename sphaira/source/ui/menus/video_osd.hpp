#pragma once

// What the video player draws over the picture: the bottom bar, the list panel, the volume and
// brightness sliders, the subtitle text. The look follows KaiVideo (MIT, github.com/mizuiroame/kaivideo).
// The menu fills an Osd each frame; HitTest() maps a tap to what it hit.

#include "ui/types.hpp"
#include "nanovg.h"

#include <string>
#include <vector>

namespace sphaira::ui::menu::video {

enum class PanelKind { None, Audio, CC, Playback };

struct Row {
    enum class Kind { Item, Setting, Separator };
    Kind kind{Kind::Item};
    int id{};
    std::string label;
    std::string value;   // Setting: the current value; Item: the text on the right (a chapter time)
    bool checked{};
};

struct Osd {
    bool bar{};
    bool pick{};                     // the film gives a picture for an icon: no lists, other buttons
    bool paused{};
    std::string title, info;
    double position{}, duration{};
    double scrub{-1};                // >= 0 while the stick scrubs: where it goes
    std::vector<double> chapters;    // start times, for the ticks on the progress bar
    PanelKind panel{PanelKind::None};
    std::string panel_title;
    std::vector<Row> rows;
    int cursor{};
    float volume{-1};                // 0..1 while the slider shows, < 0 hidden
    std::string volume_text;
    float brightness{-1};
    std::string brightness_text;
    std::string subtitle;            // '\n' separated
    std::string status;              // "Buffering..." in the middle
    float dim{};                     // black overlay, 0..1 (when the console cannot dim the screen)
};

enum class Hit { None, Back, Pause, Playback, Audio, CC, Seek, Row, Outside };

struct HitResult {
    Hit what{Hit::None};
    float fraction{};   // Seek: 0..1 along the bar
    int row{-1};        // Row: index in Osd::rows
};

auto HitTest(const Osd& osd, float x, float y) -> HitResult;
void DrawOsd(NVGcontext* vg, const Theme* theme, const Osd& osd);

auto FormatClock(double seconds) -> std::string;

} // namespace sphaira::ui::menu::video
