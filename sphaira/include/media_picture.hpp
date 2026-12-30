#pragma once

#include "fs.hpp"
#include "image.hpp"

#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <stop_token>
#include <string>
#include <string_view>

// The pictures of films and songs: the cover inside the file, or a frame of the film.
namespace sphaira::media {

// the files that the players of Kefir Hub open
auto IsVideo(std::string_view ext) -> bool;
auto IsMusic(std::string_view ext) -> bool;

constexpr int PICTURE_STACK = 1024 * 512; // a thread that calls ReadCover() or ReadFrame() needs it: FFmpeg

// Blocking. Empty: there is no such picture, or stop() said so.
auto ReadCover(const fs::FsPath& path, const std::function<bool()>& stop) -> ImageResult;
auto ReadFrame(const fs::FsPath& path, double time, const std::function<bool()>& stop) -> ImageResult;

// Blocking. A picture file, no side over max_side; empty: over 8 MB, or not a picture.
auto LoadPicture(const fs::FsPath& path, int max_side, u32 image_flags = ImageFlag_None) -> ImageResult;

// Small pictures of the pictures, films and songs in a list, read one by one on an own thread. They stay in
// /config/kefir/cache/thumbs.
// Main thread only.
class Thumbs {
public:
    static constexpr int SMALL = 256; // the longer side in the lists

    // another side than SMALL: not kept on the card
    explicit Thumbs(int side = SMALL) : m_side{side} {}
    ~Thumbs();
    Thumbs(const Thumbs&) = delete;
    Thumbs& operator=(const Thumbs&) = delete;

    enum class State { Loading, Ready, None };
    // Once a frame for each file in sight. A file that is not asked for any more is left out.
    // Ready: the picture goes to `out` and is forgotten here.
    auto Take(const fs::FsPath& path, ImageResult& out) -> State;

private:
    struct Ask {
        u64 order; // the first one asked for is the first one read
        u64 seen;
        State state{State::Loading};
        ImageResult image{};
    };

    void Loop();
    auto Load(const std::string& path) -> ImageResult;

    const int m_side;
    std::mutex m_mutex;
    std::condition_variable m_wake;
    std::map<std::string, Ask> m_asks; // by path, guarded by m_mutex
    u64 m_order{};
    std::stop_source m_stop;
    std::string m_saved;     // the thread alone: the last picture written, until the cache is trimmed
    Thread m_thread{};
    bool m_started{};
};

} // namespace sphaira::media
