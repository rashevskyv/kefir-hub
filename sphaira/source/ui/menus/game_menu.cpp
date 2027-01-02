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
namespace {

constexpr float BAND_FONT = 13.f;

auto SizeOf(const Entry& e) -> GameSizeLine {
    return CollectGameSizeLine(e.sd_size + e.ModsBytes(), e.nand_size, e.gc_size);
}

// the room the badges leave free at the foot of a cover, the same before the size is known
auto CoverBandHeight(bool with_title_id) -> float {
    return (gfx::textSize(BAND_FONT) + 4.f) * (with_title_id ? 2.f : 1.f) + 2.f;
}

// the dark band at the foot of a cover: a pill for each storage of the game and its size, and
// under them the Title ID where the layout has no text row for it (`title_id`).
void DrawCoverBand(NVGcontext* vg, const Theme* theme, const Vec4& image, const Entry& e, const char* title_id) {
    const auto size = SizeOf(e);
    if (!size.bytes && !title_id) {
        return;
    }

    const auto measure = [vg](const char* text, float font) {
        float bounds[4]{};
        gfx::fontSize(vg, font);
        gfx::textBounds(vg, 0, 0, bounds, text);
        return bounds[2] - bounds[0];
    };
    const float line = gfx::textSize(BAND_FONT) + 4.f;
    const float h = line * ((size.bytes ? 1 : 0) + (title_id ? 1 : 0)) + 2.f;
    const float y = image.y + image.h - h;
    const float cx = image.x + image.w / 2.f;
    const float radius = gfx::cardRadius(theme, 5.f);
    const auto white = nvgRGB(255, 255, 255);
    nvgBeginPath(vg);
    nvgRoundedRectVarying(vg, image.x, y, image.w, h, 0.f, 0.f, radius, radius);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, 225)); // the lettering of a cover must not show through
    nvgFill(vg);

    if (size.bytes) {
        const auto text = grid::FormatBytes(size.bytes);
        float widths[3]{};
        float total{};
        // one font for every cover with one pill, from the widest usual size; two pills shrink it more
        float font = BAND_FONT;
        // the storage capsules keep their size; only the size text shrinks to fit
        const bool small = image.w < 130.f;
        const float pill_font = gfx::isOnyx() && small ? 10.f : 10.5f;
        for (;; font -= 0.5f) {
            total = measure(text.c_str(), font);
            for (std::size_t i = 0; i < size.count; i++) {
                widths[i] = gfx::capsuleTextWidth(vg, pill_font, size.storage[i]) + 8.f;
                total += widths[i] + 4.f;
            }
            const float usual = measure("000.00 MB", font) + gfx::capsuleTextWidth(vg, pill_font, "NAND") + 12.f;
            if (font <= 7.f || std::max(total, usual) <= image.w - 6.f) {
                break;
            }
        }

        const float cy = y + line / 2.f + 1.f;
        const float pill_h = gfx::isOnyx() ? (small ? 15.f : 16.f) : (small ? 13.f : 14.f);
        float x = cx - total / 2.f;
        for (std::size_t i = 0; i < size.count; i++) {
            gfx::drawCapsule(vg, x - 0.5f, cy - pill_h / 2.f + 1.f, widths[i] + 1.f, pill_h, pill_font,
                GameBadgeInk(size.storage[i]), size.storage[i], false);
            x += widths[i] + 4.f;
        }
        // on the same middle line as the capitals of the capsules
        gfx::drawText(vg, x, cy + gfx::textSize(font) * 0.355f, font, white, text.c_str(), NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
    }

    if (title_id) {
        float font = BAND_FONT;
        while (font > 8.f && measure("0100DDDDDDDDD000", font) > image.w - 8.f) {
            font -= 0.5f;
        }
        gfx::drawText(vg, cx, image.y + image.h - line / 2.f - 1.f, font, white, title_id, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    }
}

} // namespace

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
        std::make_pair(Button::A, Action{"Details"_i18n, [this](){ OpenDetails(false); }}),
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
    StopModsCount();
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
    // something was installed or came from a computer: look at the card again, when no copy or install box holds
    // it. Not over the user's ticks, which a new scan drops.
    const bool reread = m_content.Due(armTicksToNs(armGetSystemTick()), m_selected_count || App::GetProgressActive());
    if (reread) {
        m_dirty |= RecordsFingerprint() != m_records_fp;
    }
    if (!m_dirty) {
        if (reread) {
            ReadModFolders();
        }
        return reread;
    }
    App::Notify("Updating application record list"_i18n);
    SortAndFindLastFile(true);
    return true;
}

