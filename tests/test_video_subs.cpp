// Host test for sphaira/source/video/video_subs.cpp (subtitle text of the video player)
// LINK: sphaira/source/video/video_subs.cpp

#include "../sphaira/source/video/video_subs.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::video;

int main() {
    const auto cues = ParseSrt("\xEF\xBB\xBF" "1\r\n00:00:01,500 --> 00:00:03,000\r\n<i>Hello</i>\r\nworld\r\n\r\n"
                               "2\r\n01:02:03.250 --> 01:02:05,000\r\n{\\an8}Top\r\n");
    assert(cues.size() == 2);
    assert(cues[0].start == 1.5 && cues[0].end == 3.0);
    assert(cues[0].text == "Hello\nworld");
    assert(cues[1].start == 3723.25 && cues[1].text == "Top");

    assert(AssEventText("0,0,Default,,0,0,0,,Line one\\NLine {\\i1}two,with comma") == "Line one\nLine two,with comma");

    // a cue read twice is kept once; the list stays sorted
    std::vector<Cue> list;
    InsertCue(list, {5.0, 6.0, "b"});
    InsertCue(list, {1.0, 2.0, "a"});
    InsertCue(list, {5.0, 6.0, "b"});
    assert(list.size() == 2 && list[0].text == "a" && list[1].text == "b");

    assert(ActiveText(list, 1.5) == "a");
    assert(ActiveText(list, 3.0).empty());
    assert(ActiveText(list, 5.9) == "b");
    assert(ActiveText(list, 6.0).empty());

    std::puts("video_subs: ok");
    return 0;
}
