#pragma once

// An NSZ read front to back as the NSP it was made from: the same files, each .ncz unpacked to its .nca.
// No console keys: an NCZ carries the key and counter of every encrypted section.
// zstd and AES come in as callbacks, so the offsets have a host test (tests/test_nsz_stream.cpp).

#include "nsp_dump.hpp"

#include <utility>

namespace sphaira::nsz {

inline constexpr uint64_t NCA_HEAD = 0x4000; // the start of an NCA is kept as it is in an NCZ

struct Section {
    uint64_t offset, size, crypto, padding; // offset and size in the NCA
    uint8_t key[16], counter[16];
};
static_assert(sizeof(Section) == 0x40);

struct Codec {
    std::function<void()> reset; // a new zstd frame follows
    // one streaming step: takes from in[in_at, in_size), gives into out[out_at, out_size). False: damaged
    std::function<bool(const uint8_t* in, size_t in_size, size_t& in_at, uint8_t* out, size_t out_size, size_t& out_at)> step;
};

// AES-128-CTR over `data`, which is at `offset` (a multiple of 16) of its NCA
using Crypt = std::function<void(const Section& section, uint64_t offset, uint8_t* data, size_t size)>;

struct Entry {
    std::string name{};    // in the NSP
    uint64_t offset{};     // in the NSP
    uint64_t size{};
    uint64_t source{};     // in the NSZ
    uint64_t stored{};
    bool packed{};
    std::vector<Section> sections{};
    uint64_t data{};       // where the compressed data starts, from the start of the entry
    std::vector<uint32_t> blocks{}; // stored size of each block; empty: one solid stream
    uint64_t block_size{};
};

class Stream {
public:
    // `chunk`: how much is unpacked at a time, a multiple of 16
    Stream(nsp_dump::Read read, Codec codec, Crypt crypt, size_t chunk = 1 << 20)
        : m_read{std::move(read)}, m_codec{std::move(codec)}, m_crypt{std::move(crypt)}, m_chunk_size{chunk} {}

    // reads the tables. False: not an NSZ that can be unpacked
    bool Open() {
        nsp_dump::Table table;
        if (!nsp_dump::ReadTable(m_read, table)) return false;
        m_head = std::move(table.head);
        m_size = m_head.size();
        for (size_t i = 0; i < table.files.size(); i++) {
            const auto& f = table.files[i];
            Entry e{.name = f.name, .offset = m_size, .size = f.size, .source = f.offset, .stored = f.size};
            if (e.name.ends_with(".ncz") && !OpenNcz(e)) return false;
            // the same header with the new places and sizes; ".ncz" -> ".nca" keeps the names' length
            auto* head = m_head.data() + 16 + i * 24;
            const uint64_t at = e.offset - m_head.size();
            std::memcpy(head, &at, 8);
            std::memcpy(head + 8, &e.size, 8);
            if (e.packed) {
                const auto name_at = 16 + table.files.size() * 24 + nsp_dump::U32(head + 16);
                m_head[name_at + e.name.size() - 1] = 'a';
                e.name.back() = 'a';
            }
            m_size += e.size;
            m_entries.push_back(std::move(e));
        }
        return true;
    }

    uint64_t Size() const { return m_size; }
    const std::vector<Entry>& Entries() const { return m_entries; }

    // the next bytes of the NSP; 0 at its end, -1 when the NSZ is damaged
    int64_t Next(void* data, size_t size) {
        auto* out = static_cast<uint8_t*>(data);
        size_t done = 0;
        while (done < size && m_pos < m_size) {
            size_t n = 0;
            if (m_pos < m_head.size()) {
                n = static_cast<size_t>(std::min<uint64_t>(size - done, m_head.size() - m_pos));
                std::memcpy(out + done, m_head.data() + m_pos, n);
            } else {
                while (m_pos >= m_entries[m_index].offset + m_entries[m_index].size) m_index++;
                const auto& e = m_entries[m_index];
                const auto at = m_pos - e.offset;
                n = static_cast<size_t>(std::min<uint64_t>(size - done, e.size - at));
                if (!e.packed || at < NCA_HEAD) {
                    if (e.packed) n = static_cast<size_t>(std::min<uint64_t>(n, NCA_HEAD - at));
                    if (!m_read(out + done, e.source + at, n)) return -1;
                } else {
                    if (at == NCA_HEAD) Begin(e);
                    if (at >= m_chunk_at + m_chunk.size() && !Fill(e, at)) return -1;
                    n = static_cast<size_t>(std::min<uint64_t>(n, m_chunk_at + m_chunk.size() - at));
                    std::memcpy(out + done, m_chunk.data() + (at - m_chunk_at), n);
                }
            }
            done += n;
            m_pos += n;
        }
        return static_cast<int64_t>(done);
    }

private:
    bool OpenNcz(Entry& e) {
        uint8_t h[24];
        if (e.stored < NCA_HEAD + 16 || !m_read(h, e.source + NCA_HEAD, 16) || std::memcmp(h, "NCZSECTN", 8)) return false;
        const auto count = nsp_dump::U64(h + 8);
        if (!count || count > 0x400) return false;
        e.packed = true;
        e.sections.resize(count);
        if (!m_read(e.sections.data(), e.source + NCA_HEAD + 16, count * sizeof(Section))) return false;
        e.size = NCA_HEAD;
        for (const auto& s : e.sections) {
            if (s.offset >= (1ULL << 48) || s.size >= (1ULL << 48)) return false;
            e.size = std::max(e.size, s.offset + s.size);
        }
        e.data = NCA_HEAD + 16 + count * sizeof(Section);
        if (e.stored < e.data + 8 || !m_read(h, e.source + e.data, 8)) return false;
        if (std::memcmp(h, "NCZBLOCK", 8)) return true; // one zstd stream
        if (!m_read(h, e.source + e.data, 24) || h[8] != 2 || h[9] != 1 || h[11] < 14 || h[11] > 32) return false;
        e.block_size = 1ULL << h[11];
        const uint64_t blocks = nsp_dump::U32(h + 12), unpacked = nsp_dump::U64(h + 16);
        // the block count is from the file and a failed allocation ends the Hub: 4M blocks is 64 GiB at the smallest size
        if (unpacked != e.size - NCA_HEAD || blocks != (unpacked + e.block_size - 1) / e.block_size || !blocks || blocks > 0x400000) return false;
        e.blocks.resize(blocks);
        if (!m_read(e.blocks.data(), e.source + e.data + 24, blocks * 4)) return false;
        e.data += 24 + blocks * 4;
        return true;
    }

