#pragma once

#include "image.hpp"
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace sphaira::ui::menu::emulators {

struct Cover {
    int image{}; // a texture of Covers
    int w{}, h{};
};

// The covers of the Emulators screen: a small copy from the card first, else from the network. All of it off the main
// thread, only the textures are made on it. Main thread only.
class Covers {
public:
    struct Item {
        std::string key; // rom::ThumbKey(console, file)
        std::string console, file;
        std::string rom; // the game on the card: a 3DS file carries its own icon
    };

    Covers();
    ~Covers();

    // the covers of the tiles in sight, the most needed first; all the other ones go. fetch: also from the network
    void Want(const std::vector<Item>& items, bool fetch);
    // once a frame, in Update(): a few finished covers become textures
    void Poll();
    // null: there is none, or it is still on its way
    auto Get(const std::string& key) const -> const Cover*;

private:
    enum class State { Loading, NotOnCard, Ready, Missing };
    struct Slot {
        Item item;
        State state{State::Loading};
        Cover cover;
    };
    struct Work; // what the two threads and this class share

    std::map<std::string, Slot> m_slots;
    std::set<std::string> m_missing; // the server has none: not asked again while the screen is open
    bool m_fetch{};
    std::unique_ptr<Work> m_work;
};

} // namespace sphaira::ui::menu::emulators
