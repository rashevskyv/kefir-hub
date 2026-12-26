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

    // the server list: thresholds by Kefir release, in any order
    const SupportList list{{"943", "23.6.0"}, {"921", "23.0.0"}, {"933", "23.5.0"}};
    CHECK(SupportedByList(list, "945") == "23.6.0"); // not listed: inherits
    CHECK(SupportedByList(list, "943") == "23.6.0");
    CHECK(SupportedByList(list, "940") == "23.5.0");
    CHECK(SupportedByList(list, "927") == "23.0.0"); // a Kefir with no line 2 is covered too
    CHECK(SupportedByList(list, "920").empty());
    CHECK(SupportedByList(list, "Not Found").empty());
    CHECK(SupportedByList({}, "945").empty());

    CHECK(InstalledSupported(list, "946", "24.0.0") == "24.0.0"); // stale list: the pack's line 2 is newer
    CHECK(InstalledSupported(list, "943", "24.0.0") == "23.6.0"); // exact entry wins
    CHECK(InstalledSupported(list, "946", "Not Found") == "23.6.0");
    CHECK(InstalledSupported(list, "927", "") == "23.0.0");
    CHECK(InstalledSupported({}, "945", "23.6.0") == "23.6.0");

    // duplicate keys (e.g. a broken server file): last entry wins, matching standard JSON semantics
    const SupportList dup_list{{"947", "21.1.0"}, {"947", "22.5.0"}, {"947", "23.6.0"}};
    CHECK(SupportedByList(dup_list, "947") == "23.6.0");
    CHECK(InstalledSupported(dup_list, "947", "23.6.0") == "23.6.0");

    std::printf("kefir_fw_guard: all checks passed\n");
    return 0;
}
