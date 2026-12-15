#pragma once

#include "archive_extract.hpp"
#include "archive_extract_queue.hpp"

#include <set>
#include <string>

namespace sphaira::archive {

class NativeExtract {
public:
    NativeExtract(fs::FsNative& fs, ui::InstallProgress& progress)
        : m_fs{fs}, m_progress{progress} {}

    Result Run(const std::function<Result()>& read);
    Result Check();
    Result Fail(Result rc);
    Result BeginFile(const fs::FsPath& path, s64 size);
    Result WriteData(s64 offset, const void* data, size_t size);
    Result EndFile();

    u64 source_read_ticks{};

private:
    struct FileJob {
        fs::FsPath path;
        s64 size{-1};
    };
    struct Chunk {
        std::vector<u8> data;
        s64 offset{};
        bool last{};
    };

    Result SendChunk(bool last);
    Result Create(const FileJob& job);
    Result WriteFiles();
    Result WriteFile(const FileJob& job);

    fs::FsNative& m_fs;
    ui::InstallProgress& m_progress;
    ExtractQueueState m_state;
    ExtractQueue<FileJob> m_ready{m_state, 128};
    std::set<std::string, std::less<>> m_parents;
    ExtractQueue<Chunk> m_data{m_state, 256, 4 * 1024 * 1024};
    Chunk m_chunk;
    s64 m_file_size{-1};
    u64 m_files{};
    u64 m_bytes{};
    bool m_writer_done{};
    u64 m_mkdir_ticks{}, m_create_ticks{}, m_open_ticks{}, m_write_ticks{}, m_close_ticks{}, m_commit_ticks{};
};

} // namespace sphaira::archive
