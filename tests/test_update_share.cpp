// Game updates between consoles (update_share.hpp): what an offer or an NSP may say, and the answers
// given to the receiving system. The other side of both is not ours, so the bad input matters most.
#include "update_share.hpp"

#undef NDEBUG
#include <cassert>
#include <cstdio>

using namespace sphaira::update_share;

namespace {

constexpr uint64_t APP = 0x0100ABCD12340000;
const std::string META = "00112233445566778899aabbccddeeff";
const std::string PROGRAM = "0123456789abcdef0123456789abcdef";
const std::string RIGHTS = "0100abcd123408000000000000000011";

Offer GoodOffer() {
    Offer o{};
    std::memcpy(o.magic, "SBR3", 4);
    o.platform = 1;
    o.application_id = APP;
    o.key_count = 1;
    o.record_count = 1;
    o.keys[0] = {APP | 0x800, 0x10000, META_TYPE_PATCH, 0, {}};
    return o;
}

void TestOffer() {
    auto o = GoodOffer();
    assert(CheckOffer(o));

    const auto refused = [](auto&& change) {
        auto o = GoodOffer();
        change(o);
        return !CheckOffer(o);
    };
    assert(refused([](Offer& o) { o.magic[3] = '2'; }));
    assert(refused([](Offer& o) { o.application_id = 0; }));
    assert(refused([](Offer& o) { o.application_id |= 0x800; }));
    assert(refused([](Offer& o) { o.key_count = 0; }));
    assert(refused([](Offer& o) { o.key_count = MAX_KEYS + 1; }));
    assert(refused([](Offer& o) { o.key_count = 0xFFFFFFFF; }));
    assert(refused([](Offer& o) { o.record_count = MAX_RECORDS + 1; }));
    assert(refused([](Offer& o) { o.record_count = 0; }));
    assert(refused([](Offer& o) { o.keys[0].type = 0x80; }));          // a base game
    assert(refused([](Offer& o) { o.keys[0].id = 0x0100000000000816; })); // another title
    assert(refused([](Offer& o) { o.keys[0].version = 0; }));
    assert(refused([](Offer& o) { o.keys[0].install_type = 1; }));
    assert(refused([](Offer& o) { o.key_count = 2; }));                // the second key is empty

    // a file has no share records
    o = GoodOffer();
    o.record_count = 0;
    o.flags = OfferFlag_FromFile;
    assert(CheckOffer(o));

    // texts: no terminator, and control characters
    o = GoodOffer();
    std::memset(o.name, 'A', sizeof(o.name));
    o.name[1] = '\n';
    std::memset(o.display, 'B', sizeof(o.display));
    assert(CheckOffer(o));
    assert(std::strlen(o.name) == sizeof(o.name) - 1 && o.name[1] == ' ');
    assert(std::strlen(o.display) == sizeof(o.display) - 1);
}

std::vector<Entry> GoodEntries() {
    return {
        {META + ".cnmt.nca", 0, 100},
        {PROGRAM + ".nca", 100, 3000},
        {RIGHTS + ".tik", 3100, 0x2C0},
        {RIGHTS + ".cert", 3804, 0x700},
    };
}

std::string Xml(const std::string& type, const std::string& content) {
    return "<?xml version=\"1.0\"?><ContentMeta><Type>" + type + "</Type><Id>0x0100abcd12340800</Id><Version>131072</Version>"
        "<Content><Type>Meta</Type><Id>" + META + "</Id></Content>"
        "<Content><Type>Program</Type><Id>" + content + "</Id></Content>"
        "<Content><Type>DeltaFragment</Type><Id>ffffffffffffffffffffffffffffffff</Id></Content></ContentMeta>";
}

void TestPackage() {
    const std::string name = "Game [0100ABCD12340800][v65536].nsp";
    Package p;
    assert(BuildPackage(GoodEntries(), name, "", p) == PackageError::None);
    assert(p.key.id == (APP | 0x800) && p.key.version == 65536 && p.key.type == META_TYPE_PATCH);
    assert(p.AppId() == APP && p.contents.size() == 2 && p.tickets.size() == 1 && p.cert.size == 0x700 && p.total == 3100);

    // the xml wins over the file name, and a missing delta is no fault
    assert(BuildPackage(GoodEntries(), "x.nsp", Xml("Patch", PROGRAM), p) == PackageError::None);
    assert(p.key.version == 131072);
    assert(BuildPackage(GoodEntries(), name, Xml("Application", PROGRAM), p) == PackageError::NotAnUpdate);
    assert(BuildPackage(GoodEntries(), name, Xml("Patch", RIGHTS), p) == PackageError::MissingFiles);
    // a cut xml never reads past its end; the name still answers
    assert(BuildPackage(GoodEntries(), name, "<ContentMeta><Id>0x01", p) == PackageError::None);

    assert(BuildPackage(GoodEntries(), "Game.nsp", "", p) == PackageError::NoIdentity);
    assert(BuildPackage(GoodEntries(), "Game [0100ABCD12340800].nsp", "", p) == PackageError::NoIdentity);
    assert(BuildPackage(GoodEntries(), "Game [0100ABCD12340000][v0].nsp", "", p) == PackageError::NotAnUpdate);
    assert(BuildPackage(GoodEntries(), "Game [0100ABCD12341001][v0].nsp", "", p) == PackageError::NotAnUpdate);
    assert(BuildPackage({}, name, "", p) == PackageError::NotAnUpdate);

    auto e = GoodEntries();
    e.push_back({PROGRAM + ".cnmt.nca", 0, 1});
    assert(BuildPackage(e, name, "", p) == PackageError::NotAnUpdate);
    e = GoodEntries();
    e[1].name = PROGRAM + ".ncz";
    assert(BuildPackage(e, name, "", p) == PackageError::Compressed);
    e = GoodEntries();
    e[1].size = -1;
    assert(BuildPackage(e, name, "", p) == PackageError::NotAnUpdate);

    assert(!ParseId("0123") && !ParseId("0x23456789abcdef0123456789abcdef01") && !ParseId(std::string(32, 'g')));
}

// a receiving system: `in` is what it asks, `out` what it got.
struct Peer {
    std::string in, out, file;
    size_t pos{};
    int64_t served{};

