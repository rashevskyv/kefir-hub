#include "ui/notification.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "defines.hpp"
#include "app.hpp"
#include "frame_pacing.hpp"
#include <algorithm>
#include <optional>

namespace sphaira::ui {
namespace {

constexpr u64 MAX_ENTRIES = 9;
// a long text wraps to lines instead of running off the screen
constexpr float MAX_WIDTH = 760.f;
constexpr float LINE_HEIGHT = 24.f;

} // namespace

NotifEntry::NotifEntry(std::string text, Side side)
: m_text{std::move(text)}
, m_side{side} {
}

auto NotifEntry::Draw(NVGcontext* vg, Theme* theme, float y) -> bool {
    m_pos.y = y;
    Draw(vg, theme);
    m_count--;
    return m_count == 0;
}

auto NotifEntry::Draw(NVGcontext* vg, Theme* theme) -> void {
    auto text_col = theme->GetColour(ThemeEntryID_TEXT);
    float font_size = 18.f;

    if (!m_bounds_measured) {
        m_bounds_measured = true;
        m_pos.w = 320.f;
        m_pos.h = 60.f;

        float bounds[4];
        gfx::fontSize(vg, font_size);
        nvgTextBounds(vg, 0, 0, this->m_text.c_str(), nullptr, bounds);
        // m_pos.w = std::max(bounds[2] - bounds[0] + 30.f, m_pos.w);
        m_pos.w = bounds[2] - bounds[0] + 30.f;
        if (m_pos.w > MAX_WIDTH) {
            m_pos.w = MAX_WIDTH;
            NVGtextRow rows[8];
            const auto n = nvgTextBreakLines(vg, m_text.c_str(), nullptr, MAX_WIDTH - 30.f, rows, 8);
            for (int i = 0; i < n; i++) {
                m_lines.emplace_back(rows[i].start, rows[i].end);
            }
            if (n > 1) {
                m_pos.h = std::max(60.f, static_cast<float>(n) * LINE_HEIGHT + 24.f);
            }
        }

        if (theme->onyx) { // one pill in the middle, as low as in Onyx Shell
            m_pos.w += 26.f;
            m_pos.h = m_lines.size() > 1 ? m_pos.h : 44.f;
            m_pos.x = (SCREEN_WIDTH - m_pos.w) / 2.f;
        } else switch (m_side) {
            case Side::LEFT:
                m_pos.x = 4.f;
                break;
            case Side::RIGHT:
                m_pos.x = 1280.f - (m_pos.w + 4.f);// + 30.f);
                break;
        }
    }

    if (theme->onyx) {
        m_pos.y -= m_pos.h - 44.f; // more lines grow upwards
    }
    // comes in and goes away in 12 frames
    const float shown = std::min({1.f, static_cast<float>(LIFE - m_count + 1) / 12.f, static_cast<float>(m_count) / 12.f});
    const motion::Fade fade{vg, theme->onyx ? shown : 1.f};
    if (theme->onyx) { // the ring means focus, a message has none
        gfx::drawRect(vg, m_pos, nvgRGB(0x3d, 0x3d, 0x3d), 22.f);
    } else {
        gfx::drawRectOutline(vg, theme, 4.f, m_pos);
    }
    if (m_lines.size() > 1) {
        const float top = m_pos.y + (m_pos.h - static_cast<float>(m_lines.size()) * LINE_HEIGHT) / 2.f + LINE_HEIGHT / 2.f;
        for (std::size_t i = 0; i < m_lines.size(); i++) {
            gfx::drawText(vg, Vec2{m_pos.x + (m_pos.w / 2.f), top + static_cast<float>(i) * LINE_HEIGHT}, font_size, text_col, m_lines[i].c_str(), NVG_ALIGN_MIDDLE | NVG_ALIGN_CENTER);
        }
        return;
    }
    gfx::drawText(vg, Vec2{m_pos.x + (m_pos.w / 2.f), m_pos.y + (m_pos.h / 2.f)}, font_size, text_col, m_text.c_str(), NVG_ALIGN_MIDDLE | NVG_ALIGN_CENTER);
}

auto NotifMananger::Draw(NVGcontext* vg, Theme* theme) -> void {
    mutexLock(&m_mutex);
    ON_SCOPE_EXIT(mutexUnlock(&m_mutex));

    Draw(vg, theme, m_entries_left);
    Draw(vg, theme, m_entries_right);
}

auto NotifMananger::Draw(NVGcontext* vg, Theme* theme, Entries& entries) -> void {
    // auto y = 130.f;
    auto y = theme->onyx ? 608.f : 4.f;
    std::optional<Entries::iterator> delete_pos{std::nullopt};
    if (!entries.empty()) {
        frame_pacing::MarkActive(); // a toast counts down per frame
    }

    for (auto itr = entries.begin(); itr != entries.end(); ++itr) {
        itr->Draw(vg, theme, y);
        if (itr->IsDone() && !delete_pos.has_value()) {
            delete_pos = itr;
        }
        y += theme->onyx ? -(itr->GetH() + 10.f) : itr->GetH() + 15.f;
    }

    if (delete_pos.has_value()) {
        entries.erase(*delete_pos, entries.end());
    }
}

auto NotifMananger::Push(const NotifEntry& entry) -> void {
    mutexLock(&m_mutex);
    ON_SCOPE_EXIT(mutexUnlock(&m_mutex));

    auto& entries = GetEntries(entry.GetSide());
    entries.emplace_front(entry);

    // check if we have too many entries, start removing old ones.
    if (entries.size() >= MAX_ENTRIES) {
        entries.erase(entries.begin() + MAX_ENTRIES, entries.end());
    }
}

auto NotifMananger::Pop(NotifEntry::Side side) -> void {
    mutexLock(&m_mutex);
    ON_SCOPE_EXIT(mutexUnlock(&m_mutex));

    GetEntries(side).pop_back();
}

auto NotifMananger::Clear(NotifEntry::Side side) -> void {
    mutexLock(&m_mutex);
    ON_SCOPE_EXIT(mutexUnlock(&m_mutex));

    GetEntries(side).clear();
}

auto NotifMananger::Clear() -> void {
    mutexLock(&m_mutex);
    ON_SCOPE_EXIT(mutexUnlock(&m_mutex));

    m_entries_left.clear();
    m_entries_right.clear();
}

auto NotifMananger::GetEntries(NotifEntry::Side side) -> Entries& {
    if (side == NotifEntry::Side::LEFT) {
        return m_entries_left;
    } else {
        return m_entries_right;
    }
}

} // namespace sphaira::ui