    void Begin(const Entry& e) {
        m_chunk.clear();
        m_chunk_at = NCA_HEAD;
        m_in.clear();
        m_in_at = 0;
        m_src = e.data;
        m_src_end = e.blocks.empty() ? e.stored : e.data;
        m_block = 0;
        m_block_left = 0;
        m_block_raw = false;
        m_codec.reset();
    }

    // unpacks and encrypts the NCA bytes from `at`, which follow the last ones
    bool Fill(const Entry& e, uint64_t at) {
        m_chunk.resize(static_cast<size_t>(std::min<uint64_t>(m_chunk_size, e.size - at)));
        m_chunk_at = at;
        if (!Unpack(e, m_chunk.data(), m_chunk.size())) return false;
        const auto end = at + m_chunk.size();
        for (const auto& s : e.sections) {
            // 3 and up: the AES-CTR kinds, as the installer reads it; the others are stored as they are
            if (s.crypto < 3) continue;
            const auto from = std::max(at, s.offset), to = std::min(end, s.offset + s.size);
            if (from < to) m_crypt(s, from, m_chunk.data() + (from - at), static_cast<size_t>(to - from));
        }
        return true;
    }

    bool Unpack(const Entry& e, uint8_t* out, size_t size) {
        size_t done = 0;
        while (done < size) {
            size_t want = size;
            if (!e.blocks.empty()) {
                if (!m_block_left && !NextBlock(e)) return false;
                want = done + static_cast<size_t>(std::min<uint64_t>(size - done, m_block_left));
                if (m_block_raw) {
                    if (!m_read(out + done, e.source + m_src, want - done)) return false;
                    m_src += want - done;
                    m_block_left -= want - done;
                    done = want;
                    continue;
                }
            }
            if (m_in_at == m_in.size() && m_src < m_src_end) {
                m_in.resize(static_cast<size_t>(std::min<uint64_t>(m_chunk_size, m_src_end - m_src)));
                if (!m_read(m_in.data(), e.source + m_src, m_in.size())) return false;
                m_src += m_in.size();
                m_in_at = 0;
            }
            const auto in_before = m_in_at;
            const auto done_before = done;
            if (!m_codec.step(m_in.data(), m_in.size(), m_in_at, out, want, done)) return false;
            if (done == done_before && m_in_at == in_before) return false; // the data ends too soon
            if (!e.blocks.empty()) m_block_left -= done - done_before;
        }
        return true;
    }

    bool NextBlock(const Entry& e) {
        if (m_block >= e.blocks.size()) return false;
        const auto last = m_block + 1 == e.blocks.size();
        const auto rest = (e.size - NCA_HEAD) % e.block_size;
        m_block_left = last && rest ? rest : e.block_size;
        const uint64_t stored = e.blocks[m_block++];
        m_block_raw = stored >= m_block_left; // it did not get smaller: kept as it is
        m_src = m_src_end; // the blocks follow each other, whatever the codec left unread
        m_src_end = m_src + stored;
        m_in.clear();
        m_in_at = 0;
        if (m_src_end > e.stored) return false;
        m_codec.reset();
        return true;
    }

    nsp_dump::Read m_read;
    Codec m_codec;
    Crypt m_crypt;
    size_t m_chunk_size;

    std::vector<uint8_t> m_head, m_chunk, m_in;
    std::vector<Entry> m_entries;
    uint64_t m_size{}, m_pos{}, m_chunk_at{}, m_src{}, m_src_end{}, m_block_left{};
    size_t m_index{}, m_in_at{}, m_block{};
    bool m_block_raw{};
};

} // namespace sphaira::nsz
