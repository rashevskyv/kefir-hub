#include "ui/error_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "report/report.hpp"
#include <atomic>

namespace sphaira::ui {
namespace {
std::atomic<int> g_error_boxes{0};
} // namespace

auto ErrorBoxShown() -> bool {
    return g_error_boxes > 0;
}

ErrorBox::~ErrorBox() {
    --g_error_boxes;
}

ErrorBox::ErrorBox(const std::string& message) : m_message{message} {
    ++g_error_boxes;
    log_write("[ERROR] %s\n", m_message.c_str());

    m_pos.w = 770.f;
    m_pos.h = 430.f;
    m_pos.x = 255;
    m_pos.y = 145;

    SetAction(Button::A, Action{[this](){
        SetPop();
    }});
    SetAction(Button::B, Action{[this](){
        SetPop();
    }});

    App::PlaySoundEffect(SoundEffect::SoundEffect_Error);
}

ErrorBox::ErrorBox(Result code, const std::string& message, std::source_location loc) : ErrorBox{message} {
    m_code = code;
    m_code_message = GetResultCodeName(code);
    m_code_module = std::to_string(R_MODULE(code));
    if (auto str = GetResultModuleName(code)) {
        m_code_module += " (" + std::string(str) + ")";
    }

    const auto desc = GetResultDescription(code);
    if (!desc.empty()) {
        m_message += "\n\n" + desc;
    }

    // errors.txt survives restarts, so a user can send the error box text and code later
    log_write_error("%s | Code: 0x%X Module: %s Description: %u", m_message.c_str(), R_VALUE(code), m_code_module.c_str(), R_DESCRIPTION(code));

    if (ShouldShowIssue(m_code)) {
        m_report = report::MakeJob(code, m_code_message, m_code_module, m_message, loc);
    }
}

auto ErrorBox::Update(Controller* controller, TouchInfo* touch) -> void {
    Widget::Update(controller, touch);

    if (touch->is_clicked && touch->in_range(m_ok_box)) {
        SetPop();
    }

    // the box is on the stack now: the report of this error is sent now
    if (!m_shown) {
        m_shown = true;
        if (m_report) {
            report::OnShown(m_report);
        }
    }
}

auto ErrorBox::Draw(NVGcontext* vg, Theme* theme) -> void {
    gfx::dimBackground(vg);

    const bool show_issue = ShouldShowIssue(m_code);

    std::string code_str;
    if (m_code.has_value()) {
        const auto code = m_code.value();
        if (!m_code_message.empty()) {
            code_str = "Code: " + FormatResult(code) + " (" + m_code_message + ")";
        } else if (!m_code_module.empty()) {
            code_str = "Code: " + FormatResult(code) + " (" + m_code_module + ")";
        } else {
            code_str = "Code: " + FormatResult(code);
        }
    }

    const float padding = 45.f;
    const float text_w = m_pos.w - padding * 2.f;

    nvgSave(vg);

    // Measure the error description text height dynamically
    float message_bounds[4]{};
    gfx::fontSize(vg, 22.f);
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    nvgTextLineHeight(vg, 1.25f);
    nvgTextBoxBounds(vg, 0, 0, text_w, m_message.c_str(), nullptr, message_bounds);
    const float message_h = message_bounds[3] - message_bounds[1];

    // Measure code_str height
    float code_bounds[4]{};
    float code_h = 0.f;
    if (!code_str.empty()) {
        gfx::fontSize(vg, 18.f);
        nvgTextBoxBounds(vg, 0, 0, text_w, code_str.c_str(), nullptr, code_bounds);
        code_h = code_bounds[3] - code_bounds[1];
    }

    // Measure the help text height dynamically
    // the state of the error report (sent or fixed); empty when there is nothing to say
    const std::string help_text = show_issue ? report::StatusLine(m_report) : std::string{};
    float help_bounds[4]{};
    float help_h = 0.f;
    if (!help_text.empty()) {
        gfx::fontSize(vg, 18.f);
        nvgTextLineHeight(vg, 1.25f);
        nvgTextBoxBounds(vg, 0, 0, text_w, help_text.c_str(), nullptr, help_bounds);
        help_h = help_bounds[3] - help_bounds[1];
    }

    nvgRestore(vg);

    // Dynamically calculate the popup window height
    float content_h = 125.f + 25.f + 40.f + message_h;
    if (!code_str.empty()) {
        content_h += 20.f + code_h;
    }
    if (!help_text.empty()) {
        content_h += 20.f + help_h;
    }
    content_h += 30.f + 65.f + 35.f;
    m_pos.h = std::max(400.f, content_h);
    m_pos.y = (SCREEN_HEIGHT - m_pos.h) / 2.f;

    gfx::drawDialog(vg, theme, m_pos);

    const auto center_x = m_pos.x + m_pos.w / 2.f;
    const float text_x = m_pos.x + padding;

    // Draw Error Icon
    gfx::drawText(vg, center_x, m_pos.y + 35.f, 63.f, theme->GetColour(ThemeEntryID_ERROR), "\uE140", NVG_ALIGN_CENTER | NVG_ALIGN_TOP);

    // Draw Title
    float next_y = m_pos.y + 125.f;
    gfx::drawText(vg, center_x, next_y, 25.f, theme->GetColour(ThemeEntryID_TEXT), "An error occurred"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP);

    // Draw Error Description Message
    next_y += 40.f;
    gfx::drawTextBox(vg, text_x, next_y, 22.f, text_w, theme->GetColour(ThemeEntryID_TEXT), m_message.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    next_y += message_h;

    // Draw diagnostic code string
    if (!code_str.empty()) {
        next_y += 20.f;
        gfx::drawTextBox(vg, text_x, next_y, 18.f, text_w, theme->GetColour(ThemeEntryID_TEXT_INFO), code_str.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
        next_y += code_h;
    }

    // Draw the state of the error report (wrapped to prevent overflow)
    if (!help_text.empty()) {
        next_y += 20.f;
        gfx::drawTextBox(vg, text_x, next_y, 18.f, text_w, theme->GetColour(ThemeEntryID_TEXT_INFO), help_text.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_TOP, nullptr, 1.25f);
    }

    // Draw OK button box relative to dynamically calculated height
    const Vec4 box = m_ok_box = {
        m_pos.x + (m_pos.w - 365.f) / 2.f,
        m_pos.y + m_pos.h - 65.f - 35.f,
        365.f,
        65.f
    };
    gfx::drawRectOutline(vg, theme, 4.f, box);
    gfx::drawText(vg, center_x, box.y + box.h / 2.f, 23.f, theme->GetColour(ThemeEntryID_TEXT_SELECTED), "OK"_i18n.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
}

} // namespace sphaira::ui
