#include "ui/option_box.hpp"
#include "ui/button_row.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/pages.hpp"
#include "app.hpp"

#include <algorithm>
#include <cmath>

namespace sphaira::ui {
namespace {

constexpr float OPTION_BUTTON_HEIGHT = 75.f;
constexpr float OPTION_NO_IMAGE_TEXT_Y = 58.f;
constexpr float OPTION_IMAGE_TEXT_Y = 110.f;

auto EstimateLineCount(const std::string& text, size_t chars_per_line) -> size_t {
    size_t lines = 1;
    size_t current = 0;

    for (const auto c : text) {
        if (c == '\n') {
            lines += std::max<size_t>(1, (current + chars_per_line - 1) / chars_per_line);
            current = 0;
            continue;
        }

        current++;
    }

    lines += std::max<size_t>(1, (current + chars_per_line - 1) / chars_per_line) - 1;
    return lines;
}

auto GetFontSize(const std::string& message, bool has_image) -> float {
    if (gfx::isOnyx()) {
        return message.length() < 60 ? 22.f : 20.f;
    }
    if (has_image) {
        return 22.f;
    }
    if (message.length() < 60) {
        return 26.f;
    } else if (message.length() < 120) {
        return 22.f;
    }
    return 18.f;
}

auto GetCharsPerLine(float font_size, bool has_image) -> size_t {
    if (has_image) {
        return 36;
    }
    return static_cast<size_t>(710.f / (font_size * 0.55f));
}

auto CalculateButtonYoff(const std::string& message, bool has_image) -> float {
    const auto font_size = GetFontSize(message, has_image);
    const auto text_y = has_image ? OPTION_IMAGE_TEXT_Y : OPTION_NO_IMAGE_TEXT_Y;
    const auto chars_per_line = GetCharsPerLine(font_size, has_image);
    const auto min_yoff = has_image ? 220.f : 190.f;
    const auto lines = static_cast<float>(EstimateLineCount(message, chars_per_line));

    return std::max(min_yoff, text_y + lines * font_size * 1.5f + 28.f);
}

auto AddGlyphIfMissing(const std::string& text, const std::string& glyph) -> std::string {
    if (text.empty()) {
        return text;
    }
    if (text.find(glyph) == 0) {
        return text;
    }
    return glyph + " " + text;
}

// Onyx: the ring stands inside the dialog, clear of its round corners
auto RingInset() -> float {
    return gfx::isOnyx() ? 16.f : 0.f;
}

// from the edge of a button to its text: never closer than MIN_GAP to the ring, GOOD_GAP where the row has the room
constexpr float MIN_GAP = 24.f;
constexpr float GOOD_GAP = 44.f;

auto MaxTextSize() -> float {
    return gfx::isOnyx() ? 22.f : 26.f;
}

auto TextWidth(NVGcontext* vg, const std::string& text, float size) -> float {
    gfx::useBoldFont(vg, true); // only Onyx has one, its buttons are written with it
    gfx::fontSize(vg, size);
    const float w = nvgTextBounds(vg, 0.f, 0.f, text.c_str(), nullptr, nullptr);
    gfx::useBoldFont(vg, false);
    return w;
}

} // namespace

OptionBoxEntry::OptionBoxEntry(const std::string& text, Vec4 pos)
: m_text{text} {
    m_pos = pos;
    m_text_pos = Vec2{m_pos.x + (m_pos.w / 2.f), m_pos.y + (m_pos.h / 2.f)};
}

void OptionBoxEntry::DropGlyph() {
    m_text.erase(0, m_text.find(' ') + 1); // AddGlyphIfMissing() put it there
}

auto OptionBoxEntry::Draw(NVGcontext* vg, Theme* theme) -> void {
    const auto colour = theme->GetColour(m_selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT);
    if (m_selected) {
        const float inset = RingInset();
        gfx::drawRectOutline(vg, theme, 4.f, m_pos.x + inset, m_pos.y + inset, m_pos.w - inset * 2.f, m_pos.h - inset * 2.f);
    }

    const float pad = RingInset() + MIN_GAP;
    const float inner_w = m_pos.w - pad * 2.f;
    float size = 0.f;
    bool fits = false;
    for (const float sz : {MaxTextSize(), 22.f, 20.f, 18.f}) {
        size = sz;
        fits = TextWidth(vg, m_text, size) <= inner_w;
        if (fits) {
            break;
        }
    }

    if (fits && theme->onyx) {
        gfx::drawTextBold(vg, m_text_pos.x, m_text_pos.y, size, colour, m_text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        return;
    }
    if (fits) {
        gfx::drawText(vg, m_text_pos, size, colour, m_text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        return;
    }

    gfx::fontSize(vg, size);
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    nvgTextLineHeight(vg, 1.15f);
    float box_b[4]{};
    nvgTextBoxBounds(vg, 0.f, 0.f, inner_w, m_text.c_str(), nullptr, box_b);
    const float text_h = box_b[3] - box_b[1];
    const float text_y = m_pos.y + (m_pos.h - text_h) * 0.5f;
    gfx::drawTextBox(vg, m_pos.x + pad, text_y, size, inner_w, colour, m_text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP, nullptr, 1.15f);
}

auto OptionBoxEntry::Selected(bool enable) -> void {
    m_selected = enable;
}

void OptionBoxEntry::UpdateLayout(const Vec4& pos) {
    m_pos = pos;
    m_text_pos = Vec2{m_pos.x + (m_pos.w / 2.f), m_pos.y + (m_pos.h / 2.f)};
}

auto OptionBoxEntry::GetNeededWidth(NVGcontext* vg) const -> float {
    return TextWidth(vg, m_text, MaxTextSize()) + (RingInset() + GOOD_GAP) * 2.f;
}

void LayoutButtonPair(NVGcontext* vg, OptionBoxEntry& left, OptionBoxEntry& right, Vec4 row) {
    const float right_edge = row.x + row.w;
    row.w = vg ? SplitRow(row.w, left.GetNeededWidth(vg), right.GetNeededWidth(vg)) : row.w / 2.f;
    left.UpdateLayout(row);
    row.x += row.w;
    row.w = right_edge - row.x;
    right.UpdateLayout(row);
}

OptionBox::OptionBox(const std::string& message, const Option& a, const Callback& cb, int image, bool own_image)
: m_message{message}
, m_callback{cb}
, m_image{image}
, m_own_image{own_image} {

    m_pos.w = 770.f;
    m_button_yoff = CalculateButtonYoff(message, image != 0);
    m_pos.h = m_button_yoff + OPTION_BUTTON_HEIGHT;
    m_pos.x = (SCREEN_WIDTH / 2.f) - (m_pos.w / 2.f);
    m_pos.y = (SCREEN_HEIGHT / 2.f) - (m_pos.h / 2.f);

    auto box = m_pos;
    box.y += m_button_yoff;
    box.h -= m_button_yoff;
    m_entries.emplace_back(AddGlyphIfMissing(a, "\uE0E0"), box); // A (OK)

    Setup(0);
}

OptionBox::OptionBox(const std::string& message, const Option& a, const Option& b, const Callback& cb, int image, bool own_image)
: OptionBox{message, a, b, 0, cb, image, own_image} {

}

OptionBox::OptionBox(const std::string& message, const Option& a, const Option& b, s64 index, const Callback& cb, int image, bool own_image)
: m_message{message}
, m_callback{cb}
, m_image{image}
, m_own_image{own_image} {

    m_pos.w = 770.f;
    m_button_yoff = CalculateButtonYoff(message, image != 0);
    m_pos.h = m_button_yoff + OPTION_BUTTON_HEIGHT;
    m_pos.x = (SCREEN_WIDTH / 2.f) - (m_pos.w / 2.f);
    m_pos.y = (SCREEN_HEIGHT / 2.f) - (m_pos.h / 2.f);

    auto box = m_pos;
    box.w /= 2.f;
    box.y += m_button_yoff;
    box.h -= m_button_yoff;

    std::string text_a = AddGlyphIfMissing(a, "\uE0E1"); // B (No/Cancel)
    std::string text_b = AddGlyphIfMissing(b, "\uE0EF"); // + (Yes/Accept)

    m_entries.emplace_back(text_a, box);
    box.x += box.w;
    m_entries.emplace_back(text_b, box);

    Setup(index);
}

OptionBox::OptionBox(const std::string& message, const Option& a, const Option& b, const Option& c, s64 index, const Callback& cb, int image, bool own_image)
: m_message{message}
, m_callback{cb}
, m_image{image}
, m_own_image{own_image} {

    m_pos.w = 770.f;
    m_button_yoff = CalculateButtonYoff(message, image != 0);
    m_pos.h = m_button_yoff + OPTION_BUTTON_HEIGHT * 2.f;
    m_pos.x = (SCREEN_WIDTH / 2.f) - (m_pos.w / 2.f);
    m_pos.y = (SCREEN_HEIGHT / 2.f) - (m_pos.h / 2.f);

    // a = Later (B), b = Skip (Minus, full-width row above), c = Update (+)
    m_entries.emplace_back(AddGlyphIfMissing(a, "\uE0E1"), m_pos);
    m_entries.emplace_back(AddGlyphIfMissing(b, "\uE0F0"), m_pos);
    m_entries.emplace_back(AddGlyphIfMissing(c, "\uE0EF"), m_pos);

    Setup(index);
}

OptionBox::~OptionBox() {
    if (m_image && m_own_image) {
        nvgDeleteImage(App::GetVg(), m_image);
    }
}

auto OptionBox::Update(Controller* controller, TouchInfo* touch) -> void {
    Widget::Update(controller, touch);

    if (touch->is_clicked) {
        for (s64 i = 0; i < m_entries.size(); i++) {
            auto& e = m_entries[i];
            if (touch->in_range(e.GetPos())) {
                SetIndex(i);
                FireAction(Button::A);
                break;
            }
        }
    }
}

auto OptionBox::Draw(NVGcontext* vg, Theme* theme) -> void {
    if (!m_layout_done) {
        float text_h = 0.f;
        if (m_image) {
            const float padding = 40.f;
            const float text_w = m_pos.w - 40.f - 150.f - padding - padding;
            nvgSave(vg);
            gfx::fontSize(vg, 22.f);
            nvgTextLineHeight(vg, 1.4f);
            float bounds[4];
            nvgTextBoxBounds(vg, 0.f, 0.f, text_w, m_message.c_str(), nullptr, bounds);
            text_h = bounds[3] - bounds[1];
            nvgRestore(vg);
            
            m_button_yoff = 40.f + std::max(150.f, text_h) + 40.f;
            m_button_yoff = std::max(230.f, m_button_yoff);
        } else {
            const float padding = 30.f;
            const float font_size = GetFontSize(m_message, false);
            nvgSave(vg);
            gfx::fontSize(vg, font_size);
            nvgTextLineHeight(vg, 1.4f);
            float bounds[4];
            nvgTextBoxBounds(vg, 0.f, 0.f, m_pos.w - padding * 2.f, m_message.c_str(), nullptr, bounds);
            text_h = bounds[3] - bounds[1];
            nvgRestore(vg);
            
            m_button_yoff = 40.f + text_h + 40.f;
            m_button_yoff = std::max(190.f, m_button_yoff);
        }

        const float button_rows = (m_base == 3 || HasExtra()) ? 2.f : 1.f;
        m_pos.h = m_button_yoff + OPTION_BUTTON_HEIGHT * button_rows;
        m_pos.y = (SCREEN_HEIGHT - m_pos.h) / 2.f;
        LayoutButtons(vg);

        m_layout_done = true;
    }

    gfx::dimBackground(vg);
    gfx::drawDialog(vg, theme, m_pos);

    nvgSave(vg);
    if (m_image) {
        Vec4 image{m_pos};
        image.x += 40;
        image.y += 40;
        image.w = 150;
        image.h = 150;

        const float padding = 40;
        // a picture that is not square, a game's box for one, keeps its shape
        int w = 1, h = 1;
        nvgImageSize(vg, m_image, &w, &h);
        const float scale = 150.f / std::max({w, h, 1});
        gfx::drawImage(vg, image.x + (150.f - w * scale) / 2.f, image.y + (150.f - h * scale) / 2.f, w * scale, h * scale, m_image, 5);

        // Measure text height to vertically center it next to the image
        float bounds[4];
        gfx::fontSize(vg, 22.f);
        nvgTextLineHeight(vg, 1.4f);
        nvgTextBoxBounds(vg, 0.f, 0.f, m_pos.w - (image.x - m_pos.x) - image.w - padding * 2, m_message.c_str(), nullptr, bounds);
        const float text_h = bounds[3] - bounds[1];
        const float text_y = m_pos.y + 40.f + std::max(0.f, (150.f - text_h) / 2.f);

        gfx::drawTextBox(vg, image.x + image.w + padding, text_y, 22.f, m_pos.w - (image.x - m_pos.x) - image.w - padding * 2, theme->GetColour(ThemeEntryID_TEXT), m_message.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_TOP, nullptr, 1.4f);
    } else {
        const float padding = 30;
        const float font_size = GetFontSize(m_message, false);

        gfx::fontSize(vg, font_size);
        nvgTextLineHeight(vg, 1.4f);
        float bounds[4];
        nvgTextBoxBounds(vg, m_pos.x + padding, 0.f, m_pos.w - padding * 2, m_message.c_str(), nullptr, bounds);
        const float text_h = bounds[3] - bounds[1];
        const float text_y = m_pos.y + std::max(20.f, (m_button_yoff - text_h) / 2.f);

        gfx::drawTextBox(vg, m_pos.x + padding, text_y, font_size, m_pos.w - padding * 2, theme->GetColour(ThemeEntryID_TEXT), m_message.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP, nullptr, 1.4f);
    }
    nvgRestore(vg);

    if (!theme->onyx) {
        gfx::drawRect(vg, m_spacer_line, theme->GetColour(ThemeEntryID_LINE_SEPARATOR));
    }

    const motion::CursorScope cursor{m_cursor};
    for (auto& p : m_entries) {
        p.Draw(vg, theme);
    }

    // only SetCancel() has hints. They lie on the shade, where the dark text of a light theme would not be seen.
    if (App::OwnsFooter(this)) {
        for (auto& e : GetUiButtons()) {
            e.Draw(vg, pages::IsLight(theme) ? nvgRGB(255, 255, 255) : theme->GetColour(ThemeEntryID_TEXT));
        }
    }
}

auto OptionBox::OnFocusGained() noexcept -> void {
    Widget::OnFocusGained();
    SetHidden(false);
}

auto OptionBox::OnFocusLost() noexcept -> void {
    Widget::OnFocusLost();
    SetHidden(true);
}

void OptionBox::LayoutButtons(NVGcontext* vg) {
    m_spacer_line = Vec4{m_pos.x, m_pos.y + m_button_yoff - 2.f, m_pos.w, 2.f};

    auto box = m_pos;
    box.y += m_button_yoff;
    box.h -= m_button_yoff;

    if (HasExtra()) {
        // upper row: [middle option | extra] for 3 options, [extra] alone otherwise; lower row: the first and last option
        Vec4 top = box;
        top.h = OPTION_BUTTON_HEIGHT;
        if (m_base == 3) {
            LayoutButtonPair(vg, m_entries[1], m_entries[3], top);
        } else {
            m_entries[m_base].UpdateLayout(top);
        }

        Vec4 bot = box;
        bot.y += OPTION_BUTTON_HEIGHT;
        bot.h = OPTION_BUTTON_HEIGHT;
        if (m_base > 1) {
            LayoutButtonPair(vg, m_entries[0], m_entries[m_base - 1], bot);
        } else {
            m_entries[0].UpdateLayout(bot);
        }
        return;
    }

    if (m_entries.size() == 1) {
        m_entries[0].UpdateLayout(box);
        return;
    }

    if (m_entries.size() == 3) {
        Vec4 top = box;
        top.h = OPTION_BUTTON_HEIGHT;
        m_entries[1].UpdateLayout(top);

        Vec4 bot = box;
        bot.y += OPTION_BUTTON_HEIGHT;
        bot.h = OPTION_BUTTON_HEIGHT;
        LayoutButtonPair(vg, m_entries[0], m_entries[2], bot);
        return;
    }

    LayoutButtonPair(vg, m_entries[0], m_entries[1], box);
}

auto OptionBox::Setup(s64 index) -> void {
    m_base = m_entries.size();
    m_index = std::min<s64>(m_entries.size() - 1, index);
    m_entries[m_index].Selected(true);
    LayoutButtons();

    SetActions(
        std::make_pair(Button::LEFT, Action{[this](){
            if (HasExtra()) {
                MoveTo(-1.f, 0.f);
                return;
            }
            if (m_entries.size() == 3) {
                if (m_index == 2) {
                    SetIndex(0);
                } else if (m_index == 0) {
                    SetIndex(1);
                }
                return;
            }
            if (m_index) {
                SetIndex(m_index - 1);
            }
        }}),
        std::make_pair(Button::RIGHT, Action{[this](){
            if (HasExtra()) {
                MoveTo(1.f, 0.f);
                return;
            }
            if (m_entries.size() == 3) {
                if (m_index == 0) {
                    SetIndex(2);
                } else if (m_index == 1) {
                    SetIndex(2);
                }
                return;
            }
            if (m_index < (m_entries.size() - 1)) {
                SetIndex(m_index + 1);
            }
        }}),
        std::make_pair(Button::UP, Action{[this](){
            if (HasExtra()) {
                MoveTo(0.f, -1.f);
                return;
            }
            if (m_entries.size() == 3 && m_index != 1) {
                SetIndex(1);
            }
        }}),
        std::make_pair(Button::DOWN, Action{[this](){
            if (HasExtra()) {
                MoveTo(0.f, 1.f);
                return;
            }
            if (m_entries.size() == 3 && m_index == 1) {
                SetIndex(2);
            }
        }}),
        std::make_pair(Button::A, Action{[this](){
            if (static_cast<size_t>(m_index) >= m_base) {
                m_on_extra();
                return;
            }
            m_callback(m_index);
            SetPop();
            // the first of two or more choices is what B picks: "Back", "No", "Cancel"
            m_left_with_back = m_base >= 2 && m_index == 0;
        }}),
        std::make_pair(Button::B, Action{[this](){
            if (m_base >= 2) {
                m_callback(0);
            } else {
                m_callback({});
            }
            SetPop();
        }}),
        std::make_pair(Button::SELECT, Action{[this](){
            if (m_base == 3) {
                m_callback(1);
                SetPop();
            }
        }}),
        std::make_pair(Button::START, Action{[this](){
            if (m_base >= 2) {
                m_callback(static_cast<s64>(m_base - 1));
                SetPop();
            }
        }})
    );
}

void OptionBox::SetExtra(const std::string& label, std::function<void()> on_select) {
    m_on_extra = std::move(on_select);
    m_entries.emplace_back(AddGlyphIfMissing(label, "\uE0E3"), m_pos); // Y
    LayoutButtons();
    SetAction(Button::Y, Action{[this](){
        m_on_extra();
    }});
}

void OptionBox::SetCancel() {
    for (auto& e : m_entries) {
        e.DropGlyph();
    }
    RemoveAction(Button::SELECT);
    RemoveAction(Button::START);
    SetAction(Button::A, Action{"OK"_i18n, [this](){
        m_callback(m_index);
        SetPop();
    }});
    SetAction(Button::B, Action{"Back"_i18n, [this](){
        m_callback({});
        SetPop();
    }});
}

void OptionBox::MoveTo(float dx, float dy) {
    const auto& cur = m_entries[m_index].GetPos();
    const float cx = cur.x + cur.w / 2.f;
    const float cy = cur.y + cur.h / 2.f;
    s64 best = -1;
    float best_d = 0.f;
    for (s64 i = 0; i < static_cast<s64>(m_entries.size()); i++) {
        const auto& p = m_entries[i].GetPos();
        const float ox = p.x + p.w / 2.f - cx;
        const float oy = p.y + p.h / 2.f - cy;
        // left/right stay in the row, up/down go to the other row
        if ((dx != 0.f && (ox * dx <= 1.f || std::abs(oy) > 1.f)) || (dy != 0.f && oy * dy <= 1.f)) {
            continue;
        }
        const float d = std::abs(ox) + std::abs(oy);
        if (best < 0 || d < best_d) {
            best = i;
            best_d = d;
        }
    }
    if (best >= 0) {
        SetIndex(best);
    }
}

void OptionBox::SetIndex(s64 index) {
    if (m_index != index) {
        m_entries[m_index].Selected(false);
        m_index = index;
        m_entries[m_index].Selected(true);
    }
}

} // namespace sphaira::ui
