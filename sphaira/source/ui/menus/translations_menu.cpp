#include "ui/menus/translations_menu.hpp"
#include "ui/menus/translation_page.hpp"

#include "console_games_transfer_internal.hpp"

#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/badge_capsule.hpp"
#include "ui/install_queue.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/platform_icon.hpp"
#include "ui/progress_box.hpp"
#include "ui/sidebar.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "mod_install_job.hpp"
#include "mod_store.hpp"
#include "mod_update.hpp"
#include "net.hpp"
#include "title_info.hpp"
#include "utils/thread.hpp"
#include "utils/utils.hpp"

#include <algorithm>
#include <atomic>
#include <memory>
#include <set>
#include <span>
#include <sstream>

namespace sphaira::ui::menu::translations {
namespace {

using mods::Mark;
using mods::Passports;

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

// reads the sites and the installed games in a progress box, then hands them to `done`
void ReadInBox(std::function<void(Found&)> done) {
    net::RequireConnection([done] {
        auto found = std::make_shared<Found>();
        App::Push<ProgressBox>(0, "Reading"_i18n, "Game translations"_i18n, [found](ProgressBox* pbox) -> Result {
            return Read(pbox, *found);
        }, [found, done](Result rc) {
            if (rc == Result_TransferCancelled) {
                return;
            }
            if (R_FAILED(rc)) {
                App::PushErrorBox(rc, "The catalog of translations cannot be read."_i18n);
                return;
            }
            mods::RememberUpdates(std::move(found->updates), !found->catalogs.silent.empty());
            if (found->rows.empty()) {
                App::Push<OptionBox>("There are no translations for the installed games."_i18n, "OK"_i18n);
            }
            done(*found); // an empty answer too: an open page must not keep its old rows
        }, 1, PRIO_PREEMPTIVE, 1024 * 128, false);
    });
}

struct ListPage final : grid::Menu {
    ListPage(std::vector<Row> rows, const std::string& silent)
    : grid::Menu{"Game translations"_i18n, MenuFlag_None}, m_rows{std::move(rows)} {
        title::Init();
        SetActions(
            std::make_pair(Button::B, Action{"Back"_i18n, [this]() { SetPop(); }}),
            std::make_pair(Button::A, Action{"Open"_i18n, [this]() { Choose(); }}),
            std::make_pair(Button::START, Action{"Options"_i18n, [this]() { Options(); }})
        );
        SetUpdateAll();
        OnLayoutChange(m_list, grid::LayoutType_Grid);
        SetSilent(silent);
        SetIndex(0);
    }

    ~ListPage() {
        for (auto& row : m_rows) {
            game::FreeEntry(App::GetVg(), row.game);
        }
        title::Exit();
    }

    auto GetShortTitle() const -> const char* override { return "Translations"; }

