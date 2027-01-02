// Console Transfer → Send installed games: the grid of installed games. A marks a game (it goes with
// everything installed), + opens the menu: send, or choose what goes from the list of the game's parts
// (game, update, DLC, mods, saves).
#include "console_games_transfer_internal.hpp"

#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/game_menu.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/marks.hpp"
#include "ui/nvg_util.hpp"
#include "ui/platform_icon.hpp"
#include "ui/popup_list.hpp"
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
    std::string mod{};  // id == 0
    std::string save{}; // id == 0: SaveItem::key, then it is not a mod
};

// the choice for one game; `total` is 0 for a game marked whole, its parts were not read then.
struct Chosen {
    Pick pick{};
    u64 bytes{};
    size_t ticked{}, total{};
};

// the open list of parts.
struct Contents {
    u64 app_id{};
    std::string name;
    std::vector<Part> parts;
    std::shared_ptr<std::vector<bool>> on{std::make_shared<std::vector<bool>>()};
    std::vector<bool> before; // the ticks the list opened with
    std::function<void(const Chosen&)> changed;
    std::function<void()> back; // B on the list returns to the menu it came from
};

auto Choose(const Contents& c) -> Chosen {
    Chosen out{{c.app_id, false}};
    out.total = c.parts.size();
    for (size_t i = 0; i < c.parts.size(); i++) {
        const auto& p = c.parts[i];
        if (!(*c.on)[i]) {
            continue;
        }
        out.ticked++;
        out.bytes += p.size;
        if (p.id) {
            out.pick.parts.push_back(p.id);
        } else if (!p.save.empty()) {
            out.pick.saves.push_back(p.save);
        } else {
            out.pick.mods.push_back(p.mod);
        }
    }
    out.pick.whole = out.ticked == out.total;
    return out;
}

