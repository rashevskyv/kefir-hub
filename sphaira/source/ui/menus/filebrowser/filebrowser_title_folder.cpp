// The game list of "Create folder with Title ID". See title_folder.hpp.
#include "title_folder.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "title_info.hpp"
#include "ui/option_box.hpp"
#include "ui/popup_list.hpp"
#include "ui/progress_box.hpp"
#ifndef __SWITCH2__
#include "yati/nx/es.hpp"
#endif

#include <algorithm>
#include <cstdio>
#include <set>
#include <strings.h>
#include <vector>

namespace sphaira::title_folder {
namespace {

struct Game {
    std::uint64_t id{};
    std::string name; // empty: the console has no control data of it
    bool installed{};
};

#ifndef __SWITCH2__
void AddTicketGames(std::set<std::uint64_t>& out) {
    if (R_FAILED(es::Initialize())) {
        return;
    }
    ON_SCOPE_EXIT(es::Exit());
    const auto collect = [&out](auto count_fn, auto list_fn) {
        s32 count{};
        if (R_FAILED(count_fn(&count)) || count <= 0) {
            return;
        }
        std::vector<FsRightsId> ids(count);
        s32 written{};
        if (R_SUCCEEDED(list_fn(&written, ids.data(), count))) {
            for (s32 i = 0; i < written; i++) {
                out.insert(GameIdOfRights(ids[i].c));
            }
        }
    };
    collect(es::CountCommonTicket, es::ListCommonTicket);
    collect(es::CountPersonalizedTicket, es::ListPersonalizedTicket);
}
#endif

auto Load(ui::ProgressBox* pbox, bool all, std::vector<Game>& out) -> Result {
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());

    std::set<std::uint64_t> ids;
    R_TRY(title::ForEachApplicationRecord([&ids](std::span<const NsApplicationRecord> records) {
        for (const auto& r : records) {
            ids.insert(r.application_id);
        }
    }));
    // a record stays for an archived game: installed means some content is there, as in Games.
    std::set<std::uint64_t> installed;
    for (const auto id : ids) {
        R_TRY(pbox->ShouldExitResult());
        title::MetaEntries content;
        if (R_SUCCEEDED(title::GetMetaEntries(id, content)) && title::HasContent(content)) {
            installed.insert(id);
        }
    }
#ifndef __SWITCH2__
    if (all) {
        AddTicketGames(ids);
    }
#endif

    for (const auto id : ids) {
        R_TRY(pbox->ShouldExitResult());
        Game game{.id = id, .installed = installed.contains(id)};
        const auto data = title::Get(id);
        if (data && data->status == title::NacpLoadStatus::Loaded && !title::IsPlaceholderName(data->lang.name)) {
            game.name = data->lang.name;
        }
        out.push_back(std::move(game));
    }

    // the installed games first, then by name; a game without a name goes last
    std::ranges::sort(out, [](const Game& a, const Game& b) {
        if (a.installed != b.installed) {
            return a.installed;
        }
        if (a.name.empty() != b.name.empty()) {
            return b.name.empty();
        }
        return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
    });
    R_SUCCEED();
}

using GamesPtr = std::shared_ptr<std::vector<Game>>;
using Done = std::function<void(const std::string&)>;

auto Hex(const Game& g) -> std::string {
    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llX", static_cast<unsigned long long>(g.id));
    return hex;
}

auto Row(const Game& g) -> std::string {
    return g.name.empty() ? Hex(g) : g.name + "  [" + Hex(g) + "]";
}

// loads the games behind a progress box, then hands them to `show`.
void LoadGames(bool all, std::vector<std::uint64_t> only, std::function<void(GamesPtr)> show) {
    auto games = std::make_shared<std::vector<Game>>();
    App::Push<ui::ProgressBox>(0, "Loading"_i18n, "", [all, games, only](auto pbox) -> Result {
        R_TRY(Load(pbox, all, *games));
        if (!only.empty()) {
            std::erase_if(*games, [&only](const Game& g) { return std::ranges::find(only, g.id) == only.end(); });
        }
        R_SUCCEED();
    }, [games, show](Result rc) {
        if (R_FAILED(rc)) {
            App::PushErrorBox(rc, "Failed"_i18n);
            return;
        }
        if (games->empty()) {
            App::Notify("No games found."_i18n);
            return;
        }
        show(games);
    });
}

// "Create folder with Title ID": one list, B leaves it.
void ShowGames(bool all, Done done) {
    LoadGames(all, {}, [done](GamesPtr games) {
        ui::PopupList::Items rows;
        for (const auto& g : *games) {
            rows.push_back(g.installed ? Row(g) : Row(g) + "  - " + "not installed"_i18n);
        }
        auto list = std::make_unique<ui::PopupList>("Choose a game"_i18n, std::move(rows), [games, done](std::optional<s64> op) {
            if (op && *op >= 0 && *op < static_cast<s64>(games->size())) {
                done(Hex((*games)[*op]));
            }
        });
        list->SetMenuStyle(true);
        App::Push(std::move(list));
    });
}

// the mod installer's list: the installed games, with the others behind the last row.
// B goes from the others back to the installed ones; B there asks before giving up.
void ShowModGames(GamesPtr games, bool installed, Done done) {
    auto ids = std::make_shared<std::vector<std::string>>();
    ui::PopupList::Items rows;
    bool others{};
    for (const auto& g : *games) {
        if (g.installed == installed) {
            ids->push_back(Hex(g));
            rows.push_back(Row(g));
        } else {
            others = true;
        }
    }
    if (installed && others) {
        rows.push_back("Not installed games"_i18n);
    }

    const auto title = installed ? "Choose a game"_i18n : "Not installed games"_i18n;
    auto list = std::make_unique<ui::PopupList>(title, std::move(rows), [games, ids, done](std::optional<s64> op) {
        if (op && *op >= 0 && *op < static_cast<s64>(ids->size())) {
            done((*ids)[*op]);
        } else if (op) {
            ShowModGames(games, false, done); // the row after the games
        }
    });
    list->SetMenuStyle(true);
    list->SetOnCancel([games, installed, done] {
        if (!installed) {
            ShowModGames(games, true, done);
            return;
        }
        // B on the question is "No" too.
        App::Push<ui::OptionBox>("Stop installing the mod?"_i18n, "No"_i18n, "Yes"_i18n, 0, [games, done](auto op) {
            if (!op || !*op) {
                ShowModGames(games, true, done);
            }
        });
    });
    App::Push(std::move(list));
}

} // namespace

void PickInstalled(std::vector<std::uint64_t> only, std::function<void(const std::string&)> done) {
    LoadGames(true, std::move(only), [done](GamesPtr games) {
        ShowModGames(games, true, done);
    });
}

void Pick(std::function<void(const std::string&)> done) {
#ifdef __SWITCH2__
    ShowGames(false, std::move(done)); // no tickets here: only the installed games are known
#else
    auto list = std::make_unique<ui::PopupList>("Create folder with Title ID"_i18n,
        ui::PopupList::Items{"Installed Games"_i18n, "All games"_i18n}, [done](std::optional<s64> op) {
            if (op) {
                ShowGames(*op == 1, done);
            }
        });
    list->SetMenuStyle(true);
    App::Push(std::move(list));
#endif
}

} // namespace sphaira::title_folder
