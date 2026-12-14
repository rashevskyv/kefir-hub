#include "openpak_titles.hpp"

#include <cassert>
#include <cstring>

int main() {
    using namespace sphaira::openpak;
    assert(ParseTitleStatus("live") == TitleStatus::Live);
    assert(ParseTitleStatus("beta") == TitleStatus::Beta);
    assert(ParseTitleStatus("alpha") == TitleStatus::Alpha);
    assert(ParseTitleStatus("requestable") == TitleStatus::None);
    assert(ParseTitleStatus("") == TitleStatus::None);

    assert(ParseTitleId("01006F8002326000") == 0x01006F8002326000ULL);
    assert(ParseTitleId("01009b500007c000") == 0x01009B500007C000ULL);
    assert(ParseTitleId("") == 0);
    assert(ParseTitleId("01006F800232600G") == 0);

    assert(TitleBadgeText(TitleStatus::None) == nullptr);
    assert(!std::strcmp(TitleBadgeText(TitleStatus::Beta), "OpenPak Beta"));
    return 0;
}
