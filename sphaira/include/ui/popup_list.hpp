#pragma once

#include "ui/widget.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/list.hpp"
#include <memory>
#include <optional>

namespace sphaira::ui {

class PopupList final : public Widget {
public:
    using Items = std::vector<std::string>;
    using Callback = std::function<void(std::optional<s64>)>;
    using DisabledCallback = std::function<bool(s64 index)>;

public:
    explicit PopupList(std::string title, Items items, Callback cb, s64 index = 0);
    PopupList(std::string title, Items items, Callback cb, std::string index);
    PopupList(std::string title, Items items, std::string& index_str_ref, s64& index);
    PopupList(std::string title, Items items, std::string& index_ref);
    PopupList(std::string title, Items items, s64& index_ref);

    auto Update(Controller* controller, TouchInfo* touch) -> void override;
    auto Draw(NVGcontext* vg, Theme* theme) -> void override;
    auto OnFocusGained() noexcept -> void override;
    auto OnFocusLost() noexcept -> void override;
    auto IsModal() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Bottom; }

    // render as an action menu rather than a value chooser: no "current value"
    // tick on the starting row, a right chevron on every row hinting it opens a
    // further step.
    auto SetMenuStyle(bool menu) -> PopupList& { m_menu_style = menu; return *this; }

    // per-row cloud marker drawn in a reserved left gutter (used to flag
    // remote-origin backups). the gutter is reserved for ALL rows so the text
    // stays aligned; the cloud only appears on marked rows. size must match the
    // item count or it is ignored.
    auto SetRemoteMarkers(std::vector<bool> markers) -> PopupList& { m_markers = std::move(markers); return *this; }

    auto SetIcons(std::vector<std::optional<ActionIcon>> icons) -> PopupList& { m_icons = std::move(icons); return *this; }

    // greys out the rows this returns true for, which A then leaves alone. asked
    // as the list is drawn, so it follows whatever it reads at the time.
    void SetDisabled(const DisabledCallback& disabled) {
        m_disabled = disabled;
    }

    auto SetAllowCancel(bool allow) -> PopupList&;
    // runs after B closes the list, e.g. to reopen the step before it
    auto SetOnCancel(std::function<void()> cb) -> PopupList& { m_on_cancel = std::move(cb); return *this; }

    // check list: the first checks->size() rows get a tick box that A or X toggles without closing the
    // list, Y marks all or inverts; the rows after them (e.g. "Start") run the callback and close it as usual.
    // `summary` is the small line of those last rows, asked as the list is drawn.
    auto SetChecks(std::shared_ptr<std::vector<bool>> checks, std::function<std::string()> summary = {}) -> PopupList&;
    auto IsMarkRow() -> bool override { return m_checks && m_index < static_cast<s64>(m_checks->size()); }
    // a second, smaller line under each row's text. size must match the item count or it is ignored.
    auto SetDescriptions(std::vector<std::string> descriptions) -> PopupList& {
        m_descriptions = std::move(descriptions);
        UseFullWidth();
        return *this;
    }

private:
    void SetIndex(s64 index);
    // check lists and two-line rows use the whole screen width instead of the centred 720 px block.
    void UseFullWidth();

private:
    static constexpr Vec2 m_title_pos{70.f, 28.f};
    static constexpr Vec4 m_block{280.f, 110.f, SCREEN_HEIGHT, 60.f};
    static constexpr float m_text_xoffset{15.f};
    static constexpr float m_line_width{1220.f};

    std::string m_title{};
    Items m_items{};
    Callback m_callback{};
    DisabledCallback m_disabled{};
    s64 m_index{}; // index in list array
    s64 m_starting_index{};
    bool m_menu_style{};
    bool m_allow_cancel{true};
    std::function<void()> m_on_cancel{};
    std::vector<bool> m_markers{};
    std::vector<std::optional<ActionIcon>> m_icons{};
    std::shared_ptr<std::vector<bool>> m_checks{};
    std::function<std::string()> m_summary{};
    std::vector<std::string> m_descriptions{};

    std::unique_ptr<List> m_list{};
    ScrollingText m_scroll_text{};
    ScrollingText m_scroll_title{};
    ScrollingText m_scroll_desc{};
    bool m_full_width{};

    float m_yoff{};
    float m_line_top{};
    float m_line_bottom{};
};

} // namespace sphaira::ui
