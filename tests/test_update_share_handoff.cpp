#include "update_share_handoff.hpp"

#undef NDEBUG
#include <cassert>
#include <cstdio>

using namespace sphaira::update_share::handoff;

int main() {
    assert(IsValidHexId("0100F2C0115B6000"));
    assert(IsValidHexId("0100f2c0115b6000"));
    assert(!IsValidHexId("0100F2C0115B600"));
    assert(!IsValidHexId("0100F2C0115B60001"));
    assert(!IsValidHexId("0100F2C0115B600G"));

    assert(ExtractHost("http://192.168.0.97") == "192.168.0.97");
    assert(ExtractHost("http://192.168.0.97:8080") == "192.168.0.97");
    assert(ExtractHost("https://192.168.0.97:8081/games") == "192.168.0.97");
    assert(ExtractHost("192.168.0.97:8080/") == "192.168.0.97");
    assert(ExtractHost("192.168.0.97") == "192.168.0.97");

    assert(BuildShareUpdateUrl("http://192.168.0.97:8080/", "0100F2C0115B6000")
        == "http://192.168.0.97:8080/games/share-update?id=0100F2C0115B6000");
    assert(BuildShareUpdateUrl("http://192.168.0.97", "0100F2C0115B6000")
        == "http://192.168.0.97/games/share-update?id=0100F2C0115B6000");

    const std::vector<HttpGameUpdate> games{
        {"0100F2C0115B6000", "TotK", 786432},
        {"01007EF00011E000", "BotW", 0},
        {"BADID", "Bad", 65536},
        {"0100000000010000", "SMO", 196608},
    };
    const auto filtered = FilterWithUpdates(games);
    assert(filtered.size() == 2);
    assert(filtered[0].id == "0100F2C0115B6000" && filtered[0].update_version == 786432);
    assert(filtered[1].id == "0100000000010000" && filtered[1].update_version == 196608);

    assert(ReplyAccepted("{\"ok\":true,\"port\":55555}"));
    assert(ReplyAccepted("{\"ok\": true, \"port\": 55555}"));
    assert(!ReplyAccepted("{\"ok\":false}"));
    assert(!ReplyAccepted("Not found"));

    const auto urls = CandidateGameUrls("192.168.0.97");
    assert(urls.size() == 12);
    assert(urls.front() == "http://192.168.0.97");
    assert(urls[1] == "http://192.168.0.97:8080");
    assert(urls.back() == "http://192.168.0.97:8090");

    std::puts("test_update_share_handoff: ok");
    return 0;
}
