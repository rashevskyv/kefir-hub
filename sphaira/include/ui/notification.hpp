#pragma once

#include "object.hpp"

#include <deque>
#include <string>
#include <vector>

namespace sphaira::ui {

class NotifEntry final : public Object {
public:
    enum class Side { LEFT, RIGHT };

public:
    NotifEntry(std::string text, Side side);
    ~NotifEntry() = default;

    auto Draw(NVGcontext* vg, Theme* theme, float y) -> bool;
    auto GetSide() const noexcept { return m_side; }
    auto IsDone() const noexcept { return m_count <= 0.f; }

private:
    void Draw(NVGcontext* vg, Theme* theme) override;

private:
    std::string m_text{};
    std::vector<std::string> m_lines{}; // the text broken to fit MAX_WIDTH
    static constexpr float LIFE = 180.f; // in 1/60 s
    float m_count{LIFE}; // count down to zero
    Side m_side{};
    bool m_bounds_measured{};
};

class NotifMananger final : public Object {
public:
    NotifMananger() = default;
    ~NotifMananger() = default;

    void Draw(NVGcontext* vg, Theme* theme) override;

    void Push(const NotifEntry& entry);
    void Pop(NotifEntry::Side side);
    void Clear(NotifEntry::Side side);
    void Clear();

private:
    using Entries = std::deque<NotifEntry>;

private:
    void Draw(NVGcontext* vg, Theme* theme, Entries& entries);
    auto GetEntries(NotifEntry::Side side) -> Entries&;

private:
    Entries m_entries_left{};
    Entries m_entries_right{};
    Mutex m_mutex{};
};

} // namespace sphaira::ui
