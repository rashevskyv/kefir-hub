#include "threaded_file_transfer_core.hpp"
#include "log.hpp"
#include "defines.hpp"
#include "app.hpp"

#include <cstdint>
#include <vector>
#include <algorithm>
#include <cstring>
#include <atomic>

namespace sphaira::thread {
namespace {

void UpdateTransferProgress(ui::ProgressBox* pbox, const TransferProgressCallback& progress, s64 offset, s64 size) {
    if (progress) {
        progress(offset, size);
    } else {
        pbox->UpdateTransfer(offset, size);
    }
}

struct ThreadBuffer {
    ThreadBuffer() {
        buf.reserve(NORMAL_BUFFER_SIZE);
    }

    std::vector<u8> buf;
    s64 off;
};

template<std::size_t Size>
struct RingBuf {
private:
    ThreadBuffer buf[Size]{};
    unsigned r_index{};
    unsigned w_index{};

    static_assert((sizeof(RingBuf::buf) & (sizeof(RingBuf::buf) - 1)) == 0, "Must be power of 2!");

public:
    void ringbuf_reset() {
        this->r_index = this->w_index;
    }

    unsigned ringbuf_capacity() const {
        return sizeof(this->buf) / sizeof(this->buf[0]);
    }

    unsigned ringbuf_size() const {
        return (this->w_index - this->r_index) % (ringbuf_capacity() * 2U);
    }

    unsigned ringbuf_free() const {
        return ringbuf_capacity() - ringbuf_size();
    }

    void ringbuf_push(std::vector<u8>& buf_in, s64 off_in) {
        auto& value = this->buf[this->w_index % ringbuf_capacity()];
        value.off = off_in;
        std::swap(value.buf, buf_in);

        this->w_index = (this->w_index + 1U) % (ringbuf_capacity() * 2U);
    }

    void ringbuf_pop(std::vector<u8>& buf_out, s64& off_out) {
        auto& value = this->buf[this->r_index % ringbuf_capacity()];
        off_out = value.off;
        std::swap(value.buf, buf_out);

        this->r_index = (this->r_index + 1U) % (ringbuf_capacity() * 2U);
    }
};

struct ThreadData {
    ThreadData(ui::ProgressBox* _pbox, s64 size, ReadCallback _rfunc, WriteCallback _wfunc, u64 buffer_size);

    auto GetResults() volatile -> Result;
    void WakeAllThreads();

    auto IsAnyRunning() volatile const -> bool {
        return read_running || write_running;
    }

    auto GetWriteOffset() volatile const -> s64 {
        return write_offset;
    }

    auto GetWriteSize() const {
        return write_size;
    }

    auto GetDoneEvent() {
        return &m_uevent_done;
    }

    auto GetProgressEvent() {
        return &m_uevent_progres;
    }

    // the result is stored before the running flag drops: whoever sees the thread as finished
    // must also see how it finished.
    void SetReadResult(Result result) {
        read_result = result;
        read_running = false;
        WakeAllThreads();
        if (R_FAILED(result)) {
            ueventSignal(GetDoneEvent());
        }
    }

    void SetWriteResult(Result result) {
        write_result = result;
        write_running = false;
        WakeAllThreads();
        ueventSignal(GetDoneEvent());
    }

    void SetPullResult(Result result) {
        pull_result = result;
        pull_running = false;
        WakeAllThreads();
        if (R_FAILED(result)) {
            ueventSignal(GetDoneEvent());
        }
    }

    // a thread that never started will never clear its running flag.
    void ClearNotStarted(bool read_started, bool write_started) {
        if (!read_started) {
            read_running = false;
        }
        if (!write_started) {
            write_running = false;
        }
    }

    // fail the transfer so a thread that did start winds down.
    void SetStartFailed(Result result, bool read_started, bool write_started) {
        ClearNotStarted(read_started, write_started);
        write_result = result;
        WakeAllThreads();
        ueventSignal(GetDoneEvent());
    }

    Result Pull(void* data, s64 size, u64* bytes_read);
    Result readFuncInternal();
    Result writeFuncInternal();

private:
    Result SetWriteBuf(std::vector<u8>& buf, s64 size);
    Result GetWriteBuf(std::vector<u8>& buf_out, s64& off_out);
    Result SetPullBuf(std::vector<u8>& buf, s64 size);
    Result GetPullBuf(void* data, s64 size, u64* bytes_read);

    Result Read(void* buf, s64 size, u64* bytes_read);

private:
    // these need to be copied
    ui::ProgressBox* const pbox;
    const ReadCallback rfunc;
    const WriteCallback wfunc;

