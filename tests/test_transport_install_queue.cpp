#include <ui/menus/dbi/install_queue_state.hpp>
#include <cassert>
#include <optional>
#include <string>
#include <vector>

using namespace sphaira::ui::menu::dbi;

namespace {
struct Entry {
    std::string batch_id;
    std::string file_name;
    std::optional<unsigned> install_result;
    bool failed{};
};
struct Error {
    std::string name;
};
struct Pick {
    bool install_selected;
};
}

int main() {
    assert(HasKnownBatchTotals(TransportOrigin::Dbi));
    assert(HasKnownBatchTotals(TransportOrigin::Usb));
    assert(HasKnownBatchTotals(TransportOrigin::Web));
    assert(!HasKnownBatchTotals(TransportOrigin::Mtp));
    assert(!HasKnownBatchTotals(TransportOrigin::Ftp));

    std::vector<Entry> entries{
        {"first", "same.nsp", std::nullopt, false},
        {"second", "same.nsp", std::nullopt, false},
    };

    assert(FindQueueIndex(entries, "first", "same.nsp") == 0);
    assert(FindQueueIndex(entries, "second", "same.nsp") == 1);
    assert(FindQueueIndex(entries, "missing", "same.nsp") == QueueIndexNotFound);
    assert(!AllQueueEntriesTerminal(entries));
    assert(!CanTransitionToSummary(TransportOrigin::Web, false, false, 0));

    entries[0].install_result = 0;
    assert(!AllQueueEntriesTerminal(entries));
    entries[1].install_result = 0;
    assert(AllQueueEntriesTerminal(entries));
    assert(CanTransitionToSummary(TransportOrigin::Web, true, false, 0));

    assert(!CanTransitionToSummary(TransportOrigin::Ftp, false, true, 0));
    assert(!CanTransitionToSummary(TransportOrigin::Ftp, false, false, 1));
    assert(CanTransitionToSummary(TransportOrigin::Ftp, false, false, 0));

    assert(!CanTransitionToSummary(TransportOrigin::Mtp, false, true, 0));
    assert(!CanTransitionToSummary(TransportOrigin::Mtp, false, false, 1));
    assert(CanTransitionToSummary(TransportOrigin::Mtp, false, false, 0));

    assert(SUMMARY_GRACE_PERIOD_SEC == 3.0);
    assert(!ShouldStartSummaryGracePeriod(TransportOrigin::Dbi, true, false, false));
    assert(!ShouldStartSummaryGracePeriod(TransportOrigin::Usb, true, false, false));
    assert(!ShouldStartSummaryGracePeriod(TransportOrigin::Web, true, false, false));
    assert(!ShouldStartSummaryGracePeriod(TransportOrigin::Mtp, false, false, false));
    assert(!ShouldStartSummaryGracePeriod(TransportOrigin::Mtp, true, true, false));
    assert(!ShouldStartSummaryGracePeriod(TransportOrigin::Mtp, true, false, true));
    assert(ShouldStartSummaryGracePeriod(TransportOrigin::Mtp, true, false, false));
    assert(ShouldStartSummaryGracePeriod(TransportOrigin::Ftp, true, false, false));

    // a PC list of 34 with one ticked is "1 of 1", not "1 of 34"
    std::vector<Pick> list(34, Pick{false});
    list[0].install_selected = true;
    assert(SelectedQueuePosition(list, 0).number == 1 && SelectedQueuePosition(list, 0).count == 1);
    // ticked: 0, 5, 9; the third one is "3 of 3", the second "2 of 3"
    list[5].install_selected = list[9].install_selected = true;
    assert(SelectedQueuePosition(list, 9).number == 3 && SelectedQueuePosition(list, 9).count == 3);
    assert(SelectedQueuePosition(list, 5).number == 2);
    // nothing ticked: no counter
    std::vector<Pick> none(3, Pick{false});
    assert(SelectedQueuePosition(none, 0).number == 0 && SelectedQueuePosition(none, 0).count == 0);

    // the copy of a game broke off, the second try installed it: nothing to report
    std::vector<Entry> queue{{"", "zelda.nsp", {}, false}, {"", "mario.nsp", {}, false}};
    std::vector<Error> errors;
    assert(SettleFailures(queue, errors, 0, true) == 1);
    errors.push_back({"zelda.nsp"});
    assert(SettleFailures(queue, errors, 0, true) == 1); // failed twice is still one package
    errors.push_back({"zelda.nsp"});
    assert(SettleFailures(queue, errors, 0, false) == 0 && errors.empty());
    // another game went in: the failed one stays in the list
    assert(SettleFailures(queue, errors, 0, true) == 1);
    errors.push_back({"zelda.nsp"});
    assert(SettleFailures(queue, errors, 1, false) == 1 && errors.size() == 1);
    // a web retry is a new entry with the same name
    queue.push_back({"retry", "zelda.nsp", {}, false});
    assert(SettleFailures(queue, errors, 2, true) == 1);
    assert(SettleFailures(queue, errors, 2, false) == 0 && errors.empty());
}
