#include "ui/menus/homebrew_tiles_state.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace sphaira::ui::menu::homebrew;
    using sphaira::ui::menu::kefir::FindGithubApp;
    using sphaira::ui::menu::kefir::GITHUB_APPS;

    // the three apps that left the Kefir package have a tile, the others do not
    int tiles = 0;
    for (const auto& app : GITHUB_APPS) {
        if (app.tile) {
            tiles++;
            assert(app.in_menu && !app.ukrainian_only && !app.icon.empty());
            assert(app.name == "NXLoad" || app.name == "TorrentShopNX" || app.name == "pipensx");
        }
    }
    assert(tiles == 3);

    // no tile when the card has the app: at its path, or under its name in another folder
    const auto& shop = *FindGithubApp("/switch/TorrentShopNX/TorrentShopNX.nro");
    assert(IsTileApp(shop, "/switch/torrentshopnx/TORRENTSHOPNX.nro", "Other"));
    assert(IsTileApp(shop, "/switch/apps/shop.nro", "torrentshopnx"));
    assert(!IsTileApp(shop, "/switch/pipensx/pipensx.nro", "pipensx"));

    assert(TileProgress(0, 0) == 0.f);
    assert(TileProgress(100, 0) == 0.f);
    assert(TileProgress(50, -1) == 0.f);
    assert(TileProgress(300, 300) == 0.f); // the body of a redirect
    assert(TileProgress(1 << 20, 4 << 20) == 0.25f);
    assert(TileProgress(4 << 20, 4 << 20) == 0.99f);

    assert(TileEase(0.f, 1.f) > 0.f && TileEase(0.f, 1.f) < 1.f);
    float shown = 0.f;
    for (int i = 0; i < 120; i++) {
        shown = TileEase(shown, 1.f);
    }
    assert(shown == 1.f); // the fill reaches the top, so the launch happens
    assert(TileEase(0.9f, 0.2f) == 0.2f);

    assert(TileMayLaunch(1'000'000'000ULL, 990'000'000ULL));
    assert(!TileMayLaunch(2'000'000'000ULL, 1'000'000'000ULL)); // another tab or a popup
    assert(!TileMayLaunch(1'000'000'000ULL, 0));

    assert(IsWholeNro(true, 100, 100));
    assert(!IsWholeNro(true, 99, 100));   // cut
    assert(!IsWholeNro(false, 100, 100)); // an HTML page or a cut asset header
    assert(!IsWholeNro(true, 100, 0));

    std::uint8_t px[4] = {255, 0, 0, 200};
    GreyPixel(px);
    assert(px[0] == px[1] && px[1] == px[2] && px[3] == 200);

    std::cout << "homebrew tiles: ok\n";
    return 0;
}
