#include "ui/menus/translations_menu.hpp"

#include "console_games_transfer_internal.hpp"

#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/badge_capsule.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/platform_icon.hpp"
#include "ui/popup_list.hpp"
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
    std::vector<mods::CatalogTranslation> translations{};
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

// looks at the mods of the game. `updates`: the installed translations that have a newer build.
void ReadMarks(Row& row, std::set<std::string>* updates = nullptr) {
    const auto installed = mods::Load(row.game.app_id);
    row.marks.clear();
    for (const auto& t : row.translations) {
        const auto mod = std::ranges::find_if(installed, [&t](const auto& m) { return mods::SameTranslation(m.passport, t.passport); });
        const auto* passport = mod == installed.end() ? nullptr : &mod->passport;
        const auto& build = *mods::PickBuild(t.builds, row.version, passport ? passport->game_version : "");
        row.marks.push_back(mods::MarkOf(passport, build, row.version));
        if (row.marks.back() == Mark::Update && updates) {
            updates->insert(passport->sha256);
        }
        if (row.marks.back() == mods::MarkOfGame(row.marks)) { // the size of the one the tile speaks about
            row.size = utils::formatSizeStorage(build.size);
        }
    }
}

struct Page final : grid::Menu {
    Page(std::vector<Row> rows)
    : grid::Menu{"Game translations"_i18n, MenuFlag_None}, m_rows{std::move(rows)} {
        title::Init();
        SetActions(
            std::make_pair(Button::B, Action{"Back"_i18n, [this]() { SetPop(); }}),
            std::make_pair(Button::A, Action{"Install"_i18n, [this]() { Choose(); }})
        );
        OnLayoutChange(m_list, grid::LayoutType_Grid);
        SetTitleSubHeading("Ukrainian translations from SWUK for the installed games"_i18n);
        SetIndex(0);
    }

    ~Page() {
        for (auto& row : m_rows) {
            game::FreeEntry(App::GetVg(), row.game);
        }
        title::Exit();
    }

    auto GetShortTitle() const -> const char* override { return "Translations"; }

    // back from an install: the mark of its game can be another one
    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        ReadMarks(m_rows[m_index]);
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
        const auto offer = [game = row.game.app_id, all = row.translations, version = row.version](size_t i) {
            mods::OfferTranslation(game, all[i], version);
        };
        if (row.translations.size() == 1) {
            offer(0);
            return;
        }
        PopupList::Items names;
        std::vector<std::string> about;
        for (size_t i = 0; i < row.translations.size(); i++) {
            const auto& t = row.translations[i];
            const auto& build = *mods::PickBuild(t.builds, row.version, "");
            names.push_back(t.author.empty() ? t.passport.name : t.author);
            about.push_back("Made for game version"_i18n + " " + build.game_version + " · " + utils::formatSizeStorage(build.size) +
                (row.marks[i] == Mark::None ? "" : " · " + MarkName(row.marks[i])));
        }
        auto list = std::make_unique<PopupList>("Choose a translation"_i18n, std::move(names), [offer](std::optional<s64> op) {
            if (op && *op >= 0) {
                offer(*op);
            }
        });
        list->SetMenuStyle(true).SetDescriptions(std::move(about));
        App::Push(std::move(list));
    }

    std::vector<Row> m_rows;
    s64 m_index{};
    std::unique_ptr<List> m_list{};
};

Result Read(ProgressBox* pbox, std::vector<Row>& rows, std::set<std::string>& updates) {
    mods::Catalog catalog;
    R_TRY(mods::ReadCatalog(pbox, mods::CATALOG_URL, catalog));
    std::vector<game::Entry> games;
    R_TRY(games_transfer::ScanInstalled(pbox, games));
    for (auto& e : games) {
        R_TRY(pbox->ShouldExitResult());
        const auto it = catalog.find(e.app_id);
        if (it == catalog.end()) {
            continue;
        }
        Row row{.game = std::move(e), .version = mods::InstalledVersion(it->first), .translations = std::move(it->second)};
        ReadMarks(row, &updates);
        rows.push_back(std::move(row));
    }
    R_SUCCEED();
}

} // namespace

void Open() {
    net::RequireConnection([] {
        auto rows = std::make_shared<std::vector<Row>>();
        auto updates = std::make_shared<std::set<std::string>>();
        App::Push<ProgressBox>(0, "Reading"_i18n, "Game translations"_i18n, [=](ProgressBox* pbox) -> Result {
            return Read(pbox, *rows, *updates);
        }, [=](Result rc) {
            if (rc == Result_TransferCancelled) {
                return;
            }
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "The catalog of translations cannot be read."_i18n);
                return;
            }
            mods::RememberUpdates(*updates);
            if (rows->empty()) {
                App::Push<OptionBox>("There are no translations for the installed games."_i18n, "OK"_i18n);
                return;
            }
            App::Push<Page>(std::move(*rows));
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    });
}

} // namespace sphaira::ui::menu::translations
