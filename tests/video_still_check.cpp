// The covers and the frames that become icons and thumbnails. tests/test_video_still.sh makes the files.
#include "../sphaira/source/video/video_still.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace sphaira::video;
using Kind = StillAsk::Kind;

namespace {

int g_line;
std::string g_what; // the last file and time
#define AT (g_line = __LINE__)
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d, %s: %s\n", g_line, g_what.c_str(), #x); std::exit(1); } } while (0)

auto Read(const std::string& path, Kind kind, double time = 0, int side = 1000, int max_pixels = 0) -> Still {
    g_what = path + " at " + std::to_string(time);
    return ReadStill({path.c_str(), kind, side, time, max_pixels}, [] { return false; });
}

// 'r', 'g', 'b': the colour of a point, from the middle of the picture in shares of its half
auto Colour(const Still& s, double x = 0, double y = 0) -> char {
    CHECK(s);
    const auto p = s.rgba.data() + (static_cast<int>(s.h * (0.5 + y / 2)) * s.w + static_cast<int>(s.w * (0.5 + x / 2))) * 4;
    CHECK(p[3] == 255);
    if (p[0] > 200 && p[1] < 60 && p[2] < 60) return 'r';
    if (p[1] > 200 && p[0] < 60 && p[2] < 60) return 'g';
    if (p[2] > 200 && p[0] < 60 && p[1] < 60) return 'b';
    return '?';
}

} // namespace

int main(int, char** argv) {
    const std::string dir = std::string{argv[1]} + "/";

    // the exact frame, with one key frame at the start, with many, and without an index. A path without '/' goes
    // through our own reader.
    for (const auto& file : {dir + "one_key.mp4", std::string{"one_key.mp4"}, dir + "keys.mkv", std::string{"keys.ts"}}) {
        for (const auto& [time, colour] : {std::pair{0.0, 'r'}, {2.96, 'r'}, {3.0, 'g'}, {17.4, 'g'}, {29.96, 'g'}, {30.0, 'b'}, {59.9, 'b'}, {99.0, 'b'}}) {
            AT;
            const auto s = Read(file, Kind::Frame, time);
            CHECK(s.w == 320 && s.h == 180);
            CHECK(Colour(s) == colour);
        }
    }

    AT; // a tenth of 60 s is in the green part, and the picture gets small
    const auto thumb = Read(dir + "keys.mkv", Kind::Thumb, 0, 160);
    CHECK(thumb.w == 160 && thumb.h == 90 && Colour(thumb) == 'g');
    AT; // a film that has a cover shows it
    const auto covered = Read(dir + "covered.mkv", Kind::Thumb, 0, 320);
    CHECK(covered.w == 320 && covered.h == 200 && Colour(covered) == 'r');
    AT; // but a frame of it is a frame
    CHECK(Colour(Read(dir + "covered.mkv", Kind::Frame, 40)) == 'b');
    AT; // too large for the memory
    CHECK(!Read(dir + "keys.mkv", Kind::Thumb, 0, 160, 100 * 100));

    AT; // turned a quarter to the left: the right side is at the top
    const auto turned = Read(dir + "turned.mp4", Kind::Frame);
    CHECK(turned.w == 180 && turned.h == 320);
    CHECK(Colour(turned, 0, -0.8) == 'b' && Colour(turned, 0, 0.8) == 'r');
    AT; // wide pixels
    const auto wide = Read(dir + "wide.mp4", Kind::Frame);
    CHECK(wide.w == 640 && wide.h == 180);

    for (const auto name : {"song.mp3", "song.flac", "song.m4a"}) {
        AT;
        const auto s = Read(dir + name, Kind::Cover, 0, 320);
        CHECK(s.w == 320 && s.h == 200 && Colour(s) == 'r');
    }
    AT; // no cover is an answer, a file that does not open is not
    const auto plain = Read(dir + "plain.wav", Kind::Cover);
    CHECK(!plain && !plain.failed);
    const auto broken = Read(dir + "broken.mp4", Kind::Thumb);
    CHECK(!broken && !broken.failed);
    CHECK(Read(dir + "missing.mp4", Kind::Thumb).failed);
    CHECK(Read("missing.mp4", Kind::Thumb).failed);
    AT; // stopped
    const auto path = dir + "keys.mkv";
    CHECK(ReadStill({path.c_str(), Kind::Thumb, 160}, [] { return true; }).failed);

    std::puts("ok  video_still");
}
