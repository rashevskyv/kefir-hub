// Text viewer: search in the lines, and the two line edits that care about line breaks and keyboard length.
#include "ui/menus/file_viewer/file_viewer_internal.hpp"
#include "app.hpp"
#include "i18n.hpp"
#include "swkbd.hpp"
#include "ui/sidebar.hpp"

#include <algorithm>
#include <cmath>

namespace sphaira::ui::menu::fileview {

void Menu::SetupSearchActions() {
    // edit mode has its own Y (Toggle) and X (Actions); the options reach the search from there.
    if (!CanSearch() || m_editable) {
        return;
    }

    SetAction(Button::Y, Action{"Search"_i18n, [this](){
        Search();
    }});
    if (!m_search.empty()) {
        SetAction(Button::X, Action{"Next match"_i18n, [this](){
            FindMatch(true);
        }});
    }
    // also for a file that can't be edited: the options hold the previous match.
    SetAction(Button::START, Action{"Options"_i18n, [this](){
        DisplayTextOptions();
    }});
}

void Menu::AddSearchOptions(Sidebar* options) {
    if (!CanSearch()) {
        return;
    }

    options->Add<SidebarEntryCallback>("Search"_i18n, [this](){
        Search();
    }, true, "Find words in the lines of this file."_i18n)->SetIcon(ActionIcon::Search);

    // the options close at once, so the match is in view.
    if (!m_search.empty()) {
        options->Add<SidebarEntryCallback>("Next match"_i18n, [this](){
            FindMatch(true);
        }, true)->SetIcon(ActionIcon::Search);
        options->Add<SidebarEntryCallback>("Previous match"_i18n, [this](){
            FindMatch(false);
        }, true)->SetIcon(ActionIcon::Search);
    }
}

void Menu::Search() {
    if (!CanSearch()) {
        return;
    }

    std::string out;
    if (R_FAILED(swkbd::ShowText(out, "Search"_i18n.c_str(), m_search.c_str(), 0, text_search::MAX_KEYBOARD_LENGTH))) {
        return;
    }

    m_search = out;
    m_search_hit = -1;
    m_search_total = 0;
    m_search_pos = 0;
    SetupSearchActions();
    FindMatch(true);
}

void Menu::FindMatch(bool forward) {
    if (!CanSearch() || m_search.empty()) {
        UpdateTextSubHeading();
        return;
    }

    const float step = m_text_list->GetMaxY();
    // a new search starts at the line on screen, and that line counts.
    auto from = m_search_hit;
    if (from < 0) {
        const s64 here = m_editable ? m_line_index : (step > 0.f ? static_cast<s64>(std::round(m_text_list->GetYoff() / step)) : 0);
        from = here + (forward ? -1 : 1);
    }

    const auto line = text_search::FindLine(m_lines, m_search, from, forward);
    if (line < 0) {
        m_search_hit = -1;
        App::Notify("Not found"_i18n);
        UpdateTextSubHeading();
        return;
    }

    m_search_hit = line;
    const auto tally = text_search::Count(m_lines, m_search, line);
    m_search_total = tally.total;
    m_search_pos = tally.position;

    const s64 count = static_cast<s64>(m_lines.size());
    if (m_editable) {
        m_line_index = line;
        ClearRangeSelection();
        m_text_list->EnsureVisible(line, count);
        m_line_scroll.Reset();
    } else {
        // the match is the top row, as far as the end of the file lets it be.
        const auto page = m_text_list->GetPage();
        const float y_max = count > page ? static_cast<float>(count - page) * step : 0.f;
        m_text_list->SetYoff(std::clamp(static_cast<float>(line) * step, 0.f, y_max));
    }
    App::PlaySoundEffect(SoundEffect_Focus);
    UpdateTextSubHeading();
}

auto Menu::SearchHeading() const -> std::string {
    if (m_search_hit < 0) {
        return {};
    }
    return "  |  \"" + m_search + "\" " + std::to_string(m_search_pos) + " / " + std::to_string(m_search_total);
}

void Menu::EditLine() {
    if (!m_editable) return;
    if (m_line_index < 0 || m_line_index >= static_cast<s64>(m_lines.size())) {
        return;
    }

    // in a file with mixed line breaks the line holds its own CR: the keyboard gets the text without it.
    const auto& line = m_lines[m_line_index];
    const bool cr = m_mixed_breaks && text_search::HasCr(line);
    const std::string shown{text_search::StripCr(line)};

    // the keyboard cuts what it takes beyond 500 characters: the rest of the line would be lost.
    if (!text_search::FitsKeyboard(shown)) {
        App::Notify("The keyboard can't edit this line"_i18n);
        return;
    }

    std::string out;
    if (R_FAILED(swkbd::ShowText(out, "Edit line"_i18n.c_str(), shown.c_str(), 0, 1024))) {
        return;
    }
    if (cr) {
        out += '\r';
    }

    if (out == m_lines[m_line_index]) {
        return;
    }

    PushUndo();
    m_lines[m_line_index] = out;
    ClearRangeSelection();
    m_text_dirty = (BuildText() != m_saved_text);
    UpdateTextSubHeading();
}

void Menu::JoinLine() {
    if (!m_editable) return;
    if (m_line_index + 1 >= static_cast<s64>(m_lines.size())) {
        App::Notify("No line below to join"_i18n);
        return;
    }

    PushUndo();
    auto& line = m_lines[m_line_index];
    // the break that stays is the one of the line below, which keeps its CR.
    if (m_mixed_breaks && text_search::HasCr(line)) {
        line.pop_back();
    }
    line += m_lines[m_line_index + 1];
    m_lines.erase(m_lines.begin() + m_line_index + 1);
    ClearRangeSelection();
    m_text_dirty = (BuildText() != m_saved_text);
    UpdateTextSubHeading();
}

} // namespace sphaira::ui::menu::fileview
