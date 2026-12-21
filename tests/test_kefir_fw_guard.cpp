// Host test for sphaira/include/ui/menus/kefir/kefir_fw_guard.hpp.
//     g++ -std=c++20 -I sphaira/include tests/test_kefir_fw_guard.cpp -o /tmp/t && /tmp/t

#include "ui/menus/kefir/kefir_fw_guard.hpp"

#include <cstdio>

using namespace sphaira::ui::menu::kefir::fwguard;

#define CHECK(expr)                                                     \
    do {                                                                \
        if (!(expr)) {                                                  \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr); \
            return 1;                                                   \
        }                                                               \
    } while (0)

int main() {
    // newer than supported: blocked; equal or older: allowed
    CHECK(Check("23.0.1", "23.5.0") == Verdict::Blocked);
    CHECK(Check("23.0.1", "23.0.2") == Verdict::Blocked);
    CHECK(Check("23.0.1", "23.0.1") == Verdict::Allow);
    CHECK(Check("23.0.1", "22.1.0") == Verdict::Allow);
    CHECK(Check("23.6.0", "23.10.0") == Verdict::Blocked); // numeric, not text, compare
    // not Kefir (no line 2) or unreadable target: the guard does not judge
    CHECK(Check("", "23.5.0") == Verdict::Allow);
    CHECK(Check("Not Found", "23.5.0") == Verdict::Allow);
    CHECK(Check("23.0.1", "") == Verdict::Allow);

    // pending file round trip
    CHECK(ParsePending(FormatPending("23.5.0")) == "23.5.0");
    CHECK(ParsePending("23.5.0\r\nrest") == "23.5.0");
    CHECK(ParsePending("").empty());
    CHECK(ParsePending("garbage\n").empty());

    // resume after the Kefir update
    CHECK(ResumeAfterKefirUpdate("", "23.6.0") == Resume::None);
    CHECK(ResumeAfterKefirUpdate("23.5.0", "23.6.0") == Resume::Offer);
    CHECK(ResumeAfterKefirUpdate("23.5.0", "23.0.1") == Resume::StillBlocked);
    CHECK(ResumeAfterKefirUpdate("23.5.0", "Not Found") == Resume::StillBlocked);

    std::printf("kefir_fw_guard: all checks passed\n");
    return 0;
}