void Menu::CountMods() {
    if (m_mods_job) {
        if (!m_mods_job->done) {
            return;
        }
        for (auto& e : m_entries) {
            if (e.app_id == m_mods_job->app_id) {
                e.mods_size = m_mods_job->bytes;
                UpdateStorageHighlight();
                break;
            }
        }
        m_mods_job.reset();
    }

    if (App::GetProgressActive()) {
        return; // a transfer has the card
    }
    const auto it = std::ranges::find_if(m_entries, [](const Entry& e) { return e.layeredfs && !e.mods_counted; });
    if (it == m_entries.end()) {
        return;
    }
    it->mods_counted = true;
    m_mods_job = std::make_unique<ModsJob>();
    m_mods_job->app_id = it->app_id;
    m_mods_job->thread = std::make_unique<utils::Async>([job = m_mods_job.get()]() {
        job->bytes = ModsFolderSize(job->app_id, &job->stop);
        job->done = true;
    });
    if (!m_mods_job->thread->Started()) {
        m_mods_job.reset();
    }
}

void Menu::StopModsCount() {
    if (!m_mods_job) {
        return;
    }
    m_mods_job->stop = true;
    for (auto& e : m_entries) {
        if (e.app_id == m_mods_job->app_id) {
            e.mods_counted = false; // counted again when the list is back
        }
    }
    m_mods_job.reset(); // joins: the walk leaves at the next folder
}

// details or options over the list: they may move or delete the folder that is being walked
void Menu::OnFocusLost() {
    MenuBase::OnFocusLost();
    StopModsCount();
}

void Menu::Update(Controller* controller, TouchInfo* touch) {
    Poll();
    CountMods();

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
                UpdateStorageHighlight();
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
            const auto bytes = SizeOf(e).bytes;
            list_info = bytes ? grid::FormatBytes(bytes) : std::string{};
            version = list_info.c_str();
            extra_right = MeasureListBadges(vg, e);
        }
        const auto image_v = DrawEntry(vg, theme, layout, v, selected, icon, e.GetName(), e.GetAuthor(), version, e.selected, extra_right);
        const Vec4 cover_v = image_v;
        // the covers carry the size; the icons also the Title ID, they have no text row for it
        const char* band_id = layout == grid::LayoutType_Grid ? title_id : nullptr;
        const float band_h = layout == grid::LayoutType_List ? 0.f : CoverBandHeight(band_id);
        if (e.on_gamecard) {
            DrawGameCardOutline(vg, cover_v);
        }
        // an archived title: the home menu's own cloud, in the same corner
        if (e.IsArchived()) {
            const auto r = image_v.w * 0.13f;
            const auto cx = image_v.x + image_v.w - r - 6;
            const auto cy = image_v.y + image_v.h - band_h - r - 6;
            nvgBeginPath(vg);
            nvgCircle(vg, cx, cy, r);
            nvgFillColor(vg, nvgRGBA(0, 0, 0, 170));
            nvgFill(vg);
            gfx::drawCloud(vg, cx, cy, r * 1.25f, nvgRGB(255, 255, 255));
        }
        if (layout == grid::LayoutType_List) {
            DrawListBadges(vg, theme, v, e, !list_info.empty());
        } else {
            DrawGameBadges(vg, theme, cover_v, e, band_h);
            DrawCoverBand(vg, theme, cover_v, e, band_id); // after: a missing card dims the cover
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

void Menu::OpenDetails(bool on_saves) {
    if (m_entries.empty()) {
        return;
    }
    LoadControlEntry(m_entries[m_index], true);
    OpenGameDetails(&m_entries, m_index, [this](Entry entry, std::vector<u64> ids) mutable {
        std::vector<Entry> targets;
        targets.emplace_back(entry);
        DumpEntries(std::move(targets), title::ContentFlag_All, std::move(ids), false);
    }, [this](Entry entry, u32 flags) {
        CreateRepack(entry, flags);
    }, [this](s64 index) {
        SetIndex(index);
    }, on_saves);
}

auto Menu::ShowSaves(u64 app_id) -> bool {
    Reload(false);
    Poll(); // this list is not on the screen: nothing else rescans it after a delete or an install
    const auto it = std::ranges::find(m_entries, app_id, &Entry::app_id);
    if (it == m_entries.end()) {
        return false;
    }
    SetIndex(it - m_entries.begin());
    OpenDetails(true);
    return true;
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
        SetSubHeading("0 / 0");
        ClearStorageHighlight();
        return;
    }

    index = std::clamp<s64>(index, 0, static_cast<s64>(m_entries.size()) - 1);
    m_index = index;
    if (!m_index) {
        m_list->SetYoff(0);
    }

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
            sd_size += entry.sd_size + entry.ModsBytes();
        }
    } else {
        auto& entry = m_entries[m_index];
        LoadGameSummary(entry);
        nand_size = entry.nand_size;
        sd_size = entry.sd_size + entry.ModsBytes();
    }

    SetStorageHighlight(nand_size, sd_size);
}

} // namespace sphaira::ui::menu::game