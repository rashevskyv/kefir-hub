// Host test for sphaira/include/openpak_rules.hpp and the Ed25519 check, on a real ceiling from openpak.org
// LINK: sphaira/source/openpak/ed25519.c

#include "openpak_rules.hpp"
#include "../sphaira/source/openpak/ed25519.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace sphaira::openpak;

// the value of the first "name":"..." in a JSON text (base64 only, no escapes)
static auto Field(const std::string& json, const std::string& name) -> std::string {
    auto pos = json.find("\"" + name + "\"");
    assert(pos != std::string::npos);
    pos = json.find('"', json.find(':', pos)) + 1;
    return json.substr(pos, json.find('"', pos) - pos);
}

int main() {
    assert(SupportsNetworkProfile(1, "switch"));
    assert(SupportsNetworkProfile(2, "switch"));
    assert(!SupportsNetworkProfile(0, "switch"));
    assert(!SupportsNetworkProfile(3, "switch"));
    assert(!SupportsNetworkProfile(2, "3ds"));
    assert(!SupportsNetworkProfile(1, ""));

    std::ifstream in{"tests/data/openpak_ceiling.json", std::ios::binary};
    const std::string env{std::istreambuf_iterator<char>{in}, {}};
    auto payload = Base64Decode(Field(env, "payload"));
    const auto sig = Base64Decode(Field(env, "sig"));
    assert(payload && sig && sig->size() == 64);
    assert(Field(env, "keyid") == kCeilingKeyId);
    assert(openpak_ed25519_verify(sig->data(), payload->data(), payload->size(), kCeilingKey));
    (*payload)[0] ^= 1;
    assert(!openpak_ed25519_verify(sig->data(), payload->data(), payload->size(), kCeilingKey));

    assert(!Base64Decode("") && !Base64Decode("abc") && !Base64Decode("ab!="));
    assert(IsHostname("a-1.ea.com") && !IsHostname("a b.com") && !IsHostname("x.com\n1.1.1.1") && !IsHostname(".x.com"));
    assert(IsFamily(".ea.com") && !IsFamily(".com") && !IsFamily("ea.com") && !IsFamily("*.ea.com"));
    assert(IsPublicIpv4("145.241.199.19") && !IsPublicIpv4("192.168.0.1") && !IsPublicIpv4("127.0.0.1") &&
           !IsPublicIpv4("1.2.3") && !IsPublicIpv4("1.2.3.4 evil"));

    // only what the signed families allow gets through
    const std::vector<std::string> families{".ea.com", ".nintendo.net"};
    Profile p;
    p.suffixes = {".ea.com", ".google.com"};
    p.exact = {"x.nintendo.net", "bank.example", "bad host.ea.com"};
    p.overrides = {{"nncs2-lp1.n.n.srv.nintendo.net", "145.241.228.207"}, {"y.ea.com", "10.0.0.1"}};
    const auto rules = ProfileRules(p, families);
    assert(rules.size() == 4);
    assert(rules[0].host == "*.ea.com" && rules[1].host == "ea.com" && rules[2].host == "x.nintendo.net");
    assert(rules[3].address == "145.241.228.207");
    assert(ProfileRules(p, {}).empty());

    const auto hos = [](unsigned major, unsigned minor, unsigned micro) { return (major << 16) | (minor << 8) | micro; };
    assert(FirmwareTooOld(hos(18, 0, 0)) && FirmwareTooOld(hos(22, 4, 9)));
    assert(!FirmwareTooOld(hos(22, 5, 0)) && !FirmwareTooOld(hos(23, 6, 0)));

    assert(IsNewerTag("v0.3.40", "v0.3.39") && IsNewerTag("v0.4.0", "v0.3.39"));
    assert(!IsNewerTag("v0.3.39", "v0.3.39") && !IsNewerTag("", "v0.3.39") && !IsNewerTag("nightly", "v0.3.39"));

    std::puts("test_openpak_rules: ok");
    return 0;
}
