#include "app.hpp"
#include "log.hpp"
#include "fs.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "openpak_apply.hpp"
#include "swkbd.hpp"
#include "utils/utils.hpp"

#include "ui/menus/game_menu.hpp"
#include "ui/menus/game_list_info.hpp"
#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game/game_details.hpp"
#include "ui/menus/game/game_edit.hpp"
#include "ui/menus/save_menu.hpp"
#include "ui/menus/console_games_transfer.hpp"
#include "ui/sidebar.hpp"
#include "ui/error_box.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/marks.hpp"
#include "ui/nvg_util.hpp"
#include "ui/nvg_onyx.hpp"

#include "yati/nx/ncm.hpp"
#include "yati/nx/ns.hpp"
#include "yati/nx/es.hpp"

#include <utility>
#include <cstring>
#include <algorithm>
#include <array>
#include <ranges>

namespace sphaira::ui::menu::game {

Menu::Menu(u32 flags) : grid::Menu{"Games"_i18n, flags} {
    this->SetActions(
        std::make_pair(Button::X, Action{"Select"_i18n, [this](){ ToggleCurrentSelection(); }}),
        std::make_pair(Button::Y, Action{"Invert"_i18n, [this](){ InvertSelection(); }}),
        std::make_pair(Button::B, Action{"Back"_i18n, [this](){
            if (m_selected_count) {
                ClearSelection();
            } else {
                SetPop();
            }
        }}),
        std::make_pair(Button::A, Action{"Details"_i18n, [this](){
            if (m_entries.empty()) {
                return;
            }
            auto& entry = m_entries[m_index];
            LoadControlEntry(entry, true);
            OpenGameDetails(&m_entries, m_index, [this](Entry entry, std::vector<u64> ids) mutable {
                std::vector<Entry> targets;
                targets.emplace_back(entry);
                DumpEntries(std::move(targets), title::ContentFlag_All, std::move(ids), false);
            }, [this](Entry entry, u32 flags) {
                CreateRepack(entry, flags);
            }, [this](s64 index) {
                SetIndex(index);
            });
        }}),
        std::make_pair(Button::L3, Action{"Launch"_i18n, [this](){
            if (m_entries.empty()) {
                return;
            }
            LaunchEntry(m_entries[m_index]);
        }}),
        std::make_pair(Button::START, Action{"Options"_i18n, [this](){ DisplayOptions(); }})
    );

    grid::FixStoredLayout(m_layout);
    OnLayoutChange();

    nsInitialize();
    es::Initialize();
    title::Init();
    // play statistics are a nice-to-have: if pdm is unavailable the two
    // playtime sorts simply have nothing to sort by.
    m_pdm_initialized = R_SUCCEEDED(pdmqryInitialize());
}

Menu::~Menu() {
    title::Exit();

    if (m_pdm_initialized) {
        pdmqryExit();
    }

    FreeEntries();
    nsExit();
    es::Exit();
}

auto Menu::Poll() -> bool {
    if (m_card_watch.Changed()) {
        OnGameCardChanged();
        m_card_recheck_tick = armGetSystemTick() + armNsToTicks(2'000'000'000);
    } else if (m_card_recheck_tick && armGetSystemTick() >= m_card_recheck_tick) {
        m_card_recheck_tick = 0;
        OnGameCardChanged();
    }
    if (!m_dirty) {
        return false;
    }
    App::Notify("Updating application record list"_i18n);
    SortAndFindLastFile(true);
    return true;
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    Poll();

    MenuBase::Update(controller, touch);
    m_list->OnUpdate(controller, touch, m_index, m_entries.size(), [this](bool touch, auto i) {
        if (touch && m_selected_count) {
            // marks on: a tap flips the mark of the tapped row (X); the cursor stays on it
            SetIndex(i);
            FireAction(Button::X);
            SetIndex(i);
        } else if (touch && m_index == i) {
            FireAction(Button::A);
        } else {
            App::PlaySoundEffect(SoundEffect_Focus);
            SetIndex(i);
        }
    }, this);
}

void Menu::Draw(NVGcontext* vg, Theme* theme) {
    MenuBase::Draw(vg, theme);

    if (m_entries.empty()) {
        gfx::drawTextArgs(vg, GetX() + GetW() / 2.f, GetY() + GetH() / 2.f, 36.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, theme->GetColour(ThemeEntryID_TEXT_INFO), "Empty..."_i18n.c_str());
        return;
    }

    // max images per frame, in order to not hit io / gpu too hard.
    const int image_load_max = 2;
    int image_load_count = 0;
    int summary_load_count = 0;
    int content_load_count = 0;

    // LoadGameSummary() is ns/ncm i/o and it runs here, on the render thread,
    // one entry per frame until every row has been sized. While a transfer has
    // the storage busy each of those calls queues behind its reads, so a frame
    // that issues one can take far longer than a frame should. The sizes are
    // not urgent - they resume once the transfer ends.
    const bool storage_busy = App::GetProgressActive();

    // asks for the name and the icon. false: they are on their way
    const auto fetch = [](Entry& e) {
        if (e.status == title::NacpLoadStatus::None) {
            title::PushAsync(e.app_id);
            e.status = title::NacpLoadStatus::Progress;
        } else if (e.status == title::NacpLoadStatus::Progress) {
            LoadResultIntoEntry(e, title::GetAsync(e.app_id));
        }
        return e.status != title::NacpLoadStatus::Progress;
    };
    bool waiting = false;

    m_list->Draw(vg, theme, m_entries.size(), m_index, [this, storage_busy, &fetch, &waiting, &image_load_count, &summary_load_count, &content_load_count](auto* vg, auto* theme, auto v, auto pos) {
        auto& e = m_entries[pos];

        // the archived state, a few entries a frame
        if (!e.content_loaded && content_load_count < 4) {
            LoadContentState(e);
            content_load_count++;
        }

        const bool ready = fetch(e);
        waiting |= !ready;

        // lazy load image
        if (image_load_count < image_load_max) {
            if (LoadControlImage(e, title::GetAsync(e.app_id))) {
                image_load_count++;
            }
        }
        const int icon = e.image || (ready && image_load_count < image_load_max) ? e.image : grid::IMAGE_LOADING;

        if (!storage_busy && !e.summary_attempted && summary_load_count < 1) {
            LoadGameSummary(e);
            summary_load_count++;
            if (pos == m_index && !m_selected_count) {
                SetStorageHighlight(e.nand_size, e.sd_size);
            }
        }

        char title_id[33];
        std::snprintf(title_id, sizeof(title_id), "%016lX", e.app_id);

        const auto layout = m_layout.Get();
        const auto selected = pos == m_index;
        // list rows have room for the same badge pills as the grid (plus SD/NAND);
        // the right column is only the size, badges are painted beside it.
        std::string list_info;
        float extra_right = 0.f;
        const char* version = title_id;
        if (layout == grid::LayoutType_List) {
            const auto bytes = e.nand_size + e.sd_size + e.gc_size;
            list_info = bytes ? grid::FormatBytes(bytes) : std::string{};
            version = list_info.c_str();
            extra_right = MeasureListBadges(vg, e);
        }
        const auto image_v = DrawEntry(vg, theme, layout, v, selected, icon, e.GetName(), e.GetAuthor(), version, e.selected, extra_right);
        const Vec4 cover_v = image_v;
        if (e.on_gamecard) {
            DrawGameCardOutline(vg, cover_v);
        }
        // an archived title: the home menu's own cloud, in the same corner
        if (e.IsArchived()) {
            const auto r = image_v.w * 0.13f;
            const auto cx = image_v.x + image_v.w - r - 6;
            const auto cy = image_v.y + image_v.h - r - 6;
            nvgBeginPath(vg);
            nvgCircle(vg, cx, cy, r);
            nvgFillColor(vg, nvgRGBA(0, 0, 0, 170));
            nvgFill(vg);
            gfx::drawCloud(vg, cx, cy, r * 1.25f, nvgRGB(255, 255, 255));
        }
        if (layout == grid::LayoutType_List) {
            DrawListBadges(vg, v, e, !list_info.empty());
        } else {
            DrawGameBadges(vg, theme, cover_v, e);
        }

        DrawSelectionMark(vg, theme, layout, v, v, e.selected, m_selected_count > 0);
    });

    // the next page is loaded before the cursor gets there
    if (!waiting && !image_load_count && !summary_load_count) {
        m_list->Preload(m_entries.size(), [this, &fetch](s64 pos) {
            auto& e = m_entries[pos];
            if (!fetch(e)) {
                return false;
            }
            if (!e.image && LoadControlImage(e, title::GetAsync(e.app_id))) {
                gfx::imageReady(e.image);
                return true;
            }
            if (!e.content_loaded) {
                LoadContentState(e);
            }
            if (!e.summary_attempted) {
                LoadGameSummary(e);
                return true;
            }
            return false;
        });
    }
}

void Menu::OnFocusGained() {
    MenuBase::OnFocusGained();
    Reload(false);
}

void Menu::Reload(bool drop_search) {
    openpak::RefreshTitlesAsync(); // the OpenPak badges
    if (drop_search && !m_search_query.empty()) {
        m_search_query.clear();
        m_entries.clear();
    }
    if (m_entries.empty()) {
        ScanHomebrew();
        return;
    }
    if (RecordsFingerprint() != m_records_fp) {
        m_dirty = true; // something was installed or deleted meanwhile: Update rescans
        return;
    }
    AppendGameCardEntries();
    SortAndFindLastFile(false);
}

void Menu::SetIndex(s64 index) {
    if (m_entries.empty()) {
        m_index = 0;
        SetTitleSubHeading("");
        SetSubHeading("0 / 0");
        ClearStorageHighlight();
        return;
    }

    index = std::clamp<s64>(index, 0, static_cast<s64>(m_entries.size()) - 1);
    m_index = index;
    if (!m_index) {
        m_list->SetYoff(0);
    }

    char title_id[33];
    std::snprintf(title_id, sizeof(title_id), "%016lX", m_entries[m_index].app_id);
    SetTitleSubHeading(title_id);
    this->SetSubHeading(std::to_string(m_index + 1) + " / " + std::to_string(m_entries.size()));

    auto& entry = m_entries[m_index];
    LoadGameSummary(entry);
    UpdateStorageHighlight();
}

void Menu::OnLayoutChange() {
    m_index = 0;
    grid::Menu::OnLayoutChange(m_list, m_layout.Get());
    SetIndex(0);
}

void Menu::ToggleCurrentSelection() {
    const auto next = marks::Toggle(m_entries.size(), m_index, marks::Selected(m_entries));
    m_selected_count = marks::Count(m_entries.size(), marks::Selected(m_entries));
    if (next != m_index) {
        SetIndex(next);
        m_list->EnsureVisible(m_index, m_entries.size());
        return;
    }

    UpdateStorageHighlight();
}

void Menu::InvertSelection() {
    m_selected_count = marks::OnY(m_entries.size(), marks::Selected(m_entries));
    UpdateStorageHighlight();
}

void Menu::UpdateStorageHighlight() {
    if (m_entries.empty()) {
        ClearStorageHighlight();
        return;
    }

    u64 nand_size{};
    u64 sd_size{};
    if (m_selected_count) {
        for (auto& entry : m_entries) {
            if (!entry.selected) {
                continue;
            }
            LoadGameSummary(entry);
            nand_size += entry.nand_size;
            sd_size += entry.sd_size;
        }
    } else {
        auto& entry = m_entries[m_index];
        LoadGameSummary(entry);
        nand_size = entry.nand_size;
        sd_size = entry.sd_size;
    }

    SetStorageHighlight(nand_size, sd_size);
}

} // namespace sphaira::ui::menu::game