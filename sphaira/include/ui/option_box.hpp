#pragma once

#include "ui/widget.hpp"
#include "ui/motion.hpp"
#include <optional>

namespace sphaira::ui {

class OptionBoxEntry final : public Widget {
public:
    OptionBoxEntry(const std::string& text, Vec4 pos);

    auto Update(Controller* controller, TouchInfo* touch) -> void override {}
    auto Draw(NVGcontext* vg, Theme* theme) -> void override;

    auto Selected(bool enable) -> void;
    void UpdateLayout(const Vec4& pos);
    void DropGlyph(); // see OptionBox::SetCancel()
    auto GetNeededWidth(NVGcontext* vg) const -> float; // the text and its margins

private:
    std::string m_text{};
    Vec2 m_text_pos{};
    bool m_selected{false};
};

// two buttons in one row: a long text gets the room that its neighbour does not use.
// vg: only while drawing. Without it nothing can be measured and the row is cut in half.
void LayoutButtonPair(NVGcontext* vg, OptionBoxEntry& left, OptionBoxEntry& right, Vec4 row);

class OptionBox final : public Widget {
public:
    using Callback = std::function<void(std::optional<s64> index)>;
    using Option = std::string;
    using Options = std::vector<Option>;

public:
    OptionBox(const std::string& message, const Option& a, const Callback& cb = [](auto){}, int image = 0, bool own_image = false); // confirm
    OptionBox(const std::string& message, const Option& a, const Option& b, const Callback& cb, int image = 0, bool own_image = false); // yesno
    OptionBox(const std::string& message, const Option& a, const Option& b, s64 index, const Callback& cb, int image = 0, bool own_image = false); // yesno
    OptionBox(const std::string& message, const Option& a, const Option& b, const Option& c, s64 index, const Callback& cb, int image = 0, bool own_image = false);
    ~OptionBox();

    // one more button on Y that does not close the box (it opens a screen on top, B there comes back here).
    // 3 options: it shares the upper row with the middle option; 2 options: it gets the upper row alone.
    void SetExtra(const std::string& label, std::function<void()> on_select);

    // every button is a real choice, so B leaves without one. Only A and touch choose, and the footer says so.
    void SetCancel();

    auto Update(Controller* controller, TouchInfo* touch) -> void override;
    auto Draw(NVGcontext* vg, Theme* theme) -> void override;
    auto OnFocusGained() noexcept -> void override;
    auto OnFocusLost() noexcept -> void override;
    auto IsModal() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Dialog; }

private:
    auto Setup(s64 index) -> void; // common setup values
    void SetIndex(s64 index);
    void LayoutButtons(NVGcontext* vg = nullptr);
    void MoveTo(float dx, float dy); // the nearest button in that direction (layout with the extra button)
    auto HasExtra() const -> bool { return static_cast<bool>(m_on_extra); }

private:
    const std::string m_message;
    const Callback m_callback;
    const int m_image;
    const bool m_own_image;

    Vec4 m_spacer_line{};
    float m_button_yoff{};

    s64 m_index{};
    motion::Cursor m_cursor{};
    std::vector<OptionBoxEntry> m_entries{};
    size_t m_base{}; // options that close the box; the extra button, if any, comes after them
    std::function<void()> m_on_extra{};
    bool m_layout_done{false};
};

} // namespace sphaira::ui
