// g++ -std=c++20 -Wall -Wextra -Werror -I sphaira/include tests/test_smdh_icon.cpp -o /tmp/x && /tmp/x
#include "smdh_icon.hpp"

#include <cassert>
#include <cstdio>
#include <string>

namespace {

using Bytes = std::vector<std::uint8_t>;

void Put32(Bytes& b, std::size_t at, std::uint32_t v) {
    for (int i = 0; i < 4; i++) b[at + i] = static_cast<std::uint8_t>(v >> (i * 8));
}

void Put(Bytes& b, std::size_t at, const std::string& text) {
    for (std::size_t i = 0; i < text.size(); i++) b[at + i] = static_cast<std::uint8_t>(text[i]);
}

// red at (0,0), green at (1,0), blue at (0,1), white at (8,0): the Z order inside a tile and the order of the tiles
void PutSmdh(Bytes& b, std::size_t at) {
    Put(b, at, "SMDH");
    const auto pixel = [&](int index, unsigned colour) {
        b[at + 0x24C0 + index * 2] = static_cast<std::uint8_t>(colour);
        b[at + 0x24C0 + index * 2 + 1] = static_cast<std::uint8_t>(colour >> 8);
    };
    pixel(0, 0xF800);
    pixel(1, 0x07E0);
    pixel(2, 0x001F);
    pixel(64, 0xFFFF);
}

void PutNcch(Bytes& b, std::size_t base) {
    Put(b, base + 0x100, "NCCH");
    Put32(b, base + 0x1A0, 2); // ExeFS at base + 0x400
    Put(b, base + 0x400, ".code");
    Put(b, base + 0x410, "icon");
    Put32(b, base + 0x418, 0x200); // after the ExeFS header and 0x200 of code
    PutSmdh(b, base + 0x400 + 0x200 + 0x200);
}

auto Icon(const Bytes& file) -> Bytes {
    return sphaira::smdh::Icon([&file](std::uint64_t off, void* out, std::size_t size) {
        if (off > file.size() || size > file.size() - off) return false;
        std::memcpy(out, file.data() + off, size);
        return true;
    });
}

void Check(const Bytes& icon) {
    assert(icon.size() == 48 * 48 * 4);
    const auto is = [&icon](int x, int y, int r, int g, int b) {
        const auto* p = &icon[(y * 48 + x) * 4];
        return p[0] == r && p[1] == g && p[2] == b && p[3] == 255;
    };
    assert(is(0, 0, 255, 0, 0));
    assert(is(1, 0, 0, 255, 0));
    assert(is(0, 1, 0, 0, 255));
    assert(is(8, 0, 255, 255, 255));
    assert(is(1, 1, 0, 0, 0));
}

} // namespace

int main() {
    // .cxi
    Bytes cxi(0x8000);
    PutNcch(cxi, 0);
    Check(Icon(cxi));

    // .3ds / .cci: the game is partition 0
    Bytes cci(0x9000);
    Put(cci, 0x100, "NCSD");
    Put32(cci, 0x120, 8);
    PutNcch(cci, 0x1000);
    Check(Icon(cci));

    // .3dsx with an extended header
    Bytes dsx(0x5000);
    Put(dsx, 0, "3DSX");
    dsx[4] = 44;
    Put32(dsx, 0x20, 0x1000);
    Put32(dsx, 0x24, 0x36C0);
    PutSmdh(dsx, 0x1000);
    Check(Icon(dsx));

    // .cia: certificates 0x10, ticket 0x20, TMD 0x30 (each padded to 0x40), content 0x100, then meta
    Bytes cia(0x8000);
    Put32(cia, 0, 0x2020);
    Put32(cia, 0x8, 0x10);
    Put32(cia, 0xC, 0x20);
    Put32(cia, 0x10, 0x30);
    Put32(cia, 0x14, 0x3AC0);
    Put32(cia, 0x18, 0x100);
    PutSmdh(cia, 0x2040 + 0xC0 + 0x100 + 0x400);
    Check(Icon(cia));

    // .cia without meta: the icon comes out of the content, when that is not encrypted
    Bytes bare(0xA000);
    Put32(bare, 0, 0x2020);
    Put32(bare, 0x18, 0x6000);
    PutNcch(bare, 0x2040);
    Check(Icon(bare));

    // nothing to read: an encrypted ExeFS, a cut file, a picture that is not a game
    auto locked = cxi;
    Put(locked, 0x410, "\x91\x07\x3c\x55");
    assert(Icon(locked).empty());
    cxi.resize(0x2000);
    assert(Icon(cxi).empty());
    assert(Icon(Bytes(0x400, 0xAB)).empty());
    assert(Icon(Bytes{}).empty());

    // what a .cia holds: TMD at 0x2040 (signature 0x10004, so its body is at +0x140), content after it
    const auto kind = [](const Bytes& file) {
        return sphaira::smdh::ReadCia([&file](std::uint64_t off, void* out, std::size_t size) {
            if (off > file.size() || size > file.size() - off) return false;
            std::memcpy(out, file.data() + off, size);
            return true;
        });
    };
    using sphaira::smdh::CiaKind;
    constexpr std::size_t TMD = 0x2040, BODY = TMD + 0x140, CHUNK = BODY + 0x9C4, CONTENT = TMD + 0xC00;
    Bytes game(CONTENT + 0x400);
    Put32(game, 0, 0x2020);
    Put32(game, 0x10, 0xC00);                                          // TMD size
    Put(game, TMD, std::string("\x00\x01\x00\x04", 4));
    Put(game, BODY + 0x4C, std::string("\x00\x04\x00\x00\x00\x03\x35\x00", 8));
    Put(game, CHUNK + 8, std::string("\x00\x00\x00\x00\x00\x00\x04\x00", 8)); // content 0: 0x400 bytes
    Put(game, CONTENT + 0x100, "NCCH");
    game[CONTENT + 0x188 + 7] = 4;                                     // NoCrypto
    const auto found = kind(game);
    assert(found.kind == CiaKind::Game && found.offset == CONTENT && found.size == 0x400);

    auto update = game;
    update[BODY + 0x4F] = 0x0E; // 0004000E: an update
    assert(kind(update).kind == CiaKind::Other);
    auto sealed = game;
    sealed[CHUNK + 7] = 1; // the TMD says the content is encrypted
    assert(kind(sealed).kind == CiaKind::Encrypted);
    auto scrambled = game;
    scrambled[CONTENT + 0x188 + 7] = 0; // the NCCH itself is encrypted
    assert(kind(scrambled).kind == CiaKind::Encrypted);
    assert(kind(Bytes(0x3000, 0xAB)).kind == CiaKind::Bad);
    game.resize(CONTENT);
    assert(kind(game).kind == CiaKind::Bad);

    std::puts("smdh_icon: ok");
    return 0;
}
