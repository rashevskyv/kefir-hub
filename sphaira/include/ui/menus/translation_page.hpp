#pragma once

#include "ui/menus/menu_base.hpp"
#include "ui/motion.hpp"
#include "mod_plan.hpp"
#include "mod_translation.hpp"
#include "mod_update.hpp"
#include "utils/thread.hpp"

#include <map>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

namespace sphaira::ui::menu::translations {

// bold labels with their values beside them
struct Facts {
    struct Row {
        std::string label, value;
        enum class Tone { Plain, Good, Bad } tone{};
        int lines{8}; // the most it may take
        bool movable{}; // to the left side of the page, when the right one is full
        float h{};
    };
    std::vector<Row> rows;
    float label_w{}, h{};
    float line{}, gap{};

    void Add(std::string label, std::string value, Row::Tone tone = Row::Tone::Plain, int lines = 8, bool movable = false);
    void Measure(NVGcontext* vg, float w, float line, float gap); // cuts a value that is too long
    void Draw(NVGcontext* vg, Theme* theme, float x, float y, float w) const;
};

// The page of a game's translation: pictures, what it is and where it comes from at the left, its versions and the
// install button at the right. Several translations of one game: a tab for each.
struct Page final : MenuBase {
    // `version`: of the installed game
    Page(u64 game, const std::string& name, std::string version, std::vector<mods::Copies> tabs, size_t tab = 0);
    ~Page();

    auto GetShortTitle() const -> const char* override { return "Translation"; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

private:
    struct Picture {
        std::string url;
        int texture{};
    };
    struct Link {
        std::string label, host;
        int code{}; // texture, one of m_codes
    };
    struct Section {
        std::string heading, text;
        Facts facts;
        std::vector<Link> links;
        float y{}, text_y{}, facts_y{}, links_y{}, text_h{};
    };
    struct Chip {
        std::string label;
        const char* ink; // game::GameBadgeInk
        Vec4 pos{};
    };

    auto Copies() const -> const mods::Copies& { return m_tabs[m_tab]; }
    auto Copy() const -> const mods::CatalogTranslation& { return Copies()[m_offer.copy]; }

    void Load();    // the pictures and the texts of the site, on a thread
    void Refresh(); // the mods of the game, then everything that depends on them
    void Build();   // the texts of the page
    void BuildActions();
    void ShowTab(size_t tab);
    void Install();
    void ChooseSource();
    void OpenPicture();
    void AskRequest();

    // translation_page_draw.cpp
    void Layout(NVGcontext* vg);
    void DrawPictures(NVGcontext* vg, Theme* theme, float top);
    void DrawSections(NVGcontext* vg, Theme* theme, float top);
    void DrawSide(NVGcontext* vg, Theme* theme);
    void DrawWarning(NVGcontext* vg, float y);
    auto Top() const -> float;
    auto ClipTop() const -> float;
    auto ThumbRect(s64 index) const -> Vec4;
    auto MaxScroll() const -> float;
    void ScrollTo(float y);
    void StepPicture(s64 step);

    const u64 m_game;
    const std::string m_name, m_version;
    const std::vector<mods::Copies> m_tabs;
    size_t m_tab{};
    std::optional<size_t> m_next{};   // the tab to go to
    std::optional<size_t> m_chosen{}; // the site the user chose
    std::vector<mods::Passport> m_mods{};
    mods::Offer m_offer{}; // points into m_tabs and m_mods
    std::optional<mods::Details> m_details{};
    bool m_loaded{}; // the site answered, or will not

    enum class Request { None, Offered, Sending, Sent } m_request{};

    std::vector<Picture> m_pictures{};
    s64 m_picture{};
    std::map<std::string, int> m_codes{}; // QR codes: address -> texture
    std::vector<Section> m_sections{};
    std::vector<Chip> m_chips{};
    Facts m_about{}, m_versions{};
    std::string m_warning{}, m_action{}, m_button{}; // "Install", "Install · 6.4 MB"

    bool m_dirty{true}; // the layout
    float m_content_h{}, m_side_y{}, m_warning_h{}, m_warning_text_h{};
    Vec4 m_request_pos{}, m_button_pos{};

    float m_scroll{}, m_scroll_target{}, m_drag_from{};
    bool m_dragging{}, m_stick{};
    motion::Cursor m_picture_cursor{}, m_button_cursor{};

    std::stop_source m_stop{};
    std::unique_ptr<utils::Async> m_loader{};
};

// "Check for a new version" of a translation the game has: reads the catalogs and opens its page.
void OpenFor(u64 game, const std::string& name, const mods::Passport& passport);

} // namespace sphaira::ui::menu::translations
