#include "launch32_plan.hpp"

#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <vector>

using namespace sphaira::launch32;
using namespace std::string_view_literals;

int main() {
    static_assert(IsArm32(0xea00000e));
    static_assert(IsArm32(0xeaffffff));
    static_assert(!IsArm32(0x14000004));
    static_assert(!IsArm32(0xeb000000));
    static_assert(!IsArm32(0));

#ifndef __SWITCH2__
    constexpr auto hub = sphaira::forwarder_auto::KEFIR_HUB_FORWARDER_TID;
    constexpr auto game = 0x0100000000010000ULL;
    static_assert(Classify(true, hub) == Source::Hub);
    static_assert(Classify(false, hub) == Source::Unsupported);
    static_assert(Classify(false, game) == Source::Unsupported);
    static_assert(Classify(true, game) == Source::Game);
    static_assert(Classify(true, game - 1) == Source::Unsupported);
    static_assert(Classify(true, 0x0200000000000000ULL) == Source::Unsupported);
    static_assert(Classify(true, hub + 1) == Source::Unsupported);
    static_assert(Classify(true, 0) == Source::Unsupported);

    constexpr auto path = "sdmc:/switch/foo bar.nro"sv;
    constexpr auto argv = "\"sdmc:/switch/foo bar.nro\" \"sdmc:/a b.rom\""sv;
    static_assert(Unquote("\"sdmc:/switch/foo bar.nro\"") == path);
    static_assert(Unquote(path) == path);
    static_assert(Unquote("\"") == "\"");
    const std::uint8_t expected[]{1, 2, 0, 4};
    const std::uint8_t partial[]{1, 2, 0, 0};
    const std::uint8_t foreign[]{1, 2, 0, 3};
    assert(IsStagedCopy(expected, expected));
    assert(IsStagedCopy(partial, expected));
    assert(!IsStagedCopy(foreign, expected));
    assert(!IsStagedCopy({}, expected));
    assert(!IsStagedCopy(std::span{expected}.first(2), expected));

    constexpr auto limit = 0x301;
    const auto over_game = MakeConfig(Source::Game, path, argv, limit);
    const auto over_hub = MakeConfig(Source::Hub, path, argv, limit);
    assert(over_game == "sdmc:/switch/foo bar.nro\n\"sdmc:/switch/foo bar.nro\" \"sdmc:/a b.rom\"\nhome\n");
    assert(over_hub == "sdmc:/switch/foo bar.nro\n\"sdmc:/switch/foo bar.nro\" \"sdmc:/a b.rom\"\nrestart\n");
    assert(MatchesConfig(Source::Hub, over_hub, limit));
    assert(MatchesConfig(Source::Game, over_game, limit));
    assert(!MatchesConfig(Source::Hub, over_game, limit));
    assert(!MatchesConfig(Source::Game, over_game + "extra\n", limit));
    assert(!MatchesConfig(Source::Hub, "restart\n", limit));
    assert(!MatchesConfig(Source::Hub, "", limit));
    assert(MakeConfig(Source::Unsupported, path, argv, limit).empty());
    assert(MakeConfig(Source::Game, path, argv, path.size()).empty());
    assert(!MakeConfig(Source::Game, path, std::string(2047, 'x'), path.size() + 1).empty());
    assert(MakeConfig(Source::Game, path, std::string(2048, 'x'), limit).empty());
    assert(MakeConfig(Source::Game, path, {}, limit).empty());
    assert(MakeConfig(Source::Game, "sdmc:/test\nother", argv, limit).empty());
    assert(MakeConfig(Source::Game, path, "arg\rrestart", limit).empty());
    assert(MakeConfig(Source::Game, path, "arg\0restart"sv, limit).empty());

    // MOD0 header, then the records of the NRO; the layout is the word after "XEN0".
    const auto mod0 = [](std::initializer_list<std::string_view> records) {
        std::vector<std::uint8_t> out(MOD0_HEADER_SIZE);
        std::copy_n("MOD0", 4, out.begin());
        for (auto r : records) out.insert(out.end(), r.begin(), r.end());
        return out;
    };
    constexpr auto lny = "LNY2\1\0\0\0\0\0\0\0"sv, other = "ABCD\0\0\0\0\0\0\0\0"sv;
    assert(ParseLayout(mod0({"XEN0\1\0\0\0\0\0\0\0"sv})) == Layout::Vita32);
    assert(ParseLayout(mod0({lny, "XEN0\2\0\0\0\0\0\0\0"sv})) == Layout::Ctr32);
    assert(ParseLayout(mod0({lny, "OUN0\1\0\0\0\0\0\0\0"sv, "XEN0\3\0\0\0\0\0\0\0"sv})) == Layout::Big32);
    assert(ParseLayout(mod0({"XEN0\4\0\0\0\0\0\0\0"sv})) == Layout::None); // the 64-bit layout of Fire
    assert(ParseLayout(mod0({other, "XEN0\1\0\0\0\0\0\0\0"sv})) == Layout::None);
    assert(ParseLayout(mod0({"XEN0\1\0"sv})) == Layout::None);
    assert(ParseLayout(mod0({})) == Layout::None);
    assert(ParseLayout({}) == Layout::None);
    assert(ParseLayout(std::vector<std::uint8_t>(200, 0)) == Layout::None);
    for (auto layout : LAYOUTS) assert(std::string_view{NpdmName(layout)}.size() < 0x10);
#endif
    std::puts("launch32: pass");
}
