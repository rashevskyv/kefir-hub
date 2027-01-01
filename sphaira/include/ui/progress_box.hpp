#pragma once

#include "ui/widget.hpp"
#include "ui/install_progress.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/screensaver.hpp"
#include "fs.hpp"
#include <functional>
#include <span>
#include <atomic>
#include <array>

namespace sphaira::ui {

struct ProgressBox;
using ProgressBoxCallback = std::function<Result(ProgressBox*)>;
using ProgressBoxDoneCallback = std::function<void(Result rc)>;
using ProgressBoxCancelCallback = std::function<void()>;

struct ProgressBox final : Widget, InstallProgress {
    ProgressBox(
        int image,
        const std::string& action,
        const std::string& title,
        ProgressBoxCallback callback, ProgressBoxDoneCallback done = [](Result rc){},
        int cpuid = 1, int prio = PRIO_PREEMPTIVE, int stack_size = 1024*128,
        bool cpu_boost = false
    );
    // a relay for a job that takes a ProgressBox but runs inside an install (a package's mod): no thread,
    // never pushed or drawn; progress and cancel go to the install's own view.
    explicit ProgressBox(InstallProgress& sink);
    ~ProgressBox();

    ProgressBox(const ProgressBox&) = delete;
    ProgressBox& operator=(const ProgressBox&) = delete;
    ProgressBox(ProgressBox&&) = delete;
    ProgressBox& operator=(ProgressBox&&) = delete;

    auto Update(Controller* controller, TouchInfo* touch) -> void override;
    auto Draw(NVGcontext* vg, Theme* theme) -> void override;
    auto IsModal() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Dialog; }
    auto BlocksDrawUnder() const -> bool override { return !m_minimized; }

    auto SetActionName(const std::string& action) -> ProgressBox&;
    auto SetTitle(const std::string& title) -> ProgressBox&;
    struct Stats { double seconds; s64 average; s64 max; };
    Stats GetStats() const;
    static auto ShortDuration(double seconds) -> std::string;
    auto NewTransfer(const std::string& transfer) -> ProgressBox&;
    // changes only the transfer label, keeping offset/size/speed. used when one
    // progress bar spans several steps (e.g. a multi-component title move).
    auto SetTransfer(const std::string& transfer) -> ProgressBox&;
    auto ResetTransferProgress() -> ProgressBox&;
    auto UpdateTransfer(s64 offset, s64 size) -> ProgressBox&;

    auto Mute(bool mute) -> ProgressBox& { m_muted = mute; return *this; }

    // hide the transfer speed / ETA readout. used when the progress bar is
    // driven by synthetic units (e.g. WebDAV sync, one budget per file) rather
    // than real bytes, where a "MiB/s" figure derived from those units would be
    // meaningless. the percentage and bar keep working.
    auto SetHideSpeed(bool hide) -> ProgressBox& { m_hide_speed = hide; return *this; }
    // adds a live write-speed plot (grid in MiB/s, line, "Now" readout) above the bar, the way the
    // DBI install view draws it. Makes the box taller; call once before the first transfer.
    auto SetShowGraph(bool show) -> ProgressBox&;
    // a second bar for a job over many items: `done` of `total` items, shown above the item's own bar.
    auto SetAltLine(const std::string& text) -> ProgressBox&;
    // `bytes`: the two numbers are byte counts, shown as "1.5 MiB / 35.0 GiB" and not as a raw "1539835 / 37568966080"
    void SetOverall(s64 done, s64 total, bool bytes = false) { m_overall_done = done; m_overall_total = total; m_overall_is_bytes = bytes; }
    // a job over files of unknown number and size (the PC pushing files over MTP): a line with the running count and the average
    // speed under the bar of the current file
    void SetOverallOpen(s64 files, s64 bytes) {
        m_overall_files = files;
        m_overall_bytes = bytes;
        if (!m_overall_open.exchange(true)) {
            m_overall_start_tick = armGetSystemTick();
        }
    }
    auto NewTransferForce(const std::string& transfer) -> ProgressBox&;
    auto UpdateTransferForce(s64 offset, s64 size) -> ProgressBox&;

    // not const in order to avoid copy by using std::swap
    auto SetImage(int image) -> ProgressBox&;
    auto SetImageData(std::vector<u8>& data) -> ProgressBox&;
    auto SetImageDataConst(std::span<const u8> data) -> ProgressBox&;

    void RequestExit();
    void ShowCancelConfirmation();
    // worker side: while set, a cancel the user confirms is only remembered; it is applied
    // when the flag is cleared. For a step that must not be cut off half-way (writing a save).
    void SetCancelDeferred(bool deferred);
    // B / Stop cancel at once, without "Are you sure?": for waits that lose nothing (text from a phone).
    void SetCancelWithoutConfirm(bool v) { m_cancel_no_confirm = v; }
    auto SetCancelCallback(ProgressBoxCancelCallback cancel_cb) -> ProgressBox& {
        m_cancel_cb = std::move(cancel_cb);
        return *this;
    }
    auto ShouldExit() -> bool;
    auto ShouldExitResult() -> Result;
    // the worker returned: destroying the box now does not wait on it.
    bool IsWorkerDone() const { return m_thread_data.done; }

    // extra events RequestExit signals too, e.g. a usb transfer blocked with no timeout.
    void AddCancelEvent(UEvent* event);
    void RemoveCancelEvent(const UEvent* event);

