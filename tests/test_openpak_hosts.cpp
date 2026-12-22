// Host test for sphaira/include/openpak_hosts.hpp

#include "openpak_hosts.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::openpak;

int main() {
    assert(Glob("*", "a") && Glob("*.ea.com", "x.ea.com") && !Glob("*.ea.com", "ea.com"));
    assert(CatchesNatCheck("*.nintendo.net") && CatchesNatCheck("*.srv.nintendo.net"));
    assert(!CatchesNatCheck("*.s.n.srv.nintendo.net") && !CatchesNatCheck("*.ea.com"));

    const Rules rules{{"*.nintendo.net", ""}, {"nintendo.net", ""}, {"*.ea.com", ""},
                      {"nncs2-lp1.n.n.srv.nintendo.net", "145.241.228.207"}, {"x.ea.com", "145.241.228.207"}};
    const auto eff = EffectiveRules(rules, false);
    // the family became its services, no line catches the NAT check, a name with its own address goes last
    for (const auto& r : eff) {
        assert(r.host != "*.nintendo.net");
        assert(!CatchesNatCheck(r.host));
    }
    assert(eff.back().host == "x.ea.com" && eff.back().address == "145.241.228.207");

    const std::string user = "# mine\r\n127.0.0.1 *.example.com\n1.2.3.4 api.ea.com\n";
    const auto out = Apply(user, rules, "145.241.199.19", false);
    assert(HasBlock(out) && !HasBlock(user));
    assert(out.find("#openpak-off# 1.2.3.4 api.ea.com\n") != std::string::npos);
    assert(out.find("\n127.0.0.1 *.example.com\n") != std::string::npos);
    assert(out.find("145.241.199.19 *.ea.com\n") != std::string::npos);
    assert(Apply(out, rules, "145.241.199.19", false) == out); // applying twice changes nothing
    assert(Revert(out) == user);                        // switching off gives the user's file back
    assert(IsBlank(Revert(Apply("", rules, "145.241.199.19", false))));

    // never an empty block, never a file Atmosphere cannot take
    assert(Apply(user, {}, "1.1.1.1", false).empty() && Apply(user, rules, "", false).empty());
    assert(Apply(std::string(kHostsFileMax, '#'), rules, "1.1.1.1", false).empty());

    // a Kefir that answers the NAT check: the rules as openpak.org gave them, the second NAT server last
    const auto full = Apply(user, rules, "145.241.199.19", true);
    const auto family = full.find("145.241.199.19 *.nintendo.net\n"), nat2 = full.find("145.241.228.207 nncs2-lp1.n.n.srv.nintendo.net\n");
    assert(family != std::string::npos && nat2 != std::string::npos && family < nat2);
    assert(full != out && Apply(out, rules, "145.241.199.19", true) == full && Revert(full) == user);

    std::puts("test_openpak_hosts: ok");
    return 0;
}
