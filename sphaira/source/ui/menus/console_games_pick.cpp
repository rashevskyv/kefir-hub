// Console Transfer → Send installed games: the grid of installed games. X marks a game (it goes with
// everything installed), A opens the list of its parts (game, update, DLC, mods), + sends.
#include "console_games_transfer_internal.hpp"

#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/marks.hpp"
#include "ui/nvg_util.hpp"
#include "ui/platform_icon.hpp"
#include "ui/option_box.hpp"
#include "ui/sidebar.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "mod_share.hpp"
#include "title_info.hpp"
#include "title_nsp.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <span>

namespace sphaira::ui::menu::games_transfer {
namespace {

using grid::FormatBytes;

// one thing of a game that can go by itself.
struct Part {
    std::string label;
    s64 size{};
    u64 id{};        // content meta id
    std::string mod; // id == 0
    bool on{};
};

struct Contents {
    u64 app_id{};
    std::vector<Part> parts;
};

// the choice for one game; `bytes` is 0 for a game marked whole.
struct Chosen {
    Pick pick{};
    u64 bytes{};
    size_t ticked{}, total{};
};

Result ReadContents(Contents& out, const std::string& name) {
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());

    std::vector<title::NspEntry> entries;
    R_TRY(title::BuildNspEntries(out.app_id, name.c_str(), title::ContentFlag_All, false, entries));
    std::ranges::stable_sort(entries, {}, [](const auto& e) { return e.status.application_id; });
    int dlc{};
    for (const auto& e : entries) {
        const auto id = e.status.application_id;
        std::string label;
        if (e.status.meta_type == NcmContentMetaType_Application) {
            label = "Base game"_i18n;
        } else if (e.status.meta_type == NcmContentMetaType_Patch) {
            label = "Update"_i18n + " v" + std::to_string(e.status.version >> 16);
        } else {
            char buf[32];
            std::snprintf(buf, sizeof(buf), " %d · %016lX", ++dlc, id);
            label = "DLC" + std::string{buf};
        }
        out.parts.push_back({std::move(label), static_cast<s64>(e.nsp_size), id, {}});
    }
    for (const auto& mod : mods::ListShared(out.app_id)) {
        s64 size{};
        for (const auto& f : mods::SharedFiles(out.app_id, mod.name)) {
            size += f.size;
        }
        const auto name_of = mod.name.empty() ? "Unnamed mod"_i18n : mod.name;
        out.parts.push_back({"Mod"_i18n + ": " + name_of, size, 0, mod.name});
    }
    R_SUCCEED();
}

struct SendGrid final : grid::Menu {
    // the marks of ui/marks.hpp; first, so the uses below know the deduced type
    auto Mark() {
        return [this](std::size_t i) -> bool& { return m_games[i].selected; };
    }

    SendGrid(std::vector<game::Entry> games)
    : grid::Menu{"Send installed games"_i18n, MenuFlag_None}, m_games{std::move(games)}, m_chosen(m_games.size()) {
        title::Init();
        SetActions(
            std::make_pair(Button::B, Action{"Back"_i18n, [this]() {
                if (marks::Count(m_games.size(), Mark())) {
                    marks::SetAll(m_games.size(), false, Mark());
                    Total();
                    return;
                }
                SetPop();
            }}),
            std::make_pair(Button::A, Action{"Choose contents"_i18n, [this]() { OpenContents(); }}),
            std::make_pair(Button::X, Action{"Mark"_i18n, [this]() {
                const auto i = m_index;
                const auto next = marks::Toggle(m_games.size(), m_index, Mark());
                m_chosen[i] = {}; // X always takes the whole game
                Total();
                if (next != m_index) {
                    SetIndex(next);
                    m_list->EnsureVisible(m_index, m_games.size());
                }
            }}),
            std::make_pair(Button::Y, Action{"Invert"_i18n, [this]() {
                marks::OnY(m_games.size(), Mark());
                std::ranges::fill(m_chosen, Chosen{});
                Total();
            }}),
            std::make_pair(Button::START, Action{"Send"_i18n, [this]() { Send(); }})
        );
        OnLayoutChange(m_list, grid::LayoutType_Grid);
        SetIndex(0);
        Total();
    }