    void Ask(uint8_t cmd, const std::string& payload) {
        char head[16]{'L', 'D', 'R', 'q', static_cast<char>(cmd)};
        const uint64_t size = payload.size();
        std::memcpy(head + 8, &size, 8);
        in.append(head, 16).append(payload);
    }

    ServeEnd Run(const Package& p) {
        const ServeIo io{
            [this](void* buf, size_t size) {
                if (in.size() - pos < size) return false;
                std::memcpy(buf, in.data() + pos, size);
                pos += size;
                return true;
            },
            [this](const void* buf, size_t size) { out.append(static_cast<const char*>(buf), size); return true; },
            [this](void* buf, int64_t offset, size_t size) {
                if (offset + size > file.size()) return false;
                std::memcpy(buf, file.data() + offset, size);
                return true;
            },
            [this](int64_t n) { served = n; },
        };
        std::vector<uint8_t> buf(1024); // smaller than the program: it goes in parts
        return Serve(p, io, buf.data(), buf.size());
    }
};

std::string Raw(const std::string& hex) {
    const auto id = *ParseId(hex);
    return {reinterpret_cast<const char*>(id.data()), id.size()};
}

uint64_t ReplySize(const std::string& out, size_t at, uint8_t cmd) {
    assert(!out.compare(at, 4, "LDRs") && static_cast<uint8_t>(out[at + 4]) == cmd);
    uint64_t size;
    std::memcpy(&size, out.data() + at + 8, 8);
    return size;
}

void TestServe() {
    Package p;
    assert(BuildPackage(GoodEntries(), "Game [0100ABCD12340800][v65536].nsp", "", p) == PackageError::None);
    p.meta_hash.fill(0xAB);
    std::string file(3804 + 0x700, '\0');
    for (size_t i = 0; i < file.size(); i++) file[i] = static_cast<char>(i * 7);
    const std::string key(reinterpret_cast<const char*>(&p.key), 16);

    Peer peer;
    peer.file = file;
    peer.Ask(1, key);
    peer.Ask(2, Raw(META));
    peer.Ask(3, Raw(RIGHTS));
    peer.Ask(2, Raw(PROGRAM));
    peer.Ask(4, "");
    peer.Ask(0, "");
    assert(peer.Run(p) == ServeEnd::Finished);
    assert(peer.served == p.total);

    size_t at = 0;
    assert(ReplySize(peer.out, at, 1) == 56);
    assert(peer.out.substr(at + 16, 32) == std::string(32, '\xAB') && peer.out.substr(at + 48, 16) == Raw(META));
    assert(peer.out.substr(at + 64, 8) == std::string("\x64\0\0\0\0\0\0\0", 8));
    at += 16 + 56;
    assert(ReplySize(peer.out, at, 2) == 100 && peer.out.substr(at + 16, 100) == file.substr(0, 100));
    at += 16 + 100;
    assert(ReplySize(peer.out, at, 3) == 8 + 0x2C0 + 0x700);
    assert(peer.out.substr(at + 16, 8) == std::string("\xC0\x02\0\0\0\x07\0\0", 8));
    assert(peer.out.substr(at + 24, 0x2C0 + 0x700) == file.substr(3100));
    at += 16 + 8 + 0x2C0 + 0x700;
    assert(ReplySize(peer.out, at, 2) == 3000 && peer.out.substr(at + 16, 3000) == file.substr(100, 3000));
    at += 16 + 3000;
    assert(ReplySize(peer.out, at, 4) == 0 && peer.out.size() == at + 16);

    const auto end = [&](uint8_t cmd, const std::string& payload) {
        Peer peer;
    peer.file = file;
        peer.Ask(cmd, payload);
        const auto e = peer.Run(p);
        assert(peer.out.empty()); // nothing leaks to a wrong request
        return e;
    };
    auto other = key;
    other[8]++; // another version
    assert(end(1, other) == ServeEnd::Refused);
    assert(end(1, key.substr(0, 12)) == ServeEnd::Refused);
    assert(end(2, Raw(RIGHTS)) == ServeEnd::Refused); // a ticket is no content
    assert(end(2, "") == ServeEnd::Refused);
    assert(end(3, Raw(PROGRAM)) == ServeEnd::Refused);
    assert(end(9, "") == ServeEnd::Refused);
    assert(end(1, std::string(2000, 'x')) == ServeEnd::Refused); // longer than the buffer
    assert(Peer{}.Run(p) == ServeEnd::Broken);

    // the file ends early
    Peer cut;
    cut.file = file.substr(0, 2000);
    cut.Ask(2, Raw(PROGRAM));
    assert(cut.Run(p) == ServeEnd::Broken);
}

} // namespace

int main() {
    TestOffer();
    TestPackage();
    TestServe();
    std::puts("update_share: ok");
}
