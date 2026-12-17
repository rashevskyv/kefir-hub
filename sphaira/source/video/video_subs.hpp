#pragma once

// Plain-text subtitles for the video player: the .srt next to the file and the text streams of the
// container (subrip, ass, mov_text, webvtt). No libnx, no FFmpeg: this header is covered by a host test.
// Pictures subtitles (PGS, DVD) and ASS styling are not handled; the text is drawn plain with an outline.

#include <string>
#include <string_view>
#include <vector>

namespace sphaira::video {

struct Cue {
    double start{};
    double end{};
    std::string text; // lines are separated by '\n'
};

// "1\n00:00:01,000 --> 00:00:03,500\nHello\n\n"; a BOM, CRLF and <i>, {\an8} tags are accepted.
auto ParseSrt(std::string_view data) -> std::vector<Cue>;

// An FFmpeg ASS event "ReadOrder,Layer,Style,Name,MarginL,MarginR,MarginV,Effect,Text" -> the plain text.
auto AssEventText(std::string_view event) -> std::string;

// Removes <tags>, {overrides}; "\N" becomes a new line, "\h" a space.
auto StripMarkup(std::string_view text) -> std::string;

// Keeps the cue list sorted by start. A cue with the same start and text is dropped (a seek reads it again).
void InsertCue(std::vector<Cue>& cues, Cue cue);

// The text to show at `time`, '\n' separated; empty when no cue is active. The cues of a time overlap rarely.
auto ActiveText(const std::vector<Cue>& cues, double time) -> std::string;

} // namespace sphaira::video