    ~SendGrid() {
        for (auto& e : m_games) {
            game::FreeEntry(App::GetVg(), e);
        }
        title::Exit();
    }

    auto GetShortTitle() const -> const char* override { return "Games"; }
    auto IsMarkRow() -> bool override { return marks::Count(m_games.size(), Mark()) > 0; }

    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        Apply();
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        MenuBase::Update(controller, touch);
        m_list->OnUpdate(controller, touch, m_index, m_games.size(), [this](bool touch, auto i) {
            if (touch && m_index == i) {
                FireAction(Button::A);
            } else {
                App::PlaySoundEffect(SoundEffect_Focus);
                SetIndex(i);
            }
        }, this);
    }

    void Draw(NVGcontext* vg, Theme* theme) override {
        MenuBase::Draw(vg, theme);
        const bool any = marks::Count(m_games.size(), Mark()) > 0;
        int images = 2, summaries = App::GetProgressActive() ? 0 : 1; // reads per frame
        m_list->Draw(vg, theme, m_games.size(), m_index, [this, any, &images, &summaries](auto* vg, auto* theme, auto v, auto pos) {
            auto& e = m_games[pos];
            if (e.status == title::NacpLoadStatus::None) {
                title::PushAsync(e.app_id);
                e.status = title::NacpLoadStatus::Progress;
            } else if (e.status == title::NacpLoadStatus::Progress) {
                game::LoadResultIntoEntry(e, title::GetAsync(e.app_id));
            }
            if (images && game::LoadControlImage(e, title::GetAsync(e.app_id))) {
                images--;
            }
            if (!e.summary_attempted && summaries) {
                summaries--;
                game::LoadGameSummary(e);
                Total();
            }

            const auto& chosen = m_chosen[pos];
            const bool partial = e.selected && chosen.total; // only some parts of this game go
            const auto icon = DrawEntry(vg, theme, grid::LayoutType_Grid, v, pos == m_index, e.image, e.GetName(), e.GetAuthor(), "", e.selected);
            game::DrawGameBadges(vg, theme, icon, e, partial ? gfx::tileStripHeight(false) : 0.f);
            if (partial) {
                const auto count = std::to_string(chosen.ticked) + "/" + std::to_string(chosen.total);
                gfx::drawTileStrip(vg, v, gfx::cardRadius(theme, 5.f), count.c_str(), nullptr);
            }
            DrawSelectionMark(vg, theme, grid::LayoutType_Grid, v, v, e.selected, any);
        });
    }

private:
    auto Bytes(size_t i) const -> u64 {
        const auto& e = m_games[i];
        return e.selected && m_chosen[i].total ? m_chosen[i].bytes : e.nand_size + e.sd_size + e.gc_size;
    }

    void SetIndex(s64 index) {
        m_index = index;
        if (!m_index) {
            m_list->SetYoff(0);
        }
        SetSubHeading(std::to_string(m_games.empty() ? 0 : m_index + 1) + " / " + std::to_string(m_games.size()));
    }

    void Total() {
        u64 bytes{};
        size_t count{};
        for (size_t i = 0; i < m_games.size(); i++) {
            if (m_games[i].selected) {
                count++;
                bytes += Bytes(i);
            }
        }
        SetTitleSubHeading(count ? "Chosen"_i18n + " " + std::to_string(count) + " · " + FormatBytes(bytes)
            : "A marked game goes complete. Press A to choose parts."_i18n);
    }

    void OpenContents() {
        if (m_games.empty()) {
            return;
        }
        const auto index = m_index;
        auto contents = std::make_shared<Contents>();
        contents->app_id = m_games[index].app_id;
        const std::string name = m_games[index].GetName();
        App::Push<ProgressBox>(0, "Reading"_i18n, name, [contents, name](ProgressBox*) -> Result {
            return ReadContents(*contents, name);
        }, [this, contents, index, name](Result rc) {
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "Could not read the installed games"_i18n);
                return;
            }
            // what the game has now: nothing, everything or the earlier choice.
            const auto& chosen = m_chosen[index];
            for (auto& p : contents->parts) {
                p.on = m_games[index].selected && (!chosen.total || (p.id ? chosen.pick.HasPart(p.id) : chosen.pick.HasMod(p.mod)));
            }
            m_open = contents;
            m_open_index = index;

            auto side = std::make_unique<Sidebar>(name, Sidebar::Side::RIGHT);
            for (size_t i = 0; i < contents->parts.size(); i++) {
                const auto& p = contents->parts[i];
                side->Add<SidebarEntryCheckbox>(p.label + " · " + FormatBytes(p.size),
                    [contents, i] { return contents->parts[i].on; }, [contents, i](bool on) { contents->parts[i].on = on; }, "");
            }
            App::Push(std::move(side));
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    }

