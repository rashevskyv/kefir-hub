#include "ui/menus/emulators_covers.hpp"
#include "ui/menus/preview_pane.hpp"
#include "app.hpp"
#include "fs.hpp"
#include "net.hpp"
#include "rom_thumbs.hpp"
#include "smdh_icon.hpp"
#include "utils/thread.hpp"

#include <algorithm>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <stop_token>

namespace sphaira::ui::menu::emulators {
namespace {

constexpr int SMALL = 256;           // the longer side of the copy that the tiles show
constexpr int TEXTURES_A_FRAME = 4;  // an upload costs the frame about a millisecond

// the small copy beside the picture; made from it the first time
auto LoadSmall(const std::string& key) -> ImageResult {
    const auto small = fs::FsPath{tools::PicturePath(key.substr(0, key.rfind('.')) + ".jpg")};
    fs::FsNativeSd sd;
    if (sd.FileExists(small)) {
        if (auto image = ImageLoadFromFile(small); !image.data.empty()) return image;
    }
    auto image = tools::LoadKeptPicture(key);
    if (image.data.empty()) return image;
    if (const auto side = std::max(image.w, image.h); side > SMALL) {
        image = ImageResize(image.data, image.w, image.h, std::max(1, image.w * SMALL / side), std::max(1, image.h * SMALL / side));
    }
    if (const auto jpg = ImageConvertToJpg(image.data, image.w, image.h, 88); !jpg.data.empty()) {
        sd.write_entire_file(small, jpg.data);
    }
    return image;
}

// a 3DS game carries its own icon: that one, not a box picture from the network
auto LoadGameIcon(const Covers::Item& item) -> ImageResult {
    if (item.console != "3ds") return {};
    fs::FsNativeSd sd;
    fs::File file;
    if (R_FAILED(sd.OpenFile(item.rom, FsOpenMode_Read, &file))) return {};
    auto rgba = smdh::Icon([&file](u64 off, void* out, u64 size) {
        u64 got{};
        return R_SUCCEEDED(file.Read(off, out, size, FsReadOption_None, &got)) && got == size;
    });
    if (rgba.empty()) return {};
    return {std::move(rgba), smdh::SIDE, smdh::SIDE};
}

} // namespace

struct Covers::Work {
    struct Done {
        std::string key;
        ImageResult image; // empty: not there
        bool from_net;
    };

    std::mutex mutex;
    std::condition_variable wake;
    std::deque<Item> card, net;
    std::vector<Done> done;
    std::string card_key, net_key; // what the threads work on now
    std::string downloaded;        // the last one, until the cache is trimmed
    std::deque<std::string> facts; // systems whose facts are still to read
    std::set<std::string> facts_asked;
    std::stop_source stop;
    // after all they use: joined first
    std::unique_ptr<utils::Async> card_thread, net_thread;

    auto IsUnderway(const std::string& key, const std::string& now) const -> bool {
        return key == now || std::ranges::any_of(done, [&key](const Done& d) { return d.key == key; });
    }

    void RunCard() {
        std::unique_lock lock{mutex};
        while (true) {
            wake.wait(lock, [this] { return stop.stop_requested() || !card.empty(); });
            if (stop.stop_requested()) return;
            const auto item = std::move(card.front());
            card.pop_front();
            card_key = item.key;
            lock.unlock();
            auto image = LoadGameIcon(item);
            if (image.data.empty()) image = LoadSmall(item.key);
            lock.lock();
            card_key.clear();
            done.push_back({item.key, std::move(image), false});
        }
    }

