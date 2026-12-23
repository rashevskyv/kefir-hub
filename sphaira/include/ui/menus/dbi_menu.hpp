#pragma once

#include "ui/install_progress.hpp"
#include "ui/list.hpp"
#include "ui/menus/menu_base.hpp"
#include "ui/menus/dbi/package_skip_gate.hpp"
#include "ui/screensaver.hpp"
#include "ui/screensaver_timeout.hpp"
#include "ui/menus/dbi/install_queue_state.hpp"
#include "ui/menus/update_choice.hpp"
#include "yati/source/usb.hpp"
#include "yati/yati.hpp"
#include <array>
#include <functional>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace sphaira::ui::menu::dbi {

enum class State {
    WaitingForUsb,
    WaitingForList,
    Analysing,
    ReviewQueue,
    Installing,
    Summary,
    Cancelled,
    Failed,
};

enum class InstallTarget {
    Auto,
    Sd,
    Nand,
};

struct QueueEntry {
    std::string batch_id{};
    std::string file_name{};
    yati::InstallAnalysis analysis{};
    Result analysis_result{};
    std::optional<Result> install_result{};
    bool selected{true};
    bool installed{};
    bool failed{}; // the last try failed (not cancelled, not skipped), see SettleFailures
    InstallTarget target{InstallTarget::Auto};
    bool install_selected{};
    bool analysis_deferred{};
    // where the queue plan puts this package. planned_sd is recomputed while the
    // queue is being reviewed; install_sd is copied at confirm, and Auto entries
    // are re-picked from live usable space at each package start.
    bool planned_sd{};
    bool install_sd{};
    bool rejected_no_space{};
    s64 source_size{0};
    size_t source_index{0};
    // selected/target changed on the console and not yet sent to the PC: the
    // live queue from the PC must not overwrite them until SendQueuePlan ran.
    bool sync_dirty{};
    // a package the install went past without installing it (failed, skipped,
    // unticked) that the PC has since shown unticked: ticking it again on the PC
    // queues it once more (Retry). Unticked first, so a failed package the PC
    // still shows ticked is not retried in a loop.
    bool retry_armed{};
};

// a local queue entry that is not a package: files of a release (a port, a mod, a save) that
// `run` writes. The name is a bundle name (sd_bundle_rules.hpp, save_bundle_rules.hpp); a save
// bundle gets the user the queue asked for.
struct LocalJob {
    std::string name{};
    s64 size{};
    std::function<Result(InstallProgress*, const AccountUid&)> run{};
};

// how a session-log line is drawn: events are bold, results are coloured.
enum class LogKind {
    Normal,   // plain informational line
    Event,    // start / finish / requested -- drawn bold
    Success,  // installed or skipped-already-present -- green
    Warning,  // cancelled -- amber
    Error,    // failed -- red
};

struct LogEntry {
    std::string text{};
    LogKind kind{LogKind::Normal};
};

// a failure kept for the summary screen. Recorded independently of the rolling
// session log (which is capped and drops old lines) and of whether file logging
// is enabled at all, so the list is always complete when the queue ends.
struct SessionError {
    std::string name{};      // package the failure belongs to
    std::string stage{};     // what was being done, e.g. "Install" / "Analysis"
    Result rc{};
    std::string code_name{}; // symbolic name, empty when the code is unknown
    std::string detail{};    // translated explanation, empty when there is none
};

// totals for the run, shown on the summary panel once the queue ends.
struct SessionStats {
    size_t installed{};
    size_t skipped{};
    size_t failed{};
    s64 read_bytes{};   // pulled from the source (over usb / off disk)
    s64 write_bytes{};  // committed to storage after decompression
    s64 sd_bytes{};
    s64 nand_bytes{};
    u64 elapsed_ns{};
};

} // namespace sphaira::ui::menu::dbi

namespace sphaira::ui::menu::stream {
struct Stream;
}

namespace sphaira::ui::menu::dbi {

struct InstallSession : MenuBase, InstallProgress {
    InstallSession(const std::string& title, u32 flags, TransportOrigin origin = TransportOrigin::Dbi);
    virtual ~InstallSession();

    auto GetShortTitle() const -> const char* override { return "Install"; }
    auto WantsChrome() const -> bool override { return !m_screensaver.OwnsScreen() && !m_minimized; }
    auto BlocksDrawUnder() const -> bool override { return !m_minimized; }
    auto IsMinimized() const -> bool override { return m_minimized; }
    void ToggleMinimized() override;
    void SetMinimized(bool min) override;

    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;

