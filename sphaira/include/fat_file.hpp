#pragma once

#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

namespace sphaira {

// One file of a FAT32 volume, read past the filesystem: for a file another process keeps
// open, which fs refuses to open a second time. Read only.
// libnx-free, see tests/test_fat_file.cpp.
class FatFile {
public:
    // reads `size` bytes at `offset` of the volume, false on failure.
    using Source = std::function<bool(std::uint64_t offset, void* out, std::uint64_t size)>;

    // path like "save/80000000000000e2": ascii, any case, no leading slash.
    bool Open(Source volume, std::string_view path);
    bool Read(std::uint64_t offset, void* out, std::uint64_t size) const;
    std::uint64_t Size() const { return m_size; }
    // the check a failed Open stopped at, for the log.
    const char* Why() const { return m_why; }

private:
    bool Chain(std::uint32_t cluster, std::vector<std::uint32_t>& out);
    bool FindIn(std::uint32_t dir, std::string_view name, std::uint32_t& cluster, std::uint32_t& size);
    bool ReadCluster(std::uint32_t cluster, std::uint64_t offset, void* out, std::uint64_t size) const;

    Source m_volume;
    std::uint64_t m_fat{}, m_data{}, m_cluster{}, m_size{};
    std::vector<std::uint32_t> m_chain;
    std::vector<std::uint8_t> m_window; // the piece of the FAT read last
    std::uint64_t m_window_at{};
    const char* m_why{""};
};

} // namespace sphaira