Result ReadContents(Contents& out) {
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());

    if (out.name.empty()) {
        if (const auto data = title::Get(out.app_id); data && data->status == title::NacpLoadStatus::Loaded) {
            out.name = data->lang.name;
        }
    }
    std::vector<title::NspEntry> entries;
    R_TRY(title::BuildNspEntries(out.app_id, out.name.c_str(), title::ContentFlag_All, false, entries));
    std::ranges::stable_sort(entries, {}, [](const auto& e) { return e.status.application_id; });
    int dlc{};
    for (const auto& e : entries) {
        const auto id = e.status.application_id;
        std::string label;
        if (e.status.meta_type == NcmContentMetaType_Application) {
            label = "Base game"_i18n;
        } else if (e.status.meta_type == NcmContentMetaType_Patch) {
            label = "Update v"_i18n + std::to_string(e.status.version >> 16);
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
    for (const auto& s : ListSaves(out.app_id)) {
        out.parts.push_back({"Save data"_i18n + ": " + s.nick, static_cast<s64>(s.info.size), 0, {}, s.key});
    }
    R_SUCCEED();
}

// the parts of one game with a tick each and "Send" below them. "Send" sends this game only; B gives a
// choice that differs from the one the list opened with to `changed`.
void ShowPartList(std::shared_ptr<Contents> c) {
    PopupList::Items items;
    std::vector<std::string> sizes;
    for (const auto& p : c->parts) {
        items.push_back(p.label);
        sizes.push_back(FormatBytes(p.size));
    }
    items.push_back("Send"_i18n);
    sizes.emplace_back();

    auto list = std::make_unique<PopupList>(c->name + " · " + "What to send"_i18n, std::move(items), [c](auto op_index) {
        if (op_index) {
            auto chosen = Choose(*c);
            SendPicks({std::move(chosen.pick)}, c->name + " · " + FormatBytes(chosen.bytes), [c] { ShowPartList(c); });
        }
    });
    list->SetChecks(c->on, [c]() -> std::string {
        const auto chosen = Choose(*c);
        return chosen.ticked ? "Parts: "_i18n + std::to_string(chosen.ticked) + " · " + FormatBytes(chosen.bytes) : "Nothing is marked"_i18n;
    });
    list->SetDescriptions(std::move(sizes));
    list->SetDisabled([c](s64 i) { return i == static_cast<s64>(c->parts.size()) && !Choose(*c).ticked; });
    list->SetOnCancel([c] {
        if (c->changed && *c->on != c->before) {
            c->changed(Choose(*c));
        }
        if (c->back) {
            c->back();
        }
    });
    App::Push(std::move(list));
}

// reads what the game has, then shows the list. `now` is the choice it opens with.
void ShowParts(u64 app_id, const std::string& name, Pick now, std::function<void(const Chosen&)> changed = {}, std::function<void()> back = {}) {
    auto c = std::make_shared<Contents>();
    c->app_id = app_id;
    c->name = name;
    c->changed = std::move(changed);
    c->back = std::move(back);
    App::Push<ProgressBox>(0, "Reading"_i18n, name, [c](ProgressBox*) -> Result {
        return ReadContents(*c);
    }, [c, now = std::move(now)](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Could not read the installed games"_i18n);
            return;
        }
        for (const auto& p : c->parts) {
            c->on->push_back(p.id ? now.HasPart(p.id) : p.save.empty() ? now.HasMod(p.mod) : now.HasSave(p.save));
        }
        c->before = *c->on;
        ShowPartList(c);
    }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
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
            std::make_pair(Button::A, Action{"Mark"_i18n, [this]() { ToggleMark(); }}),
            std::make_pair(Button::X, Action{"", [this]() { ToggleMark(); }}), // X marks in every list
            std::make_pair(Button::Y, Action{"Invert"_i18n, [this]() {
                marks::OnY(m_games.size(), Mark());
                std::ranges::fill(m_chosen, Chosen{});
                Total();
            }}),
            std::make_pair(Button::START, Action{"Options"_i18n, [this]() { OpenMenu(); }})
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
            const bool partial = e.selected && chosen.ticked < chosen.total; // only some parts of this game go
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
        SetTitleSubHeading(count ? "Marked games: "_i18n + std::to_string(count) + " · " + FormatBytes(bytes) + ". " + "Press + to send."_i18n
            : "A marks a game. + sends it or opens the list of its parts."_i18n);
    }

    // the cursor stays: + works on the same game.
    void ToggleMark() {
        if (m_games.empty()) {
            return;
        }
        Mark()(m_index) = !Mark()(m_index);
        m_chosen[m_index] = {}; // a fresh mark takes the whole game
        Total();
    }

    // on_parts: the cursor is on "Choose what to send", the row the user left with B
    void OpenMenu(bool on_parts = false) {
        if (m_games.empty()) {
            return;
        }
        // the marked games, or the one under the cursor
        const auto rows = marks::Targets(m_games.size(), m_index, Mark());
        const bool any = m_games[rows.front()].selected;
        u64 bytes{};
        for (const auto i : rows) {
            bytes += Bytes(i);
        }
        const auto what = (any ? "Marked games: "_i18n + std::to_string(rows.size()) : m_games[m_index].GetName()) + " · " + FormatBytes(bytes);

        auto side = std::make_unique<Sidebar>("Options"_i18n, Sidebar::Side::RIGHT);
        const auto add = [raw = side.get()](const std::string& title, const std::string& value, std::function<void()> work) {
            return raw->Add<SidebarEntryTextBase>(title, value, [raw, work = std::move(work)] {
                raw->SetPop();
                work();
            });
        };
        add(any ? "Send the marked games"_i18n : "Send the game"_i18n, what, [this, rows, what] {
            std::vector<Pick> picks;
            for (const auto i : rows) {
                picks.push_back(m_chosen[i].total ? m_chosen[i].pick : Pick{m_games[i].app_id});
            }
            SendPicks(std::move(picks), what, [this] { OpenMenu(); });
        });
        const auto parts = add("Choose what to send"_i18n, m_games[m_index].GetName(), [this] { OpenParts(); });
        if (on_parts) {
            side->SetDefaultEntry(parts);
        }
        App::Push(std::move(side));
    }

    void OpenParts() {
        const auto& chosen = m_chosen[m_index];
        ShowParts(m_games[m_index].app_id, m_games[m_index].GetName(), chosen.total ? chosen.pick : Pick{}, [this, i = m_index](const Chosen& now) {
            m_games[i].selected = now.ticked > 0;
            m_chosen[i] = now.ticked ? now : Chosen{};
            Total();
        }, [this] { OpenMenu(true); });
    }

    std::vector<game::Entry> m_games;
    std::vector<Chosen> m_chosen;
    s64 m_index{};
    std::unique_ptr<List> m_list{};
};

} // namespace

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

void ShowSendParts(u64 app_id) {
    ShowParts(app_id, "", {});
}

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