    Result CheckCancelled() override;
    UEvent* GetInstallCancelEvent() override { return &m_cancel_event; }
    void SetInstallTitle(const std::string& title) override;
    void SetInstallImage(std::vector<u8>&) override {}
    void SetInstallTransfer(const std::string& transfer) override;
    void UpdateInstallTransfer(s64 offset, s64 size) override;
    void UpdateInstallReadWrite(s64 read_offset, s64 write_offset) override;
    void InstallYield() override;
    bool PromptReinstall(const std::string& title_name) override;
    bool PromptDowngrade(const std::string& title_name, u32 installed, u32 incoming) override;
    // "Already installed. Reinstall?" via AskOrDefer; one answer per package.
    bool Ask(const std::string& title_name, const std::string& question);
    // A queue does not wait: in its first pass the question is noted for the Resolve page and
    // the file goes to the end. Stream: a box for 10 s. nullopt = no answer (noted or expired).
    std::optional<bool> AskOrDefer(const std::string& question, PendingInstall pending);
    // after the first pass: the Resolve page for the noted questions; waits for its button.
    void ResolvePending();
    // before queue entry i starts: false = skipped (logged), nullopt = moved to the end of the queue.
    std::optional<bool> CheckQueuedUpdate(size_t i, bool final_pass);
    // An update or DLC whose base game is not installed waits for the end of the queue (base games go
    // first), then the user is asked once whether to install those at all. Same result as above.
    std::optional<bool> CheckNoBase(size_t i, bool final_pass);
    void OnInstallSkipped() override;
    void OnCompatibilityWarning(const CompatibilityWarning& warning) override;
    void SetInstallTarget(bool to_sd) override;

    void EnqueueFile(const std::string& name, s64 size = 0, bool to_sd = true, const std::string& batch_id = "");
    bool HasQueuedFile(const std::string& name) const;
    bool HasQueuedItem(const std::string& batch_id, const std::string& name) const;
    const std::vector<QueueEntry>& GetQueue() const { return m_queue; }
    void SetCurrentPackageIndex(size_t index);
    void SetCurrentPackageByName(const std::string& name);
    void SetCurrentPackage(const std::string& batch_id, const std::string& name, s64 size = 0, bool to_sd = true);
    void SetCurrentPackageTarget(bool to_sd);
    void RecordCurrentPackageResult(Result rc, bool cancelled = false, bool user_skipped = false);
    void MarkPackageComplete(size_t index, Result rc, bool user_skipped = false);
    void TransitionToSummary(bool failed = false);
    bool AllPackagesTerminal() const;

    auto GetTransportOrigin() const -> TransportOrigin { return m_origin; }
    auto GetOrigin() const -> TransportOrigin { return m_origin; }
    size_t GetQueueSize() const { return m_queue.size(); }
    size_t GetCurrentPackageIndex() const { return m_current_package; }
    auto GetState() const -> State { return m_state.load(); }
    void SetState(State state);

    bool IsCancelRequested() const { return m_cancel_requested.load(); }
    bool IsSkipRequested() const { return m_skip_requested.load(); }
    void ResetSkipRequest() { m_skip_requested = false; }
    bool ShouldExit() const { return m_should_exit.load(); }
    void RequestExit() { m_should_exit = true; }

    void SetStream(std::shared_ptr<stream::Stream> s) { m_stream = s; }
    auto GetStream() const { return m_stream; }

    virtual void CancelSession();
    // true when the skip was accepted for the package that is installing now (Menu decides, see PackageSkipGate)
    virtual bool SkipCurrentPackage(size_t expected_package) { (void)expected_package; return false; }
    virtual void UpdateActions();

    void AddLog(const std::string& text, LogKind kind = LogKind::Normal);
    void AddError(const std::string& name, const std::string& stage, Result rc);
    void BeginSessionStats();
    void ToggleErrorView();
    void RecordPackageResult(size_t index, Result rc, bool cancelled, bool user_skipped, bool to_sd, s64 read_delta, s64 write_delta);
    void RecordPackageResultLocked(size_t index, Result rc, bool cancelled, bool user_skipped, bool to_sd, s64 read_delta, s64 write_delta);

    auto AvgWriteBps() const -> s64;
    auto OverallDone() const -> s64;
    // the whole queue by bytes (caller holds m_mutex): the one number the transfer page, the mini badge and the
    // screensaver all show. nullopt when the batch has no known total (a stream, or nothing planned yet)
    auto OverallRatio() const -> std::optional<double>;
    auto ComputeSaverInfo() -> SaverInfo;

