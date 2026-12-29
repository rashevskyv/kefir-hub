// Jumps in files without a list of key frames (.ts, .m2ts, .mpg, .vob). tests/test_video_keyframe.sh makes the
// files (60 s, a key frame each 10 s) and builds this with the FFmpeg of the PC.
#include "../sphaira/source/video/video_keyframe.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

using namespace sphaira::video;

#define CHECK(x) do { if (!(x)) { std::printf("FAIL %s, target %.1f, forward %d: %s\n", path, target, forward, #x); std::exit(1); } } while (0)

int main(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        const auto path = argv[i];
        double target{};
        bool forward{};
        AVFormatContext* format{};
        CHECK(avformat_open_input(&format, path, nullptr, nullptr) >= 0 && avformat_find_stream_info(format, nullptr) >= 0);
        CHECK(HasNoIndex(format));
        const int video = av_find_best_stream(format, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        const double origin = format->start_time / static_cast<double>(AV_TIME_BASE);

        // the size of the next picture packet, 0 at the end. A row of sizes tells a place in the file.
        const auto next = [&] {
            auto packet = av_packet_alloc();
            int size = 0;
            while (!size && av_read_frame(format, packet) >= 0) {
                size = packet->stream_index == video ? packet->size : 0;
                av_packet_unref(packet);
            }
            av_packet_free(&packet);
            return size;
        };
        std::vector<int> all;
        av_seek_frame(format, -1, 0, AVSEEK_FLAG_BYTE);
        while (const auto size = next()) {
            all.push_back(size);
        }
        CHECK(all.size() >= 1499);

        for (const double t : {0.0, 0.5, 9.5, 17.0, 25.3, 44.0, 58.5, 59.5}) {
            for (const bool f : {false, true}) {
                target = t;
                forward = f;
                Packets packets;
                const auto key = ReadFromKeyFrame({format, video, origin, target, forward, 24 << 20}, packets, [] { return false; });
                CHECK(!std::isnan(key));
                CHECK(!packets.list.empty() && packets.list[0]->stream_index == video && (packets.list[0]->flags & AV_PKT_FLAG_KEY));
                if (forward && key >= target) {
                    CHECK(key < target + 10.5);
                } else {
                    CHECK(!forward || target > 49); // back only when no key frame is ahead
                    CHECK(key <= std::max(target, 0.1) && key > target - 10.5);
                }
                // nothing is lost between the packets of the search and the ones the demuxer gives after them.
                std::vector<int> got;
                for (const auto packet : packets.list) {
                    if (packet->stream_index == video) {
                        got.push_back(packet->size);
                    }
                }
                const auto want = got.size() + 50;
                while (got.size() < want) {
                    const auto size = next();
                    if (!size) {
                        break;
                    }
                    got.push_back(size);
                }
                CHECK(std::search(all.begin(), all.end(), got.begin(), got.end()) != all.end());
            }
        }

        // a small limit: the search stops there, the demuxer has the rest.
        {
            Packets packets;
            target = 9.5;
            forward = false;
            CHECK(!std::isnan(ReadFromKeyFrame({format, video, origin, target, false, 50'000}, packets, [] { return false; })));
            int64_t bytes = 0;
            for (const auto packet : packets.list) {
                bytes += packet->size;
            }
            CHECK(bytes >= 50'000 && bytes < 200'000);
        }
        // the player closes or the user jumps again.
        Packets packets;
        CHECK(std::isnan(ReadFromKeyFrame({format, video, origin, 30, false, 24 << 20}, packets, [] { return true; })));
        avformat_close_input(&format);
        std::printf("ok  video_keyframe: %s\n", path);
    }
    return 0;
}
