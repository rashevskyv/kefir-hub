// Host test for sphaira/include/video_resume.hpp (where each video was stopped)

#include "video_resume.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::video_resume;

int main() {
    std::vector<Entry> list;
    Update(list, {"/a.mkv", 100.0, 1000.0, 1});
    Update(list, {"smb2:/b.mp4", 50.0, 60.0, 2});
    assert(list.size() == 2);

    // same path: replaced, and the newest goes last
    Update(list, {"/a.mkv", 200.0, 1000.0, 3});
    assert(list.size() == 2 && list.back().path == "/a.mkv" && list.back().position == 200.0);

    // stopped in the first seconds: forgotten
    Update(list, {"/a.mkv", 2.0, 1000.0, 4});
    assert(list.size() == 1 && Find(list, "/a.mkv") == nullptr);

    // bounded: the oldest go
    std::vector<Entry> many;
    for (int i = 0; i < 12; i++) {
        Update(many, {"/f" + std::to_string(i), 10.0, 100.0, static_cast<uint64_t>(i)}, 10);
    }
    assert(many.size() == 10 && many.front().path == "/f2" && many.back().path == "/f11");

    // watched / start position
    assert(Watched({"x", 96.0, 100.0, 0}) && !Watched({"x", 94.0, 100.0, 0}) && !Watched({"x", 5.0, 0.0, 0}));
    assert(StartPosition({"x", 100.0, 1000.0, 0}) == 97.0);
    assert(StartPosition({"x", 990.0, 1000.0, 0}) == 0.0);
    assert(StartPosition({"x", 4.0, 1000.0, 0}) == 0.0);
    assert(Fraction({"x", 250.0, 1000.0, 0}) == 0.25 && Fraction({"x", 5.0, 0.0, 0}) == 0.0);

    // round trip; a path with spaces and a bad line
    std::vector<Entry> in;
    Update(in, {"/my videos/film one.mkv", 61.5, 7200.0, 1234567890123ULL});
    Update(in, {"ums0:/c.avi", 30.0, 90.0, 5});
    const auto text = Serialize(in) + "garbage line\n-1.0\t5\t1\t/neg.mkv\n";
    const auto out = Parse(text);
    assert(out.size() == 2);
    assert(out[0].path == "/my videos/film one.mkv" && out[0].position == 61.5 && out[0].duration == 7200.0 && out[0].time == 1234567890123ULL);
    assert(out[1].path == "ums0:/c.avi");

    std::puts("video_resume: ok");
    return 0;
}
