// Switch 2, games from files: one row for a Switch 1 game with the update and DLC files beside it, and what is
// done with those files: NSZ unpacked to NSP, files moved next to their game, where NX2 Flow looks for them.

#include "ui/menus/nup_games_internal.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "game_file.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "nsp_dump.hpp"
#include "nsz_unpack.hpp"
#include "nup_launch.hpp"
#include "remote_shop.hpp"

#include <algorithm>
#include <cstdio>

namespace sphaira::ui::menu::nup_games {
namespace {

using namespace sphaira::nup_launch;
using nsp_dump::Kind;

auto FileName(const std::string& path) -> std::string { return path.substr(path.find_last_of('/') + 1); }
auto Folder(const std::string& path) -> std::string { return path.substr(0, path.find_last_of('/')); }
auto NameHas(const std::string& path, std::string_view what) -> bool { return FolderKey(FileName(path)).find(what) != std::string::npos; }
auto IsNsz(const std::string& path) -> bool { return Switch1Whole(path).ends_with(".nsz"); }

// the title id of what the file holds: its ticket's, else the one in its name. 0: unknown without keys
auto DumpId(fs::FsNativeSd& sd, const std::string& path, s64 size) -> u64 {
    if (!Switch1IsXci(path)) {
        auto file = game_file::SplitReader(sd, path, size);
        nsp_dump::Table table;
        if (nsp_dump::ReadTable([&file](void* out, uint64_t off, size_t n) { return file.Read(off, out, n); }, table)) {
            if (const auto id = nsp_dump::TicketTitle(table)) {
                return id;
            }
        }
    }
    u64 id{};
    shop::ParseTitleId(FileName(path), id);
    return id;
}

// what the file is by itself: an update or DLC with no game row to go under says so
auto OwnBadges(const Game& g) -> nsp_dump::Badges {
    const auto kind = g.dump_id ? nsp_dump::KindOf(g.dump_id) : Kind::Base;
    const bool update = kind == Kind::Update || Switch1IsUpdate(FileName(g.path));
    const bool dlc = kind == Kind::Dlc || (!g.dump_id && NameHas(g.path, "[dlc]"));
    return {false, update, dlc};
}

// the update and DLC files ticked with their game move into its folder, "[title id]" added to a name that
// does not tell which file it is
void Combine(const std::vector<Game>& rows) {
    const auto refuse = [](const std::string& why) { App::Push<OptionBox>(why, "OK"_i18n); };

    std::vector<std::pair<const Game*, u64>> files;
    const Game* base{};
    u64 app{};
    for (const auto& g : rows) {
        const auto id = g.dump_id ? g.dump_id : ReadDumpId(g.path);
        if (!id) {
            return refuse("Cannot tell what this file is:"_i18n + "\n" + FileName(g.path));
        }
        if (nsp_dump::KindOf(id) == Kind::Base) {
            if (base) {
                return refuse("Tick one game with its update and DLC."_i18n);
            }
            base = &g;
            app = id;
        }
        files.emplace_back(&g, id);
    }
    if (!base) {
        return refuse("Tick one game with its update and DLC."_i18n);
    }

    fs::FsNativeSd sd;
    const auto folder = Folder(base->path);
    std::vector<std::pair<std::string, std::string>> moves; // from, to
    for (const auto& [g, id] : files) {
        if (nsp_dump::AppOf(id) != app) {
            return refuse("This file is of another game:"_i18n + "\n" + FileName(g->path));
        }
        const bool rename = !g->dump_id && !NameHas(g->path, ".update.");
        if (!rename && FolderKey(Folder(g->path)) == FolderKey(folder)) {
            continue;
        }
        char tag[24];
        std::snprintf(tag, sizeof(tag), " [%016lX]", id);
        for (const auto& from : DumpFiles(sd, g->path)) {
            auto name = FileName(from);
            if (rename) {
                name.insert(Switch1Whole(name).size() - 4, tag); // before ".nsp", ".nsz" or ".xci"
            }
            const auto to = folder + "/" + name;
            if (sd.FileExists(fs::FsPath{to})) {
                return refuse("The game's folder already has this file:"_i18n + "\n" + name);
            }
            moves.emplace_back(from, to);
        }
    }
    if (moves.empty()) {
        return refuse("These files are already in one folder."_i18n);
    }

    auto question = "Move these files next to the game?"_i18n;
    for (size_t i = 0; i < moves.size() && i < 6; i++) {
        question += "\n" + FileName(moves[i].second);
    }
    if (moves.size() > 6) {
        question += "\n...";
    }
    App::Push<OptionBox>(question, "Back"_i18n, "Move"_i18n, 0, [moves](auto op) {
        if (!op || !*op) {
            return;
        }
        fs::FsNativeSd sd;
        for (const auto& [from, to] : moves) {
            log_write("[NUP] move %s -> %s\n", from.c_str(), to.c_str());
            if (const auto rc = sd.RenameFile(fs::FsPath{from}, fs::FsPath{to}); R_FAILED(rc)) {
                App::PushErrorBox(rc, "Could not move the file."_i18n);
                return;
            }
        }
    });
}

} // namespace

auto DumpFiles(fs::FsNativeSd& sd, const std::string& path) -> std::vector<std::string> {
    std::vector<std::string> out{path};
    const bool switch1 = Switch1Dump(FileName(path)) != Switch1::No;
    const auto slash = path.find_last_of('/');
    const auto prefix = path.substr(0, slash + 1);
    fs::Dir d;
    std::vector<FsDirectoryEntry> entries;
    if (R_FAILED(sd.OpenDirectory(fs::FsPath{slash ? path.substr(0, slash) : "/"}, FsDirOpenMode_ReadFiles, &d)) || R_FAILED(d.ReadAll(entries))) {
        return out;
    }
    d.Close();
    for (const auto& e : entries) {
        const auto other = prefix + e.name;
        // a Switch 1 dump is its own file and its numbered parts: an update of the same name is not a part
        if (other == path || !(switch1 ? Switch1Whole(other) == Switch1Whole(path) : SameDump(path, other))) {
            continue;
        }
        if (switch1 && (FolderKey(path) == Switch1Whole(path) || FolderKey(other) == Switch1Whole(other))) {
            continue; // a whole file and a split copy of it are two dumps, each with a row
        }
        fs::File f;
        u8 head[4]{};
        u64 got{};
        if (!switch1 && R_SUCCEEDED(sd.OpenFile(fs::FsPath{other}, FsOpenMode_Read, &f)) &&
            R_SUCCEEDED(f.Read(0, head, sizeof(head), FsReadOption_None, &got)) && IsNupHeader({head, got})) {
            continue; // a NUP of its own
        }
        out.push_back(other);
    }
    return out;
}

auto Switch1Row(fs::FsNativeSd& sd, const std::string& path, s64 size, bool part) -> Game {
    Game g{path, Switch1Name(path), size};
    g.switch1 = true;
    g.part = part;
    g.dump_id = DumpId(sd, path, size);
    g.info.title_id = g.dump_id ? nsp_dump::AppOf(g.dump_id) : 0;
    return g;
}

void GroupSwitch1(std::vector<Game>& games) {
    std::vector<bool> gone(games.size());
    // an NSZ kept beside the NSP made of it goes with that NSP, and says nothing of its own
    for (size_t i = 0; i < games.size(); i++) {
        if (games[i].switch1 && IsNsz(games[i].path)) {
            const auto made = FolderKey(nsz::NspPath(games[i].path)); // the card ignores case
            if (const auto it = std::ranges::find_if(games, [&made](const Game& g) { return FolderKey(g.path) == made; }); it != games.end()) {
                it->extras.push_back(games[i].path);
                gone[i] = true;
            }
        }
    }
    std::vector<size_t> rows;
    std::vector<std::string> folders, wholes; // what `dumps` points into
    for (size_t i = 0; i < games.size(); i++) {
        if (games[i].switch1 && !gone[i]) {
            rows.push_back(i);
            folders.push_back(FolderKey(Folder(games[i].path)));
            wholes.push_back(Switch1Whole(FileName(games[i].path)));
        }
    }
    std::vector<nsp_dump::Dump> dumps;
    for (size_t k = 0; k < rows.size(); k++) {
        const auto& g = games[rows[k]];
        dumps.push_back({folders[k], wholes[k], g.name, g.dump_id, g.part});
    }
    const auto of = nsp_dump::Group(dumps);
    std::vector<nsp_dump::Badges> own;
    for (const auto i : rows) {
        own.push_back(OwnBadges(games[i]));
    }
    const auto badges = nsp_dump::Tally(std::move(own), of);

    for (size_t k = 0; k < rows.size(); k++) {
        auto& file = games[rows[k]];
        file.info.has_base = badges[k].base;
        file.info.has_update = badges[k].update;
        file.info.dlc_count = badges[k].dlc;
        if (of[k] >= 0) {
            auto& into = games[rows[of[k]]].extras;
            into.push_back(file.path);
            std::ranges::copy(file.extras, std::back_inserter(into));
            gone[rows[k]] = true;
        }
    }
    size_t i = 0;
    std::erase_if(games, [&gone, &i](const Game&) { return gone[i++]; });
}

auto ListStale(const std::vector<Game>& games) -> bool {
    fs::FsNativeSd sd;
    return std::ranges::any_of(games, [&sd](const Game& g) {
        if (!g.switch1) {
            return false;
        }
        const auto stale = [&sd, &g](const std::string& path) {
            if (!sd.FileExists(fs::FsPath{path})) {
                return true;
            }
            if (!IsNsz(path)) {
                return false;
            }
            const auto made = nsz::NspPath(path); // an unpack has made it since the list was read
            const auto is_made = [key = FolderKey(made)](const std::string& other) { return FolderKey(other) == key; };
            return !is_made(g.path) && sd.FileExists(fs::FsPath{made}) && std::ranges::none_of(g.extras, is_made);
        };
        return stale(g.path) || std::ranges::any_of(g.extras, stale);
    });
}

// the NSZ files of a game that have no NSP made of them yet
auto NszFiles(const Game& game) -> std::vector<std::string> {
    std::vector<std::string> out;
    if (!game.switch1) {
        return out;
    }
    fs::FsNativeSd sd;
    const auto add = [&out, &sd](const std::string& path) {
        if (IsNsz(path) && !sd.FileExists(fs::FsPath{nsz::NspPath(path)})) {
            out.push_back(path);
        }
    };
    add(game.path);
    std::ranges::for_each(game.extras, add);
    return out;
}

void UnpackNsz(std::vector<std::string> files, std::function<void()> changed) {
    auto question = "Unpack to NSP? Each NSZ is deleted after its NSP passes the check."_i18n + " (" + std::to_string(files.size()) + ")";
    App::Push<OptionBox>(question, "Back"_i18n, "Unpack"_i18n, 0, [files, changed](auto op) {
        if (!op || !*op) {
            return;
        }
        // NSZ files whose NSP is made but does not match the checksums: the user says whether they go
        auto kept = std::make_shared<std::vector<std::string>>();
        App::Push<ProgressBox>(0, "Unpacking"_i18n, "", [files, kept](auto pbox) -> Result {
            for (const auto& file : files) {
                pbox->SetTitle(FileName(file));
                pbox->NewTransfer(FileName(file));
                log_write("[NSZ] unpack %s\n", file.c_str());
                bool verified{};
                R_TRY(nsz::Unpack(pbox, file, verified));
                if (!verified) {
                    kept->push_back(file);
                }
            }
            R_SUCCEED();
        }, [kept, changed](Result rc) {
            App::PushErrorBox(rc, "Could not unpack the NSZ."_i18n);
            if (changed) {
                changed();
            }
            if (kept->empty()) {
                return;
            }
            const auto question = "The NSP is made, but its checksums do not match: the dump was converted or is damaged. Delete the NSZ anyway?"_i18n + " (" + std::to_string(kept->size()) + ")";
            App::Push<OptionBox>(question, "Keep"_i18n, "Delete"_i18n, 0, [kept, changed](auto op) {
                if (!op || !*op) {
                    return;
                }
                for (const auto& file : *kept) {
                    App::PushErrorBox(nsz::Remove(file), "Could not delete the game."_i18n);
                }
                if (changed) {
                    changed();
                }
            });
        });
    });
}

void AddFileOptions(Sidebar& options, const std::vector<Game>& rows) {
    std::vector<std::string> nsz_files;
    for (const auto& g : rows) {
        std::ranges::copy(NszFiles(g), std::back_inserter(nsz_files));
    }
    if (!nsz_files.empty()) {
        options.Add<SidebarEntryCallback>("Unpack NSZ to NSP"_i18n, [nsz_files]() { UnpackNsz(nsz_files); }, true,
            "NX2 Flow cannot read NSZ. The NSZ is deleted after a successful unpack."_i18n)->SetIcon(ActionIcon::Dump);
    }
    if (rows.size() > 1 && std::ranges::all_of(rows, &Game::switch1)) {
        options.Add<SidebarEntryCallback>("Combine into one game"_i18n, [rows]() { Combine(rows); }, true,
            "Move the ticked update and DLC files into the game's folder, where NX2 Flow finds them."_i18n)->SetIcon(ActionIcon::Join);
    }
}

} // namespace sphaira::ui::menu::nup_games
