#include "ui/menus/homebrew_flight.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include "ui/layout.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"

#include <algorithm>

namespace sphaira::ui::menu::homebrew {

namespace {

constexpr float SHADOW = 24.f; // how far the shadow of a flying icon goes
constexpr u64 BREAK_NS = 250'000'000ULL; // no frame for this long: the user was on another screen

auto Seconds(u64 since) -> float {
    return static_cast<float>(armTicksToNs(armGetSystemTick() - since)) / 1e9f;
}

auto ToRect(const Vec4& v) -> hb_flight::Rect {
    return {v.x, v.y, v.w, v.h};
}

auto Find(const std::vector<Flight::Row>& rows, Flight::Key key) -> const Flight::Row* {
    const auto it = std::ranges::find(rows, key, &Flight::Row::key);
    return it == rows.end() ? nullptr : &*it;
}

} // namespace

void Flight::BeginFrame() {
    const auto now = armGetSystemTick();
    if (!m_seen_since || armTicksToNs(now - m_last_frame) > BREAK_NS) {
        m_seen_since = now;
    }
    m_last_frame = now;
    m_rows.clear();

    if (!Busy() && m_new.empty()) {
        return;
    }
    frame_pacing::MarkActive(); // 60 fps, also when the user does nothing
    if (!m_start) {
        m_start = now; // the save and the new view before this frame may be slow
    }
    m_elapsed = homebrew::Seconds(m_start);
    if (m_elapsed >= (Busy() ? m_total : hb_flight::APPEAR)) {
        Stop();
    }
}

void Flight::Record(Key key, const Vec4& card, const Vec4& icon) {
    m_rows.push_back({key, ToRect(card), ToRect(icon)});
}

void Flight::Start(const hb_flight::Look& look, const Vec4& view, const std::vector<Row>& rows,
    const std::vector<Row>& before, const std::vector<Row>& after, const std::vector<Move>& moves) {
    Stop();
    m_look = look;
    m_view = ToRect(view);

    for (size_t i = 0; i < after.size(); i++) {
        const auto& to = after[i];
        const auto from = Find(before, to.key);
        m_cards.push_back({to.key, from ? from->card.x - to.card.x : 0.f, from ? from->card.y - to.card.y : 0.f, !from});
        if (from && hb_flight::InView(from->card, m_view) && !hb_flight::InView(to.card, m_view)) {
            m_leaving.push_back(static_cast<s64>(i));
        }
    }

    size_t icons = 0;
    for (const auto& m : moves) {
        Ghost g{.app = m.app, .to = m.to, .grow = m.from.folder};
        const auto from = Find(rows, m.from);
        const auto to = Find(after, m.to);
        if (from) {
            g.from = from->icon;
            // the icon has the same place on every card; a folder that has no row in this view is above it
            g.rest = to ? to->card : hb_flight::Rect{from->card.x, m_view.y - from->card.h * 2.f, 0.f, 0.f};
            g.rest = {g.rest.x + from->icon.x - from->card.x, g.rest.y + from->icon.y - from->card.y, from->icon.w, from->icon.h};
            g.seen = to && hb_flight::InView(to->card, m_view);
            g.flies = g.seen || m.to.folder;
        }
        icons += g.flies;
        m_ghosts.push_back(g);
    }
    size_t next = 0;
    for (auto& g : m_ghosts) {
        if (g.flies) {
            g.lands = hb_flight::Delay(look, next++, icons) + look.fly;
        }
    }
    for (auto& g : m_ghosts) {
        if (!g.flies) { // 0 when no icon flies to the folder: at once
            for (const auto& other : m_ghosts) {
                g.lands = other.flies && other.to == g.to ? std::max(g.lands, other.lands) : g.lands;
            }
        }
    }
    m_total = hb_flight::TotalSeconds(look, icons);
}

void Flight::Appear(std::vector<Key> keys) {
    Stop();
    m_new = std::move(keys);
}

void Flight::Stop() {
    m_cards.clear();
    m_leaving.clear();
    m_ghosts.clear();
    m_new.clear();
    m_total = m_elapsed = 0.f;
    m_start = 0;
}

void Flight::Clear() {
    Stop();
    m_rows.clear();
    m_seen_since = 0;
}

auto Flight::SeenSeconds() const -> float {
    if (!m_seen_since || armTicksToNs(armGetSystemTick() - m_last_frame) > BREAK_NS) {
        return 0.f;
    }
    return homebrew::Seconds(m_seen_since);
}

auto Flight::PoseOf(s64 pos, Key key, const Vec4& rest) const -> List::Pose {
    List::Pose pose{rest};
    if (pos < static_cast<s64>(m_cards.size()) && m_cards[pos].key == key) {
        const auto& c = m_cards[pos];
        const float k = hb_flight::Slide(m_look, m_elapsed);
        pose.v.x += c.dx * (1.f - k);
        pose.v.y += c.dy * (1.f - k);
        if (c.fresh) {
            pose.alpha = k;
            pose.scale = key.folder ? 0.86f + 0.14f * k : 1.f;
        }
    } else if (std::ranges::find(m_new, key) != m_new.end()) {
        pose.alpha = hb_flight::Ease(m_elapsed / hb_flight::APPEAR);
        pose.scale = 0.9f + 0.1f * pose.alpha;
    }
    for (const auto& g : m_ghosts) {
        if (g.flies && g.to == key) {
            if (key.folder) {
                pose.scale *= hb_flight::Bump(m_look, m_elapsed - g.lands);
            } else {
                pose.alpha = m_elapsed < g.lands ? 0.f : 1.f;
            }
        }
    }
    // many icons land close together: not bigger than two bumps
    pose.scale = std::min(pose.scale, (1.f + m_look.bump) * (1.f + m_look.bump));
    pose.scale = hb_flight::CardScale(pose.scale, rest.w);
    return pose;
}

auto Flight::IsComing(u32 app, u32 folder) const -> bool {
    return std::ranges::any_of(m_ghosts, [&](const Ghost& g) {
        return g.app == app && g.to == Key{true, folder} && g.lands > m_elapsed;
    });
}

auto Flight::CountComing(u32 folder) const -> s64 {
    return std::ranges::count_if(m_ghosts, [&](const Ghost& g) {
        return g.to == Key{true, folder} && g.lands > m_elapsed;
    });
}

auto Flight::IsMoving(u32 app) const -> bool {
    return std::ranges::find(m_ghosts, app, &Ghost::app) != m_ghosts.end();
}

void Flight::Draw(NVGcontext* vg, Theme* theme, const std::function<int(u32 app)>& image, Layer layer) {
    if (layer == Layer::All) {
        nvgCurrentTransform(vg, m_transform);
    }
    const auto clip = layout::PaddedContentClipY(m_view.y, m_view.h, gfx::SELECTION_OUTLINE_PAD);
    for (const auto& g : m_ghosts) {
        const float t = (m_elapsed - g.lands) / m_look.fly + 1.f;
        if (!g.flies || t >= 1.f || (t <= 0.f ? g.grow || layer == Layer::InAir : layer == Layer::Waiting)) {
            continue;
        }
        // to where the card is now; a folder that is not in view: to that edge of the list, and fade out
        const auto row = Find(m_rows, g.to);
        const auto to = !g.seen ? hb_flight::Edge(g.rest, m_view) : row ? row->icon : g.rest;
        auto [r, tilt] = hb_flight::At(m_look, g.from, to, t, g.grow);
        r.y = std::max(r.y, 0.f); // the arc may go over the header, not off the screen

        const motion::Fade fade{vg, g.seen ? 1.f : 1.f - hb_flight::Ease(t)}; // also takes back what follows
        nvgResetTransform(vg);
        nvgTransform(vg, m_transform[0], m_transform[1], m_transform[2], m_transform[3], m_transform[4], m_transform[5]);
        const float top = std::min(g.from.y, to.y) < clip.y ? clip.y : 0.f; // from or to a row that is cut at the top
        nvgIntersectScissor(vg, m_view.x - gfx::SELECTION_OUTLINE_PAD, top, m_view.w + gfx::SELECTION_OUTLINE_PAD * 2.f, clip.y + clip.h - top);
        const float cx = r.x + r.w / 2.f, cy = r.y + r.h / 2.f;
        nvgTranslate(vg, cx, cy);
        nvgRotate(vg, nvgDegToRad(tilt));
        nvgTranslate(vg, -cx, -cy);

        const float radius = gfx::cardRadius(theme, 5.f) * r.w / std::max(g.from.w, 1.f);
        // no shadow while it waits or lands: many icons can lie on one folder
        const float lift = 4.f * hb_flight::Ease(t) * (1.f - hb_flight::Ease(t));
        const auto shadow = nvgBoxGradient(vg, r.x, r.y + 6.f, r.w, r.h, radius, SHADOW, nvgRGBAf(0.f, 0.f, 0.f, 0.6f * lift), nvgRGBA(0, 0, 0, 0));
        gfx::drawRect(vg, Vec4{r.x - SHADOW, r.y - SHADOW, r.w + SHADOW * 2.f, r.h + SHADOW * 2.f + 6.f}, shadow);
        const auto icon = image(g.app);
        gfx::drawImage(vg, Vec4{r.x, r.y, r.w, r.h}, icon ? icon : App::GetDefaultImage(), radius);
    }
}

} // namespace sphaira::ui::menu::homebrew
