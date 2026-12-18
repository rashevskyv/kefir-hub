// host test for the text format of the download queue (download_queue.hpp). Run by tests/run.sh.
#include "download_queue.hpp"
#include <cassert>
#include <cstdio>

using namespace sphaira::dlqueue;

int main() {
    Queue q;
    q.title = "Alone in the Dark\tA New Nightmare\n";
    q.items.push_back({"https://archive.org/download/x/a b.rar", "/roms/ps2/a b.rar", "", 0, 3733832535ull});
    q.items.push_back({"https://x/y.zip", "/roms/ps2/y.zip", "d41d8cd98f00b204e9800998ecf8427e", 2, 123});

    // a round trip keeps every job; a tab or line break in the title is turned into a space
    const auto back = Parse(Serialize(q));
    assert(back && back->title == "Alone in the Dark A New Nightmare ");
    assert(back->items.size() == 2);
    assert(back->items[0].url == q.items[0].url && back->items[0].dest == q.items[0].dest);
    assert(back->items[0].hash.empty() && back->items[0].size == 3733832535ull);
    assert(back->items[1].hash == q.items[1].hash && back->items[1].hash_type == 2 && back->items[1].size == 123);
    assert(TotalSize(*back) == 3733832535ull + 123);

    // not ours, empty, or without a job: nothing to go on with
    assert(!Parse(""));
    assert(!Parse("hello\njob\ta\tb\t0\t\t5\n"));
    assert(!Parse("KEFIRQ1\ntitle\tx\n"));

    // bad lines are skipped, the good one stays; CRLF is accepted
    const auto mixed = Parse("KEFIRQ1\r\njob\tonly\ttwo\r\njob\t\t/d\t0\t\t5\r\njob\tu\t/d\t0\t\t5\r\njob\tu\t/e\t0\t\tx7\r\n");
    assert(mixed && mixed->items.size() == 2);
    assert(mixed->items[0].dest == "/d" && mixed->items[0].size == 5);
    assert(mixed->items[1].dest == "/e" && mixed->items[1].size == 0); // a size that is not a number reads as 0

    // a hash type the Hub does not know, or a path too long for FsPath, is not trusted (hash::Hash would hit unreachable())
    const auto odd = Parse("KEFIRQ1\njob\tu\t/a\t7\tabcd\t5\njob\tu\t/b\t3\tabcd\t5\njob\tu\t/" + std::string(800, 'x') + "\t0\t\t5\n");
    assert(odd && odd->items.size() == 1 && odd->items[0].dest == "/b" && odd->items[0].hash_type == 3);

    std::puts("test_download_queue: ok");
    return 0;
}
