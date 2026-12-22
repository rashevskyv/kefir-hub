// Host test for sphaira/include/openpak_check.hpp

#include "openpak_check.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::openpak;

int main() {
    // no server address: nothing to compare with
    assert(JudgeNames(1, 1, 2, 0, 2, true) == Check::Unknown);
    // the sign-in name must lead to the server on every Kefir
    assert(JudgeNames(9, 1, 2, 1, 2, true) == Check::Bad && JudgeNames(0, 0, 0, 1, 2, false) == Check::Bad);
    // the NAT names count only when this Kefir answers them
    assert(JudgeNames(1, 0, 0, 1, 2, false) == Check::Ok);
    assert(JudgeNames(1, 1, 2, 1, 2, true) == Check::Ok);
    assert(JudgeNames(1, 1, 1, 1, 2, true) == Check::Bad && JudgeNames(1, 0, 2, 1, 2, true) == Check::Bad);

    const std::uint32_t a[4] = {1, 500, 77, 0}, b[4] = {1, 501, 77, 0}, junk[4] = {2, 500, 77, 0}, zero[4] = {1, 0, 77, 0};
    NatProbe p;
    p.Reply(0, a, 12, 1);
    p.Reply(0, junk, 16, 1);
    p.Reply(0, zero, 16, 1);
    assert(p.replies == 0);
    p.Reply(0, a, 16, 1);
    p.Reply(0, b, 16, 1); // a second answer of the same server does not count
    p.Reply(1, a, 16, 1);
    assert(p.replies == 3 && !p.changed);
    p.Reply(2, b, 16, 1);
    assert(p.replies == 7 && p.changed);

    std::puts("test_openpak_check: ok");
    return 0;
}
