#pragma once

#include "ui/widget.hpp"
#include <string>

namespace sphaira::ui {

struct ScrollingText final {
public:
    void Draw(NVGcontext*, bool focus, float x, float y, float w, float size, int align, const NVGcolor& colour, const std::string& text_entry, bool bold = false);
    void Reset(const std::string& text_entry = "");

private:
    std::string m_str;
    float m_tick{}; // wait before the text starts, in 1/60 s
    float m_text_xoff{};
};

} // namespace sphaira::ui
