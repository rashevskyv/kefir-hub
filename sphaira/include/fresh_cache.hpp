#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sphaira {

// What was downloaded in the last `lifetime`, by its address, so a page opened again does not ask the site
// again. It lives as long as the Hub runs. Any thread may use it.
// ponytail: the clock may stop while the console sleeps; then a list from before the sleep is used for the
// rest of its lifetime after the wake. Take the time of day if that is ever seen.
class FreshCache {
public:
    using Clock = std::chrono::steady_clock;

    explicit FreshCache(Clock::duration lifetime) : m_lifetime{lifetime} {}

    auto Get(const std::string& url, Clock::time_point now = Clock::now()) -> std::optional<std::vector<std::uint8_t>> {
        std::scoped_lock lock{m_mutex};
        const auto it = m_entries.find(url);
        if (it == m_entries.end() || now - it->second.at >= m_lifetime) {
            return std::nullopt;
        }
        return it->second.data;
    }

    void Put(const std::string& url, std::vector<std::uint8_t> data, Clock::time_point now = Clock::now()) {
        std::scoped_lock lock{m_mutex};
        m_entries[url] = {std::move(data), now};
    }

    void Clear() {
        std::scoped_lock lock{m_mutex};
        m_entries.clear();
    }

private:
    struct Entry {
        std::vector<std::uint8_t> data;
        Clock::time_point at;
    };

    const Clock::duration m_lifetime;
    std::mutex m_mutex;
    std::map<std::string, Entry> m_entries;
};

} // namespace sphaira
