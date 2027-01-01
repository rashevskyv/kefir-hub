#include "ui/menus/game/game_details_format.hpp"
#include "ui/menus/game/game_details_internal.hpp"
#include "ui/menus/game/game_edit.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/list.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "forced_language.hpp"
#include "sw2_dump.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "ui/sidebar.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/save/save_paths.hpp"
#include "yati/nx/ncm.hpp"
#include "utils/utils.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <vector>

namespace sphaira::ui::menu::game {

using grid::FormatBytes;
using title::ContentInfoEntry;
using title::BuildContentEntry;

namespace {

auto MakeTabList(DbiDetailsMenu::Tab tab) -> std::unique_ptr<List> {
    if (tab == DbiDetailsMenu::Tab::Saves) {
        auto list = std::make_unique<List>(1, 4, Vec4{40.f, 384.f, 1200.f, 250.f}, Vec4{40.f, 384.f, 1200.f, 60.f}, Vec2{0.f, 0.f});
        list->SetScrollBarPos(1240.f, 384.f, 240.f);
        return list;
    }
    auto list = std::make_unique<List>(1, 4, LIST_AREA, Vec4{45.f, 382.f, 1190.f, 54.f}, Vec2{0.f, 5.f});
    list->SetScrollBarPos(1240.f, 368.f, 256.f);
    return list;
}

} // namespace

DbiDetailsMenu::DbiDetailsMenu(std::vector<Entry>* entries, s64 index,
        std::function<void(Entry, std::vector<u64>)> dump_callback,
        std::function<void(Entry, u32)> repack_callback,
        std::function<void(s64)> selection_callback)
    : MenuBase{"Game Details"_i18n, MenuFlag_None}
    , m_entries{entries}
    , m_game_index{index}
    , m_dump_callback{std::move(dump_callback)}
    , m_repack_callback{std::move(repack_callback)}
    , m_selection_callback{std::move(selection_callback)} {
        this->SetActions(
            std::make_pair(Button::B, Action{"Back"_i18n, [this](){ SetPop(); }}),
            std::make_pair(Button::L, Action{"Previous tab"_i18n, [this](){ ChangeTab(-1); }}),
            std::make_pair(Button::R, Action{"Next tab"_i18n, [this](){ ChangeTab(1); }}),
            std::make_pair(Button::L2, Action{"Previous game"_i18n, [this](){ ChangeGame(-1); }}),
            std::make_pair(Button::R2, Action{"Next game"_i18n, [this](){ ChangeGame(1); }}),
            std::make_pair(Button::L3, Action{"Launch"_i18n, [this](){ LaunchEntry(CurrentEntry()); }}),
            std::make_pair(Button::A, Action{"Actions"_i18n, [this](){ FireA(); }})
        );

        m_list = MakeTabList(m_tab);
        SyncSelectActions();
        LoadGame();
    }


void DbiDetailsMenu::OnFocusGained() {
        MenuBase::OnFocusGained();
#ifdef __SWITCH2__
        sw2dump::CloseBrowse(); // nothing reads the game files now; a delete or a move needs them closed
#endif
        // mods may have just been added (or removed) in the file browser this
        // menu pushed, so the folder state is re-read rather than cached.
        LoadMods(); // first: it removes merged files that no mod is left for
        ProbeModsFolder(CurrentEntry());
        m_forced_language = forced_language::Get(CurrentEntry().app_id); // Tools > Force language
#ifndef __SWITCH2__
        if (m_tab == Tab::Mods) {
            AfterModsChanged(); // a mod installed in that browser
        }
#endif
        // a restore or a delete from the Saves tab has just ended.
        if (m_tab == Tab::Saves) {
            LoadSaves(CurrentEntry().app_id);
            m_row_index = std::clamp<s64>(m_row_index, 0, std::max<s64>(CurrentCount(), 1) - 1);
        }
    }

void DbiDetailsMenu::Update(Controller* controller, TouchInfo* touch) {
        SyncActionHint();
        MenuBase::Update(controller, touch);

        // a tap on a summary cell focuses and opens it, from either region.
        if (touch->is_clicked) {
            // a tap on the icon changes it (and the name).
            if (touch->in_range(COVER)) {
                ShowEditGame(m_entries, CurrentEntry().app_id);
                return;
            }
            for (u8 i = 0; i < HeaderItem_Count; i++) {
                if (touch->in_range(HEADER_CELL[i])) {
                    m_header_index = i;
                    SetHeaderFocus(true);
                    ActivateHeaderItem();
                    return;
                }
            }

            if (touch->in_range(TAB_BAR)) {
                SetTab(static_cast<Tab>(std::clamp<s64>((touch->cur.x - BAR_X) / (TAB_W + TAB_GAP), 0, TABS - 1)));
                return;
            }
        }

        if (m_header_focus) {
            s8 next = m_header_index;
            bool moved = true;
            if (controller->GotDown(Button::ANY_UP)) {
                next = HEADER_UP[m_header_index];
            } else if (controller->GotDown(Button::ANY_DOWN)) {
                next = HEADER_DOWN[m_header_index];
            } else if (controller->GotDown(Button::ANY_LEFT)) {
                next = HEADER_LEFT[m_header_index];
            } else if (controller->GotDown(Button::ANY_RIGHT)) {
                next = HEADER_RIGHT[m_header_index];
            } else {
                moved = false;
            }

            if (moved && next >= 0) {
                if (next != m_header_index) {
                    m_header_index = next;
                    App::PlaySoundEffect(SoundEffect_Focus);
                }
                return;
            }

            // leaving the summary: off the bottom of a column, or a tap in the
            // list below (which then falls through and selects that row).
            if (!moved && !(touch->is_clicked && touch->in_range(LIST_AREA))) {
                // everything else (A, L/R, ...) is handled by the actions; the
                // list stays frozen while the summary has focus.
                return;
            }
            SetHeaderFocus(false);
        } else if (controller->GotDown(Button::ANY_UP) && !m_row_index) {
            // up from the first row leaves the list for the summary, landing on
            // the counter of the tab currently open.
            m_header_index = TabHeaderItem();
            SetHeaderFocus(true);
            return;
        }

        const auto count = CurrentCount();
        m_list->OnUpdate(controller, touch, m_row_index, count, [this](bool touch, auto index){
            if (touch && m_row_index == index) {
                FireAction(Button::A);
            } else {
                m_row_index = index;
            }
        }, this);
    }

void DbiDetailsMenu::Draw(NVGcontext* vg, Theme* theme) {
        MenuBase::Draw(vg, theme);

        const auto& entry = CurrentEntry();
        const auto text = theme->GetColour(ThemeEntryID_TEXT);
        const auto info = theme->GetColour(ThemeEntryID_TEXT_INFO);
        const auto grid = theme->GetColour(ThemeEntryID_GRID);

        gfx::drawRect(vg, 30, 90, 1220, 550, grid, 5.f);
        const auto& cover = COVER;
        gfx::drawImage(vg, cover, entry.image ? entry.image : App::GetDefaultImage(), 7.f);
        DrawGameBadges(vg, theme, cover, entry);

        // the name ends before the right column (x = 810): a longer one scrolls instead of running over "Play time"
        m_title_scroll.Draw(vg, true, 265.f, 105.f, 525.f, 28.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, text, entry.GetName());
        const auto accent = theme->GetColour(ThemeEntryID_HIGHLIGHT_1);

        // Fit and clip each cell independently: translations and account names can be much wider than English.
        const auto measure_text = [&](float size, const std::string& value, bool bold = false) {
            gfx::fontSize(vg, size);
            gfx::useBoldFont(vg, bold);
            float b[4]{};
            gfx::textBounds(vg, 0.f, 0.f, b, value.c_str());
            gfx::useBoldFont(vg, false);
            return b[2] - b[0];
        };
        const auto draw_cell = [&](float x, float cy, float width, float size, const NVGcolor& colour,
                                   const std::string& value, bool bold = false, bool right = false) {
            nvgSave(vg);
            nvgIntersectScissor(vg, x, cy - size, width, size * 2.f);
            gfx::fontSize(vg, size);
            gfx::useBoldFont(vg, bold);
            const auto fitted = gfx::fitText(vg, value, width);
            gfx::useBoldFont(vg, false);
            const auto align = (right ? NVG_ALIGN_RIGHT : NVG_ALIGN_LEFT) | NVG_ALIGN_MIDDLE;
            if (bold) {
                gfx::drawTextBold(vg, right ? x + width : x, cy, size, colour, fitted.c_str(), align);
            } else {
                gfx::drawText(vg, right ? x + width : x, cy, size, colour, fitted.c_str(), align);
            }
            nvgRestore(vg);
        };
        draw_cell(265.f, 149.f, 525.f, 18.f, info, entry.GetAuthor());

        // The fill is below all text. The animated outline is drawn above the header after the text.
        if (m_header_focus) {
            gfx::drawRect(vg, HEADER_CELL[m_header_index], theme->GetColour(ThemeEntryID_SELECTED_BACKGROUND), gfx::cardRadius(theme, 4.f));
        }

        char id_str[24];
        std::snprintf(id_str, sizeof(id_str), "%016lX", entry.app_id);
        char saves_str[48];
        std::snprintf(saves_str, sizeof(saves_str), "%zu (%s)", SaveCount(), FormatBytes(m_save_allocated_size).c_str());
        const auto tid_label = "Title ID"_i18n;
        const float tid_lw = std::min(measure_text(16.f, tid_label, true) + 2.f, 110.f);
        draw_cell(266.f, 185.f, tid_lw, 16.f, text, tid_label, true);
        const float tid_vx = 266.f + tid_lw + 8.f;
        const float tid_vw = std::min(measure_text(16.f, id_str) + 4.f, 230.f);
        draw_cell(tid_vx, 185.f, tid_vw, 16.f, info, id_str);
        const float ver_x = tid_vx + tid_vw + 24.f;
        const auto ver_label = "Version"_i18n;
        const float ver_lw = std::min(measure_text(16.f, ver_label, true) + 2.f, std::max(0.f, 740.f - ver_x));
        if (ver_lw > 0.f) {
            draw_cell(ver_x, 185.f, ver_lw, 16.f, text, ver_label, true);
        }
        const float ver_vx = ver_x + ver_lw + 8.f;
        if (ver_vx < 780.f) {
            draw_cell(ver_vx, 185.f, 780.f - ver_vx, 16.f, info, m_display_version[0] ? m_display_version : "-");
        }

        const auto& languages = HEADER_CELL[HeaderItem_Languages];
        const auto& mods = HEADER_CELL[HeaderItem_Mods];
        const auto language_text = ForcedLanguageText().empty() ? (m_languages.empty() ? "-" : m_languages) : ForcedLanguageText();
        const auto lang_label = "Languages"_i18n;
        const float lang_lw = std::min(measure_text(17.f, lang_label, true) + 2.f, 180.f);
        draw_cell(266.f, languages.y + 15.f, lang_lw, 17.f, text, lang_label, true);
        const float lang_vx = 266.f + lang_lw + 12.f;
        const float lang_vw = std::max(40.f, 776.f - lang_vx);
        nvgSave(vg);
        nvgIntersectScissor(vg, lang_vx, languages.y + 2.f, lang_vw, 26.f);
        m_language_scroll.Draw(vg, m_header_focus && m_header_index == HeaderItem_Languages,
            lang_vx, languages.y + 15.f, lang_vw, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, accent, language_text);
        nvgRestore(vg);
        draw_cell(266.f, languages.y + 35.f, 510.f, 14.f, info, HeaderItemHint(HeaderItem_Languages));

        const auto mods_label = "Mods folder"_i18n;
        const float mods_lw = std::min(measure_text(17.f, mods_label, true) + 2.f, 220.f);
        draw_cell(266.f, mods.y + 15.f, mods_lw, 17.f, text, mods_label, true);
        const float mods_vx = 266.f + mods_lw + 12.f;
        const float mods_vw = std::max(40.f, 776.f - mods_vx);
        const auto mod_text = !entry.mods_folder ? "Not found"_i18n
            : (entry.layeredfs ? "Found"_i18n + " · " + FormatBytes(static_cast<u64>(m_mods_size)) : "Empty"_i18n);
        draw_cell(mods_vx, mods.y + 15.f, mods_vw, 16.f, accent, mod_text);
        draw_cell(266.f, mods.y + 35.f, 510.f, 14.f, info, "Open mods folder"_i18n);

        const auto draw_right = [&](int row, const std::string& label, const std::string& value, bool clickable) {
            const float cy = 122.f + 32.f * static_cast<float>(row);
            draw_cell(812.f, cy, 164.f, 16.f, text, label, true);
            draw_cell(984.f, cy, 246.f, 16.f, clickable ? accent : info, value);
        };
        draw_right(0, "Play time"_i18n, FormatPlaytime(entry.playtime), false);
        draw_right(1, "Last played"_i18n, FormatLastPlayed(entry.last_played), false);
        draw_right(2, "Components"_i18n, std::to_string(m_components.size()), true);
#ifdef __SWITCH2__
        draw_right(3, "Memory"_i18n, m_memory.empty() ? "-" : m_memory, false);
#else
        draw_right(3, "Tickets"_i18n, std::to_string(m_tickets.size()), true);
#endif
        draw_right(4, "Saves"_i18n, saves_str, true);
        draw_right(5, "Save quota"_i18n, FormatBytes(m_save_size) + " + " + FormatBytes(m_save_journal_size), false);

        if (m_header_focus) {
            const motion::CursorScope cursor{m_header_cursor};
            motion::Recolour colours{theme};
            colours.Set(ThemeEntryID_SELECTED_BACKGROUND, nvgRGBA(0, 0, 0, 0));
            gfx::drawRectOutline(vg, theme, 3.f, HEADER_CELL[m_header_index], 4.f);
        }

        const std::array<std::string, 3> tab_names{"Content"_i18n, "Saves"_i18n, "Mods"_i18n};
        const std::array<size_t, 3> tab_counts{m_components.size(), SaveCount(), m_mods.size() - std::ranges::count(m_mods, true, &mods::Mod::generated)};

        // the tab bar and the content panel share the POPUP surface tone, so the
        // selected tab reads as one continuous surface with the list below it.
        // tabs round only their top corners (flat bottom, like a folder tab) and
        // the panel rounds only its bottom corners; the selected tab flows into
        // the panel with no seam, while the others sit lower and recessed.
        const float body_top = TAB_TOP + TAB_H;
        const float radius = 8.f;

        const auto surface = theme->GetColour(ThemeEntryID_POPUP);
        const auto recessed = theme->GetColour(ThemeEntryID_BACKGROUND);

        // content panel (flat top so the selected tab flows into it).
        gfx::drawRectVarying(vg, LIST_AREA, surface, 0.f, 0.f, radius, radius);

        constexpr float tab_w = TAB_W;
        for (size_t i = 0; i < static_cast<size_t>(TABS); i++) {
            const bool selected = i == static_cast<size_t>(m_tab);
            const float x = BAR_X + i * (tab_w + TAB_GAP);
            const float y = selected ? TAB_TOP : TAB_TOP + 5.f;
            const float h = body_top - y; // flat bottom always meets the panel edge.
            gfx::drawRectVarying(vg, Vec4{x, y, tab_w, h}, selected ? surface : recessed, radius, radius, 0.f, 0.f);
            const auto label_colour = theme->GetColour(selected ? ThemeEntryID_TEXT : ThemeEntryID_TEXT_INFO);
            char label[96];
            std::snprintf(label, sizeof(label), "%s  %zu", tab_names[i].c_str(), tab_counts[i]);
            const float text_y = (TAB_TOP + body_top) * 0.5f; // one height for every tab: a label does not jump
            if (selected) {
                gfx::drawTextBold(vg, x + tab_w * 0.5f, text_y, 20.f, label_colour, label, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            } else {
                gfx::drawText(vg, x + tab_w * 0.5f, text_y, 20.f, label_colour, label, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            }
        }

        {
            const motion::CursorScope cursor{m_tab_cursor};
            const auto tab_x = BAR_X + static_cast<size_t>(m_tab) * (tab_w + TAB_GAP);
            const auto v = motion::OutlineRect(Vec4{tab_x, TAB_TOP, tab_w, 3.f});
            gfx::drawRect(vg, v, accent, 1.f);
        }

        if (R_FAILED(m_load_result) && !m_components.empty()) {
            char warning[64];
            std::snprintf(warning, sizeof(warning), "Partial metadata read (0x%X)", m_load_result);
            draw_cell(265.f, 168.f, 525.f, 11.f, theme->GetColour(ThemeEntryID_ERROR), warning);
        }

        if (R_FAILED(m_load_result) && m_components.empty() && m_tab == Tab::Content) {
            gfx::drawTextArgs(vg, 55, 405, 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, info,
                "Unable to read installed metadata (0x%X)", m_load_result);
            return;
        }

        const auto how_to_add = "To add a mod, open Files, select its archive or folder, press + and choose Install as mod."_i18n;
        if (!CurrentCount()) {
            const auto empty = m_tab == Tab::Content ? "No installed components"_i18n
                : m_tab == Tab::Saves ? "No save data found for this title"_i18n
                : m_mods_locked ? mods::LockedText() : how_to_add;
            gfx::drawText(vg, 640, 475, m_tab == Tab::Mods ? 18.f : 22.f, info, empty.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            return;
        }

        float hex_cell_width = 0.f;
        if (m_tab == Tab::Saves) {
            draw_cell(60.f, 368.f, 200.f, 13.f, info, "PROFILE"_i18n, true);
            draw_cell(280.f, 368.f, 310.f, 13.f, info, "Type"_i18n, true);
            draw_cell(610.f, 368.f, 280.f, 13.f, info, StripTrailingColon("Save ID: "_i18n), true);
            draw_cell(910.f, 368.f, 310.f, 13.f, info, StripTrailingColon("Allocated: "_i18n), true, true);
            nvgSave(vg);
            gfx::fontSize(vg, 16.f);
            gfx::useBoldFont(vg, false);
            for (const char digit : "0123456789ABCDEF") {
                if (!digit) break;
                const char probe[]{digit, '\0'};
                float bounds[4];
                gfx::textBounds(vg, 0.f, 0.f, bounds, probe);
                hex_cell_width = std::max(hex_cell_width, bounds[2] - bounds[0] + 1.f);
            }
            hex_cell_width = std::min(hex_cell_width, 280.f / 16.f);
            nvgRestore(vg);
        }

        m_list->Draw(vg, theme, CurrentCount(), m_header_focus ? List::NO_FOCUS : m_row_index, [this, &draw_cell, hex_cell_width](auto* vg, auto* theme, auto v, auto index){
            const bool selected = !m_header_focus && index == m_row_index;
            const auto primary = theme->GetColour(selected ? ThemeEntryID_TEXT_SELECTED : ThemeEntryID_TEXT);
            const auto secondary = theme->GetColour(ThemeEntryID_TEXT_INFO);
            if (selected) {
                gfx::drawRectOutline(vg, theme, 4.f, v, 4.f);
            } else if (m_tab == Tab::Saves) {
                if (index % 2 == 1) {
                    gfx::drawRect(vg, v, theme->GetColour(ThemeEntryID_BACKGROUND), gfx::cardRadius(theme, 4.f));
                }
            } else {
                gfx::drawRect(vg, v, theme->GetColour(ThemeEntryID_BACKGROUND), 4.f);
            }

            if (const auto& ticks = Marks(); index < static_cast<s64>(ticks.size()) && ticks[index]) {
                gfx::drawMarkedRow(vg, theme, v);
            }

            if (m_tab == Tab::Content) {
                const auto& row = m_components[index];
                // DBI-style row: [SD]/[NAND] location, type, readable version on
                // the top line; per-component Title ID, size and content/rights
                // counts underneath.
                const bool on_sd = row.status.storageID == NcmStorageId_SdCard;
                const auto loc_col = theme->GetColour(on_sd ? ThemeEntryID_HIGHLIGHT_1 : ThemeEntryID_HIGHLIGHT_2);
                gfx::drawTextBold(vg, v.x + 15, v.y + 7, 18.f, loc_col, on_sd ? "[SD]" : "[NAND]");

                gfx::drawTextArgs(vg, v.x + 105, v.y + 6, 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, primary,
                    "%s", ncm::GetMetaTypeStr(row.status.meta_type));

                // the content-meta version, then the version the game shows, when the row has one.
                gfx::drawTextArgs(vg, v.x + 430, v.y + 8, 17.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary,
                    "%s", row.VersionText().c_str());

                gfx::drawTextArgs(vg, v.x + 15, v.y + 31, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary,
                    "Title ID  %016lX", row.status.application_id);
                gfx::drawTextArgs(vg, v.x + 430, v.y + 31, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, secondary,
                    "%s · %u contents · %u rights", FormatBytes(row.size).c_str(), row.content_count, row.rights_count);
            } else if (m_tab == Tab::Mods) {
                DrawModRow(vg, theme, v, index, selected);
            } else if (m_saves[index].missing) {
                const auto grey = nvgRGB(130, 130, 130);
                const float cy = v.y + v.h * 0.5f;
                draw_cell(v.x + 20.f, cy, 200.f, 17.f, grey, m_saves[index].account);
                draw_cell(v.x + 240.f, cy, 940.f, 16.f, grey, "No save yet. A restore creates it."_i18n);
            } else {
                const auto& row = m_saves[index];
                const float cy = v.y + v.h * 0.5f;
                const float y_top = cy - 10.f;
                const float y_bot = cy + 11.f;
                const auto rank = row.info.save_data_rank == FsSaveDataRank_Primary ? "Primary"_i18n : "Secondary"_i18n;
                const auto type = i18n::get(save::GetSaveTypeLabel(row.info.save_data_type));
                const auto rank_index = FormatSaveRankIndex(rank, "Index: "_i18n, row.info.save_data_index);
                char save_id[24];
                std::snprintf(save_id, sizeof(save_id), "%016lX", row.info.save_data_id);

                draw_cell(v.x + 20.f, y_top, 200.f, 17.f, primary, row.account);
                draw_cell(v.x + 20.f, y_bot, 200.f, 13.f, secondary, GetSaveSpaceLabel(row.info.save_data_space_id));
                draw_cell(v.x + 240.f, y_top, 310.f, 17.f, primary, type);
                draw_cell(v.x + 240.f, y_bot, 310.f, 13.f, secondary, rank_index);
                // Draw fixed-width hexadecimal digits, centred vertically in their column.
                nvgSave(vg);
                nvgIntersectScissor(vg, v.x + 570.f, v.y + 4.f, 280.f, v.h - 8.f);
                for (size_t i = 0; i < 16; ++i) {
                    gfx::drawText(vg, v.x + 570.f + hex_cell_width * (static_cast<float>(i) + 0.5f), cy,
                        16.f, &save_id[i], &save_id[i] + 1, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, primary);
                }
                nvgRestore(vg);
                draw_cell(v.x + 870.f, y_top, 310.f, 17.f, primary, FormatBytes(row.info.size), false, true);
                if (row.has_extra) {
                    const auto sizes = FormatSaveDataJournal("Allocated: %s · Data: %s · Journal: %s"_i18n,
                        FormatBytes(row.extra.data_size), FormatBytes(row.extra.journal_size));
                    draw_cell(v.x + 870.f, y_bot, 310.f, 13.f, secondary, sizes, false, true);
                } else {
                    char error[512];
                    std::snprintf(error, sizeof(error), ("Extra data unreadable (0x%X)"_i18n).c_str(), row.extra_rc);
                    draw_cell(v.x + 870.f, y_bot, 310.f, 12.f,
                        theme->GetColour(ThemeEntryID_ERROR), error, false, true);
                }
            }
        });

        if (m_tab == Tab::Mods && m_mods.empty()) {
            const auto how = m_mods_locked ? mods::LockedText() : how_to_add;
            gfx::drawText(vg, 640, 500, 18.f, info, how.c_str(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        }
    }

auto DbiDetailsMenu::CurrentCount() const -> size_t {
    switch (m_tab) {
        case Tab::Content: return m_components.size();
        case Tab::Saves: return m_saves.size();
        case Tab::Mods: return m_mods.size() + CHEAT_ROWS;
    }
    return 0;
}


void DbiDetailsMenu::LoadSaves(u64 app_id) {
        const auto before = std::move(m_saves);
        LoadGameSaves(app_id, m_saves, m_save_allocated_size);
        AddMissingUserRows(app_id, m_saves);
        // ticks go by position: a list that changed drops them.
        const auto same = std::ranges::equal(before, m_saves, [](const GameSaveRow& a, const GameSaveRow& b) {
            return a.info.save_data_id == b.info.save_data_id && !std::memcmp(&a.info.uid, &b.info.uid, sizeof(AccountUid));
        });
        if (m_tab == Tab::Saves && !same) {
            m_row_marks.clear();
        }
    }

void DbiDetailsMenu::ChangeGame(s64 delta) {
        if (!m_entries || m_entries->empty()) return;
        const auto count = static_cast<s64>(m_entries->size());
        m_game_index = (m_game_index + delta + count) % count;
        LoadGame();
        m_selection_callback(m_game_index);
    }

void DbiDetailsMenu::ChangeTab(s64 delta) {
        SetTab(static_cast<Tab>((static_cast<s64>(m_tab) + delta + TABS) % TABS));
    }

void DbiDetailsMenu::SetTab(Tab tab) {
        m_tab = tab;
        m_list = MakeTabList(tab);
        m_row_index = 0;
        m_row_marks.clear();
        m_list->SetYoff(0);
        SetHeaderFocus(false);
        SyncSelectActions();
        if (tab == Tab::Mods) {
            LoadMods();
#ifndef __SWITCH2__
            AfterModsChanged();
#endif
        }
    }

auto DbiDetailsMenu::TabHeaderItem() const -> u8 {
    switch (m_tab) {
        case Tab::Mods: return HeaderItem_Mods;
        case Tab::Saves: return HeaderItem_Saves;
        default: return HeaderItem_Components;
    }
}

void DbiDetailsMenu::SetHeaderFocus(bool focus) {
        if (m_header_focus != focus) {
            App::PlaySoundEffect(SoundEffect_Focus);
        }
        if (!focus) {
            m_header_cursor.Reset();
        }
        m_header_focus = focus;
    }

void DbiDetailsMenu::FireA() {
        if (m_header_focus) {
            ActivateHeaderItem();
        } else {
            ShowCurrentActions();
        }
    }

    // A does different things in the two focus regions, so its footer hint
    // follows the focus. Re-registering the action from inside the action's own
    // callback would replace the std::function while it is running, so the hint
    // is synced here instead, before actions are dispatched.
void DbiDetailsMenu::SyncActionHint() {
        if (m_hint_is_header == m_header_focus) {
            return;
        }
        m_hint_is_header = m_header_focus;
        SetAction(Button::A, Action{m_header_focus ? "Open"_i18n : "Actions"_i18n, [this](){ FireA(); }});
    }

auto DbiDetailsMenu::HeaderItemHint(u8 item) -> std::string {
        switch (item) {
#ifdef __SWITCH2__
            case HeaderItem_Languages: return "Languages"_i18n;
#else
            case HeaderItem_Languages: return "Choose the language this game starts in"_i18n;
#endif
#ifdef __SWITCH2__
            case HeaderItem_Mods: return "Open /kaihen/contents/<Title ID>, where kaiHEN loads mods from"_i18n;
#else
            case HeaderItem_Mods: return "Open /atmosphere/contents/<Title ID>, where LayeredFS loads mods from"_i18n;
#endif
            case HeaderItem_Components: return "Show the installed base, updates and DLC"_i18n;
            case HeaderItem_Tickets: return "Show the rights IDs and tickets of this game"_i18n;
            default: return "Show the save data of this game"_i18n;
        }
    }


void OpenGameDetails(
    std::vector<Entry>* entries,
    s64 index,
    std::function<void(Entry, std::vector<u64>)> dump_callback,
    std::function<void(Entry, u32)> repack_callback,
    std::function<void(s64)> selection_callback,
    bool on_saves)
{
    auto menu = std::make_unique<DbiDetailsMenu>(entries, index, std::move(dump_callback), std::move(repack_callback), std::move(selection_callback));
    if (on_saves) {
        menu->SetTab(DbiDetailsMenu::Tab::Saves);
    }
    App::Push(std::move(menu));
}

} // namespace sphaira::ui::menu::game
