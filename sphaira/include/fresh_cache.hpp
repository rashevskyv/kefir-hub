#pragma once

#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sphaira {

// Answers of web sites, by their address, so a page opened again does not ask the site again. It lives as long
// as the Hub runs, with no time limit. Each answer is kept with the `version` of the console it was asked at
// (content_changes.hpp): an install or a transfer from a computer moves the version, and the answer is old.
// Any thread may use it.
class FreshCache {
public:
    auto Get(const std::string& url, std::uint32_t version) -> std::optional<std::vector<std::uint8_t>> {
        std::scoped_lock lock{m_mutex};
        const auto it = m_entries.find(url);
        if (it == m_entries.end() || it->second.version != version) {
            return std::nullopt;
        }
        return it->second.data;
    }

    // `version` from before the request: a change while the answer is on its way makes it old
    void Put(const std::string& url, std::vector<std::uint8_t> data, std::uint32_t version) {
        std::scoped_lock lock{m_mutex};
        m_entries[url] = {std::move(data), version};
    }

    void Clear() {
        std::scoped_lock lock{m_mutex};
        m_entries.clear();
    }

private:
    struct Entry {
        std::vector<std::uint8_t> data;
        std::uint32_t version;
    };

    std::mutex m_mutex;
    std::map<std::string, Entry> m_entries;
};

} // namespace sphaira
