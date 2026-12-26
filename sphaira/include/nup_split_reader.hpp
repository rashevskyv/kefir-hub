#pragma once

// Read 7-Zip numbered NUP parts as one file. The callbacks provide physical files.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace sphaira::nup_split {

class Reader {
public:
    using SizeFn = std::function<bool(const std::string&, uint64_t&)>;
    using ReadFn = std::function<bool(const std::string&, uint64_t, void*, size_t)>;

    Reader(std::string first, uint64_t size, SizeFn size_fn, ReadFn read_fn)
        : m_first{std::move(first)}, m_sizes{size}, m_size_fn{std::move(size_fn)}, m_read_fn{std::move(read_fn)} {
        m_numbered = m_first.ends_with(".001");
    }

    bool Read(uint64_t offset, void* output, size_t count) {
        auto* out = static_cast<uint8_t*>(output);
        size_t part = 0;
        while (count) {
            if (!Ensure(part)) return false;
            const auto size = m_sizes[part];
            if (offset >= size) {
                offset -= size;
                ++part;
                continue;
            }
            const auto chunk = static_cast<size_t>(std::min<uint64_t>(size - offset, count));
            if (!m_read_fn(Path(part), offset, out, chunk)) return false;
            out += chunk;
            count -= chunk;
            offset = 0;
            ++part;
        }
        return true;
    }

    uint64_t Size() {
        while (Ensure(m_sizes.size())) {}
        uint64_t total = 0;
        constexpr auto limit = uint64_t{std::numeric_limits<int64_t>::max()};
        for (const auto size : m_sizes) {
            if (size > limit - total) return limit;
            total += size;
        }
        return total;
    }

private:
    std::string Path(size_t part) const {
        if (!part) return m_first;
        auto number = std::to_string(part + 1);
        if (number.size() < 3) number.insert(0, 3 - number.size(), '0');
        return m_first.substr(0, m_first.size() - 3) + number;
    }

    bool Ensure(size_t part) {
        while (part >= m_sizes.size()) {
            if (!m_numbered || m_sizes.size() >= 10000) return false;
            uint64_t size{};
            if (!m_size_fn(Path(m_sizes.size()), size) || !size || size > uint64_t{std::numeric_limits<int64_t>::max()}) return false;
            m_sizes.push_back(size);
        }
        return true;
    }

    std::string m_first;
    std::vector<uint64_t> m_sizes;
    SizeFn m_size_fn;
    ReadFn m_read_fn;
    bool m_numbered{};
};

} // namespace sphaira::nup_split