    // ponytail: one cover at a time. A second thread needs a lock around the name list of a system (rom_thumbs.cpp)
    void RunNet() {
        const auto token = stop.get_token();
        std::unique_lock lock{mutex};
        while (true) {
            wake.wait(lock, [this] { return stop.stop_requested() || !net.empty() || !downloaded.empty() || !facts.empty(); });
            if (stop.stop_requested()) return;
            if (!net.empty()) {
                const auto item = std::move(net.front());
                net.pop_front();
                net_key = item.key;
                lock.unlock();
                ImageResult image{};
                const bool fetched = tools::FetchPicture(item.key, rom::ResolveThumbUrl(item.console, item.file, token), token);
                if (fetched) image = LoadSmall(item.key);
                lock.lock();
                net_key.clear();
                if (fetched) downloaded = item.key;
                done.push_back({item.key, std::move(image), true});
            } else if (!downloaded.empty()) {
                const auto keep = std::move(downloaded);
                downloaded.clear();
                lock.unlock();
                tools::TrimPictures(keep, token);
                lock.lock();
            } else {
                const auto console = std::move(facts.front());
                facts.pop_front();
                lock.unlock();
                rom::PrefetchMeta(console, token); // year, maker, players: "About the game" shows them
                lock.lock();
            }
        }
    }
};

Covers::Covers() : m_work{std::make_unique<Work>()} {
    m_work->card_thread = std::make_unique<utils::Async>([work = m_work.get()] { work->RunCard(); });
    m_work->net_thread = std::make_unique<utils::Async>([work = m_work.get()] { work->RunNet(); });
}

Covers::~Covers() {
    {
        std::scoped_lock lock{m_work->mutex};
        m_work->stop.request_stop();
    }
    m_work->wake.notify_all();
    m_work.reset();
    for (const auto& [_, slot] : m_slots) {
        if (slot.cover.image) nvgDeleteImage(App::GetVg(), slot.cover.image);
    }
}

void Covers::Want(const std::vector<Item>& items, bool fetch) {
    auto old = std::move(m_slots);
    m_slots.clear();
    m_fetch = fetch && net::IsConnectedCached();
    {
        std::scoped_lock lock{m_work->mutex};
        m_work->card.clear();
        m_work->net.clear();
        for (const auto& item : items) {
            if (item.key.empty() || m_slots.contains(item.key)) continue;
            auto node = old.extract(item.key);
            auto& slot = node ? m_slots.insert(std::move(node)).position->second : m_slots.emplace(item.key, Slot{item}).first->second;
            if (slot.state == State::Loading && !m_work->IsUnderway(item.key, m_work->card_key)) {
                m_work->card.push_back(item);
            } else if (slot.state == State::NotOnCard && m_fetch && !m_missing.contains(item.key) && !m_work->IsUnderway(item.key, m_work->net_key)) {
                m_work->net.push_back(item);
            }
            if (m_fetch && m_work->facts_asked.insert(item.console).second) m_work->facts.push_back(item.console);
        }
    }
    m_work->wake.notify_all();
    for (const auto& [_, slot] : old) {
        if (slot.cover.image) nvgDeleteImage(App::GetVg(), slot.cover.image);
    }
}

void Covers::Poll() {
    std::vector<Work::Done> done;
    bool asked = false;
    {
        std::scoped_lock lock{m_work->mutex};
        auto& all = m_work->done;
        // a failure costs nothing, the pictures of a full page would stop the animation
        int textures = 0;
        const auto end = std::ranges::find_if(all, [&textures](const auto& d) { return !d.image.data.empty() && ++textures > TEXTURES_A_FRAME; });
        done.assign(std::make_move_iterator(all.begin()), std::make_move_iterator(end));
        all.erase(all.begin(), end);

        for (const auto& d : done) {
            const auto it = m_slots.find(d.key);
            if (it == m_slots.end() || it->second.state == State::Ready || !d.image.data.empty()) continue;
            it->second.state = d.from_net ? State::Missing : State::NotOnCard;
            if (d.from_net) {
                m_missing.insert(d.key);
            } else if (m_fetch && !m_missing.contains(d.key)) {
                m_work->net.push_back(it->second.item);
                asked = true;
            }
        }
    }
    if (asked) m_work->wake.notify_all();

    for (const auto& d : done) {
        const auto it = m_slots.find(d.key);
        if (it == m_slots.end() || it->second.state == State::Ready || d.image.data.empty()) continue;
        it->second.cover = {nvgCreateImageRGBA(App::GetVg(), d.image.w, d.image.h, 0, d.image.data.data()), d.image.w, d.image.h};
        it->second.state = it->second.cover.image ? State::Ready : State::Missing;
    }
}

auto Covers::Get(const std::string& key) const -> const Cover* {
    const auto it = m_slots.find(key);
    return it != m_slots.end() && it->second.state == State::Ready ? &it->second.cover : nullptr;
}

} // namespace sphaira::ui::menu::emulators
