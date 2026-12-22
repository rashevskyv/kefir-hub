// Host test for sphaira/include/openpak_certs.hpp

#include "openpak_certs.hpp"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace sphaira::openpak;

static Bytes Store(std::initializer_list<std::uint32_t> ids, std::uint32_t status = 1) {
    Bytes b(8 + ids.size() * 16);
    store::Put32(b, 0, kStoreMagic);
    store::Put32(b, 4, static_cast<std::uint32_t>(ids.size()));
    std::size_t i = 0;
    for (const auto id : ids) {
        const auto pos = 8 + i++ * 16;
        store::Put32(b, pos, id);
        store::Put32(b, pos + 4, status);
        store::Put32(b, pos + 8, 3);
        store::Put32(b, pos + 12, static_cast<std::uint32_t>(b.size() - 8));
        b.insert(b.end(), 3, static_cast<std::uint8_t>(id));
    }
    return b;
}

int main() {
    // the CA that the Hub ships is one DER certificate
    std::ifstream f("assets/romfs/openpak/sd/atmosphere/contents/0100000000000803/romfs/browser/RootCaEtc.pem", std::ios::binary);
    const std::string pem{std::istreambuf_iterator<char>(f), {}};
    const auto ca = PemToDer(pem);
    assert(ca && ca->size() > 500 && (*ca)[0] == 0x30 && (*ca)[1] == 0x82);
    assert(ca->size() == 4u + ((*ca)[2] << 8 | (*ca)[3]));
    assert(!PemToDer("no certificate") && !PemToDer("-----BEGIN CERTIFICATE-----\nMIIB"));

    const auto src = Store({1, 1033, 7});
    const auto out = BuildStore(src, *ca);
    assert(!StoreHasCa(src, *ca) && StoreHasCa(out, *ca));
    // only the size and the offset of the slot differ from the source; the CA is at the end, aligned
    const std::size_t slot = 8 + 16;
    for (std::size_t i = 0; i < src.size(); i++) {
        assert(src[i] == out[i] || (i >= slot + 8 && i < slot + 16));
    }
    assert((out.size() - ca->size()) % 4 == 0);

    // never patched twice, never from a store that is not understood
    assert(BuildStore(out, *ca).empty());
    assert(BuildStore(Store({1, 7}), *ca).empty());
    assert(BuildStore(Store({1033}, 0), *ca).empty());
    assert(BuildStore(Store({1033, 1033}), *ca).empty());
    assert(BuildStore({}, *ca).empty() && BuildStore(src, {}).empty());
    auto broken = src;
    store::Put32(broken, 8 + 12, 0xFFFFFFF0);
    assert(BuildStore(broken, *ca).empty());
    store::Put32(broken, 4, 0x7FFFFFFF);
    assert(BuildStore(broken, *ca).empty() && !StoreHasCa(broken, *ca));
    assert(BuildStore(Bytes(src.begin(), src.end() - 1), *ca).empty());

    assert(KefirReady("Kefir 946") && KefirReady("1000") && KefirReady("Kefir 946.1"));
    assert(!KefirReady("Kefir 945") && !KefirReady("") && !KefirReady("Kefir"));

    std::puts("test_openpak_certs: ok");
    return 0;
}
