// FTP upload over an existing file: the temporary name, and when the old file may be replaced.
// The whole flow through the patched ftpsrv library: test_ftpsrv_busy.c.
#include "ftp_store.hpp"

#include <cassert>
#include <string>

using namespace sphaira::ftp_store;

static std::string Side(const std::string& target, std::string_view suffix = TMP, std::size_t size = 0x301) {
    std::string out(size, '\0');
    return SideName(target, suffix, out.data(), size) ? std::string{out.c_str()} : std::string{};
}

int main() {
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

    std::puts("ok  ftp_store: temporary name, replace or discard");
}
