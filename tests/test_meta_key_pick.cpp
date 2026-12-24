#include "meta_key_pick.hpp"

#include <cstdio>
#include <vector>

struct Key {
    std::uint32_t version;
};

int main() {
    using sphaira::ncm::PickKey;
    int fail = 0;
    const auto check = [&fail](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAIL %s\n", what);
            fail = 1;
        }
    };

    const std::vector<Key> two{{720896}, {786432}}; // 1.4.3 left behind, 1.5.0 in use
    check(PickKey(two, 786432) == &two[1], "the version in use, not the first key");
    check(PickKey(two, 720896) == &two[0], "the old version by its own number");
    check(PickKey(two, 1) == nullptr, "two keys and neither fits: no guess");

    const std::vector<Key> one{{65536}};
    check(PickKey(one, 65536) == &one[0], "one key");
    check(PickKey(one, 0) == &one[0], "one key is the answer whatever the version");
    check(PickKey(std::vector<Key>{}, 0) == nullptr, "no key");
    return fail;
}
