#pragma once

#include <atomic>
#include <cstdint>

namespace sphaira {

// How many times, in this run, something was installed or a computer changed the card. Whatever is kept in
// memory notes the number and reads again when it has moved: the lists of translations, the lists of games.
inline std::atomic<std::uint32_t> g_content_changes{};

inline void NoteContentChange() {
    g_content_changes++;
}

// A list on screen watches the card with this. Main thread only.
struct ContentWatch {
    std::uint32_t seen{g_content_changes};
    std::uint64_t due_ns{}; // 0: nothing waits

    // the list has just been read
    void Looked() {
        seen = g_content_changes;
        due_ns = 0;
    }

    // true once after a change: the card has been quiet for a second, and `busy` is false (a copy or an install
    // box holds the card, or the user has ticks that a new list would drop). Call it every frame.
    auto Due(std::uint64_t now_ns, bool busy) -> bool {
        if (const std::uint32_t changes = g_content_changes; changes != seen) {
            seen = changes;
            due_ns = now_ns + 1'000'000'000;
        }
        if (!due_ns || busy || now_ns < due_ns) {
            return false;
        }
        due_ns = 0;
        return true;
    }
};

} // namespace sphaira