    void DrawSummaryPanel(NVGcontext* vg, Theme* theme, const Vec4& area);
    void DrawBottomList(NVGcontext* vg, Theme* theme);
    void DrawInstalling(NVGcontext* vg, Theme* theme);
    void DrawMiniBadge(NVGcontext* vg, Theme* theme);

    static auto TargetName(InstallTarget target) -> std::string;
    static auto FormatDuration(u64 ns) -> std::string;

protected:
    TransportOrigin m_origin{TransportOrigin::Dbi};
    std::atomic<State> m_state{State::Installing};
    std::atomic_bool m_cancel_requested{false};
    std::atomic_bool m_skip_requested{false};
    std::atomic_bool m_actions_dirty{true};
    std::atomic_bool m_should_exit{false};
    bool m_minimized{false};

    Mutex m_mutex{};
    UEvent m_cancel_event{};

    SessionStats m_stats{};
    std::vector<SessionError> m_errors{};
    std::unique_ptr<List> m_log_list{};
    std::unique_ptr<List> m_error_list{};
    bool m_show_errors{false};
    s64 m_error_index{0};
    s64 m_log_index{0};
    s64 m_log_last_seen_size{0};
    TimeStamp m_session_timestamp{};
    std::optional<TimeStamp> m_summary_grace_timestamp{};
    std::atomic<s64> m_peak_write_bps{0};

    std::vector<QueueEntry> m_queue{};
    std::vector<LogEntry> m_log{};
    bool m_session_failed{false};
    std::string m_fail_reason{};
    std::string m_current_title{};
    ScrollingText m_scroll_install_title{}; // a long game title scrolls beside the fixed numbers
    std::string m_current_transfer{};
    s64 m_progress_offset{0};
    s64 m_progress_size{0};
    s64 m_progress_last_offset{0};
    s64 m_progress_speed{0};
    std::array<s64, 8> m_progress_speed_samples{};
    size_t m_progress_speed_sample_count{0};
    size_t m_progress_speed_sample_index{0};
    TimeStamp m_progress_timestamp{};
    size_t m_current_package{0};
    PackageSkipGate m_skip_gate{};

    static constexpr size_t SPEED_HISTORY = 96;
    std::atomic<s64> m_total_read{0};
    std::atomic<s64> m_total_write{0};
    s64 m_last_file_read{0};
    s64 m_last_file_write{0};
    s64 m_graph_last_read{0};
    s64 m_graph_last_write{0};
    std::array<s64, SPEED_HISTORY> m_read_history{};
    std::array<s64, SPEED_HISTORY> m_write_history{};
    size_t m_history_index{0};
    size_t m_history_count{0};
    TimeStamp m_graph_timestamp{};

    struct PromptData {
        std::string title;
        std::string question;
        std::atomic<int> choice{-1}; // -1 new, -2 shown, 0 No, 1 Yes
        std::atomic<bool> expired{};  // nobody waits for it any more: the UI closes the box
        Widget* box{};                // the shown box, touched only on the UI thread
    };
    std::shared_ptr<PromptData> m_prompt_data{};
    // UI thread: shows a posted question box, or the Resolve page.
    void ShowPrompts(const std::shared_ptr<PromptData>& prompt, const std::shared_ptr<ResolveData>& resolve);
    std::optional<bool> m_current_file_reinstall_choice{};
    bool m_current_file_skipped{false};

    // the user a save bundle writes to (save_bundle_rules.hpp NextPickStep): asked once per
    // session in a list the UI thread shows, while the queue goes on.
    struct AccountPick {
        std::vector<AccountUid> uids;
        std::vector<std::string> names;
        std::atomic<int> choice{-1};
    };
    std::shared_ptr<AccountPick> m_account_pick{}; // guarded by m_mutex
    AccountUid m_save_uid{};                        // worker thread only
    // a save bundle: true = write it now, false = skip it, nullopt = after the queue.
    std::optional<bool> CheckSaveBundle(const std::string& name, bool final_pass);
    void ShowAccountPick(const std::shared_ptr<AccountPick>& pick); // UI thread

    // how AskOrDefer treats a question (update_choice.hpp).
    AskMode m_ask_mode{AskMode::Stream};
    // questions the first pass did not wait for, and their answers from the Resolve page (worker thread only).
    std::vector<PendingInstall> m_pending{};
    std::unordered_map<size_t, bool> m_resolved{};
    // the answer to "install updates and DLC without a base game"; nullopt until asked.
    std::optional<bool> m_nobase_install{};
    std::shared_ptr<ResolveData> m_resolve_data{}; // the open Resolve page, guarded by m_mutex
    // the update version the user chose for a game, by title id (worker thread only).
    std::unordered_map<u64, u32> m_update_picks{};
    int m_current_update_count{};      // ticked updates of this game in the queue, 0 unknown
    bool m_current_update_picked{};    // the user chose this update in the queue
    bool m_current_file_deferred{};    // a question was noted: install the file after the Resolve page

