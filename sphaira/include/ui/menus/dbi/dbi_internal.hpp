#pragma once

#include "ui/menus/dbi_menu.hpp"
#include "ui/nvg_util.hpp"

#include <optional>
#include <string>
#include <vector>

namespace sphaira::ui::menu::dbi {

constexpr u64 CONNECTION_TIMEOUT = UINT64_MAX;
constexpr u64 TRANSFER_TIMEOUT = UINT64_MAX;
constexpr u64 FINISHED_TIMEOUT = 1e+9 * 3;
// after Back / cancel: the exit command is still sent, but nobody waits seconds for the PC to read it.
constexpr u64 FINISHED_TIMEOUT_CANCELLED = 1e+9 * 0.25;
constexpr size_t MAX_LOG_LINES = 128;
// how long to wait for the host to re-enumerate us and answer the replayed
// handshake after the link dropped. Bounded, unlike the session timeouts
// above, so an unplugged cable ends the queue instead of hanging on it.
constexpr u64 RECONNECT_TIMEOUT = 1e+9 * 15;
// a blip usually recovers on the first attempt; the cap is there so a link
// that keeps flapping ends the session rather than looping forever.
constexpr u32 MAX_LINK_RETRIES = 3;

void thread_func(void* user);

auto ResultText(Result rc) -> std::string;
auto IsDbiSessionError(Result rc) -> bool;
void AddSizeSaturated(s64& total, s64 value);
s64 PlanSize(const QueueEntry& entry);

// a queue name's analysis. A microSD bundle from the PC (sd_bundle_rules.hpp) is no package: it
// writes its own size to the microSD, which the PC marks as its target.
Result AnalyzeQueueName(yati::source::Usb* source, const std::string& name, yati::InstallAnalysis& out);
// yati's analysis; Switch 2: also refuses what is not a game update.
Result AnalyzePackage(yati::source::Base* source, const fs::FsPath& path, const std::string& name, yati::InstallAnalysis& out);
// installs an analysed package of the queue. Switch 2: only a game update, by the system itself.
Result InstallPackage(ui::InstallProgress* progress, yati::source::Base* source, const std::string& name, const yati::InstallAnalysis& analysis, const yati::ConfigOverride& override);
s64 QueuePackageSize(const QueueEntry& entry);
bool IsEntryAlreadyInstalled(const QueueEntry& entry);
bool IsBaseMissing(const QueueEntry& entry);
// the newest version of this title id on the console, nullopt when it is not installed
std::optional<u32> ConsoleVersion(u64 id);

// one "label: value" cell of a stats row.
struct StatItem {
    std::string label{};
    std::string value{};
    // value colour; the label is always drawn in the info colour.
    std::optional<NVGcolor> colour{};
};

// draws stat cells left to right, with the label faked bold (over-drawn -- no
// bold font face is loaded) so the labels stand out from the numbers.
void DrawStatRow(NVGcontext* vg, NVGcolor info_col, float x0, float y, float size, const std::vector<StatItem>& items);

// "how long until those bytes are written at that rate". Empty when either
// number cannot answer the question.
auto FormatEta(s64 bytes_left, s64 bps) -> std::string;

} // namespace sphaira::ui::menu::dbi