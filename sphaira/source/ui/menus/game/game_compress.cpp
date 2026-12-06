// Game Actions > Compress game: estimate what an installed game would save, ask, then replace it with its
// LZ4-compressed copy through the hacBrewPackLZ engine (hbp_bridge.hpp).

#include "ui/menus/game/game_internal.hpp"
#include "ui/menus/grid_menu_base.hpp"
#include "ui/option_box.hpp"
#include "ui/progress_box.hpp"
#include "hbp_bridge.hpp"
#include "hbp_checks.hpp"
#include "keys_dump.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"

#include <memory>

namespace sphaira::ui::menu::game {
namespace {

struct CompressState {
    hbp::Estimate estimate;
    s64 before{};
    s64 after{};
    std::string error;
};

auto ProgressInto(ProgressBox* pbox) -> hbp::ProgressFn {
    return [pbox, last = std::string{}](const char* label, s64 done, s64 total) mutable {
        if (last != label) {
            last = label;
            pbox->NewTransfer(label);
        }
        pbox->UpdateTransfer(done, total);
        return !pbox->ShouldExit();
    };
}

auto ResultOf(const std::string& error) -> Result {
    if (error.empty()) {
        R_SUCCEED();
    }
    return error == hbp::Stopped ? Result_TransferCancelled : Result_CompressFailed;
}

constexpr const char* KeysProblem = "The console keys (prod.keys) are missing, outdated or do not fit this console. Kefir Hub needs them to read and rebuild the game.";

// keys errors get the dump offer; the rest the engine's own words.
void ShowError(Result rc, const std::string& error) {
    if (rc == Result_TransferCancelled) {
        return;
    }
    if (hbp::IsKeysProblem(error)) {
        keys_dump::OfferDump(i18n::get(KeysProblem) + "\n" + error);
        return;
    }
    App::PushErrorBox(rc, "Compress failed!"_i18n + "\n" + error);
}

// checks that need no game read: firmware and keys. False = said why, stop.
bool CanStart() {
    if (hosversionBefore(12, 0, 0)) {
        App::Push<OptionBox>("Compressed games need firmware 12.0.0 or newer. Update the console first."_i18n, "OK"_i18n);
        return false;
    }
    fs::FsNativeSd sd;
    if (keys_dump::KeysBad() || (!sd.FileExists("/switch/prod.keys") && !sd.FileExists("/prod.keys"))) {
        keys_dump::OfferDump(i18n::get(KeysProblem));
        return false;
    }
    return true;
}

// the new copy goes beside the old one: refuse before anything is written. True = there is room.
bool HasRoom(const hbp::Estimate& e) {
    const auto needed = hbp::RoomNeeded(e.after, e.total);
    if (e.free >= needed) {
        return true;
    }
    const auto where = e.on_sd ? "the microSD card"_i18n : "the console memory"_i18n;
    std::string msg = "Not enough free space to compress this game."_i18n + "\n\n";
    msg += "Needed on"_i18n + " " + where + ": " + grid::FormatBytes(needed) + "\n";
    msg += "Free now"_i18n + ": " + grid::FormatBytes(e.free) + "\n";
    msg += "Free up at least"_i18n + " " + grid::FormatBytes(needed - e.free) + ".\n\n";
    msg += "The new copy is written next to the game before the old one is deleted, and 2% of the storage always stays free."_i18n;
    App::Push<OptionBox>(msg, "OK"_i18n);
    return false;
}

auto BuildSummary(const hbp::Estimate& e) -> std::string {
    const auto saved = e.now > e.after ? e.now - e.after : 0;
    const auto percent = e.now ? saved * 100 / e.now : 0;
    std::string msg;
    msg += "Size now"_i18n + ": " + grid::FormatBytes(e.now) + "\n";
    msg += "After compressing"_i18n + ": ~" + grid::FormatBytes(e.after) + " (± " + grid::FormatBytes(e.margin) + ")\n";
    msg += "Space saved"_i18n + ": ~" + grid::FormatBytes(saved) + " (" + std::to_string(percent) + "%)\n\n";
    if (e.has_update) {
        msg += "The update becomes part of the game."_i18n + "\n";
    }
    msg += "Official updates do not install over a compressed game. Install the original game again first."_i18n + "\n";
    msg += "Needs firmware 12.0.0+ and sigpatches."_i18n;
    return msg;
}

void StartCompress(u64 app_id, const std::string& name, std::function<void()> on_done) {
    auto state = std::make_shared<CompressState>();
    App::Push<ProgressBox>(0, "Compressing"_i18n, name, [app_id, state](auto pbox) -> Result {
        // cpu-bound: ProgressBox no longer boosts by itself.
        const bool boost = App::GetApp()->m_progress_boost_mode.Get();
        if (boost) App::SetBoostMode(true);
        ON_SCOPE_EXIT(if (boost) App::SetBoostMode(false));
        state->error = hbp::CompressGame(app_id, state->before, state->after, ProgressInto(pbox));
        return ResultOf(state->error);
    }, [state, on_done](Result rc) {
        if (R_SUCCEEDED(rc)) {
            const auto freed = state->before > state->after ? state->before - state->after : 0;
            App::Notify("Compressed, freed"_i18n + " " + grid::FormatBytes(freed));
            on_done();
        } else {
            ShowError(rc, state->error);
        }
    // the engine runs deep call chains: 1 MiB stack, as its own app gives it.
    // cpu boost stays off: FastLoad drops the gpu to 76.8 MHz and the UI looks hung for minutes.
    }, 1, PRIO_PREEMPTIVE, 1024 * 1024, false);
}

} // namespace

void ShowCompressGame(u64 app_id, const std::string& name, std::function<void()> on_done) {
    if (!CanStart()) {
        return;
    }
    auto state = std::make_shared<CompressState>();
    App::Push<ProgressBox>(0, "Estimating"_i18n, name, [app_id, state](auto pbox) -> Result {
        state->error = hbp::EstimateGame(app_id, state->estimate, ProgressInto(pbox));
        return ResultOf(state->error);
    }, [app_id, name, state, on_done](Result rc) {
        if (R_FAILED(rc)) {
            ShowError(rc, state->error);
            return;
        }
        if (state->estimate.already_compressed) {
            App::Notify("This game is already compressed"_i18n);
            return;
        }
        if (!HasRoom(state->estimate)) {
            return;
        }
        App::Push<OptionBox>(BuildSummary(state->estimate), "Back"_i18n, "Compress"_i18n, 1, [app_id, name, on_done](auto op_index) {
            if (op_index && *op_index) {
                StartCompress(app_id, name, on_done);
            }
        });
    }, 1, PRIO_PREEMPTIVE, 1024 * 1024, false);
}

} // namespace sphaira::ui::menu::game
