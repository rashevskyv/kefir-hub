#pragma once

#include "ui/widget.hpp"
#include <cstdint>
#include <string>

namespace sphaira::ui {

class AboutBox final : public Widget {
public:
    // with a target: "What's new", the notes of every release after `installed` up to `target`
    // of the GitHub repository `repo` ("owner/name"), each headed by `product`
    explicit AboutBox(std::string installed = {}, std::string target = {},
                      std::string repo = "rashevskyv/kefir-hub", std::string product = "Kefir Hub");

    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    auto IsModal() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Dialog; }

private:
    static constexpr float FONT_SIZE = 19.f;
    static constexpr float HEADER_FONT_SIZE = 24.f;
    static constexpr float LINE_HEIGHT = 1.45f;
    static constexpr float SCROLL_STEP = 36.f;

    void FetchReleaseRange();
    auto IsWhatsNew() const -> bool { return !m_target.empty(); }
    void ApplyRelease(const char* tag, const std::string& text, const std::string& download_url);
    void RefreshFooterActions();
    void ScrollBy(float amount);
    void DrawChangelogText(NVGcontext* vg, Theme* theme);

    std::string m_title{"About Kefir Hub"};
    const std::string m_installed;
    const std::string m_target;
    const std::string m_repo;
    const std::string m_product;
    std::string m_version_str;
    std::string m_text;
    Vec4 m_text_area{};
    float m_scroll{0.f};
    float m_max_scroll{0.f};
    float m_text_height{0.f};
    bool m_loading{true};
    bool m_touch_dragging{false};
    float m_touch_last_y{0.f};
    std::uint8_t m_footer_job_state{0xFF};
};

} // namespace sphaira::ui
