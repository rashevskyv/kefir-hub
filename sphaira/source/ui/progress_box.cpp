#include "ui/progress_box.hpp"
#include "ui/option_box.hpp"
#include "ui/nvg_util.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "log.hpp"
#include "threaded_file_transfer.hpp"
#include "i18n.hpp"
#include "version_compare.hpp"
#include <cerrno>
#include <cstring>
#include <cmath>
#include <algorithm>

namespace sphaira::ui {
namespace {

void threadFunc(void* arg) {
    auto d = static_cast<ProgressBox::ThreadData*>(arg);
    d->result = d->callback(d->pbox);
    d->done = true;
    d->pbox->RequestExit();
}

} // namespace

ProgressBox::ProgressBox(int image, const std::string& action, const std::string& title, ProgressBoxCallback callback, ProgressBoxDoneCallback done, int cpuid, int prio, int stack_size, bool cpu_boost) {
    App::SetProgressActive(true);
    // the console must not lock or sleep while any job runs (MTP, copies, downloads), whatever the system setting says.
    App::SetAutoSleepDisabled(true);
    // off by default: FastLoad clocks the GPU to 76.8 MHz and the main thread then stood 30 s+ in
    // nvgEndFrame (frozen UI, B and HOME dead) during storage-bound jobs: copies, extracts, the
    // /_install/ bundles, ncm moves. cpu-bound work boosts itself (yati installs, game compression).
    if (cpu_boost && App::GetApp()->m_progress_boost_mode.Get()) {
        m_boosted = true;
        App::SetBoostMode(true);
    }

    SetAction(Button::B, Action{"Back"_i18n, [this](){
        ShowCancelConfirmation();
    }});
    // here, not in the first Update(): that comes after the first draw, and the hint row blinked with each new box.
    SetAction(Button::SELECT, Action{"Screen off"_i18n, [this](){ m_saver.Start(); }});

    m_pos.w = 770.f;
    m_pos.h = 315.f;
    m_pos.x = (SCREEN_WIDTH / 2.f) - (m_pos.w / 2.f);
    m_pos.y = (SCREEN_HEIGHT / 2.f) - (m_pos.h / 2.f);

    m_done = done;
    m_title = title;
    m_action = action;
    m_image = image;

    // create cancel event.
    ueventCreate(&m_uevent, false);

    m_cpuid = cpuid;
    m_thread_data.pbox = this;
    m_thread_data.callback = callback;
    auto rc = threadCreate(&m_thread, threadFunc, &m_thread_data, nullptr, stack_size, prio, cpuid);
    if (R_SUCCEEDED(rc)) {
        rc = threadStart(&m_thread);
        if (R_FAILED(rc)) {
            threadClose(&m_thread);
        }
    }
    m_thread_started = R_SUCCEEDED(rc);
    if (!m_thread_started) {
        // the callback never runs: hand the failure to m_done and let the box close.
        log_write("failed to create or start thread: 0x%X\n", rc);
        m_thread_data.result = rc;
        m_thread_data.done = true;
        RequestExit();
    }
}

void ProgressBox::OnCompatibilityWarning(const CompatibilityWarning& warning) {
    SCOPED_MUTEX(&m_mutex);
    auto w = warning;
    if (w.title_name.empty() && !m_title.empty()) {
        w.title_name = m_title;
    }
    for (auto& existing : m_compat_warnings) {
        // one firmware and one dlc warning per game, each keeping the highest demand
        if (existing.title_id == w.title_id && !existing.required_game == !w.required_game) {
            if (existing.required_game < w.required_game || version::IsLower(existing.required_hos, w.required_hos)) {
                existing = w;
            }
            return;
        }
    }
    m_compat_warnings.push_back(w);
}

ProgressBox::ProgressBox(InstallProgress& sink) : m_sink{&sink} {
    ueventCreate(&m_uevent, false);
    m_cpuid = svcGetCurrentProcessorNumber();
}

ProgressBox::~ProgressBox() {
    if (m_sink) { // took nothing from the app, and the cancel event is not its own
        return;
    }
    ueventSignal(GetCancelEvent());
    m_stop_source.request_stop();

    // a thread that never started can be neither joined nor closed.
    if (m_thread_started) {
        if (R_FAILED(threadWaitForExit(&m_thread))) {
            log_write("failed to join thread\n");
        }
        if (R_FAILED(threadClose(&m_thread))) {
            log_write("failed to close thread\n");
        }
    }

    FreeImage();
    if (!App::IsExiting()) {
        m_done(m_thread_data.result);

        if (R_SUCCEEDED(m_thread_data.result)) {
            for (const auto& w : m_compat_warnings) {
                App::Push<OptionBox>(FormatCompatibilityWarning(w), "OK"_i18n);
            }
        }
    }

    // only the reference this box took: a yati install may hold its own.
    if (m_boosted) App::SetBoostMode(false);
    App::SetProgressActive(false);
    App::SetAutoSleepDisabled(false);
}

void ProgressBox::UpdateLayout(bool graph, bool overall) {
    m_pos.h = (m_detached || overall) ? 360.f : 315.f;
    if (graph) m_pos.h += 140.f;
    m_pos.y = (SCREEN_HEIGHT / 2.f) - (m_pos.h / 2.f);
}

auto ProgressBox::Update(Controller* controller, TouchInfo* touch) -> void {
    const bool graph = m_show_graph.load();
    UpdateLayout(graph, !graph && m_overall_total.load() > 0);

    // any job can run for hours: Minus, or the blank timeout of the
    // settings, hands the screen to the screensaver; any input brings the box back.
    // A detached box (an MTP copy, an install) too: App::Update() calls StopSaver() while the box has no input.
    {
        if (m_saver.IsActive()) {
            m_saver.Update(controller, touch);
            if (m_saver.WantsWake(controller, touch)) {
                m_saver.Stop();
                m_saver.FlushPendingBrightness();
                m_last_input.Update();
            }
            if (m_thread_data.done) {
                SetPop();
            }
            return; // the waking press must not also reach Stop
        }
        if (controller->m_kdown || touch->is_touching) {
            m_last_input.Update();
        }
        const auto timeout = App::GetBlankTimeout();
        if (timeout > 0 && m_last_input.GetSeconds() >= static_cast<u64>(timeout)) {
            m_saver.Start();
        }
    }

    Widget::Update(controller, touch);

    if (m_thread_data.done) {
        SetPop();
    }

    if (touch->is_clicked) {
        const float center_x = m_pos.x + m_pos.w / 2.f;
        const float btn_w = 200.f;
        const float btn_h = 40.f;
        const float btn_x = center_x - btn_w / 2.f;
        const float btn_y = m_detached ? (m_pos.y + m_pos.h - 95.f) : (m_pos.y + m_pos.h - 65.f);
        if (touch->in_range(btn_x, btn_y, btn_w, btn_h)) {
            App::PlaySoundEffect(SoundEffect_Focus);
            ShowCancelConfirmation();
        }
    }
}

void ProgressBox::StopSaver() {
    if (m_saver.IsActive()) {
        m_saver.Stop();
        m_saver.FlushPendingBrightness();
    }
    m_last_input.Update();
}

auto ProgressBox::SetActionName(const std::string& action)  -> ProgressBox& {
    mutexLock(&m_mutex);
    m_action = action;
    mutexUnlock(&m_mutex);
    Yield();
    return *this;
}

auto ProgressBox::SetTitle(const std::string& title)  -> ProgressBox& {
    if (m_muted) return *this;
    mutexLock(&m_mutex);
    m_title = title;
    mutexUnlock(&m_mutex);
    Yield();
    return *this;
}

auto ProgressBox::SetAltLine(const std::string& text) -> ProgressBox& {
    mutexLock(&m_mutex);
    m_alt = text;
    mutexUnlock(&m_mutex);
    return *this;
}

auto ProgressBox::GetStats() const -> Stats {
    SCOPED_MUTEX(&m_mutex);
    const auto seconds = m_transfer_start.GetSecondsD();
    return {seconds, seconds > 0 ? static_cast<s64>(m_offset / seconds) : 0, m_max_speed};
}

auto ProgressBox::NewTransfer(const std::string& transfer) -> ProgressBox& {
    return m_muted ? *this : NewTransferForce(transfer);
}

void ProgressBox::ResetTransferLocked() {
    m_size = 0;
    m_offset = 0;
    m_last_offset = 0;
    m_speed = 0;
    m_max_speed = 0;
    m_average = 0;
    m_graph_count = m_graph_index = 0;
    m_speed_samples.fill(0);
    m_speed_sample_count = 0;
    m_speed_sample_index = 0;
    m_timestamp.Update();
    m_transfer_start.Update();
}

auto ProgressBox::NewTransferForce(const std::string& transfer) -> ProgressBox& {
    mutexLock(&m_mutex);
    m_transfer = transfer;
    ResetTransferLocked();
    mutexUnlock(&m_mutex);
    Yield();
    return *this;
}

auto ProgressBox::SetTransfer(const std::string& transfer) -> ProgressBox& {
    if (m_muted) return *this;
    mutexLock(&m_mutex);
    m_transfer = transfer;
    mutexUnlock(&m_mutex);
    Yield();
    return *this;
}

auto ProgressBox::ResetTransferProgress() -> ProgressBox& {
    if (m_muted) return *this;
    mutexLock(&m_mutex);
    ResetTransferLocked();
    mutexUnlock(&m_mutex);
    Yield();
    return *this;
}

auto ProgressBox::UpdateTransfer(s64 offset, s64 size)  -> ProgressBox& {
    if (m_muted) return *this;
    mutexLock(&m_mutex);
    m_size = size;
    m_offset = offset;
    mutexUnlock(&m_mutex);
    if (m_sink) {
        m_sink->UpdateInstallTransfer(offset, size);
    }
    Yield();
    return *this;
}

auto ProgressBox::UpdateTransferForce(s64 offset, s64 size)  -> ProgressBox& {
    mutexLock(&m_mutex);
    m_size = size;
    m_offset = offset;
    mutexUnlock(&m_mutex);
    Yield();
    return *this;
}

auto ProgressBox::SetImage(int image) -> ProgressBox& {
    if (m_muted) return *this;
    mutexLock(&m_mutex);
    m_image_pending = image;
    m_is_image_pending = true;
    m_image_data.clear(); // an icon still waiting to be shown belongs to the previous item
    mutexUnlock(&m_mutex);
    return *this;
}

auto ProgressBox::SetImageData(std::vector<u8>& data) -> ProgressBox& {
    if (m_muted) return *this;
    mutexLock(&m_mutex);
    std::swap(m_image_data, data);
    mutexUnlock(&m_mutex);
    return *this;
}

auto ProgressBox::SetImageDataConst(std::span<const u8> data) -> ProgressBox& {
    if (m_muted) return *this;
    mutexLock(&m_mutex);
    m_image_data.resize(data.size());
    std::memcpy(m_image_data.data(), data.data(), m_image_data.size());
    mutexUnlock(&m_mutex);
    return *this;
}

void ProgressBox::RequestExit() {
    m_stop_source.request_stop();
    ueventSignal(GetCancelEvent());

    SCOPED_MUTEX(&m_mutex);
    for (auto e : m_cancel_events) {
        ueventSignal(e);
    }
}

void ProgressBox::AddCancelEvent(UEvent* event) {
    if (!event) {
        return;
    }
    SCOPED_MUTEX(&m_mutex);
    if (std::ranges::find(m_cancel_events, event) == m_cancel_events.end()) {
        m_cancel_events.emplace_back(event);
    }
}

void ProgressBox::RemoveCancelEvent(const UEvent* event) {
    SCOPED_MUTEX(&m_mutex);
    std::erase(m_cancel_events, event);
}

void ProgressBox::SetCancelDeferred(bool deferred) {
    m_cancel_deferred = deferred;
    if (!deferred && m_cancel_pending.exchange(false)) {
        RequestExit();
    }
}

void ProgressBox::ShowCancelConfirmation() {
    if (m_cancel_no_confirm) {
        if (m_cancel_cb) {
            m_cancel_cb();
        }
        RequestExit();
        SetActionName("Cancellation requested."_i18n); // Update() pops the box once the worker returns
        return;
    }
    App::Push<OptionBox>("Are you sure you wish to cancel?"_i18n, "\uE0E1 " + "No"_i18n, "\uE0EF " + "Yes"_i18n, 1, [this](auto op_index){
        if (op_index && *op_index) {
            if (m_cancel_deferred) {
                // applied by SetCancelDeferred(false); the box stays up until the worker is done.
                m_cancel_pending = true;
                if (!m_cancel_deferred && m_cancel_pending.exchange(false)) {
                    RequestExit();
                }
                return;
            }
            if (m_cancel_cb) {
                m_cancel_cb();
            }
            RequestExit();
            SetActionName("Cancellation requested."_i18n); // Update() pops the box once the worker returns
        }
    });
}

auto ProgressBox::ShouldExit() -> bool {
    // a relay asks the box above it, which does not know that the relay defers the cancel.
    return m_sink ? !m_cancel_deferred && R_FAILED(m_sink->CheckCancelled()) : m_stop_source.stop_requested();
}

auto ProgressBox::ShouldExitResult() -> Result {
    if (ShouldExit()) {
        R_THROW(Result_TransferCancelled);
    }
    R_SUCCEED();
}

auto ProgressBox::CopyFile(fs::Fs* fs_src, fs::Fs* fs_dst, const fs::FsPath& src_path, const fs::FsPath& dst_path, bool single_threaded) -> Result {
    const auto is_file_based_emummc = App::IsFileBaseEmummc();
    const auto is_both_native = fs_src->IsNative() && fs_dst->IsNative();

    // the error box only has the code: errors.txt names the step that broke, for every caller.
    // errno says why on stdio mounts (usb drive, phone, network); 0 on the console's own storage
    // and inside archives, which answer with their own codes.
    const auto step = [&](const char* name, const fs::Fs* fs, s64 off, Result rc) -> Result {
        if (R_FAILED(rc)) {
            log_write_error("[COPY] %s failed 0x%X errno %d at %lld: %s -> %s", name, rc,
                fs->IsNative() || fs->IsVirtual() ? 0 : errno, static_cast<long long>(off), src_path.s, dst_path.s);
        }
        return rc;
    };

    fs::File src_file;
    R_TRY(step("open source", fs_src, 0, fs_src->OpenFile(src_path, FsOpenMode_Read, &src_file)));

    s64 src_size;
    R_TRY(step("source size", fs_src, 0, src_file.GetSize(&src_size)));

    // this can fail if it already exists so we ignore the result.
    // if the file actually failed to be created, the result is implicitly
    // handled when we try and open it for writing.
    fs_dst->CreateFile(dst_path, src_size, 0);

    fs::File dst_file;
    R_TRY(step("open destination", fs_dst, 0, fs_dst->OpenFile(dst_path, FsOpenMode_Write, &dst_file)));
    R_TRY(step("set destination size", fs_dst, src_size, dst_file.SetSize(src_size)));

    const auto rc = thread::Transfer(this, src_size,
        [&](void* data, s64 off, s64 size, u64* bytes_read) -> Result {
            const auto rc = step("read", fs_src, off, src_file.Read(off, data, size, 0, bytes_read));

            if (is_both_native && is_file_based_emummc) {
                svcSleepThread(2e+6); // 2ms
            }

            return rc;
        },
        [&](const void* data, s64 off, s64 size) -> Result {
            const auto rc = step("write", fs_dst, off, dst_file.Write(off, data, size, 0));

            if (is_both_native && is_file_based_emummc) {
                svcSleepThread(2e+6); // 2ms
            }

            return rc;
        }, single_threaded ? thread::Mode::SingleThreaded : thread::Mode::MultiThreaded
    );

    if (R_FAILED(rc)) {
        // the file has its full size from the start, so half a copy would look like a whole one.
        // only on the console's own storage: a server that went away would add another timeout.
        dst_file.Close();
        if (fs_dst->IsNative()) {
            fs_dst->DeleteFile(dst_path);
        }
        return rc;
    }

    // a move deletes the source next, so the copy must be on the disk now.
    return step("close destination", fs_dst, src_size, dst_file.Close());
}

auto ProgressBox::CopyFile(fs::Fs* fs, const fs::FsPath& src_path, const fs::FsPath& dst_path, bool single_threaded) -> Result {
    return CopyFile(fs, fs, src_path, dst_path, single_threaded);
}

auto ProgressBox::CopyFile(const fs::FsPath& src_path, const fs::FsPath& dst_path, bool single_threaded) -> Result {
    fs::FsNativeSd fs;
    R_TRY(fs.GetFsOpenResult());
    return CopyFile(&fs, src_path, dst_path, single_threaded);
}

auto ProgressBox::SetShowGraph(bool show) -> ProgressBox& {
    // Called from workers. Only the UI thread changes the box geometry.
    m_show_graph = show;
    return *this;
}

void ProgressBox::Yield() {
    svcSleepThread(YieldType_ToAnyThread);
}

void ProgressBox::FreeImage() {
    if (m_image && m_own_image) {
        nvgDeleteImage(App::GetVg(), m_image);
    }

    m_image = 0;
    m_own_image = false;
}

} // namespace sphaira::ui
