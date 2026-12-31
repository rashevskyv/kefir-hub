#include "fat_file.hpp"

#include <algorithm>
#include <bit>
#include <cstring>
#include <string>

namespace sphaira {
namespace {

constexpr std::uint32_t BAD = 0x0FFFFFF7; // above it: the end of a chain
constexpr std::size_t MAX_CHAIN = 0x40000; // 4 GiB of 16 KiB clusters
constexpr std::uint64_t WINDOW = 0x4000;

std::uint32_t Le(const std::uint8_t* data, int bytes) {
    std::uint32_t out{};
    for (int i = bytes; i--;) {
        out = out << 8 | data[i];
    }
    return out;
}

bool Same(std::string_view a, std::string_view b) {
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; };
    return std::ranges::equal(a, b, [&lower](char x, char y) { return lower(x) == lower(y); });
}

// "NAME    EXT" of a directory entry as "NAME.EXT".
std::string ShortName(const std::uint8_t* entry) {
    const auto part = [entry](int from, int to) {
        while (to > from && entry[to - 1] == ' ') {
            to--;
        }
        return std::string{entry + from, entry + to};
    };
    const auto name = part(0, 8), extension = part(8, 11);
    return extension.empty() ? name : name + '.' + extension;
}

} // namespace

bool FatFile::Open(Source volume, std::string_view path) {
    m_volume = std::move(volume);
    m_window.clear();
    m_chain.clear();
    m_size = 0;

    std::uint8_t boot[512];
    m_why = "boot sector";
    if (!m_volume(0, boot, sizeof(boot)) || Le(boot + 510, 2) != 0xAA55) {
        return false;
    }
    const auto sector = Le(boot + 0x0B, 2);
    const std::uint32_t per_cluster = boot[0x0D];
    const auto reserved = Le(boot + 0x0E, 2);
    const std::uint32_t fats = boot[0x10];
    const auto per_fat = Le(boot + 0x24, 4);
    // FAT32 only: it keeps the 16 bit "sectors per FAT" at zero.
    if (sector < 512 || sector > 4096 || !std::has_single_bit(sector) || !std::has_single_bit(per_cluster) ||
        Le(boot + 0x16, 2) || !per_fat || !fats) {
        return false;
    }
    m_cluster = std::uint64_t{sector} * per_cluster;
    m_fat = std::uint64_t{reserved} * sector;
    m_data = m_fat + std::uint64_t{fats} * per_fat * sector;

    auto cluster = Le(boot + 0x2C, 4);
    std::uint32_t size{};
    m_why = "no such file";
    while (!path.empty()) {
        const auto name = path.substr(0, path.find('/'));
        path.remove_prefix(std::min(path.size(), name.size() + 1));
        if (!FindIn(cluster, name, cluster, size)) {
            return false;
        }
    }
    m_why = "cluster chain";
    if (!Chain(cluster, m_chain) || size > m_chain.size() * m_cluster) {
        return false;
    }
    m_size = size;
    return true;
}

bool FatFile::Chain(std::uint32_t cluster, std::vector<std::uint32_t>& out) {
    out.clear();
    while (cluster >= 2 && cluster < BAD) {
        const auto at = m_fat + std::uint64_t{cluster} * 4;
        const auto start = at - at % WINDOW;
        if (m_window.empty() || m_window_at != start) {
            m_window.resize(WINDOW);
            if (!m_volume(start, m_window.data(), m_window.size())) {
                m_window.clear();
                return false;
            }
            m_window_at = start;
        }
        if (out.size() >= MAX_CHAIN) {
            return false;
        }
        out.push_back(cluster);
        cluster = Le(m_window.data() + at % WINDOW, 4) & 0x0FFFFFFF;
    }
    return cluster > BAD && !out.empty();
}

bool FatFile::ReadCluster(std::uint32_t cluster, std::uint64_t offset, void* out, std::uint64_t size) const {
    return m_volume(m_data + (std::uint64_t{cluster} - 2) * m_cluster + offset, out, size);
}

bool FatFile::FindIn(std::uint32_t dir, std::string_view name, std::uint32_t& cluster, std::uint32_t& size) {
    std::vector<std::uint32_t> chain;
    if (!Chain(dir, chain)) {
        return false;
    }

    std::vector<std::uint8_t> data(m_cluster);
    std::string long_name;
    for (const auto c : chain) {
        if (!ReadCluster(c, 0, data.data(), data.size())) {
            return false;
        }
        for (std::size_t off = 0; off + 32 <= data.size(); off += 32) {
            const auto entry = data.data() + off;
            if (!entry[0]) {
                return false; // the end of the directory
            }
            if (entry[0] == 0xE5) {
                long_name.clear();
                continue;
            }
            if (entry[11] == 0x0F) { // a piece of a long name, the last piece first
                const std::size_t piece = entry[0] & 0x1F;
                if (entry[0] & 0x40) {
                    long_name.assign(piece * 13, '\0');
                }
                if (!piece || piece * 13 > long_name.size()) {
                    long_name.clear();
                    continue;
                }
                constexpr int UNITS[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
                for (int i = 0; i < 13; i++) {
                    const auto unit = Le(entry + UNITS[i], 2);
                    long_name[(piece - 1) * 13 + i] = unit < 0x80 ? static_cast<char>(unit) : '?';
                }
                continue;
            }
            const bool label = entry[11] & 0x08;
            if (!label && (Same(name, long_name.c_str()) || Same(name, ShortName(entry)))) {
                cluster = Le(entry + 20, 2) << 16 | Le(entry + 26, 2);
                size = Le(entry + 28, 4);
                return true;
            }
            long_name.clear();
        }
    }
    return false;
}

bool FatFile::Read(std::uint64_t offset, void* out, std::uint64_t size) const {
    if (offset > m_size || size > m_size - offset) {
        return false;
    }
    auto dst = static_cast<std::uint8_t*>(out);
    while (size) {
        const auto skip = offset % m_cluster;
        const auto n = std::min(size, m_cluster - skip);
        if (!ReadCluster(m_chain[offset / m_cluster], skip, dst, n)) {
            return false;
        }
        offset += n, dst += n, size -= n;
    }
    return true;
}

} // namespace sphaira
