#pragma once

#include "archive_extract.hpp"
#include "archive_extract_queue.hpp"

#include <deque>
#include <set>
#include <string>

namespace sphaira::archive {

// A file over 4 GiB - 1 does not fit the FAT32 card as one file: it is made as a Horizon "big file"
// (a folder of parts that the system and the homebrew see as one file).
inline u32 CreateOption(s64 size) {
    return size > 0xFFFFFFFFLL ? FsCreateOption_BigFile : 0;
}

class NativeExtract {
public:
    NativeExtract(fs::FsNative& fs, ui::InstallProgress& progress)
        : m_fs{fs}, m_progress{progress} {
        for (size_t i = 0; i < LANES; ++i) {
            m_lanes.emplace_back(*this);
        }
    }

    Result Run(const std::function<Result()>& read);
    Result Check();
    Result Fail(Result rc);
    Result WaitForPath(const fs::FsPath& path);
    Result BeginFile(const fs::FsPath& path, s64 size);
    Result WriteData(s64 offset, const void* data, size_t size);
    Result EndFile();

    u64 source_read_ticks{};

private:
    static constexpr unsigned LANES = 1;

    struct FileJob {
        fs::FsPath path;
        s64 size{-1};
    };
    struct Chunk {
        std::vector<u8> data;
        s64 offset{};
        bool last{};
    };

    struct Lane {
        explicit Lane(NativeExtract& owner) : m_owner{owner} {}

        Result Create(const FileJob& job);
        Result WriteFiles();
        Result WriteFile(const FileJob& job);

        NativeExtract& m_owner;
        fs::FsNative& m_fs{m_owner.m_fs};
        ExtractQueueState& m_state{m_owner.m_state};
        ExtractQueue<FileJob> m_ready{m_state, 128};
        ExtractQueue<Chunk> m_data{m_state, 256, 4 * 1024 * 1024 / LANES};
        std::set<std::string, std::less<>> m_parents;
        Thread m_thread{};
        u64 m_files{}, m_bytes{};
        u64 m_mkdir_ticks{}, m_create_ticks{}, m_open_ticks{}, m_write_ticks{}, m_close_ticks{}, m_commit_ticks{};
    };

    Result SendChunk(bool last);

    fs::FsNative& m_fs;
    ui::InstallProgress& m_progress;
    ExtractQueueState m_state;
    std::set<std::string> m_pending; // queued or open files, guarded by m_state.mutex
    std::deque<Lane> m_lanes;
    size_t m_done{};
    size_t m_current{};
    Chunk m_chunk;
    s64 m_file_size{-1};
};

} // namespace sphaira::archive
