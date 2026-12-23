#if ENABLE_NETWORK_INSTALL

#include "ui/menus/dbi/dbi_internal.hpp"
#include "ui/menus/install_plan.hpp"
#include "ui/menus/update_choice.hpp"
#include "path_util.hpp"
#include "app.hpp"
#include "orphan_content.hpp"
#include "defines.hpp"
#include "fs.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/error_box.hpp"
#include "ui/nvg_util.hpp"
#include "ui/option_box.hpp"
#include "ui/sidebar.hpp"
#include "swkbd.hpp"
#include "usb/usbds.hpp"
#include "utils/devoptab_curl_thread.hpp"
#include "utils/utils.hpp"
#include "yati/source/file.hpp"
#include <usbhsfs.h>

#include "title_info.hpp"
#include "version_compare.hpp"
#include "ui/menus/settings/settings_fs_utils.hpp"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <ranges>

#include "ui/menus/install_stream_menu_base.hpp"
#include "haze_helper.hpp"

namespace sphaira::ui::menu::dbi {
void InstallSession::CancelSession() {
    m_cancel_requested = true;
    ueventSignal(&m_cancel_event);
    if (m_stream) {
        m_stream->Disable();
    }
    if (m_origin == TransportOrigin::Mtp) {
        sphaira::haze::CancelTransfer();
    }
    m_should_exit = true;
    SetPop();
}

void Menu::CancelSession() {
    InstallSession::CancelSession();
    if (m_local_fs && !m_local_fs->IsNative()) {
        devoptab::common::CancelActiveCurlTransfers();
    }
    const auto state = m_state.load();
    if (state == State::WaitingForUsb || state == State::WaitingForList || state == State::Analysing || state == State::Installing) {
        if (m_usb_source) m_usb_source->SignalCancel();
    }
}

bool Menu::SkipCurrentPackage(size_t expected_package) {
    {
        SCOPED_MUTEX(&m_mutex);
        if (m_state.load() != State::Installing || !m_skip_gate.Accept(expected_package)) {
            return false;
        }
        m_skip_requested = true;
        if (m_usb_source) m_usb_source->SignalCancel();
        ueventSignal(&m_cancel_event);
        if (m_stream) m_stream->Disable();
        if (m_local_fs && !m_local_fs->IsNative()) {
            devoptab::common::CancelActiveCurlTransfers();
        }
    }
    return true;
}

void InstallSession::ToggleMinimized() {
    m_minimized = !m_minimized;
    m_actions_dirty = true;
}

void InstallSession::SetMinimized(bool min) {
    m_minimized = min;
    m_actions_dirty = true;
}

void InstallSession::SetState(State state) {
    if (state == State::Installing) {
        // a new file after the summary: back to the log, no button closes the error list now.
        SCOPED_MUTEX(&m_mutex);
        m_show_errors = false;
    }
    m_state = state;
    m_actions_dirty = true;
}

void InstallSession::SetInstallTarget(bool to_sd) {
    SCOPED_MUTEX(&m_mutex);
    if (m_current_package < m_queue.size()) {
        m_queue[m_current_package].install_sd = to_sd;
        m_queue[m_current_package].planned_sd = to_sd;
        m_queue[m_current_package].target = to_sd ? InstallTarget::Sd : InstallTarget::Nand;
    }
}

void InstallSession::SetCurrentPackageTarget(bool to_sd) {
    SetInstallTarget(to_sd);
}

void InstallSession::EnqueueFile(const std::string& name, s64 size, bool to_sd, const std::string& batch_id) {
    SCOPED_MUTEX(&m_mutex);
    if (FindQueueIndex(m_queue, batch_id, name) != QueueIndexNotFound) return;
    QueueEntry entry{};
    entry.batch_id = batch_id;
    entry.file_name = name;
    entry.source_size = size;
    entry.source_index = m_queue.size();
    entry.selected = true;
    entry.install_selected = true;
    entry.target = to_sd ? InstallTarget::Sd : InstallTarget::Nand;
    entry.analysis.source_size = size;
    entry.analysis.install_size = 0;
    entry.analysis_deferred = true;
    entry.planned_sd = to_sd;
    entry.install_sd = to_sd;
    AddSizeSaturated(m_plan_total_bytes, PlanSize(entry));
    m_queue.push_back(std::move(entry));
    m_actions_dirty = true;
}

bool InstallSession::HasQueuedFile(const std::string& name) const {
    auto* mut = const_cast<Mutex*>(&m_mutex);
    SCOPED_MUTEX(mut);
    return FindQueueIndex(m_queue, "", name) != QueueIndexNotFound;
}

bool InstallSession::HasQueuedItem(const std::string& batch_id, const std::string& name) const {
    auto* mut = const_cast<Mutex*>(&m_mutex);
    SCOPED_MUTEX(mut);
    return FindQueueIndex(m_queue, batch_id, name) != QueueIndexNotFound;
}

void InstallSession::SetCurrentPackageIndex(size_t index) {
    SCOPED_MUTEX(&m_mutex);
    if (index < m_queue.size()) {
        m_current_package = index;
        m_current_title = m_queue[index].file_name;
        m_package_write_start = m_total_write.load();
    }
}

void InstallSession::SetCurrentPackage(const std::string& batch_id, const std::string& name, s64 size, bool to_sd) {
    SCOPED_MUTEX(&m_mutex);
    const auto index = FindQueueIndex(m_queue, batch_id, name);
    if (index != QueueIndexNotFound) {
        m_current_package = index;
        m_current_title = m_queue[index].file_name;
        // stream files come one by one: the last file's Reinstall answer must not carry over.
        m_current_file_reinstall_choice = std::nullopt;
        m_queue[index].install_sd = to_sd;
        m_queue[index].planned_sd = to_sd;
        m_queue[index].target = to_sd ? InstallTarget::Sd : InstallTarget::Nand;
        m_package_write_start = m_total_write.load();
        m_actions_dirty = true;
        return;
    }
    QueueEntry entry{};
    entry.batch_id = batch_id;
    entry.file_name = name;
    entry.source_size = size;
    entry.source_index = m_queue.size();
    entry.selected = true;
    entry.install_selected = true;
    entry.target = to_sd ? InstallTarget::Sd : InstallTarget::Nand;
    entry.analysis.source_size = size;
    entry.analysis.install_size = 0;
    entry.analysis_deferred = true;
    entry.planned_sd = to_sd;
    entry.install_sd = to_sd;
    AddSizeSaturated(m_plan_total_bytes, PlanSize(entry));
    m_queue.push_back(std::move(entry));
    m_current_package = m_queue.size() - 1;
    m_current_title = name;
    m_current_file_reinstall_choice = std::nullopt;
    m_package_write_start = m_total_write.load();
    m_actions_dirty = true;
}

void InstallSession::SetCurrentPackageByName(const std::string& name) {
    SetCurrentPackage("", name);
}

void InstallSession::RecordCurrentPackageResult(Result rc, bool cancelled, bool user_skipped) {
    SCOPED_MUTEX(&m_mutex);
    if (m_current_package < m_queue.size()) {
        bool to_sd = m_queue[m_current_package].install_sd;
        s64 write_delta = m_total_write.load() - m_package_write_start;
        if (write_delta < 0) write_delta = 0;
        RecordPackageResultLocked(m_current_package, rc, cancelled, user_skipped, to_sd, write_delta, write_delta);
    }
}

void InstallSession::MarkPackageComplete(size_t index, Result rc, bool user_skipped) {
    const bool cancelled = m_cancel_requested;
    std::string name;
    {
        SCOPED_MUTEX(&m_mutex);
        if (index >= m_queue.size()) return;
        name = m_queue[index].file_name;
        bool to_sd = m_queue[index].install_sd;
        s64 write_delta = m_total_write.load() - m_package_write_start;
        if (write_delta < 0) write_delta = 0;
        RecordPackageResultLocked(index, rc, cancelled, user_skipped, to_sd, write_delta, write_delta);
    }
    if (R_FAILED(rc) && !cancelled && !user_skipped) AddError(name, "Install"_i18n, rc);
}

bool InstallSession::AllPackagesTerminal() const {
    auto* mut = const_cast<Mutex*>(&m_mutex);
    SCOPED_MUTEX(mut);
    return AllQueueEntriesTerminal(m_queue);
}

void InstallSession::TransitionToSummary(bool failed) {
    orphan_content::SetInstallRunning(false);
    {
        SCOPED_MUTEX(&m_mutex);
        if (m_state == State::Cancelled) {
            return;
        }
        if (m_state == State::Failed && !failed) {
            return;
        }
        // a failed package does not make a failed session: the summary offers its error list.
        m_session_failed = failed || (m_state == State::Failed);
        if (m_session_timestamp.GetNs() == 0) {
            m_session_timestamp.Update();
        }
        m_stats.elapsed_ns = m_session_timestamp.GetNs();
        m_state = m_session_failed ? State::Failed : State::Summary;
    }
    m_actions_dirty = true;
}

auto InstallSession::TargetName(InstallTarget target) -> std::string {
    if (target == InstallTarget::Sd) return "microSD"_i18n;
    if (target == InstallTarget::Nand) return "System memory"_i18n;
    return "Auto"_i18n;
}

void InstallSession::ToggleErrorView() {
    {
        SCOPED_MUTEX(&m_mutex);
        if (m_errors.empty()) {
            return;
        }
        m_show_errors = !m_show_errors;
        m_error_index = 0;
        m_error_list->SetYoff(0.f);
        // the log view follows its tail; make it re-snap when it comes back.
        m_log_last_seen_size = 0;
    }
    m_actions_dirty = true;
}

void InstallSession::BeginSessionStats() {
    orphan_content::SetInstallRunning(true); // no "update without base" question while packages are still going in
    m_update_picks.clear();
    m_nobase_install.reset();
    m_pending.clear();
    m_resolved.clear();
    SCOPED_MUTEX(&m_mutex);
    m_stats = {};
    for (auto& entry : m_queue) entry.failed = false; // the queue stays for the next run, its failures do not
    m_errors.clear();
    m_error_index = 0;
    m_show_errors = false;
    m_peak_write_bps = 0;
    m_compat_warnings.clear();
    m_pending_warning_popups.clear();
    m_session_timestamp.Update();
}

void InstallSession::RecordPackageResultLocked(size_t index, Result rc, bool cancelled, bool user_skipped, bool to_sd, s64 read_delta, s64 write_delta) {
    if (index >= m_queue.size()) return;
    m_queue[index].install_result = rc;
    m_queue[index].installed = !user_skipped && R_SUCCEEDED(rc);
    m_stats.read_bytes += std::max<s64>(0, read_delta);
    m_stats.write_bytes += std::max<s64>(0, write_delta);
    // the package is off the queue either way; book its whole planned size so
    // the overall bar advances even when it was skipped or failed.
    AddSizeSaturated(m_plan_done_bytes, PlanSize(m_queue[index]));
    m_package_write_start = m_total_write.load();

    if (user_skipped) {
        m_stats.skipped++;
    } else if (R_SUCCEEDED(rc)) {
        m_queue[index].selected = false; // uncheck a package that went through
        if (m_current_file_skipped) {
            m_stats.skipped++;
        } else {
            m_stats.installed++;
        }
        // where the payload actually landed, for the summary breakdown.
        (to_sd ? m_stats.sd_bytes : m_stats.nand_bytes) += std::max<s64>(0, write_delta);
        m_stats.failed = SettleFailures(m_queue, m_errors, index, false);
        m_error_index = 0;
    } else if (!cancelled) {
        m_stats.failed = SettleFailures(m_queue, m_errors, index, true);
    }
}

void InstallSession::RecordPackageResult(size_t index, Result rc, bool cancelled, bool user_skipped, bool to_sd, s64 read_delta, s64 write_delta) {
    SCOPED_MUTEX(&m_mutex);
    RecordPackageResultLocked(index, rc, cancelled, user_skipped, to_sd, read_delta, write_delta);
}

void InstallSession::AddError(const std::string& name, const std::string& stage, Result rc) {
    SessionError error{};
    error.name = name;
    error.stage = stage;
    error.rc = rc;
    if (const auto code_name = GetResultCodeName(rc)) {
        error.code_name = code_name;
    }
    error.detail = GetResultDescription(rc);

    // written unconditionally: the user may have file logging switched off, and
    // a failed queue is exactly when the trace is needed afterwards.
    log_write_error("install queue: %s failed for \"%s\" -- %s%s%s",
        stage.c_str(), name.c_str(), ResultText(rc).c_str(),
        error.code_name.empty() ? "" : " ", error.code_name.c_str());

    SCOPED_MUTEX(&m_mutex);
    m_errors.emplace_back(std::move(error));
    m_actions_dirty = true; // the summary may be up already: it needs its Y button
}

auto InstallSession::FormatDuration(u64 ns) -> std::string {
    const auto total = ns / 1000000000ULL;
    char buf[32]{};
    if (total >= 3600) {
        std::snprintf(buf, sizeof(buf), "%lluh %llum %llus", total / 3600, total % 3600 / 60, total % 60);
    } else if (total >= 60) {
        std::snprintf(buf, sizeof(buf), "%llum %llus", total / 60, total % 60);
    } else {
        std::snprintf(buf, sizeof(buf), "%llus", total);
    }
    return buf;
}

void InstallSession::AddLog(const std::string& text, LogKind kind) {
    SCOPED_MUTEX(&m_mutex);
    const bool follow_tail = m_log.empty() || m_log_index >= static_cast<s64>(m_log.size()) - 1;
    if (m_log.size() == MAX_LOG_LINES) {
        m_log.erase(m_log.begin());
        if (!follow_tail && m_log_index > 0) m_log_index--;
    }
    m_log.emplace_back(LogEntry{text, kind});
    if (follow_tail) m_log_index = m_log.size() - 1;
}

void InstallSession::OnInstallSkipped() {
    // yati reached a title that is already installed and skipped it. Flag the
    // current queue item so it is logged as skipped rather than installed.
    m_current_file_skipped = true;
}

Result InstallSession::CheckCancelled() {
    R_UNLESS(!m_cancel_requested && !m_skip_requested && !GetToken().stop_requested(), Result_TransferCancelled);
    R_SUCCEED();
}

void InstallSession::SetInstallTitle(const std::string& title) {
    SCOPED_MUTEX(&m_mutex);
    m_current_title = title;
}

void InstallSession::SetInstallTransfer(const std::string& transfer) {
    SCOPED_MUTEX(&m_mutex);
    m_current_transfer = transfer;
    m_progress_offset = 0;
    m_progress_size = 0;
    m_progress_last_offset = 0;
    m_progress_speed = 0;
    m_progress_speed_samples.fill(0);
    m_progress_speed_sample_count = 0;
    m_progress_speed_sample_index = 0;
    m_progress_timestamp.Update();
}

void InstallSession::UpdateInstallTransfer(s64 offset, s64 size) {
    SCOPED_MUTEX(&m_mutex);
    m_progress_offset = offset;
    m_progress_size = size;
}

void InstallSession::UpdateInstallReadWrite(s64 read_offset, s64 write_offset) {
    // offsets reset for every nca; fold them into monotonic totals.
    auto delta_read = read_offset - m_last_file_read;
    if (delta_read < 0) {
        delta_read = read_offset;
    }
    auto delta_write = write_offset - m_last_file_write;
    if (delta_write < 0) {
        delta_write = write_offset;
    }
    m_last_file_read = read_offset;
    m_last_file_write = write_offset;
    m_total_read += delta_read;
    m_total_write += delta_write;
}

void InstallSession::InstallYield() {
    svcSleepThread(1e+6);
}

bool InstallSession::PromptReinstall(const std::string& title_name) {
    return Ask(title_name, "Already installed. Reinstall?"_i18n);
}

bool InstallSession::PromptDowngrade(const std::string& title_name, u32 installed, u32 incoming) {
    const auto step = OlderThanConsoleStep(UpdateChoiceOption().Get(), m_current_update_count, m_current_update_picked);
    if (step == UpdateStep::Install) return true;
    if (step == UpdateStep::Skip) {
        AddLog("Skipped: "_i18n + title_name + " — " + "a newer update is on the console"_i18n, LogKind::Success);
        return false;
    }
    // patch versions are major << 16; the release names them v2, v4
    char text[512];
    std::snprintf(text, sizeof(text), "This update (v%u) is older than the one on the console (v%u). Install it? The game goes back to v%u. Some mods need an older update."_i18n.c_str(),
        incoming >> 16, installed >> 16, incoming >> 16);
    PendingInstall pending{};
    pending.kind = PendingKind::Older;
    pending.version = incoming;
    pending.console = installed;
    {
        SCOPED_MUTEX(&m_mutex);
        if (m_current_package < m_queue.size()) pending.id = ParseNameTitle(m_queue[m_current_package].file_name).id;
    }
    const auto answer = AskOrDefer(text, pending);
    if (!answer && m_ask_mode == AskMode::Stream) {
        AddLog("No answer: kept the newer update on the console"_i18n, LogKind::Warning);
    }
    return answer.value_or(false);
}

option::OptionLong& UpdateChoiceOption() {
    static option::OptionLong opt{App::INI_SECTION, "multi_update_choice", UpdateChoice_Newest};
    return opt;
}

std::optional<bool> InstallSession::AskOrDefer(const std::string& question, PendingInstall pending) {
    std::string title, file_name;
    {
        SCOPED_MUTEX(&m_mutex);
        title = m_current_title; // yati renames it to the game
        pending.file = m_current_package;
        if (m_current_package < m_queue.size()) file_name = m_queue[m_current_package].file_name;
    }
    if (m_ask_mode != AskMode::Stream) {
        if (const auto it = m_resolved.find(pending.file); it != m_resolved.end()) return it->second;
    }
    if (m_ask_mode == AskMode::Defer) {
        pending.game = title.empty() || title == file_name ? GameName(file_name) : title;
        const bool noted = std::any_of(m_pending.begin(), m_pending.end(), [&](const auto& p) { return p.file == pending.file; });
        if (!noted) m_pending.push_back(std::move(pending));
        m_current_file_deferred = true;
        return std::nullopt;
    }

    // Stream: 10 s, the data cannot wait. Wait: a question the Resolve page did not cover.
    auto data = std::make_shared<PromptData>();
    data->title = title;
    data->question = question;
    {
        SCOPED_MUTEX(&m_mutex);
        m_prompt_data = data;
    }
    const auto start = armTicksToNs(armGetSystemTick());
    for (;;) {
        const bool interrupted = m_cancel_requested || m_skip_requested || GetToken().stop_requested();
        switch (UpdateAskStep(m_ask_mode, data->choice, interrupted, armTicksToNs(armGetSystemTick()) - start)) {
            case AskEnd::Waiting:
                svcSleepThread(10'000'000ULL); // 10ms
                continue;
            case AskEnd::Answered:
                return data->choice == 1;
            case AskEnd::Expire:
                data->expired = true;
                return std::nullopt;
        }
    }
}

void InstallSession::ResolvePending() {
    if (m_pending.empty()) return;
    auto data = std::make_shared<ResolveData>();
    data->rows = BuildResolveRows(m_pending);
    m_pending.clear();
    AddLog("Queue done. Choose what to do with the skipped files."_i18n, LogKind::Event);
    {
        SCOPED_MUTEX(&m_mutex);
        m_resolve_data = data;
    }
    while (!data->done && !m_cancel_requested && !GetToken().stop_requested()) {
        svcSleepThread(10'000'000ULL); // 10ms
    }
    data->done = true; // cancelled: the page closes
    {
        SCOPED_MUTEX(&m_mutex);
        m_resolve_data = nullptr;
    }
    m_resolved = ResolveAnswers(data->rows);
}

bool InstallSession::Ask(const std::string& title_name, const std::string& question) {
    {
        SCOPED_MUTEX(&m_mutex);
        if (m_current_file_reinstall_choice.has_value()) {
            return *m_current_file_reinstall_choice;
        }
    }
    PendingInstall pending{};
    pending.kind = PendingKind::Reinstall;
    {
        SCOPED_MUTEX(&m_mutex);
        if (m_current_title.empty()) m_current_title = title_name;
        if (m_current_package < m_queue.size()) {
            const auto t = ParseNameTitle(m_queue[m_current_package].file_name);
            pending.id = t.id;
            pending.version = t.version;
            pending.console = t.version;
        }
    }
    const auto answer = AskOrDefer(question, pending);
    if (answer) {
        SCOPED_MUTEX(&m_mutex);
        m_current_file_reinstall_choice = *answer;
    }
    return answer.value_or(false);
}

void InstallSession::OnCompatibilityWarning(const CompatibilityWarning& warning) {
    SCOPED_MUTEX(&m_mutex);
    auto w = warning;
    if (w.title_name.empty() && !m_current_title.empty()) {
        w.title_name = m_current_title;
    }
    for (auto& existing : m_compat_warnings) {
        // one firmware and one dlc warning per game, each keeping the highest demand
        if (existing.title_id == w.title_id && !existing.required_game == !w.required_game) {
            if (existing.required_game < w.required_game || version::IsLower(existing.required_hos, w.required_hos)) {
                existing = w;
                for (auto& pending : m_pending_warning_popups) {
                    if (pending.title_id == w.title_id && !pending.required_game == !w.required_game) {
                        pending = w;
                    }
                }
            }
            return;
        }
    }
    m_compat_warnings.push_back(w);
    m_pending_warning_popups.push_back(w);
}
} // namespace sphaira::ui::menu::dbi

#endif
