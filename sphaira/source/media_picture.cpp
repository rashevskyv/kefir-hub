#include "media_picture.hpp"

#include "app.hpp"
#include "game_file.hpp"
#include "log.hpp"
#include "nup_launch.hpp"
#include "path_util.hpp"
#include "ui/file_icon.hpp"
#include "ui/menus/music_menu.hpp"
#include "ui/menus/preview_pane.hpp"
#include "ui/menus/video_menu.hpp"
#include "utils/thread.hpp"
#include "video/video_still.hpp"

#include <algorithm>
#include <cstring>

namespace sphaira::media {
namespace {

using Kind = video::StillAsk::Kind;

constexpr int COVER_SIDE = 1024;
constexpr int FRAME_SIDE = 1920;
constexpr u64 FORGET_NS = 1'000'000'000; // not in sight for so long
constexpr u64 FRAME_NS = 100'000'000;    // seen in the same frame, about

constexpr s64 MAX_PICTURE_FILE = 8 * 1024 * 1024;

auto Read(const char* path, Kind kind, int side, double time, const std::function<bool()>& stop, bool* failed = nullptr) -> ImageResult {
    // the Album gives an applet little memory: the frames of a 4K film do not fit
    auto still = video::ReadStill({path, kind, side, time, App::IsApplet() ? 1920 * 1088 : 0}, stop);
    if (failed) {
        *failed = still.failed;
    }
    return {std::move(still.rgba), still.w, still.h};
}

// The name, the size and the time of the file: a moved folder or another USB port keeps the picture.
auto KeyOf(const std::string& path) -> std::string {
    fs::FsStdio stdio;
    FsTimeStampRaw time{};
    s64 size{};
    if (R_FAILED(stdio.FileGetSizeAndTimestamp(fs::FsPath{path}, &time, &size))) {
        return {};
    }
    auto hash = path::FoldNroListing(0xcbf29ce484222325ULL, path.substr(path.rfind('/') + 1), size);
    hash = path::FoldNroListing(hash, {}, time.is_valid ? time.modified : 0);
    char key[40];
    std::snprintf(key, sizeof(key), "media/%016llx", static_cast<unsigned long long>(hash));
    return key;
}

} // namespace

auto IsVideo(std::string_view ext) -> bool {
    return path::IsAnyOfIC(ext, ui::menu::video::EXTENSIONS);
}

auto IsMusic(std::string_view ext) -> bool {
    return path::IsAnyOfIC(ext, ui::menu::music::EXTENSIONS);
}

auto ReadCover(const fs::FsPath& path, const std::function<bool()>& stop) -> ImageResult {
    return Read(path, Kind::Cover, COVER_SIDE, 0, stop);
}

auto ReadFrame(const fs::FsPath& path, double time, const std::function<bool()>& stop) -> ImageResult {
    return Read(path, Kind::Frame, FRAME_SIDE, time, stop);
}

auto LoadPicture(const fs::FsPath& path, int max_side, u32 image_flags) -> ImageResult {
    fs::FsStdio stdio;
    FsTimeStampRaw time{};
    s64 size{};
    if (R_SUCCEEDED(stdio.FileGetSizeAndTimestamp(path, &time, &size)) && size > MAX_PICTURE_FILE) {
        return {};
    }
    auto image = ImageLoadFromFile(path, image_flags);
    if (image.data.empty()) {
        return {};
    }
    if (const auto side = std::max(image.w, image.h); side > max_side) {
        auto small = ImageResize(image.data, image.w, image.h, std::max(1, image.w * max_side / side), std::max(1, image.h * max_side / side));
        if (!small.data.empty()) {
            return small;
        }
    }
    return image;
}

Thumbs::~Thumbs() {
    if (m_started) {
        {
            std::scoped_lock lock{m_mutex};
            m_stop.request_stop();
        }
        m_wake.notify_all();
        threadWaitForExit(&m_thread);
        threadClose(&m_thread);
    }
}

auto Thumbs::Take(const fs::FsPath& path, ImageResult& out) -> State {
    if (!m_started) {
        if (R_FAILED(utils::CreateThread(&m_thread, [](void* self) { static_cast<Thumbs*>(self)->Loop(); }, this, PICTURE_STACK))) {
            return State::None;
        }
        if (R_FAILED(threadStart(&m_thread))) {
            threadClose(&m_thread);
            return State::None;
        }
        m_started = true;
    }

    const auto now = armTicksToNs(armGetSystemTick());
    std::scoped_lock lock{m_mutex};
    const auto [it, added] = m_asks.try_emplace(path.s, Ask{m_order, now});
    if (added) {
        m_order++;
        m_wake.notify_all();
        return State::Loading;
    }
    it->second.seen = now;
    const auto state = it->second.state;
    if (state != State::Loading) {
        out = std::move(it->second.image);
        m_asks.erase(it);
    }
    return state;
}

void Thumbs::Loop() {
    const auto token = m_stop.get_token();
    std::unique_lock lock{m_mutex};
    while (!token.stop_requested()) {
        const auto now = armTicksToNs(armGetSystemTick());
        std::erase_if(m_asks, [now](const auto& item) { return item.second.seen + FORGET_NS < now; });
        // the files in sight first, in the order they were asked for
        u64 newest{};
        for (const auto& [_, ask] : m_asks) {
            newest = std::max(newest, ask.seen);
        }
        auto next = m_asks.end();
        for (auto it = m_asks.begin(); it != m_asks.end(); ++it) {
            const auto rank = [newest](const Ask& ask) { return std::pair{ask.seen + FRAME_NS < newest, ask.order}; };
            if (it->second.state == State::Loading && (next == m_asks.end() || rank(it->second) < rank(next->second))) {
                next = it;
            }
        }
        if (next == m_asks.end()) {
            if (!m_saved.empty()) {
                const auto keep = std::move(m_saved);
                m_saved.clear();
                lock.unlock();
                ui::menu::tools::TrimPictures(keep, token);
                lock.lock();
                continue;
            }
            m_wake.wait(lock);
            continue;
        }

        const auto path = next->first;
        lock.unlock();
        auto image = Load(path);
        lock.lock();
        if (const auto it = m_asks.find(path); it != m_asks.end()) {
            it->second.state = image.data.empty() ? State::None : State::Ready;
            it->second.image = std::move(image);
        }
    }
}

auto Thumbs::Load(const std::string& path) -> ImageResult {
    const auto ext = path.substr(path.rfind('.') + 1);
    const auto read = [&](bool* failed) -> ImageResult {
        if (nup_launch::HasGameIcon(path)) {
            const auto icon = game_file::ReadIcon(path);
            *failed = icon.empty(); // not remembered: the keys can come later
            return icon.empty() ? ImageResult{} : ImageLoadFromMemory(icon);
        }
        if (ui::file_icon::IsImageExt(ext)) {
            return LoadPicture(fs::FsPath{path}, m_side);
        }
        return Read(path.c_str(), IsVideo(ext) ? Kind::Thumb : Kind::Cover, m_side, 0, [this] { return m_stop.stop_requested(); }, failed);
    };
    bool failed{};
    const auto key = m_side == SMALL ? KeyOf(path) : std::string{};
    if (key.empty()) {
        return read(&failed);
    }

    fs::FsNativeSd sd;
    const fs::FsPath kept{ui::menu::tools::PicturePath(key)};
    if (std::vector<u8> small; R_SUCCEEDED(sd.read_entire_file(kept, small))) {
        if (small.empty()) {
            return {}; // looked before: the file has no picture
        }
        if (auto image = ImageLoadFromMemory(small); !image.data.empty()) {
            return image;
        }
    }

    auto image = read(&failed);
    if (failed) {
        return {};
    }
    std::vector<u8> small;
    if (!image.data.empty()) {
        bool clear{}; // a see-through picture: JPEG has no place for that
        for (size_t i = 3; i < image.data.size() && !clear; i += 4) {
            clear = image.data[i] != 255;
        }
        small = (clear ? ImageConvertToPng(image.data, image.w, image.h) : ImageConvertToJpg(image.data, image.w, image.h, 88)).data;
        if (small.empty()) {
            return image;
        }
    }
    sd.CreateDirectoryRecursively(fs::FsPath{ui::menu::tools::PicturePath("media")});
    if (R_SUCCEEDED(sd.write_entire_file(kept, small))) {
        m_saved = key;
    }
    return image;
}

} // namespace sphaira::media
