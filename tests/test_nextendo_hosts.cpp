// Host test for sphaira/include/nextendo_hosts.hpp

#include "nextendo_hosts.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::nextendo;

int main() {
    // IPv4 check
    assert(IsIpv4("51.178.29.194") && IsIpv4("0.0.0.0") && IsIpv4("255.255.255.255"));
    assert(!IsIpv4("") && !IsIpv4("1.2.3") && !IsIpv4("1.2.3.4.5") && !IsIpv4("256.1.1.1") && !IsIpv4("1.2.3.4 "));
    assert(!IsIpv4("a.b.c.d") && !IsIpv4("1..2.3") && !IsIpv4("1.2.3.4:80") && !IsIpv4("1234.1.1.1") && !IsIpv4("host.name"));

    // build: every placeholder is gone, the mark is in the first lines, last matching line wins so order is kept
    const auto ips = SnapshotIps();
    assert(ips.main == "51.178.29.194" && ips.nncs2 == "164.132.111.120");
    const auto text = BuildHosts(ips);
    assert(!text.empty() && text.find('{') == std::string::npos);
    assert(HasMark(text));
    assert(text.find("51.178.29.194    *.nintendo.com\n") != std::string::npos);
    assert(text.find("164.132.111.120 g2b309e01-lp1.s.n.srv.nintendo.net\n") != std::string::npos);
    assert(text.find("51.178.29.194          receive-%.dg.srv.nintendo.net\n") != std::string::npos);
    // d4c is not redirected on purpose (nim keeps a persistent flag)
    assert(text.find("d4c.nintendo.net") == std::string::npos);
    assert(text.find("ctest.cdn.nintendo.net\n") != std::string::npos);
    // a bad IP never gives a half file
    assert(BuildHosts({"1.2.3", ips.nncs2}).empty());
    assert(BuildHosts({ips.main, "evil\n1.1.1.1"}).empty());
    // other IP, same shape
    const auto other = BuildHosts({"10.0.0.1", "10.0.0.2"});
    assert(other.size() < text.size() && other.find("51.178.29.194") == std::string::npos);

    // classify: own file, stale file, user file, empty, missing
    assert(Classify(std::nullopt, text) == FileState::Missing);
    assert(Classify(std::string{}, text) == FileState::Missing);
    assert(Classify(std::string{" \n\t"}, text) == FileState::Missing);
    assert(Classify(text, text) == FileState::Current);
    assert(Classify(other, text) == FileState::Stale);
    assert(Classify(std::string{"1.2.3.4 example.com\n"}, text) == FileState::UserOwned);
    // a user file that quotes the mark far below the top is still the user's
    assert(Classify(std::string(600, '#') + std::string(kHostsMark), text) == FileState::UserOwned);

    // plans
    assert(PlanApply(FileState::Missing) == ApplyAction::Write);
    assert(PlanApply(FileState::Current) == ApplyAction::Skip);
    assert(PlanApply(FileState::Stale) == ApplyAction::Write);
    assert(PlanApply(FileState::UserOwned) == ApplyAction::BackupThenWrite);
    assert(PlanRemove(FileState::Current) == RemoveAction::Delete);
    assert(PlanRemove(FileState::Stale) == RemoveAction::Delete);
    assert(PlanRemove(FileState::UserOwned) == RemoveAction::Leave);
    assert(PlanRemove(FileState::Missing) == RemoveAction::Leave);

    // the Hub file ends with its own mark; the same text without it is a Prelude file: written over, never removed
    assert(HasHubMark(text) && text.size() > kHubMark.size() && text.back() == '\n');
    std::string prelude = text;
    prelude.erase(prelude.find(kHubMark));
    assert(HasMark(prelude) && !HasHubMark(prelude));
    assert(Classify(prelude, text) == FileState::Foreign);
    assert(PlanApply(FileState::Foreign) == ApplyAction::Write);
    assert(PlanRemove(FileState::Foreign) == RemoveAction::Leave);

    // config text: the real lines of nextendo_config.h v4.0.11, a comment copy, garbage
    const std::string cfg =
        "#define NEXTENDO_SERVER_IP_DEFAULT  \"1.1.1.1\"\n"
        "#define NEXTENDO_SERVER_IP_ALT      \"3.135.232.168\"\n"
        "#define NEXTENDO_SERVER_IP_NNCSD2   \"2.2.2.2\"\n";
    const auto parsed = ParseConfigIps(cfg);
    assert(parsed && parsed->main == "1.1.1.1" && parsed->nncs2 == "2.2.2.2");
    assert(!ParseConfigIps(""));
    assert(!ParseConfigIps("garbage \"1.1.1.1\" NEXTENDO_SERVER_IP_DEFAULT"));
    assert(!ParseConfigIps("#define NEXTENDO_SERVER_IP_DEFAULT \"not-an-ip\"\n#define NEXTENDO_SERVER_IP_NNCSD2 \"2.2.2.2\"\n"));
    assert(!ParseConfigIps("// #define NEXTENDO_SERVER_IP_DEFAULT \"1.1.1.1\"\n#define NEXTENDO_SERVER_IP_NNCSD2 \"2.2.2.2\"\n"));
    assert(!ParseConfigIps("#define NEXTENDO_SERVER_IP_DEFAULT \"1.1.1.1\"\n")); // second IP missing
    assert(!ParseConfigIps("#define NEXTENDO_SERVER_IP_DEFAULT\n\"1.1.1.1\"\n#define NEXTENDO_SERVER_IP_NNCSD2 \"2.2.2.2\"\n"));

    // old browser check line: only a line of ours goes (a listed ip); a user's ip, a comment, other hosts and the
    // line endings stay
    const std::vector<std::string> ours{"1.1.1.1", std::string{kBrowserCheckIp}};
    assert(WithoutBrowserCheckLine("", ours).empty());
    assert(WithoutBrowserCheckLine("1.1.1.1 bvc-hac-lp1.cdn.nintendo.net\r\n", ours).empty());
    const std::string user = "# mine\r\n9.9.9.9 bvc-hac-lp1.cdn.nintendo.net\r\n185.199.108.153 example.com\r\n"
                             "185.199.108.153\tbvc-hac-lp1.cdn.nintendo.net\r\n# 1.1.1.1 bvc-hac-lp1.cdn.nintendo.net\r\n2.2.2.2 b";
    assert(WithoutBrowserCheckLine(user, ours) ==
           "# mine\r\n9.9.9.9 bvc-hac-lp1.cdn.nintendo.net\r\n185.199.108.153 example.com\r\n"
           "# 1.1.1.1 bvc-hac-lp1.cdn.nintendo.net\r\n2.2.2.2 b");
    const auto done = WithoutBrowserCheckLine(user, ours);
    assert(WithoutBrowserCheckLine(done, ours) == done); // stable: no write on the next start

    // leftovers: lines to a Nextendo server go, the user's lines, comments and a longer address stay
    const std::vector<std::string> servers{"1.1.1.1", "2.2.2.2"};
    const auto mixed = SplitServerLines("# 1.1.1.1 a\r\n  1.1.1.1\tconntest.nintendowifi.net\r\n11.1.1.1 b\n2.2.2.2 c", servers);
    assert(mixed.nextendo && !mixed.browser_check && mixed.rest == "# 1.1.1.1 a\r\n11.1.1.1 b\n");
    // the browser check line alone (Kefir shipped it) is not a Nextendo setup
    const auto only_check = SplitServerLines("1.1.1.1 bvc-hac-lp1.cdn.nintendo.net\r\n", servers);
    assert(!only_check.nextendo && only_check.browser_check && only_check.rest.empty());
    const auto clean = SplitServerLines("9.9.9.9 example.com\n", servers);
    assert(!clean.nextendo && !clean.browser_check && clean.rest == "9.9.9.9 example.com\n");
    // the GitHub Pages line of Hub 0.14.588 is not a Nextendo one: it never starts the leftovers prompt
    assert(!SplitServerLines("185.199.108.153 bvc-hac-lp1.cdn.nintendo.net\n", {SnapshotIps().main, SnapshotIps().nncs2}).browser_check);

    std::puts("test_nextendo_hosts: ok");
    return 0;
}