    // these need to be created
    Mutex mutex{};
    Mutex pull_mutex{};

    CondVar can_read{};
    CondVar can_write{};
    CondVar can_pull{};
    CondVar can_pull_write{};

    UEvent m_uevent_done{};
    UEvent m_uevent_progres{};

    RingBuf<2> write_buffers{};
    std::vector<u8> pull_buffer{};
    s64 pull_buffer_offset{};

    const u64 read_buffer_size;
    const s64 write_size;

    // these are shared between threads
    std::atomic<s64> read_offset{};
    std::atomic<s64> write_offset{};

    std::atomic<Result> read_result{};
    std::atomic<Result> write_result{};
    std::atomic<Result> pull_result{};

    std::atomic_bool read_running{true};
    std::atomic_bool write_running{true};
    std::atomic_bool pull_running{true};
};

// a waiter looks at the results and the running flags again after this time, so a missed
// wake-up or a cancel can delay a transfer but never hang it.
constexpr u64 WAIT_TIMEOUT_NS = 100'000'000;

ThreadData::ThreadData(ui::ProgressBox* _pbox, s64 size, ReadCallback _rfunc, WriteCallback _wfunc, u64 buffer_size)
: pbox{_pbox}
, rfunc{_rfunc}
, wfunc{_wfunc}
, read_buffer_size{buffer_size}
, write_size{size} {
    mutexInit(std::addressof(mutex));
    mutexInit(std::addressof(pull_mutex));

    condvarInit(std::addressof(can_read));
    condvarInit(std::addressof(can_write));
    condvarInit(std::addressof(can_pull));
    condvarInit(std::addressof(can_pull_write));

    ueventCreate(&m_uevent_done, false);
    ueventCreate(&m_uevent_progres, true);
}

auto ThreadData::GetResults() volatile -> Result {
    R_TRY(pbox->ShouldExitResult());
    R_TRY(read_result.load());
    R_TRY(write_result.load());
    R_TRY(pull_result.load());
    R_SUCCEED();
}

void ThreadData::WakeAllThreads() {
    condvarWakeAll(std::addressof(can_read));
    condvarWakeAll(std::addressof(can_write));
    condvarWakeAll(std::addressof(can_pull));
    condvarWakeAll(std::addressof(can_pull_write));
}

Result ThreadData::SetWriteBuf(std::vector<u8>& buf, s64 size) {
    buf.resize(size);

    SCOPED_MUTEX(std::addressof(mutex));
    while (!write_buffers.ringbuf_free()) {
        R_TRY(GetResults());
        if (!write_running) {
            R_SUCCEED();
        }
        condvarWaitTimeout(std::addressof(can_read), std::addressof(mutex), WAIT_TIMEOUT_NS);
    }

    R_TRY(GetResults());
    write_buffers.ringbuf_push(buf, 0);
    return condvarWakeOne(std::addressof(can_write));
}

Result ThreadData::GetWriteBuf(std::vector<u8>& buf_out, s64& off_out) {
    SCOPED_MUTEX(std::addressof(mutex));
    while (!write_buffers.ringbuf_size()) {
        R_TRY(GetResults());
        if (!read_running) {
            buf_out.resize(0);
            R_SUCCEED();
        }
        condvarWaitTimeout(std::addressof(can_write), std::addressof(mutex), WAIT_TIMEOUT_NS);
    }

    R_TRY(GetResults());
    write_buffers.ringbuf_pop(buf_out, off_out);
    return condvarWakeOne(std::addressof(can_read));
}

Result ThreadData::SetPullBuf(std::vector<u8>& buf, s64 size) {
    buf.resize(size);

    SCOPED_MUTEX(std::addressof(pull_mutex));
    while (!pull_buffer.empty()) {
        R_TRY(GetResults());
        if (!pull_running) {
            R_SUCCEED();
        }
        condvarWaitTimeout(std::addressof(can_pull_write), std::addressof(pull_mutex), WAIT_TIMEOUT_NS);
    }

    R_TRY(GetResults());

    pull_buffer.swap(buf);
    return condvarWakeOne(std::addressof(can_pull));
}

Result ThreadData::GetPullBuf(void* data, s64 size, u64* bytes_read) {
    SCOPED_MUTEX(std::addressof(pull_mutex));
    while (pull_buffer.empty()) {
        R_TRY(GetResults());
        if (!write_running) {
            // everything was pulled.
            *bytes_read = 0;
            R_SUCCEED();
        }
        condvarWaitTimeout(std::addressof(can_pull), std::addressof(pull_mutex), WAIT_TIMEOUT_NS);
    }

    R_TRY(GetResults());

    *bytes_read = size = std::min<s64>(size, pull_buffer.size() - pull_buffer_offset);
    std::memcpy(data, pull_buffer.data() + pull_buffer_offset, size);
    pull_buffer_offset += size;

    if (pull_buffer_offset == pull_buffer.size()) {
        pull_buffer_offset = 0;
        pull_buffer.clear();
        return condvarWakeOne(std::addressof(can_pull_write));
    } else {
        R_SUCCEED();
    }
}

Result ThreadData::Read(void* buf, s64 size, u64* bytes_read) {
    size = std::min<s64>(size, write_size - read_offset);
    const auto rc = rfunc(buf, read_offset, size, bytes_read);
    read_offset += *bytes_read;
    return rc;
}

Result ThreadData::Pull(void* data, s64 size, u64* bytes_read) {
    return GetPullBuf(data, size, bytes_read);
}

// read thread reads all data from the source
Result ThreadData::readFuncInternal() {
    // the main buffer which data is read into.
    std::vector<u8> buf;
    buf.reserve(this->read_buffer_size);

    while (this->read_offset < this->write_size && R_SUCCEEDED(this->GetResults())) {
        // read more data
        s64 read_size = this->read_buffer_size;

        u64 bytes_read{};
        buf.resize(read_size);
        R_TRY(this->Read(buf.data(), read_size, std::addressof(bytes_read)));
        // the source is shorter than its size said: a copy that is cut short is not a success.
        R_UNLESS(bytes_read, Result_StreamUnexpectedEof);

        auto buf_size = bytes_read;
        R_TRY(this->SetWriteBuf(buf, buf_size));
    }

    log_write("finished read thread success!\n");
    R_SUCCEED();
}

// write thread writes data to wfunc.
Result ThreadData::writeFuncInternal() {
    std::vector<u8> buf;
    buf.reserve(this->read_buffer_size);

    while (this->write_offset < this->write_size && R_SUCCEEDED(this->GetResults())) {
        s64 dummy_off;
        R_TRY(this->GetWriteBuf(buf, dummy_off));
        const auto size = buf.size();
        if (!size) {
            log_write("exiting write func early because no data was received\n");
            break;
        }

        if (!this->wfunc) {
            R_TRY(this->SetPullBuf(buf, buf.size()));
        } else {
            R_TRY(this->wfunc(buf.data(), this->write_offset, buf.size()));
        }

        this->write_offset += size;
        ueventSignal(GetProgressEvent());
    }

    log_write("finished write thread success!\n");
    R_SUCCEED();
}

void readFunc(void* d) {
    auto t = static_cast<ThreadData*>(d);
    t->SetReadResult(t->readFuncInternal());
    log_write("read thread returned now\n");
}

void writeFunc(void* d) {
    auto t = static_cast<ThreadData*>(d);
    t->SetWriteResult(t->writeFuncInternal());
    log_write("write thread returned now\n");
}

auto GetAlternateCore(int id) {
    return id == 1 ? 2 : 1;
}

} // namespace

Result TransferInternal(ui::ProgressBox* pbox, s64 size, ReadCallback rfunc, WriteCallback wfunc, StartCallback2 sfunc, Mode mode, u64 buffer_size, TransferProgressCallback progress) {
    const auto is_file_based_emummc = App::IsFileBaseEmummc();

    if (is_file_based_emummc) {
        buffer_size = SMALL_BUFFER_SIZE;
    }

    if (mode == Mode::SingleThreadedIfSmaller) {
        if (size <= buffer_size) {
            mode = Mode::SingleThreaded;
        } else {
            mode = Mode::MultiThreaded;
        }
    }

    // single threaded pull buffer is not supported.
    log_write("checking invalid transfer mode: %u %u\n", mode == Mode::MultiThreaded, !sfunc);
    R_UNLESS(mode == Mode::MultiThreaded || !sfunc, 0x1);
    log_write("valid transfer mode\n");

    // todo: support single threaded pull buffer.
    if (mode == Mode::SingleThreaded) {
        std::vector<u8> buf(buffer_size);

        s64 offset{};
        while (offset < size) {
            R_TRY(pbox->ShouldExitResult());

            u64 bytes_read{};
            const auto rsize = std::min<s64>(buf.size(), size - offset);
            R_TRY(rfunc(buf.data(), offset, rsize, &bytes_read));
            R_UNLESS(bytes_read, Result_StreamUnexpectedEof);

            R_TRY(wfunc(buf.data(), offset, bytes_read));

            offset += bytes_read;
            UpdateTransferProgress(pbox, progress, offset, size);
        }

        R_SUCCEED();
    }
    else {
        const auto WRITE_THREAD_CORE = sfunc ? pbox->GetCpuId() : GetAlternateCore(pbox->GetCpuId());
        const auto READ_THREAD_CORE = GetAlternateCore(WRITE_THREAD_CORE);

        ThreadData t_data{pbox, size, rfunc, wfunc, buffer_size};

        Thread t_read{};
        R_TRY(threadCreate(&t_read, readFunc, std::addressof(t_data), nullptr, 1024*256, 0x3B, READ_THREAD_CORE));
        ON_SCOPE_EXIT(threadClose(&t_read));

        Thread t_write{};
        R_TRY(threadCreate(&t_write, writeFunc, std::addressof(t_data), nullptr, 1024*256, 0x3B, WRITE_THREAD_CORE));
        ON_SCOPE_EXIT(threadClose(&t_write));

        bool read_started = false;
        bool write_started = false;
        const auto start_threads = [&]() -> Result {
            log_write("starting threads\n");
            auto rc = threadStart(std::addressof(t_read));
            read_started = R_SUCCEEDED(rc);
            if (read_started) {
                rc = threadStart(std::addressof(t_write));
                write_started = R_SUCCEEDED(rc);
            }
            if (R_FAILED(rc)) {
                t_data.SetStartFailed(rc, read_started, write_started);
            }
            return rc;
        };

        // a thread that never started cannot be joined.
        ON_SCOPE_EXIT(if (read_started) { threadWaitForExit(std::addressof(t_read)); });
        ON_SCOPE_EXIT(if (write_started) { threadWaitForExit(std::addressof(t_write)); });

        if (sfunc) {
            log_write("[THREAD] doing sfuncn\n");
            t_data.SetPullResult(sfunc(start_threads, [&](void* data, s64 size, u64* bytes_read) -> Result {
                R_TRY(t_data.GetResults());
                return t_data.Pull(data, size, bytes_read);
            }));
            // sfunc may fail before it starts the threads.
            t_data.ClearNotStarted(read_started, write_started);
        } else {
            log_write("[THREAD] doing normal\n");
            // not R_TRY: a failed start is recorded in t_data and signals the done event,
            // so the wait below ends at once and the common teardown returns that result.
            start_threads();
            log_write("[THREAD] started threads\n");

            const auto waiter_progress = waiterForUEvent(t_data.GetProgressEvent());
            const auto waiter_cancel = waiterForUEvent(pbox->GetCancelEvent());
            const auto waiter_done = waiterForUEvent(t_data.GetDoneEvent());

            for (;;) {
                s32 idx;
                if (R_FAILED(waitMulti(&idx, UINT64_MAX, waiter_progress, waiter_cancel, waiter_done))) {
                    break;
                }

                if (!idx) {
                    UpdateTransferProgress(pbox, progress, t_data.GetWriteOffset(), t_data.GetWriteSize());
                } else {
                    break;
                }
            }
        }

        // wait for all threads to close.
        log_write("waiting for threads to close\n");
        while (t_data.IsAnyRunning()) {
            t_data.WakeAllThreads();
            pbox->Yield();

            if (R_FAILED(waitSingleHandle(t_read.handle, 1000))) {
                continue;
            } else if (R_FAILED(waitSingleHandle(t_write.handle, 1000))) {
                continue;
            }
            break;
        }
        log_write("threads closed\n");

        // if any of the threads failed, wake up all threads so they can exit.
        if (R_FAILED(t_data.GetResults())) {
            log_write("some reads failed, waking threads\n");
            log_write("returning due to fail\n");
            return t_data.GetResults();
        }

        log_write("returning from thread func\n");
        return t_data.GetResults();
    }
}

Result Transfer(ui::ProgressBox* pbox, s64 size, ReadCallback rfunc, WriteCallback wfunc, Mode mode) {
    return TransferInternal(pbox, size, rfunc, wfunc, nullptr, mode);
}

Result TransferPull(ui::ProgressBox* pbox, s64 size, ReadCallback rfunc, StartCallback sfunc, Mode mode) {
    return TransferInternal(pbox, size, rfunc, nullptr, [sfunc](StartThreadCallback start, PullCallback pull) -> Result {
        R_TRY(start());
        return sfunc(pull);
    }, mode);
}

Result TransferPull(ui::ProgressBox* pbox, s64 size, ReadCallback rfunc, StartCallback2 sfunc, Mode mode) {
    return TransferInternal(pbox, size, rfunc, nullptr, sfunc, mode);
}

} // namespace sphaira::thread
