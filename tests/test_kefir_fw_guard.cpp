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

    // the watcher: installed Kefir supports up to 23.0.1, console runs 23.0.1
    CHECK(Watch("23.0.1", "23.5.0", "23.0.1", "") == Notice::Hold);               // new firmware, no Kefir for it
    CHECK(Watch("23.0.1", "23.5.0", "23.0.1", "23.0.1") == Notice::Hold);         // latest Kefir does not support it either
    CHECK(Watch("23.0.1", "23.5.0", "23.0.1", "23.5.0") == Notice::UpdateKefir);  // a Kefir supports it
    CHECK(Watch("23.0.1", "23.5.0", "23.0.1", "23.6.0") == Notice::UpdateKefir);
    CHECK(Watch("23.0.1", "23.5.0", "23.5.0", "23.5.0") == Notice::None);         // installed Kefir supports it
    CHECK(Watch("23.5.0", "23.5.0", "23.0.1", "") == Notice::None);               // console already runs it
    CHECK(Watch("23.0.1", "23.5.0", "Not Found", "") == Notice::None);            // not Kefir
    CHECK(Watch("23.0.1", "", "23.0.1", "") == Notice::None);                     // store unreadable
    CHECK(SeenKey(Notice::Hold, "23.5.0") == "hold 23.5.0");
    CHECK(SeenKey(Notice::UpdateKefir, "23.5.0") == "kefir 23.5.0");

    // the newest Kefir's supported firmware from its server file
    CHECK(LatestKefirSupported("945", "946\n23.6.0\n23.0.1\n") == "23.6.0");
    CHECK(LatestKefirSupported("945", "945\r\n23.0.1\r\n") == "23.0.1");  // the same release
    CHECK(LatestKefirSupported("946", "945\n23.0.1\n").empty());          // older than the installed one
    CHECK(LatestKefirSupported("945", "946\n").empty());                  // no firmware line
    CHECK(LatestKefirSupported("945", "").empty());

    std::printf("kefir_fw_guard: all checks passed\n");
    return 0;
}
