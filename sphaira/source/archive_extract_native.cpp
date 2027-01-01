#include "archive_extract_native.hpp"
#include "archive_extract_plan.hpp"
#include "fs_diag.hpp"

#include <string_view>

namespace sphaira::archive {
namespace {

constexpr size_t CHUNK_SIZE = 256 * 1024;
constexpr u64 COMMIT_INTERVAL = 256;

template <typename F>
auto Timed(u64& ticks, F call) {
    const auto start = armGetSystemTick();
    ON_SCOPE_EXIT(ticks += armGetSystemTick() - start);
    return call();
}

double Milliseconds(u64 ticks) {
    return armTicksToNs(ticks) / 1'000'000.0;
}

Result Start(Thread& thread, ThreadFunc fn, void* arg, int core) {
    R_TRY(threadCreate(&thread, fn, arg, nullptr, 64 * 1024, PRIO_PREEMPTIVE, core));
    const auto rc = threadStart(&thread);
    if (R_FAILED(rc)) {
        threadClose(&thread);
    }
    return rc;
}

} // namespace

Result NativeExtract::Run(const std::function<Result()>& read) {
    const auto start = armGetSystemTick();
    log_write("[ARCHIVE] native: start lanes=%u\n", LANES);
    size_t started = 0;
    auto rc = Check();
    while (R_SUCCEEDED(rc) && started < LANES) {
        auto& lane = m_lanes[started];
        rc = Start(lane.m_thread, [](void* arg) {
            auto& writer = *static_cast<Lane*>(arg);
            writer.m_state.Fail(writer.WriteFiles());
            {
                std::lock_guard lock{writer.m_state.mutex};
                ++writer.m_owner.m_done;
            }
            writer.m_state.changed.notify_all();
        }, &lane, started == 0 ? 2 : 1);
        if (R_SUCCEEDED(rc)) {
            ++started;
        }
    }
    if (R_SUCCEEDED(rc)) {
        rc = read();
        if (R_SUCCEEDED(rc)) {
            rc = Check();
        }
    }
    m_state.Fail(rc);
    for (auto& lane : m_lanes) {
        lane.m_ready.Finish();
        lane.m_data.Finish();
    }

    {
        std::unique_lock lock{m_state.mutex};
        m_state.Wait(lock, [&] { return m_done == started; }, [&] { Check(); });
    }
    Check();
    for (size_t i = 0; i < started; ++i) {
        auto& thread = m_lanes[i].m_thread;
        m_state.Fail(threadWaitForExit(&thread));
        threadClose(&thread);
    }

    u64 files{}, bytes{}, mkdir_ticks{}, create_ticks{}, open_ticks{}, write_ticks{}, close_ticks{}, commit_ticks{};
    std::string counts;
    for (const auto& lane : m_lanes) {
        if (!counts.empty()) {
            counts += '+';
        }
        counts += std::to_string(lane.m_files);
        files += lane.m_files;
        bytes += lane.m_bytes;
        mkdir_ticks += lane.m_mkdir_ticks;
        create_ticks += lane.m_create_ticks;
        open_ticks += lane.m_open_ticks;
        write_ticks += lane.m_write_ticks;
        close_ticks += lane.m_close_ticks;
        commit_ticks += lane.m_commit_ticks;
    }
    log_write("[ARCHIVE] native: files=%llu lane_files=%s lanes=%u MiB=%.2f wall_ms=%.2f OnRead_ms=%.2f mkdir_ms=%.2f "
              "create_ms=%.2f open_ms=%.2f write_ms=%.2f close_ms=%.2f commit_ms=%.2f\n",
              static_cast<unsigned long long>(files), counts.c_str(), LANES, bytes / (1024.0 * 1024.0),
              Milliseconds(armGetSystemTick() - start), Milliseconds(source_read_ticks),
              Milliseconds(mkdir_ticks), Milliseconds(create_ticks), Milliseconds(open_ticks),
              Milliseconds(write_ticks), Milliseconds(close_ticks), Milliseconds(commit_ticks));
    return m_state.Error();
}

Result NativeExtract::Check() {
    R_TRY(m_state.Error());
    return Fail(m_progress.CheckCancelled());
}

Result NativeExtract::Fail(Result rc) {
    m_state.Fail(rc);
    return m_state.Error();
}

// A repeated destination must be closed before the reader checks existence or mtime.
Result NativeExtract::WaitForPath(const fs::FsPath& path) {
    const auto key = DestinationKey(path.s);
    std::unique_lock lock{m_state.mutex};
    m_state.Wait(lock, [&] { return !m_pending.contains(key); }, [&] { Check(); });
    return m_state.Error();
}

Result NativeExtract::BeginFile(const fs::FsPath& path, s64 size) {
    R_TRY(Check());
    const std::string_view name{path.s};
    const auto slash = name.rfind('/');
    const auto parent = name.substr(0, slash == name.npos ? 0 : slash);
    u32 hash = 2166136261u; // FNV-1a
    for (unsigned char c : parent) {
        hash = (hash ^ c) * 16777619u;
    }
    m_current = hash % LANES;
    m_file_size = size;
    {
        std::lock_guard lock{m_state.mutex};
        m_pending.insert(DestinationKey(path.s));
    }
    m_lanes[m_current].m_ready.Push(FileJob{path, size}, 0, [&] { Check(); });
    return m_state.Error();
}

Result NativeExtract::SendChunk(bool last) {
    m_chunk.last = last;
    const auto bytes = m_chunk.data.capacity();
    m_lanes[m_current].m_data.Push(std::move(m_chunk), bytes, [&] { Check(); });
    m_chunk = {};
    return m_state.Error();
}

Result NativeExtract::WriteData(s64 offset, const void* data, size_t size) {
    R_UNLESS(offset >= 0 && size <= static_cast<u64>(INT64_MAX - offset), Result_ArchiveDamaged);
    R_UNLESS(m_file_size < 0 || offset + static_cast<s64>(size) <= m_file_size, Result_ArchiveDamaged);
    auto src = static_cast<const u8*>(data);
    while (size) {
        R_TRY(Check());
        const auto used = m_chunk.data.size();
        if (used == CHUNK_SIZE || (used && offset != m_chunk.offset + static_cast<s64>(used))) {
            R_TRY(SendChunk(false));
        }
        if (m_chunk.data.empty()) {
            m_chunk.offset = offset;
        }
        const auto n = std::min(size, CHUNK_SIZE - m_chunk.data.size());
        m_chunk.data.insert(m_chunk.data.end(), src, src + n);
        src += n;
        offset += n;
        size -= n;
    }
    R_SUCCEED();
}

Result NativeExtract::EndFile() {
    R_TRY(Check());
    return SendChunk(true);
}

Result NativeExtract::Lane::Create(const FileJob& job) {
    auto* fs = &m_fs.m_fs;
    const std::string_view path{job.path.s};
    R_UNLESS(m_fs.IgnoresReadOnly() || !fs::is_read_only_root(path), Result_FsReadOnly);
    const auto last_slash = path.find_last_of('/');
    if (last_slash != path.npos && last_slash && !m_parents.contains(path.substr(0, last_slash))) {
        for (auto i = path.find('/', 1); i <= last_slash; i = path.find('/', i + 1)) {
            const auto parent = path.substr(0, i);
            if (parent.ends_with(':') || m_parents.contains(parent)) {
                continue;
            }
            const auto rc = Timed(m_mkdir_ticks, [&] { return fsFsCreateDirectory(fs, fs::FsPath{parent}); });
            if (R_FAILED(rc) && rc != FsError_PathAlreadyExists) {
                return fs_diag::ExplainMakeFolder(fs, fs::FsPath{parent}, rc);
            }
            m_parents.emplace(parent);
        }
    }

    // an empty file that grows as it is written, like every other extraction: no space is reserved up front
    // (a file over 4 GiB is made in the big-file form).
    const auto create = [&] {
        return Timed(m_create_ticks, [&] { return fsFsCreateFile(fs, job.path, 0, CreateOption(job.size)); });
    };
    auto rc = create();
    if (rc == FsError_PathAlreadyExists) {
        R_UNLESS(m_fs.IgnoresReadOnly() || !fs::is_read_only(path), Result_FsReadOnly);
        R_TRY(Timed(m_create_ticks, [&] { return fsFsDeleteFile(fs, job.path); }));
        rc = create();
    }
    // a file with the folder's name one level up answers "already exists" above, and this here
    return rc == FsError_PathNotFound ? fs_diag::ExplainMakeFolder(fs, job.path, rc) : rc;
}

Result NativeExtract::Lane::WriteFile(const FileJob& job) {
    FsFile file{};
    const u32 mode = FsOpenMode_Write | FsOpenMode_Append;
    R_TRY(m_state.Error());
    // the path goes to errors.txt: a too long or invalid name is only visible here (issue 37).
    const auto logged = [&](const char* step, Result rc) {
        if (R_FAILED(rc) && rc != Result_TransferCancelled) {
            log_write_error("[ARCHIVE] %s failed 0x%X: %s", step, rc, job.path.s);
        }
        return rc;
    };
    R_TRY(logged("create", Create(job)));
    R_TRY(logged("open", Timed(m_open_ticks, [&] { return fsFsOpenFile(&m_fs.m_fs, job.path, mode, &file); })));
    ON_SCOPE_EXIT(Timed(m_close_ticks, [&] { fsFileClose(&file); }));

    Chunk chunk;
    while (m_data.Pop(chunk)) {
        R_TRY(m_state.Error());
        if (!chunk.data.empty()) {
            const auto rc = Timed(m_write_ticks, [&] {
                return fsFileWrite(&file, chunk.offset, chunk.data.data(), chunk.data.size(), FsWriteOption_None);
            });
            if (R_FAILED(rc)) {
                return m_owner.Fail(logged("write", rc));
            }
            m_bytes += chunk.data.size();
        }
        if (chunk.last) {
            R_SUCCEED();
        }
    }
    R_TRY(m_state.Error());
    return Result_ArchiveDamaged;
}

Result NativeExtract::Lane::WriteFiles() {
    const auto commit = [&] {
        R_TRY(m_state.Error());
        return Timed(m_commit_ticks, [&] { return fsFsCommit(&m_fs.m_fs); });
    };
    FileJob job;
    while (m_ready.Pop(job)) {
        R_TRY(WriteFile(job));
        u64 files = 0;
        {
            std::lock_guard lock{m_state.mutex};
            m_owner.m_pending.erase(DestinationKey(job.path.s));
            ++m_files;
            for (const auto& lane : m_owner.m_lanes) {
                files += lane.m_files;
            }
        }
        m_state.changed.notify_all();
        svcSleepThread(1'000'000); // the card is free for the UI and the log between two files
        if (m_files % COMMIT_INTERVAL == 0) {
            R_TRY(commit());
        }
        if (files % 1000 == 0) {
            log_write("[ARCHIVE] native: %llu files written lanes=%u\n", static_cast<unsigned long long>(files), LANES);
        }
    }
    return commit();
}

} // namespace sphaira::archive
