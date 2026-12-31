#pragma once

#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

namespace sphaira {

// Read-only view of a system save as its file lies on the SYSTEM partition (a "DISF"
// container). For a save that cannot be mounted because its owner keeps it open.
// Layout after hactool's save.c (ISC). libnx-free, see tests/test_raw_save.cpp.
// ponytail: no signature check, and data is not checked against its hash tree (a block
// never written would read as stale bytes, not zeros) - the caller checks what it reads.
class RawSave {
public:
    // reads `size` bytes at `offset` of the save file, false on failure.
    using Source = std::function<bool(std::uint64_t offset, void* out, std::uint64_t size)>;
    // SHA-256 of `size` bytes into 32 bytes.
    using Hash = std::function<void(const void* data, std::uint64_t size, std::uint8_t* out)>;

    struct File {
        std::uint32_t block{};
        std::uint64_t size{};
    };

    // with a hash, only a header copy whose hash holds is used.
    bool Open(Source source, const Hash& hash = {});
    // the check a failed Open stopped at, for the log.
    const char* Why() const { return m_why; }
    // by name only, in any directory: the saves read here have no two files with one name.
    bool Find(std::string_view name, File& out) const;
    bool Read(const File& file, std::uint64_t offset, void* out, std::uint64_t size) const;

private:
    struct Extent {
        std::uint64_t virt, phys, size;
    };
    // two copies of a region, and a bit per block that says which one is current.
    struct Duplex {
        std::uint64_t a{}, b{};
        std::uint32_t power{};
        std::vector<std::uint8_t> bits;
    };

    bool ReadData(std::uint64_t offset, void* out, std::uint64_t size) const;
    bool ReadMeta(std::uint64_t offset, void* out, std::uint64_t size) const;
    bool ReadDuplex(const Duplex& duplex, std::uint64_t offset, void* out, std::uint64_t size) const;
    bool ReadChain(std::uint32_t block, std::uint64_t offset, void* out, std::uint64_t size) const;

    Source m_source;
    std::vector<Extent> m_data, m_meta;
    Duplex m_duplex;
    std::vector<std::uint32_t> m_journal; // virtual block -> physical block
    std::vector<std::uint8_t> m_fat;
    std::uint64_t m_data_base{}, m_journal_data{}, m_journal_block{}, m_files_data{}, m_block{};
    std::uint32_t m_file_table{};
    const char* m_why{""};
};

} // namespace sphaira
