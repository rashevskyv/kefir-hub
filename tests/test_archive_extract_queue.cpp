#include "archive_extract_queue.hpp"

#include <cassert>
#include <cstdio>
#include <thread>
#include <vector>

using sphaira::archive::ExtractQueue;
using sphaira::archive::ExtractQueueState;

int main() {
    // Ordered handoff through three independently bounded queues. The data
    // queue can hold one full chunk even though there are more item slots.
    {
        ExtractQueueState state;
        ExtractQueue<int> pending{state, 2}, ready{state, 2};
        ExtractQueue<std::vector<int>> data{state, 8, 8 * sizeof(int)};
        std::thread creator{[&] {
            int job{};
            while (pending.Pop(job)) {
                assert(ready.Push(std::move(job)));
            }
            ready.Finish();
        }};
        std::thread writer{[&] {
            int job{};
            for (int i = 1; i <= 500; ++i) {
                std::vector<int> chunk;
                assert(ready.Pop(job) && job == i);
                assert(data.Pop(chunk) && chunk == std::vector<int>(8, i));
            }
            assert(!ready.Pop(job));
        }};
        for (int i = 1; i <= 500; ++i) {
            assert(pending.Push(int{i}));
            assert(data.Push(std::vector<int>(8, i), 8 * sizeof(int)));
        }
        pending.Finish();
        data.Finish();
        creator.join();
        writer.join();
    }

    // Cancellation while a producer waits for bytes, with item slots free.
    // A consumer on another queue also wakes, and a later error loses.
    {
        ExtractQueueState state;
        ExtractQueue<int> full{state, 8, 8}, empty{state, 8};
        assert(full.Push(1, 8));
        std::thread consumer{[&] {
            int item{};
            assert(!empty.Pop(item));
        }};
        assert(!full.Push(2, 1, [&] { state.Fail(42); }));
        consumer.join();
        state.Fail(43);
        assert(state.Error() == 42);
        int item{};
        assert(!full.Pop(item));
    }

    // Item limits also apply to zero-byte jobs. Finish releases a producer.
    {
        ExtractQueueState state;
        ExtractQueue<int> queue{state, 1};
        assert(queue.Push(1));
        assert(!queue.Push(2, 0, [&] { queue.Finish(); }));
        int item{};
        assert(queue.Pop(item) && item == 1);
        assert(!queue.Pop(item));
        assert(!queue.Push(3));
    }

    std::puts("test_archive_extract_queue: ok");
}