    // a "detached" box lives outside the widget stack (see App::PushTransfer()):
    // it still runs its worker thread and can be Draw()n, but never receives
    // Update() and thus never blocks input to whatever menu is on screen.
    // it can be minimised into a small corner badge via R3 (see App::Update()).
    void SetDetached(bool detached) { m_detached = detached; }
    // a detached box that gets no Update() this frame (minimised, a dialog or an install page over it):
    // the screensaver ends, since no press could wake it, and the idle time starts again.
    void StopSaver();
    auto IsDetached() const { return m_detached; }
    void ToggleMinimized() override { m_minimized = !m_minimized; }
    auto IsMinimized() const -> bool override { return m_minimized; }
    void SetMinimized(bool min) override { m_minimized = min; }

    // helper functions
    auto CopyFile(fs::Fs* fs_src, fs::Fs* fs_dst, const fs::FsPath& src, const fs::FsPath& dst, bool single_threaded = false) -> Result;
    auto CopyFile(fs::Fs* fs, const fs::FsPath& src, const fs::FsPath& dst, bool single_threaded = false) -> Result;
    auto CopyFile(const fs::FsPath& src, const fs::FsPath& dst, bool single_threaded = false) -> Result;
    void Yield();

    auto GetCpuId() const {
        return m_cpuid;
    }

    auto OnDownloadProgressCallback() {
        return [this](s64 dltotal, s64 dlnow, s64 ultotal, s64 ulnow){
            if (this->ShouldExit()) {
                return false;
            }

            if (dltotal) {
                this->UpdateTransfer(dlnow, dltotal);
            } else {
                this->UpdateTransfer(ulnow, ultotal);
            }

            return true;
        };
    }

    // auto-clear = false
    auto GetCancelEvent() -> UEvent* {
        return m_sink ? m_sink->GetInstallCancelEvent() : &m_uevent;
    }

    Result CheckCancelled() override { return ShouldExitResult(); }
    UEvent* GetInstallCancelEvent() override { return GetCancelEvent(); }
    void SetInstallTitle(const std::string& title) override { SetTitle(title); }
    void SetInstallImage(std::vector<u8>& image) override { SetImageData(image); }
    void SetInstallTransfer(const std::string& transfer) override { NewTransfer(transfer); }
    void UpdateInstallTransfer(s64 offset, s64 size) override { UpdateTransfer(offset, size); }
    void InstallYield() override { Yield(); }
    void OnCompatibilityWarning(const CompatibilityWarning& warning) override;

private:
    void FreeImage();
    void UpdateLayout(bool graph, bool overall);
    void ResetTransferLocked();

public:
    struct ThreadData {
        ProgressBox* pbox{};
        ProgressBoxCallback callback{};
        Result result{};
        // the box pops only after the worker returned: the destructor's join then never blocks the UI
        // thread behind one long fs call (a 37k-file delete held it for minutes, 2026-12-04).
        std::atomic<bool> done{false};
    };

private:
    InstallProgress* m_sink{};
    UEvent m_uevent{};
    mutable Mutex m_mutex{};
    Thread m_thread{};
    bool m_boosted{false}; // this box holds one boost reference
    bool m_thread_started{false}; // set once in the constructor, read in the destructor (main thread)
    std::atomic<bool> m_cancel_deferred{false}; // worker writes, main thread reads
    std::atomic<bool> m_cancel_pending{false};
    std::atomic<bool> m_cancel_no_confirm{false}; // worker may set it, main thread reads
    ThreadData m_thread_data{};
    ProgressBoxDoneCallback m_done{};
    std::vector<UEvent*> m_cancel_events{};
    ProgressBoxCancelCallback m_cancel_cb{};

    // shared data start.
    std::string m_action{};
    std::string m_title{};
    std::string m_alt{}; // a small second line under the title (the alternative web address)
    std::string m_transfer{};
    s64 m_size{};
    s64 m_offset{};
    s64 m_last_offset{};
    s64 m_speed{};
    s64 m_max_speed{};
    std::array<s64, 8> m_speed_samples{};
    // one sample per second, kept for the optional speed plot.
    static constexpr size_t GRAPH_HISTORY = 120;
    std::array<s64, GRAPH_HISTORY> m_graph{};
    size_t m_graph_count{};
    size_t m_graph_index{};
    std::atomic<bool> m_show_graph{false};
    std::atomic<s64> m_overall_done{0};
    std::atomic<s64> m_overall_total{0};
    std::atomic<bool> m_overall_is_bytes{false};
    std::atomic<bool> m_overall_open{false};
    std::atomic<u64> m_overall_start_tick{0};
    std::atomic<s64> m_overall_files{0};
    std::atomic<s64> m_overall_bytes{0};
    // whole-transfer average, refreshed with the samples once a second so the figures do not flicker.
    double m_average{};
    size_t m_speed_sample_count{};
    size_t m_speed_sample_index{};
    TimeStamp m_timestamp{};
    // when the current transfer began: the plot's average speed.
    TimeStamp m_transfer_start{};
    std::vector<u8> m_image_data{};
    int m_image_pending{};
    bool m_is_image_pending{};
    // shared data end.

    ScrollingText m_scroll_action{};
    ScrollingText m_scroll_title{};
    ScrollingText m_scroll_alt{};
    ScrollingText m_scroll_transfer{};

    int m_cpuid{};
    int m_image{};
    bool m_own_image{};
    std::atomic<bool> m_muted{false};
    std::atomic<bool> m_hide_speed{false};
    bool m_detached{false};
    bool m_minimized{false};
    // long jobs (the ones with the speed graph): Minus or the blank timeout starts the screensaver.
    Screensaver m_saver{};
    TimeStamp m_last_input{};
    std::vector<CompatibilityWarning> m_compat_warnings{};
};

// this is a helper function that does many things.
// 1. creates a progress box, pushes that box to app
// 2. creates a thread and passes the pbox and callback to that thread
// 3. that thread calls the callback.

// this allows for blocking processes to run on a seperate thread whilst
// updating the ui with the progress of the operation.
// the callback should poll ShouldExit() whether to keep running

} // namespace sphaira::ui {
