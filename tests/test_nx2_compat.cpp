// The Switch 2's modules for Switch 1 games: found among a process's code pieces and made into NSO files.

#include "nx2_compat.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::nx2_compat;

namespace {

constexpr std::uint32_t TEXT = 0x1000, RO = 0x1000, DATA = 0x1000;
constexpr std::uint64_t ADDR = 0x7100000000;

template<typename T>
void Put(std::vector<std::uint8_t>& img, std::size_t at, T v) {
    std::memcpy(img.data() + at, &v, sizeof(v));
}

// one module as the SDK builds it: code, read-only data with its name and symbols, data with the dynamic table
auto Image(std::string_view name) {
    std::vector<std::uint8_t> img(TEXT + RO + DATA);
    constexpr std::uint32_t mod0 = 0x40, dyn = TEXT + RO + 0x100, rela = TEXT + 0x800, slot = TEXT + RO + 0x300;
    constexpr std::uint32_t hash = TEXT + 0x200, symtab = TEXT + 0x300, strtab = TEXT + 0x330;
    Put<std::uint32_t>(img, 0, 0x14000000);
    Put<std::uint32_t>(img, 4, mod0);
    std::memcpy(img.data() + mod0, "MOD0", 4);
    Put<std::int32_t>(img, mod0 + 4, dyn - mod0);
    Put<std::int32_t>(img, mod0 + 8, TEXT + RO + 0x800 - mod0);  // zeros start
    Put<std::int32_t>(img, mod0 + 12, TEXT + RO + 0x900 - mod0); // zeros end
    Put<std::uint32_t>(img, TEXT + 0x10, name.size());
    std::memcpy(img.data() + TEXT + 0x14, name.data(), name.size());
    Put<std::uint32_t>(img, hash + 4, 2); // two symbols
    const std::uint64_t tags[][2]{{4, hash}, {5, strtab}, {6, symtab}, {7, rela}, {8, 24}, {10, 0x20}, {0, 0}};
    std::memcpy(img.data() + dyn, tags, sizeof(tags));
    Put<std::uint64_t>(img, rela, slot);
    Put<std::uint64_t>(img, rela + 8, 0x403); // a relative relocation
    return img;
}

auto Pieces(const std::vector<std::uint8_t>& img, std::uint64_t addr) {
    return std::vector<Piece>{
        {img.data(), addr, TEXT, PERM_R | PERM_X},
        {img.data() + TEXT, addr + TEXT, RO, PERM_R},
        {img.data() + TEXT + RO, addr + TEXT + RO, DATA, PERM_R | PERM_W},
    };
}

} // namespace

int main() {
    std::vector<std::vector<std::uint8_t>> images;
    for (const auto name : NAMES) images.push_back(Image(name));
    const auto all = [&] {
        std::vector<Piece> out;
        for (std::size_t k = 0; k < images.size(); k++) {
            for (const auto& p : Pieces(images[k], ADDR + k * 0x10000)) out.push_back(p);
        }
        return out;
    };

    std::array<Module, 3> modules;
    std::string why;
    assert(FindModules(all(), modules, why));
    const auto& m = modules[2];
    assert(m.base == images[2].data() && m.text_size == TEXT && m.ro_size == RO);
    assert(m.data_size == 0x800 && m.bss_size == 0x100 && !m.started);
    assert(m.dynsym_off == 0x300 && m.dynsym_size == 48 && m.dynstr_off == 0x330 && m.dynstr_size == 0x20);

    const auto nso = MakeNso(m);
    const auto u32 = [&](std::size_t at) { return detail::Read<std::uint32_t>(nso.data() + at); };
    assert(nso.size() == 0x100 + TEXT + RO + 0x800 && !std::memcmp(nso.data(), "NSO0", 4));
    assert(u32(0x10) == 0x100 && u32(0x14) == 0 && u32(0x18) == TEXT);
    assert(u32(0x20) == 0x100 + TEXT && u32(0x24) == TEXT && u32(0x28) == RO);
    assert(u32(0x30) == 0x100 + TEXT + RO && u32(0x34) == TEXT + RO && u32(0x38) == 0x800);
    assert(u32(0x3C) == 0x100 && u32(0x60) == TEXT && u32(0x64) == RO && u32(0x68) == 0x800);
    assert(u32(0x90) == 0x330 && u32(0x94) == 0x20 && u32(0x98) == 0x300 && u32(0x9C) == 48);
    assert(!std::memcmp(nso.data() + 0x100, images[2].data(), nso.size() - 0x100));

    // only two of them
    auto two = all();
    two.resize(6);
    assert(!FindModules(two, modules, why) && why == "nnCompat is not in this process");

    // a module that ran: its relocation slot holds an address
    Put<std::uint64_t>(images[1], TEXT + RO + 0x300, ADDR);
    why.clear();
    assert(!FindModules(all(), modules, why) && why == "the running game has used them already");

    // a broken one is refused: a table that points outside, then a missing piece
    images[1] = Image(NAMES[1]);
    Put<std::int32_t>(images[0], 0x40 + 4, 0x100000);
    why.clear();
    assert(!FindModules(all(), modules, why) && why == "nnCompatTrampoline cannot be read");
    images[0] = Image(NAMES[0]);
    auto cut = all();
    cut.pop_back();
    why.clear();
    assert(!FindModules(cut, modules, why) && why == "nnCompat cannot be read");

    // the file of a module: a zstd frame of raw blocks (128 KiB each, here two whole and one byte)
    std::vector<std::uint8_t> big(256 * 1024 + 1);
    for (std::size_t k = 0; k < big.size(); k++) big[k] = static_cast<std::uint8_t>(k * 7);
    const auto frame = ZstdStore(big);
    assert(frame.size() == 9 + big.size() + 3 * 3);
    assert(detail::Read<std::uint32_t>(frame.data()) == 0xFD2FB528 && frame[4] == 0xA0);
    assert(detail::Read<std::uint32_t>(frame.data() + 5) == big.size());
    std::vector<std::uint8_t> back;
    std::size_t at = 9;
    for (bool last = false; !last;) {
        const std::uint32_t head = frame[at] | frame[at + 1] << 8 | frame[at + 2] << 16;
        const std::size_t n = head >> 3;
        last = head & 1;
        assert((head >> 1 & 3) == 0 && n <= 128 * 1024);
        back.insert(back.end(), frame.begin() + at + 3, frame.begin() + at + 3 + n);
        at += 3 + n;
    }
    assert(at == frame.size() && back == big);

    std::puts("nx2 compat: ok");
}