    // back from the page of a game: after an install its marks are other ones
    void OnFocusGained() override {
        grid::Menu::OnFocusGained();
        ReadMarks(m_rows[m_index], Passports(m_rows[m_index].game.app_id));
        SetUpdateAll();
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

    // the sites that did not answer the last read
    void SetSilent(const std::string& silent) {
        m_silent = silent.empty() ? std::string{} : "No answer from"_i18n + " " + silent;
        SetTitleSubHeading(m_silent.empty() ? "Ukrainian translations for the installed games"_i18n : m_silent);
    }

    void Options() {
        auto options = std::make_unique<Sidebar>("Game translations"_i18n, Sidebar::Side::RIGHT);
        ON_SCOPE_EXIT(App::Push(std::move(options)));
        options->Add<SidebarEntryCallback>("Download all translations"_i18n, [this]() { DownloadAll(); }, true)->SetIcon(ActionIcon::Save);
        options->Add<SidebarEntryCallback>("Update all translations"_i18n, [this]() { Reread(true); }, true)->SetIcon(ActionIcon::Refresh);
        options->Add<SidebarEntryCallback>("Refresh the list"_i18n, [this]() { Reread(false); }, true)->SetIcon(ActionIcon::Refresh);
        options->Add<SidebarEntryCallback>("Install queue"_i18n, []() { InstallQueue::Get().ShowMenu(); }, true);
    }

    // asks the sites again; with `update`, then updates what has a newer build
    void Reread(bool update) {
        mods::ForgetCatalogs();
        ReadInBox([this, update, token = GetToken()](Found& found) {
            if (token.stop_requested()) {
                return;
            }
            if (found.rows.empty()) {
                SetPop(); // once the message about it is closed
                return;
            }
            for (auto& row : m_rows) {
                game::FreeEntry(App::GetVg(), row.game);
            }
            m_rows = std::move(found.rows);
            SetSilent(found.catalogs.silent);
            SetIndex(std::min<s64>(m_index, m_rows.size() - 1));
            SetUpdateAll();
            if (update) {
                UpdateAll();
            }
        });
    }

    // the button is there only when an installed translation has a newer build
    void SetUpdateAll() {
        if (std::ranges::any_of(m_rows, [](const auto& r) { return mods::MarkOfGame(r.marks) == Mark::Update; })) {
            SetAction(Button::Y, Action{"Update all"_i18n, [this]() { UpdateAll(); }});
        } else {
            RemoveAction(Button::Y);
        }
    }

    void ReadAllMarks() {
        for (auto& row : m_rows) {
            ReadMarks(row, Passports(row.game.app_id));
        }
        SetUpdateAll();
    }

    // after a job of the queue. The box can be minimized, so this page may be gone when it ends.
    auto MarksLater() -> std::function<void()> {
        return [this, token = GetToken()]() {
            if (!token.stop_requested()) {
                ReadAllMarks();
            }
        };
    }

    // a translation for every game that has none
    void DownloadAll() {
        constexpr size_t MAX_NAMES = 6;
        std::vector<mods::PendingUpdate> list;
        std::string names;
        s64 size{};
        int other{};
        for (const auto& row : m_rows) {
            bool misfit{};
            if (auto u = mods::PendingInstall({.id = row.game.app_id, .version = row.version, .mods = Passports(row.game.app_id), .tabs = row.tabs}, &misfit)) {
                if (list.size() < MAX_NAMES) {
                    names += "\n" + std::string{row.game.GetName()};
                }
                size += u->build.size;
                list.push_back(std::move(*u));
            }
            other += misfit;
        }
        const auto skipped = other ? "\n\n" + "Skipped, made for another game version:"_i18n + " " + std::to_string(other) : std::string{};
        if (list.empty()) {
            App::Push<OptionBox>("There is nothing to download."_i18n + skipped, "OK"_i18n);
            return;
        }
        auto message = "Translations to download:"_i18n + " " + std::to_string(list.size());
        if (size > 0) {
            message += " (" + utils::formatSizeStorage(size) + ")";
        }
        message += names + (list.size() > MAX_NAMES ? "\n..." : "") + skipped;
        App::Push<OptionBox>(message, "Back"_i18n, "Download"_i18n, 1, [list, done = MarksLater()](auto op) {
            if (op && *op == 1) {
                mods::UpdateTranslations(list, done, true);
            }
        });
    }

    void UpdateAll() {
        std::vector<mods::PendingUpdate> list;
        std::string names;
        for (const auto& row : m_rows) {
            const auto pending = mods::PendingUpdates({.id = row.game.app_id, .version = row.version, .mods = Passports(row.game.app_id), .tabs = row.tabs});
            if (!pending.empty()) {
                names += "\n" + std::string{row.game.GetName()};
                list.insert(list.end(), pending.begin(), pending.end());
            }
        }
        if (list.empty()) {
            // a site that did not answer may have a newer build: do not say that all is up to date
            App::Notify(m_silent.empty() ? "Everything is up to date."_i18n : m_silent);
            return;
        }
        App::Push<OptionBox>("Updates are available:"_i18n + names, "Back"_i18n, "Update"_i18n, 1, [list, done = MarksLater()](auto op) {
            if (op && *op == 1) {
                mods::UpdateTranslations(list, done);
            }
        });
    }

    std::vector<Row> m_rows;
    std::string m_silent; // "No answer from …", empty when every site answered
    s64 m_index{};
    std::unique_ptr<List> m_list{};
};

// the check of one run: the catalogs, then (on a worker) the installed games, then the news
struct Check {
    mods::Catalogs catalogs{};
    std::vector<mods::InstalledGame> games{};
    bool ok{}; // the list of the installed games was read
    std::atomic_bool done{};
    std::stop_source stop{};
    std::unique_ptr<utils::Async> worker{}; // last: joined before the fields it writes go away
    ~Check() { stop.request_stop(); }       // the join then waits for one game at most
};

std::unique_ptr<Check> g_check; // from the moment the catalogs are here until the news is told

// each game reads its mods and its version: on the ui thread this stops the menu
void ReadGames(Check& check) {
    if (R_FAILED(title::Init())) {
        return;
    }
    ON_SCOPE_EXIT(title::Exit());
    const auto stop = check.stop.get_token();
    std::vector<u64> ids;
    if (R_FAILED(mods::InstalledGames(check.catalogs, ids, stop))) {
        return;
    }
    for (const auto id : ids) {
        if (stop.stop_requested()) {
            return;
        }
        check.games.push_back({.id = id, .version = mods::InstalledVersion(id), .mods = Passports(id),
            .tabs = mods::Group(std::move(check.catalogs.games[id]))});
    }
    check.ok = true;
}

auto ReadText(const char* path) -> std::string {
    std::vector<u8> data;
    fs::FsNativeSd().read_entire_file(path, data);
    return {data.begin(), data.end()};
}

void WriteText(const char* path, const std::string& text) {
    fs::FsNativeSd fs;
    fs.CreateDirectoryRecursivelyWithPath(path);
    if (const auto rc = fs.write_entire_file(path, {text.begin(), text.end()}); R_FAILED(rc)) {
        log_write("[MODS] cannot write %s: 0x%X\n", path, rc); // then the same news comes again
    }
}

// "\nName" for each game, for a message
auto GameNames(const std::vector<u64>& games) -> std::string {
    constexpr size_t MAX_NAMES = 6;
    title::Init();
    ON_SCOPE_EXIT(title::Exit());
    std::string out;
    for (size_t i = 0; i < games.size() && i < MAX_NAMES; i++) {
        const auto* data = title::Get(games[i]);
        out += "\n" + std::string{data && data->lang.name[0] ? data->lang.name : "?"};
    }
    if (games.size() > MAX_NAMES) {
        out += "\n...";
    }
    return out;
}

void Tell(const Check& check) {
    std::set<std::string> told;
    std::istringstream lines{ReadText(mods::TRANSLATION_TOLD)};
    for (std::string line; std::getline(lines, line);) {
        told.insert(line);
    }
    const auto known = told.size();
    const auto requests = ReadText(mods::TRANSLATION_REQUESTS);
    const auto news = mods::FindNews(check.games, requests, std::move(told));
    if (news.told.size() != known) {
        std::string text;
        for (const auto& line : news.told) {
            text += line + "\n";
        }
        WriteText(mods::TRANSLATION_TOLD, text);
    }
    if (news.requests != requests) {
        WriteText(mods::TRANSLATION_REQUESTS, news.requests);
    }

    // the "Updates" mark on the game card, as the list of the translations keeps it
    std::set<std::string> updates;
    for (const auto& game : check.games) {
        for (const auto& copies : game.tabs) {
            if (const auto offer = mods::MakeOffer(copies, game.mods, game.version); offer.mark == Mark::Update) {
                updates.insert(offer.mod->sha256);
            }
        }
    }
    mods::RememberUpdates(std::move(updates), !check.catalogs.silent.empty());

    std::string message;
    if (!news.updated.empty()) {
        message = "The translation you asked for is updated:"_i18n + GameNames(news.updated);
    }
    if (!news.added.empty()) {
        message += (message.empty() ? "" : "\n\n") + "New translations for the installed games:"_i18n + GameNames(news.added);
    }
    if (!message.empty()) {
        App::Push<OptionBox>(message, "Later"_i18n, "Open"_i18n, 1, [](auto op) {
            if (op && *op == 1) {
                Open();
            }
        });
    }
}

} // namespace

void CheckInBackground() {
    static bool started = false;
    if (!started) {
        if (!i18n::IsUkrainian() || !net::IsConnectedCached()) {
            return;
        }
        started = true;
        mods::ReadCatalogsInBackground({}, [](const mods::Catalogs& catalogs) {
            g_check = std::make_unique<Check>();
            g_check->catalogs = catalogs;
            g_check->worker = std::make_unique<utils::Async>([check = g_check.get()]() {
                ReadGames(*check);
                check->done = true;
            });
            if (!g_check->worker->Started()) {
                g_check.reset();
            }
        });
        return;
    }
    if (g_check && g_check->done) {
        const auto check = std::move(g_check);
        if (check->ok) { // a list that failed would clear the "Updates" marks
            Tell(*check);
        }
    }
}

void StopCheck() {
    g_check.reset();
}

void Open() {
    ReadInBox([](Found& found) {
        if (!found.rows.empty()) {
            App::Push<ListPage>(std::move(found.rows), found.catalogs.silent);
        }
    });
}

} // namespace sphaira::ui::menu::translations