    // the panel was closed: its ticks become the choice of that game.
    void Apply() {
        if (!m_open) {
            return;
        }
        auto& chosen = m_chosen[m_open_index];
        chosen = {};
        chosen.pick.app_id = m_open->app_id;
        chosen.pick.whole = false;
        chosen.total = m_open->parts.size();
        for (const auto& p : m_open->parts) {
            if (!p.on) {
                continue;
            }
            chosen.ticked++;
            chosen.bytes += p.size;
            if (p.id) {
                chosen.pick.parts.push_back(p.id);
            } else {
                chosen.pick.mods.push_back(p.mod);
            }
        }
        m_games[m_open_index].selected = chosen.ticked;
        if (chosen.ticked == chosen.total) {
            chosen = {};
        }
        m_open.reset();
        Total();
    }

    void Send() {
        std::vector<Pick> picks;
        u64 bytes{};
        for (size_t i = 0; i < m_games.size(); i++) {
            if (!m_games[i].selected) {
                continue;
            }
            picks.push_back(m_chosen[i].total ? m_chosen[i].pick : Pick{m_games[i].app_id});
            bytes += Bytes(i);
        }
        if (picks.empty()) {
            App::Notify("No games chosen"_i18n);
            return;
        }
        const auto title = "Send"_i18n + " " + std::to_string(picks.size()) + " " + "games"_i18n + " · " + FormatBytes(bytes);
        SendPicks(std::move(picks), title);
    }

    std::vector<game::Entry> m_games;
    std::vector<Chosen> m_chosen;
    std::shared_ptr<Contents> m_open;
    size_t m_open_index{};
    s64 m_index{};
    std::unique_ptr<List> m_list{};
};

// every application with installed content, by name.
Result ScanInstalled(ProgressBox* pbox, std::vector<game::Entry>& out) {
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());

    title::ForEachApplicationRecord([&](std::span<const NsApplicationRecord> records) {
        for (const auto& rec : records) {
            if (pbox->ShouldExit()) {
                return;
            }
            title::MetaEntries installed;
            if (R_FAILED(title::GetMetaEntries(rec.application_id, installed)) || !title::HasContent(installed)) {
                continue;
            }
            game::Entry e{rec.application_id};
            game::LoadResultIntoEntry(e, title::Get(rec.application_id));
            if (!e.lang.name[0]) {
                std::snprintf(e.lang.name, sizeof(e.lang.name), "%016lX", rec.application_id);
            }
            // title::Exit() below may drop the control cache: the grid asks for name and icon again
            e.status = title::NacpLoadStatus::None;
            out.push_back(std::move(e));
        }
    });

    std::ranges::sort(out, [](const game::Entry& a, const game::Entry& b) { return strcasecmp(a.GetName(), b.GetName()) < 0; });
    return pbox->ShouldExit() ? pbox->ShouldExitResult() : Result{0};
}

} // namespace

void ShowSendGrid() {
    auto games = std::make_shared<std::vector<game::Entry>>();
    App::Push<ProgressBox>(0, "Reading"_i18n, "Installed games"_i18n, [games](ProgressBox* pbox) -> Result {
        return ScanInstalled(pbox, *games);
    }, [games](Result rc) {
        if (R_FAILED(rc)) {
            if (rc != Result_TransferCancelled) {
                App::PushErrorBox(rc, "Could not read the installed games"_i18n);
            }
            return;
        }
        if (games->empty()) {
            App::Push<OptionBox>("No installed games to send."_i18n, "OK"_i18n);
            return;
        }
        App::Push<SendGrid>(std::move(*games));
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
}

} // namespace sphaira::ui::menu::games_transfer
