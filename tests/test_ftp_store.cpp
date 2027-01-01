// An upload over an existing file (FTP, a .nro from the web page): the temporary name, when the old file may be
// replaced, and the replacement. The whole FTP flow through the patched ftpsrv library: test_ftpsrv_busy.c.
#include "ftp_store.hpp"

#include <cassert>
#include <map>
#include <string>

using namespace sphaira::ftp_store;

static std::string Side(const std::string& target, std::string_view suffix = TMP, std::size_t size = 0x301) {
    std::string out(size, '\0');
    return SideName(target, suffix, out.data(), size) ? std::string{out.c_str()} : std::string{};
}

using Card = std::map<std::string, std::string>; // name -> content

// runs Replace on a card that, like Horizon, does not rename over a file. Renames to or from `stuck` give error 7,
// after `good` of them worked.
static int Swap(Card& card, const std::string& stuck = "", int good = 0) {
    return Replace("app", "app.hubtmp", "app.hubbak",
        [&](const char* path) { return card.contains(path); },
        [&](const char* from, const char* to) {
            if ((stuck == from || stuck == to) && --good < 0) {
                return 7;
            }
            if (!card.contains(from) || card.contains(to)) {
                return 1;
            }
            card[to] = card[from];
            card.erase(from);
            return 0;
        },
        [&](const char* path) { card.erase(path); });
}

static void TestReplace() {
    Card card{{"app", "old"}, {"app.hubtmp", "new"}};
    assert(!Swap(card) && card == (Card{{"app", "new"}}));

    card = {{"app.hubtmp", "new"}}; // the first upload of this file
    assert(!Swap(card) && card == (Card{{"app", "new"}}));

    card = {{"app", "old"}, {"app.hubtmp", "new"}, {"app.hubbak", "older"}}; // a side file left by a power loss
    assert(!Swap(card) && card == (Card{{"app", "new"}}));

    card = {{"app.hubtmp", "new"}, {"app.hubbak", "old"}}; // the power went between the two renames
    assert(!Swap(card) && card == (Card{{"app", "new"}}));

    card = {{"app", "old"}, {"app.hubtmp", "new"}}; // the old file is locked
    assert(Swap(card, "app") == 7 && card == (Card{{"app", "old"}}));

    card = {{"app", "old"}, {"app.hubtmp", "new"}}; // the new one cannot move in: the old one comes back
    assert(Swap(card, "app.hubtmp") == 7 && card == (Card{{"app", "old"}}));

    card = {{"app", "old"}, {"app.hubtmp", "new"}}; // the old one cannot come back either: both stay
    assert(Swap(card, "app", 1) == 7 && card == (Card{{"app.hubtmp", "new"}, {"app.hubbak", "old"}}));

    card = {{"app.hubtmp", "new"}, {"app.hubbak", "old"}}; // the only copy of the old file is not deleted
    assert(Swap(card, "app") == 7 && card == (Card{{"app.hubbak", "old"}}));
}

int main() {
    TestReplace();

    assert(Side("/sdmc:/hbmenu.nro") == "/sdmc:/hbmenu.nro.hubtmp");
    assert(Side("/hbmenu.nro", BAK) == "/hbmenu.nro.hubbak");
    assert(Side("/sdmc:/switch/a.b/game") == "/sdmc:/switch/a.b/game.hubtmp");
    assert(Side("name") == "name.hubtmp");

    // a long name is cut to 255 bytes, the folder stays.
    const std::string folder = "/sdmc:/switch/";
    assert(Side(folder + std::string(248, 'a')) == folder + std::string(248, 'a') + ".hubtmp");
    assert(Side(folder + std::string(255, 'a')) == folder + std::string(248, 'a') + ".hubtmp");
    assert(Side(folder + std::string(255, 'a')).size() == folder.size() + LONGEST_NAME);

    // the cut is between characters: "ї" has two bytes.
    std::string cyrillic = "x";
    for (int i = 0; i < 127; i++) {
        cyrillic += "\xD1\x97";
    }
    const auto cut = Side(folder + cyrillic);
    const auto stem = cut.substr(folder.size(), cut.size() - folder.size() - TMP.size());
    assert(stem.size() % 2 == 1 && cyrillic.starts_with(stem) && cut.ends_with(TMP));

    // no room: false, never an overflow or a name without a stem.
    assert(Side("/abcdef", TMP, 10) == "/a.hubtmp");
    assert(Side("/abcdef", TMP, 9).empty());
    assert(Side("/" + std::string(0x2F8, 'd') + "/f").empty());
    assert(Side("/folder/").empty());

    assert(MayReplace(true, true, 41, 41));
    assert(MayReplace(true, true, 0, 0)); // an empty upload is a whole one
    assert(!MayReplace(false, true, 41, 41)); // aborted
    assert(!MayReplace(true, false, 41, 41)); // the last block did not reach the card
    assert(!MayReplace(true, true, 40, 41));
    assert(!MayReplace(true, true, -1, 0));

    assert(!WhyNotResume(false, 41, 0));  // APPE
    assert(!WhyNotResume(false, 41, 41)); // REST at the end of the file
    assert(!WhyNotResume(false, 0, 0));   // APPE to a new file
    assert(WhyNotResume(false, 41, 40));
    assert(WhyNotResume(false, 0, 41)); // the part that was sent is gone
    assert(WhyNotResume(true, 41, 0));  // the card has the old file: its size says nothing about the new one
    assert(WhyNotResume(true, 41, 41));

    std::puts("ok  ftp_store: temporary name, replace or discard");
}
