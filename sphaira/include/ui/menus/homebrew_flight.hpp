#pragma once

// The move of the rows when "Sort by category" changes the view: icons fly between their row and a folder,
// the cards that stay slide to their new places, a new card fades in. Time and drawing only, the math is in
// homebrew_flight_math.hpp. The list holds the new view from the first frame, so a flight can end at any
// moment and the screen is right.

#include "homebrew_flight_math.hpp"
#include "ui/list.hpp"

#include <functional>
#include <span>
#include <vector>

namespace sphaira::ui::menu::homebrew {

class Flight {
public:
    // a row of a view: an app (index into the entries) or a folder (folder id)
    struct Key {
        bool folder{};
        u32 id{};
        auto operator==(const Key&) const -> bool = default;
    };
    // the card of a row and the icon on it. The icon is known only for a row that was drawn.
    struct Row {
        Key key{};
        hb_flight::Rect card{};
        hb_flight::Rect icon{};
    };
    // an app that leaves the row `from` for the row `to`
    struct Move {
        u32 app{};
        Key from{};
        Key to{};
    };
    // Waiting: still on the old row
    enum class Layer { All, Waiting, InAir };

    // the draw pass of the list: BeginFrame, Record for every row, then Draw with every icon.
    // The panel of the first tidy draws the two other layers again over itself.
    void BeginFrame();
    void Record(Key key, const Vec4& card, const Vec4& icon);
    void Draw(NVGcontext* vg, Theme* theme, const std::function<int(u32 app)>& image, Layer layer = Layer::All);

    // `rows`: the icons before the change; `before` and `after`: every row of the two views, at rest;
    // `moves`: in the order of the app rows
    void Start(const hb_flight::Look& look, const Vec4& view, const std::vector<Row>& rows,
        const std::vector<Row>& before, const std::vector<Row>& after, const std::vector<Move>& moves);
    // new apps on the top level: they fade in, nothing flies
    void Appear(std::vector<Key> keys);
    // ends the flight: every row is at its place in the next frame
    void Stop();
    // also forgets the rows: the view or the entries change
    void Clear();

    auto Busy() const -> bool { return m_total > 0.f; }
    auto Seconds() const -> float { return m_total; }
    auto Rows() const -> const std::vector<Row>& { return m_rows; }
    // how long the rows of this view have been on screen without a break
    auto SeenSeconds() const -> float;

    // where row `pos` is now, given its place at rest: a slide, a new card that fades in, the bump of a folder
    // when an icon lands, an app row that waits for its icon
    auto PoseOf(s64 pos, Key key, const Vec4& rest) const -> List::Pose;
    // rows still in view whose place at rest is not
    auto Leaving() const -> std::span<const s64> { return m_leaving; }
    // the app is in the folder, but its icon has not landed: the folder does not show or count it yet
    auto IsComing(u32 app, u32 folder) const -> bool;
    auto CountComing(u32 folder) const -> s64;
    // the app moves in this flight, also after its icon landed
    auto IsMoving(u32 app) const -> bool;

private:
    struct Card {
        Key key{};
        float dx{}, dy{}; // from its place at rest to its old place
        bool fresh{};     // not in the old view
    };
    struct Ghost {
        u32 app{};
        Key to{};
        bool flies{}; // false: its row was not in view. It lands with the last icon of the folder
        bool grow{};  // out of a folder
        bool seen{};  // the row it flies to is in view
        float lands{};
        hb_flight::Rect from{}; // the icon at the start
        hb_flight::Rect rest{}; // the icon on the row `to` at rest
    };

    std::vector<Row> m_rows{};
    std::vector<Card> m_cards{};
    std::vector<s64> m_leaving{};
    std::vector<Ghost> m_ghosts{};
    std::vector<Key> m_new{};
    hb_flight::Look m_look{hb_flight::QUICK};
    hb_flight::Rect m_view{}; // the area of the list
    float m_transform[6]{};   // of the menu: a panel that still opens is drawn smaller, the icons are not
    float m_total{};   // 0: no flight
    float m_elapsed{}; // of the flight, or of the new apps that fade in
    u64 m_start{};     // 0: the first frame is still to come
    u64 m_seen_since{};
    u64 m_last_frame{};
};

} // namespace sphaira::ui::menu::homebrew
