#include "archive_extract_native.hpp"

#include <set>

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
    Thread creator{}, writer{};
    auto rc = Check();
    if (R_SUCCEEDED(rc)) {
        rc = Start(writer, [](void* arg) {
            auto& self = *static_cast<NativeExtract*>(arg);
            self.m_state.Fail(self.WriteFiles());
            {
                std::lock_guard lock{self.m_state.mutex};
                self.m_writer_done = true;
            }
            self.m_state.changed.notify_all();
        }, this, 2);
    }
    const bool writer_started = R_SUCCEEDED(rc);
    if (writer_started) {
        rc = Start(creator, [](void* arg) {
            auto& self = *static_cast<NativeExtract*>(arg);
            self.m_state.Fail(self.CreateFiles());
            self.m_ready.Finish();
        }, this, 1);
    }
    const bool creator_started = R_SUCCEEDED(rc);
    if (creator_started) {
        rc = read();
        if (R_SUCCEEDED(rc)) {
            rc = Check();
        }
    }
    m_state.Fail(rc);
    m_pending.Finish();
    m_data.Finish();

    if (writer_started) {
        {
            std::unique_lock lock{m_state.mutex};
            m_state.Wait(lock, [&] { return m_writer_done; }, [&] { Check(); });
        }
        Check();
        m_state.Fail(threadWaitForExit(&writer));
        threadClose(&writer);
    }
    if (creator_started) {
        m_state.Fail(threadWaitForExit(&creator));
        threadClose(&creator);
    }

    log_write("[ARCHIVE] native: files=%llu MiB=%.2f wall_ms=%.2f OnRead_ms=%.2f mkdir_ms=%.2f "
              "create_ms=%.2f open_ms=%.2f write_ms=%.2f close_ms=%.2f commit_ms=%.2f\n",
              static_cast<unsigned long long>(m_files), m_bytes / (1024.0 * 1024.0),
              Milliseconds(armGetSystemTick() - start), Milliseconds(source_read_ticks),
              Milliseconds(m_mkdir_ticks), Milliseconds(m_create_ticks), Milliseconds(m_open_ticks),
              Milliseconds(m_write_ticks), Milliseconds(m_close_ticks), Milliseconds(m_commit_ticks));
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

Result NativeExtract::BeginFile(const fs::FsPath& path, s64 size) {
    R_TRY(Check());
    m_file_size = size;
    m_pending.Push(FileJob{path, size}, 0, [&] { Check(); });
    return m_state.Error();
}

Result NativeExtract::SendChunk(bool last) {
    m_chunk.last = last;
    const auto bytes = m_chunk.data.capacity();
    m_data.Push(std::move(m_chunk), bytes, [&] { Check(); });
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

Result NativeExtract::CreateFiles() {
    auto* fs = &m_fs.m_fs;
    std::set<std::string, std::less<>> parents;
    u64 created{};
    FileJob job;
    while (m_pending.Pop(job)) {
        R_TRY(m_state.Error());
        const std::string_view path{job.path.s};
        R_UNLESS(m_fs.IgnoresReadOnly() || !fs::is_read_only_root(path), Result_FsReadOnly);
        const auto last_slash = path.find_last_of('/');
        if (last_slash != path.npos && last_slash && !parents.contains(path.substr(0, last_slash))) {
            for (auto i = path.find('/', 1); i <= last_slash; i = path.find('/', i + 1)) {
                const auto parent = path.substr(0, i);
                if (parent.ends_with(':') || parents.contains(parent)) {
                    continue;
                }
                R_TRY(m_state.Error());
                const auto rc = Timed(m_mkdir_ticks, [&] { return fsFsCreateDirectory(fs, fs::FsPath{parent}); });
                if (rc != FsError_PathAlreadyExists) {
                    R_TRY(rc);
                }
                parents.emplace(parent);
            }
        }

        const auto create = [&] {
            const auto size = std::max<s64>(0, job.size);
            const auto flags = size >= 4LL * 1024 * 1024 * 1024 ? FsCreateOption_BigFile : 0;
            return Timed(m_create_ticks, [&] { return fsFsCreateFile(fs, job.path, size, flags); });
        };
        R_TRY(m_state.Error());
        auto rc = create();
        if (rc == FsError_PathAlreadyExists) {
            R_UNLESS(m_fs.IgnoresReadOnly() || !fs::is_read_only(path), Result_FsReadOnly);
            // A previous entry can map to the same FAT path. Let the writer close it first.
            {
                std::unique_lock lock{m_state.mutex};
                if (!m_state.Wait(lock, [&] { return m_files == created; })) {
                    return m_state.Error();
                }
            }
            R_TRY(m_state.Error());
            R_TRY(Timed(m_create_ticks, [&] { return fsFsDeleteFile(fs, job.path); }));
            R_TRY(m_state.Error());
            rc = create();
        }
        R_TRY(rc);
        if (!m_ready.Push(std::move(job))) {
            break;
        }
        ++created;
    }
    return m_state.Error();
}

Result NativeExtract::WriteFile(const FileJob& job) {
    FsFile file{};
    const u32 mode = FsOpenMode_Write | (job.size < 0 ? FsOpenMode_Append : 0);
    R_TRY(m_state.Error());
    R_TRY(Timed(m_open_ticks, [&] { return fsFsOpenFile(&m_fs.m_fs, job.path, mode, &file); }));
    ON_SCOPE_EXIT(Timed(m_close_ticks, [&] { fsFileClose(&file); }));

    Chunk chunk;
    while (m_data.Pop(chunk)) {
        R_TRY(m_state.Error());
        if (!chunk.data.empty()) {
            const auto rc = Timed(m_write_ticks, [&] {
                return fsFileWrite(&file, chunk.offset, chunk.data.data(), chunk.data.size(), FsWriteOption_None);
            });
            if (R_FAILED(rc)) {
                return Fail(rc);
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

Result NativeExtract::WriteFiles() {
    const auto commit = [&] {
        R_TRY(m_state.Error());
        return Timed(m_commit_ticks, [&] { return fsFsCommit(&m_fs.m_fs); });
    };
    FileJob job;
    while (m_ready.Pop(job)) {
        R_TRY(WriteFile(job));
        {
            std::lock_guard lock{m_state.mutex};
            ++m_files;
        }
        m_state.changed.notify_all();
        if (m_files % COMMIT_INTERVAL == 0) {
            R_TRY(commit());
        }
    }
    return commit();
}

} // namespace sphaira::archive
