#include "ui/menus/translations_menu.hpp"
#include "ui/menus/translation_page.hpp"

#include "console_games_transfer_internal.hpp"

#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/badge_capsule.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/platform_icon.hpp"
#include "ui/progress_box.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "mod_update.hpp"
#include "net.hpp"
#include "title_info.hpp"
#include "utils/utils.hpp"

#include <algorithm>
#include <memory>
#include <set>

namespace sphaira::ui::menu::translations {
namespace {

using mods::Mark;

struct Row {
    game::Entry game{};
    std::string version{}; // of the installed game
    std::vector<mods::Copies> tabs{}; // its translations
    std::vector<Mark> marks{}; // one for each of them
    std::string size{};
};

auto MarkName(Mark mark) -> std::string {
    switch (mark) {
        case Mark::Update: return "Updates"_i18n;
        case Mark::Installed: return "Installed"_i18n;
        case Mark::OtherVersion: return "Other version"_i18n;
        case Mark::None: break;
    }
    return {};
}

// the colours of the badges of a game
auto MarkInk(Mark mark) -> gfx::CapsuleInk {
    return game::GameBadgeInk(mark == Mark::Update ? "Update" : mark == Mark::Installed ? "LayeredFS" : "");
}

auto Passports(u64 game) -> std::vector<mods::Passport> {
    std::vector<mods::Passport> out;
    for (const auto& m : mods::Load(game)) {
        out.push_back(m.passport);
    }
    return out;
}

// compares the translations with the mods of the game. `updates`: the installed ones that have a newer build.
void ReadMarks(Row& row, const std::vector<mods::Passport>& installed, std::set<std::string>* updates = nullptr) {
    row.marks.clear();
    for (const auto& copies : row.tabs) {
        const auto offer = mods::MakeOffer(copies, installed, row.version);
        row.marks.push_back(offer.mark);
        if (offer.mark == Mark::Update && updates) {
            updates->insert(offer.mod->sha256);
        }
        if (offer.mark == mods::MarkOfGame(row.marks)) { // the size of the one the tile speaks about
            row.size = utils::formatSizeStorage(offer.build->size);
        }
    }
}

struct ListPage final : grid::Menu {
    ListPage(std::vector<Row> rows, const std::string& silent)
    : grid::Menu{"Game translations"_i18n, MenuFlag_None}, m_rows{std::move(rows)} {
        title::Init();
        SetActions(
            std::make_pair(Button::B, Action{"Back"_i18n, [this]() { SetPop(); }}),
            std::make_pair(Button::A, Action{"Open"_i18n, [this]() { Choose(); }})
        );
        OnLayoutChange(m_list, grid::LayoutType_Grid);
        SetTitleSubHeading(silent.empty() ? "Ukrainian translations for the installed games"_i18n : "No answer from"_i18n + " " + silent);
        SetIndex(0);
    }

    ~ListPage() {
        for (auto& row : m_rows) {
            game::FreeEntry(App::GetVg(), row.game);
        }
        title::Exit();
    }

    auto GetShortTitle() const -> const char* override { return "Translations"; }

    // back from an install: the mark of its game can be another one
    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        ReadMarks(m_rows[m_index], Passports(m_rows[m_index].game.app_id));
    }

    void Update(Controller* controller, TouchInfo* touch) override {
        MenuBase::Update(controller, touch);
        m_list->OnUpdate(controller, touch, m_index, m_rows.size(), [this](bool touch, auto i) {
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
        int images = 2; // reads per frame
        m_list->Draw(vg, theme, m_rows.size(), m_index, [this, &images](auto* vg, auto* theme, auto v, auto pos) {
            auto& row = m_rows[pos];
            auto& e = row.game;
            if (e.status == title::NacpLoadStatus::None) {
                title::PushAsync(e.app_id);
                e.status = title::NacpLoadStatus::Progress;
            } else if (e.status == title::NacpLoadStatus::Progress) {
                game::LoadResultIntoEntry(e, title::GetAsync(e.app_id));
            }
            if (images && game::LoadControlImage(e, title::GetAsync(e.app_id))) {
                images--;
            }

            const auto icon = DrawEntry(vg, theme, grid::LayoutType_Grid, v, pos == m_index, e.image, e.GetName(), e.GetAuthor(), "");
            gfx::drawTileStrip(vg, v, gfx::cardRadius(theme, 5.f), row.size.c_str(), nullptr);
            if (const auto mark = mods::MarkOfGame(row.marks); mark != Mark::None) {
                const auto label = MarkName(mark);
                const auto [h, font, margin, gap, compact] = gfx::coverCapsules(icon.w, icon.h - gfx::tileStripHeight(false), 1);
                const auto w = std::min(gfx::capsuleTextWidth(vg, font, label.c_str()) + gfx::CAPSULE_DOT_W, icon.w - margin * 2.f);
                gfx::drawCapsule(vg, icon.x + margin, icon.y + margin, w, h, font, MarkInk(mark), label.c_str(), true);
            }
        });
    }

private:
    void SetIndex(s64 index) {
        m_index = index;
        if (!m_index) {
            m_list->SetYoff(0);
        }
        SetSubHeading(std::to_string(m_index + 1) + " / " + std::to_string(m_rows.size()));
    }

    void Choose() {
        const auto& row = m_rows[m_index];
        App::Push<Page>(row.game.app_id, row.game.GetName(), row.version, row.tabs);
    }

    std::vector<Row> m_rows;
    s64 m_index{};
    std::unique_ptr<List> m_list{};
};

struct Found {
    std::vector<Row> rows;
    std::set<std::string> updates;
    mods::Catalogs catalogs;
};

Result Read(ProgressBox* pbox, Found& found) {
    R_TRY(mods::ReadCatalogs(pbox, found.catalogs));
    std::vector<game::Entry> games;
    R_TRY(games_transfer::ScanInstalled(pbox, games));
    for (auto& e : games) {
        R_TRY(pbox->ShouldExitResult());
        const auto it = found.catalogs.games.find(e.app_id);
        if (it == found.catalogs.games.end()) {
            continue;
        }
        const auto installed = Passports(it->first);
        Row row{.game = std::move(e), .version = mods::InstalledVersion(it->first), .tabs = mods::Group(std::move(it->second))};
        mods::SortTabs(row.tabs, installed, row.version);
        ReadMarks(row, installed, &found.updates);
        found.rows.push_back(std::move(row));
    }
    R_SUCCEED();
}

} // namespace

void Open() {
    net::RequireConnection([] {
        auto found = std::make_shared<Found>();
        App::Push<ProgressBox>(0, "Reading"_i18n, "Game translations"_i18n, [=](ProgressBox* pbox) -> Result {
            return Read(pbox, *found);
        }, [=](Result rc) {
            if (rc == Result_TransferCancelled) {
                return;
            }
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "The catalog of translations cannot be read."_i18n);
                return;
            }
            const auto& silent = found->catalogs.silent;
            mods::RememberUpdates(std::move(found->updates), !silent.empty());
            if (found->rows.empty()) {
                App::Push<OptionBox>("There are no translations for the installed games."_i18n, "OK"_i18n);
                return;
            }
            App::Push<ListPage>(std::move(found->rows), silent);
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    });
}

} // namespace sphaira::ui::menu::translations