    s64 m_plan_total_bytes{0};
    s64 m_plan_done_bytes{0};
    s64 m_package_write_start{0};

    Screensaver m_screensaver{};
    SaverInfo m_cached_saver_info{};
    InactivityTracker m_inactivity_tracker{};
    TimeStamp m_inactivity_timestamp{};

    std::vector<CompatibilityWarning> m_compat_warnings{};
    std::vector<CompatibilityWarning> m_pending_warning_popups{};

    std::shared_ptr<stream::Stream> m_stream{};
};

struct Menu final : InstallSession {
    Menu(u32 flags);
    // a link the usb probe already opened, with the host's first file list.
    Menu(u32 flags, std::unique_ptr<yati::source::Usb> source, std::vector<std::string> names);
    Menu(u32 flags, fs::Fs* fs, std::vector<fs::FsPath> paths, std::vector<s64> source_sizes = {}, bool defer_analysis = false,
         std::vector<LocalJob> jobs = {});
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "DBI"; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void ThreadFunction();
    void LocalThreadFunction();
    Result ReestablishUsbLink();

    void CancelSession() override;
    bool SkipCurrentPackage(size_t expected_package) override;
    void UpdateActions() override;

private:
    void StartInstall();
    void ContinueStartInstall();
    void ConfirmInstallPlan();
    void RecomputePlan(bool force_refresh = false);
    // "already installed" mode in force: the PC's when it sent one, else the
    // console's (global or session). 0 reinstall, 1 skip, 2 prompt.
    long SkipMode() const;
    // installed and not going to be reinstalled: the plan books no space for it.
    bool TakesNoSpace(const QueueEntry& entry) const;
    bool RefreshAutoInstallTarget(size_t index);
    // false: the rest of this game (base, update, DLC from file i on, unpacked size) does not fit
    // the free space, so none of it is started; the queue goes on with the next game.
    bool CheckGroupFits(size_t i);
    void AnalyzeDeferredOf(size_t i);
    // the install order keys of the queue (game + rank), for DeferQueue
    std::vector<GroupKey> GroupKeys();
    std::unordered_set<uint64_t> m_group_no_space; // games that did not fit this session
    bool ApplyLiveQueue(const std::vector<yati::source::Usb::LiveQueueItem>& items, size_t active_index = 0, bool is_installing = false);
    bool ApplyLiveSelection(const std::unordered_map<std::string, bool>& selections, const std::unordered_map<std::string, int>& targets = {});
    void SetIndex(s64 index);
    void CycleSelectedTarget();
    void DisplayQueueOptions(bool left_side = false);
    void SortQueue();
    // usb thread: sends the queue plan to the PC when it differs from the last
    // one sent (selection, targets, where Auto packages go, install sizes).
    void SendQueuePlanIfChanged();

    u32 m_last_acked_revision{0};
    // tick of the last plan sent to the PC: its next replies may still carry the old selection (see ApplyLiveQueue)
    std::atomic<u64> m_plan_sent_tick{0};
    std::string m_sent_plan_digest{};

    std::unique_ptr<yati::source::Usb> m_usb_source{};
    std::atomic_bool m_usb_session_finished{false};
    // file list the probe received; the first loop uses it instead of waiting.
    std::vector<std::string> m_handover_names{};
    fs::Fs* m_local_fs{};
    std::vector<fs::FsPath> m_local_paths{};
    std::vector<s64> m_local_source_sizes{};
    std::vector<LocalJob> m_local_jobs{}; // queued after the packages
    bool m_defer_local_analysis{};
    std::unique_ptr<List> m_list{};
    bool m_was_mtp_enabled{};
    s64 m_index{};

    Thread m_thread{};
    bool m_thread_created{};
    std::atomic_bool m_install_requested{};

    TimeStamp m_usb_poll_ts{};
    char m_usb_link_buf[128]{};

    long m_session_skip_if_already_installed{1};
    long m_session_install_location{4};
    long m_session_reserve_mb{500};
    long m_session_reserve_sd_mb{500};
    long m_session_sort_type{0};
    long m_session_sort_order{0};
};

} // namespace sphaira::ui::menu::dbi
