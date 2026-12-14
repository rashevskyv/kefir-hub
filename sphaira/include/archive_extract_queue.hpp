#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <type_traits>
#include <utility>

namespace sphaira::archive {

// All queues share one stop result. Change it under the wait mutex so a
// failing stage wakes every producer and consumer, even when a queue is full.
struct ExtractQueueState {
    std::mutex mutex;
    std::condition_variable changed;

    std::uint32_t Error() const { return m_error.load(); }

    void Fail(std::uint32_t error) {
        if (!error) {
            return;
        }
        {
            std::lock_guard lock{mutex};
            if (!Error()) {
                m_error.store(error);
            }
        }
        changed.notify_all();
    }

    // Only the reader polls for UI cancellation when it would otherwise sleep.
    template <typename Ready, typename Poll = std::nullptr_t>
    bool Wait(std::unique_lock<std::mutex>& lock, Ready ready, Poll poll = nullptr) {
        const auto stop_or_ready = [&] { return Error() || ready(); };
        if constexpr (std::is_same_v<Poll, std::nullptr_t>) {
            changed.wait(lock, stop_or_ready);
        } else {
            while (!changed.wait_for(lock, std::chrono::milliseconds{20}, stop_or_ready)) {
                lock.unlock();
                poll();
                lock.lock();
            }
        }
        return !Error();
    }

private:
    std::atomic<std::uint32_t> m_error{};
};

template <typename T>
class ExtractQueue {
public:
    ExtractQueue(ExtractQueueState& state, size_t items, size_t bytes = 0)
        : m_state{state}, m_max_items{items}, m_max_bytes{bytes} {}

    // The producer supplies the payload's allocated size. It must fit in one queue.
    template <typename Poll = std::nullptr_t>
    bool Push(T&& item, size_t bytes = 0, Poll poll = nullptr) {
        std::unique_lock lock{m_state.mutex};
        if (!m_state.Wait(lock, [&] {
            return m_finished || (m_items.size() < m_max_items && bytes <= m_max_bytes - m_bytes);
        }, poll) || m_finished) {
            return false;
        }
        m_items.push_back({std::move(item), bytes});
        m_bytes += bytes;
        lock.unlock();
        m_state.changed.notify_all();
        return true;
    }

    bool Pop(T& item) {
        std::unique_lock lock{m_state.mutex};
        if (!m_state.Wait(lock, [&] { return m_finished || !m_items.empty(); }) || m_items.empty()) {
            return false;
        }
        item = std::move(m_items.front().item);
        m_bytes -= m_items.front().bytes;
        m_items.pop_front();
        lock.unlock();
        m_state.changed.notify_all();
        return true;
    }

    void Finish() {
        {
            std::lock_guard lock{m_state.mutex};
            m_finished = true;
        }
        m_state.changed.notify_all();
    }

private:
    struct Item {
        T item;
        size_t bytes;
    };

    ExtractQueueState& m_state;
    const size_t m_max_items;
    const size_t m_max_bytes;
    std::deque<Item> m_items;
    size_t m_bytes{};
    bool m_finished{};
};

} // namespace sphaira::archive
