#include "raw_save.hpp"

#include <algorithm>
#include <cstring>

namespace sphaira {
namespace {

constexpr std::uint64_t HEADER_SIZE = 0x4000;
constexpr std::uint32_t END = 0xFFFFFFFF;
constexpr std::uint64_t ENTRY_SIZE = 0x60; // of the file table
// a system save is a few MiB. These bound what a broken header could ask for.
constexpr std::uint64_t MAX_TABLE = 0x1000000;
constexpr std::uint32_t MAX_FILES = 0x1000; // of one list walk

template <typename T>
T Get(const std::vector<std::uint8_t>& data, std::uint64_t offset) {
    T out{};
    if (offset + sizeof(T) <= data.size()) {
        std::memcpy(&out, data.data() + offset, sizeof(T));
    }
    return out;
}

bool HasMagics(const std::vector<std::uint8_t>& h) {
    const auto is = [&h](std::uint64_t offset, const char* magic) { return !std::memcmp(h.data() + offset, magic, 4); };
    return is(0x100, "DISF") && is(0x300, "DPFS") && is(0x344, "IVFC") && is(0x408, "JNGL") &&
        is(0x608, "SAVE") && is(0x650, "RMAP") && is(0x690, "RMAP");
}

} // namespace

bool RawSave::Open(Source source, const Hash& hash) {
    m_source = std::move(source);
    m_data.clear();
    m_meta.clear();
    const auto fail = [this](const char* why) {
        m_why = why;
        return false;
    };

    // two header copies: the first whose hash holds. A copy caught in the middle of a write has a bad one.
    std::vector<std::uint8_t> h;
    m_why = "no DISF header";
    for (const auto at : {std::uint64_t{0}, HEADER_SIZE}) {
        std::vector<std::uint8_t> copy(HEADER_SIZE);
        if (!m_source(at, copy.data(), copy.size()) || !HasMagics(copy)) {
            continue;
        }
        if (hash) {
            std::uint8_t sum[32]{};
            hash(copy.data() + 0x300, copy.size() - 0x300, sum);
            if (std::memcmp(sum, copy.data() + 0x108, sizeof(sum))) {
                m_why = "header hash";
                continue;
            }
        }
        h = std::move(copy);
        break;
    }
    if (h.empty()) {
        return false;
    }
    const auto u32 = [&h](std::uint64_t offset) { return Get<std::uint32_t>(h, offset); };
    const auto u64 = [&h](std::uint64_t offset) { return Get<std::uint64_t>(h, offset); };

    const auto read_map = [this](std::uint64_t offset, std::uint32_t count, std::vector<Extent>& out) {
        if (!count || count > MAX_TABLE / 0x20) {
            return false;
        }
        std::vector<std::uint8_t> raw(count * 0x20);
        if (!m_source(offset, raw.data(), raw.size())) {
            return false;
        }
        for (std::uint32_t i = 0; i < count; i++) {
            out.push_back({Get<std::uint64_t>(raw, i * 0x20), Get<std::uint64_t>(raw, i * 0x20 + 8), Get<std::uint64_t>(raw, i * 0x20 + 16)});
        }
        return true;
    };

    m_data_base = u64(0x148);
    if (!read_map(u64(0x128), u32(0x658), m_data) || !read_map(u64(0x138), u32(0x698), m_meta)) {
        return fail("remap table");
    }

    // duplex: the master bits in the header pick the copies of level 1, level 1 picks those of level 2.
    const auto master = u64(u64(0x258) == 1 ? 0x1B0 : 0x1A8);
    const auto master_size = u64(0x1B8);
    const auto l1_size = u64(0x168);
    if (master > h.size() || master_size > h.size() - master || !l1_size || l1_size > MAX_TABLE) {
        return fail("duplex sizes");
    }
    Duplex l1{u64(0x158), u64(0x160), u32(0x32C), {h.begin() + master, h.begin() + master + master_size}};
    m_duplex = {u64(0x170), u64(0x178), u32(0x340), std::vector<std::uint8_t>(l1_size)};
    if (l1.power > 30 || m_duplex.power > 30 || !ReadDuplex(l1, 0, m_duplex.bits.data(), l1_size)) {
        return fail("duplex bits");
    }

    m_journal_data = u64(0x188);
    m_journal_block = u64(0x420);
    const auto blocks = u32(0x42C);
    if (!m_journal_block || !blocks || blocks > MAX_TABLE / 8) {
        return fail("journal sizes");
    }
    std::vector<std::uint8_t> map(blocks * std::uint64_t{8});
    if (!ReadMeta(u64(0x1D8), map.data(), map.size())) {
        return fail("journal map");
    }
    m_journal.resize(blocks);
    for (std::uint32_t i = 0; i < blocks; i++) {
        m_journal[i] = Get<std::uint32_t>(map, i * std::uint64_t{8}) & 0x7FFFFFFF;
    }

    m_files_data = u64(0x39C); // level 4 of the data hash tree: the file blocks
    m_block = u64(0x618);
    m_file_table = u32(0x64C);

    // format 5 keeps the allocation table inside its own hash tree.
    const bool v5 = u32(0x104) >= 0x50000;
    const auto fat_offset = u64(v5 ? 0xB18 : 0x248);
    const auto fat_size = u64(v5 ? 0xB20 : 0x250);
    if (!m_block || !fat_size || fat_size > MAX_TABLE) {
        return fail("allocation table sizes");
    }
    m_fat.resize(fat_size);
    return ReadMeta(fat_offset, m_fat.data(), m_fat.size()) || fail("allocation table");
}

// copies [offset, offset + size) of a remapped space, extent by extent.
bool RawSave::ReadData(std::uint64_t offset, void* out, std::uint64_t size) const {
    auto dst = static_cast<std::uint8_t*>(out);
    while (size) {
        const auto it = std::ranges::find_if(m_data, [offset](const auto& e) { return offset >= e.virt && offset - e.virt < e.size; });
        if (it == m_data.end()) {
            return false;
        }
        const auto n = std::min(size, it->virt + it->size - offset);
        if (!m_source(m_data_base + it->phys + (offset - it->virt), dst, n)) {
            return false;
        }
        offset += n, dst += n, size -= n;
    }
    return true;
}

bool RawSave::ReadMeta(std::uint64_t offset, void* out, std::uint64_t size) const {
    auto dst = static_cast<std::uint8_t*>(out);
    while (size) {
        const auto it = std::ranges::find_if(m_meta, [offset](const auto& e) { return offset >= e.virt && offset - e.virt < e.size; });
        if (it == m_meta.end()) {
            return false;
        }
        const auto n = std::min(size, it->virt + it->size - offset);
        if (!ReadDuplex(m_duplex, it->phys + (offset - it->virt), dst, n)) {
            return false;
        }
        offset += n, dst += n, size -= n;
    }
    return true;
}

bool RawSave::ReadDuplex(const Duplex& duplex, std::uint64_t offset, void* out, std::uint64_t size) const {
    auto dst = static_cast<std::uint8_t*>(out);
    const auto block = std::uint64_t{1} << duplex.power;
    while (size) {
        const auto index = offset / block;
        // bits count from the top of each little-endian u32.
        const bool second = Get<std::uint32_t>(duplex.bits, index / 32 * 4) & (0x80000000u >> (index % 32));
        const auto n = std::min(size, block - offset % block);
        if (!ReadData((second ? duplex.b : duplex.a) + offset, dst, n)) {
            return false;
        }
        offset += n, dst += n, size -= n;
    }
    return true;
}

// a file is a chain of segments of blocks. Entry `block + 1` of the table describes the segment at `block`.
bool RawSave::ReadChain(std::uint32_t block, std::uint64_t offset, void* out, std::uint64_t size) const {
    auto dst = static_cast<std::uint8_t*>(out);
    const auto entries = m_fat.size() / 8;
    for (std::size_t hops = 0; size && block != END && hops < entries; hops++) {
        const auto index = std::uint64_t{block} + 1;
        if (index >= entries) {
            return false;
        }
        const auto next = Get<std::uint32_t>(m_fat, index * 8 + 4);
        std::uint64_t length = 1;
        if (next & 0x80000000) {
            const auto last = Get<std::uint32_t>(m_fat, (index + 1) * 8 + 4);
            if (last < index) {
                return false;
            }
            length = last - index + 1;
        }

        const auto bytes = length * m_block;
        if (offset >= bytes) {
            offset -= bytes;
        } else {
            auto pos = m_files_data + block * m_block + offset;
            for (auto left = std::min(size, bytes - offset); left;) {
                const auto i = pos / m_journal_block;
                if (i >= m_journal.size()) {
                    return false;
                }
                const auto n = std::min(left, m_journal_block - pos % m_journal_block);
                if (!ReadData(m_journal_data + m_journal[i] * m_journal_block + pos % m_journal_block, dst, n)) {
                    return false;
                }
                pos += n, dst += n, left -= n, size -= n;
            }
            offset = 0;
        }
        block = (next & 0x7FFFFFFF) ? (next & 0x7FFFFFFF) - 1 : END;
    }
    return !size;
}

bool RawSave::Find(std::string_view name, File& out) const {
    std::vector<std::uint8_t> entry(ENTRY_SIZE);
    // entry 0 holds the capacity, entry 1 heads the list of files in use.
    std::uint32_t capacity{};
    if (!ReadChain(m_file_table, 4, &capacity, 4) || !ReadChain(m_file_table, ENTRY_SIZE, entry.data(), entry.size())) {
        return false;
    }

    auto index = Get<std::uint32_t>(entry, 0x5C);
    for (std::uint32_t hops = 0; index && index < capacity && hops < MAX_FILES; hops++) {
        if (!ReadChain(m_file_table, index * ENTRY_SIZE, entry.data(), entry.size())) {
            return false;
        }
        const auto text = reinterpret_cast<const char*>(entry.data()) + 4;
        if (name == std::string_view{text, ::strnlen(text, 0x40)}) {
            out = {Get<std::uint32_t>(entry, 0x48), Get<std::uint64_t>(entry, 0x4C)};
            return true;
        }
        index = Get<std::uint32_t>(entry, 0x5C);
    }
    return false;
}

bool RawSave::Read(const File& file, std::uint64_t offset, void* out, std::uint64_t size) const {
    if (offset > file.size || size > file.size - offset) {
        return false;
    }
    return ReadChain(file.block, offset, out, size);
}

} // namespace sphaira
