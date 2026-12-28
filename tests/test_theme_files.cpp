// Uninstall theme (theme_files.hpp) on a temp folder laid out like the card.
#include "ui/menus/settings/theme_files.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace theme = sphaira::ui::menu::settings::theme_files;
namespace stdfs = std::filesystem;

namespace {

// the calls of fs::Fs that the header makes; 0 is success. `locked` cannot be renamed.
struct Card {
    stdfs::path root;
    std::string locked;

    auto At(const std::string& p) const -> stdfs::path { return root.string() + p; }
    void Put(const std::string& p) const {
        stdfs::create_directories(At(p).parent_path());
        std::ofstream(At(p)) << p;
    }

    bool DirExists(const std::string& p) const { return stdfs::is_directory(At(p)); }
    bool FileExists(const std::string& p) const { return stdfs::is_regular_file(At(p)); }
    int RenameDirectory(const std::string& a, const std::string& b) const {
        std::error_code ec;
        if (a == locked) return 0xE02;
        if (!DirExists(a) || stdfs::exists(At(b))) return 1;
        stdfs::rename(At(a), At(b), ec);
        return ec ? 1 : 0;
    }
    int RenameFile(const std::string& a, const std::string& b) const {
        std::error_code ec;
        if (a == locked) return 0xE02;
        if (!FileExists(a) || stdfs::exists(At(b))) return 1;
        stdfs::rename(At(a), At(b), ec);
        return ec ? 1 : 0;
    }
    int DeleteFile(const std::string& p) const { return FileExists(p) && stdfs::remove(At(p)) ? 0 : 1; }
    int DeleteDirectory(const std::string& p) const {
        return DirExists(p) && stdfs::is_empty(At(p)) && stdfs::remove(At(p)) ? 0 : 1;
    }
    int DeleteDirectoryRecursively(const std::string& p) const { return DirExists(p) && stdfs::remove_all(At(p)) ? 0 : 1; }
};

const std::string C = "/atmosphere/contents/";
const std::string FONT = C + "0100000000000811/romfs/nintendo_udsg-r_std_003.bfttf";

void PutTheme(const Card& card) {
    card.Put(C + "0100000000001000/romfs/lyt/ResidentMenu.szs");
    card.Put(C + "0100000000001000/romfs/lyt/common.szs");
    card.Put(C + "0100000000001000/fsmitm.flag");
    card.Put(C + "0100000000001000/version_hash.bin");
    card.Put(C + "0100000000001013/romfs/lyt/MyPage.szs");
    card.Put(C + "0100000000001013/fsmitm.flag");
    card.Put(C + "0100000000001007/romfs/lyt/Psl.szs");
}

void PutFont(const Card& card) {
    card.Put(FONT);
    card.Put(C + "0100000000000811/fsmitm.flag");
    card.Put(C + "0100000000000039/romfs/dummy.bin");
    card.Put(C + "0100000000000039/fsmitm.flag");
}

auto NothingAside(const Card& card) -> bool {
    for (std::size_t i = 0; i < std::size(theme::ITEMS); i++) {
        if (stdfs::exists(card.At(theme::AsidePath(i)))) return false;
    }
    return true;
}

} // namespace

int main() {
    char tmp[] = "/tmp/theme_files_XXXXXX";
    assert(mkdtemp(tmp));
    const stdfs::path base = tmp;
    auto NewCard = [&, n = 0]() mutable {
        Card card{base / std::to_string(n++), {}};
        stdfs::create_directories(card.root);
        return card;
    };
    std::string failed;

    { // no theme; a translation alone, with a font of its own, is not one
        auto card = NewCard();
        assert(!theme::AnyInstalled(card));
        card.Put(C + "0100000000001000/romfs/message/EUen/common.msbt.szs");
        card.Put(FONT);
        assert(!theme::AnyInstalled(card));
        assert(theme::Remove(card, failed) == 0);
        assert(card.FileExists(FONT));
        assert(card.FileExists(C + "0100000000001000/romfs/message/EUen/common.msbt.szs"));
    }
    { // everything goes, the translation and other titles stay
        auto card = NewCard();
        PutTheme(card);
        PutFont(card);
        card.Put(C + "0100000000001013/romfs/message/EUen/myPage.msbt.szs");
        card.Put(C + "010000000000100D/romfs/lyt/other.szs");
        assert(theme::AnyInstalled(card));
        assert(theme::Remove(card, failed) == 0 && failed.empty());
        assert(!theme::AnyInstalled(card) && NothingAside(card));
        assert(!card.DirExists(C + "0100000000001000/romfs"));
        assert(card.FileExists(C + "0100000000001000/version_hash.bin"));
        for (const auto* title : {"0100000000001007", "0100000000000811", "0100000000000039"}) {
            assert(!card.DirExists(C + title));
        }
        assert(!card.DirExists(C + "0100000000001013/romfs/lyt"));
        assert(card.FileExists(C + "0100000000001013/fsmitm.flag"));
        assert(card.FileExists(C + "0100000000001013/romfs/message/EUen/myPage.msbt.szs"));
        assert(card.FileExists(C + "010000000000100D/romfs/lyt/other.szs"));
    }
    { // only a font is installed
        auto card = NewCard();
        PutFont(card);
        assert(theme::AnyInstalled(card));
        assert(theme::Remove(card, failed) == 0);
        assert(!card.FileExists(FONT) && !theme::AnyInstalled(card));
    }
    { // one part cannot move: the theme stays whole, and the next try works over a leftover
        auto card = NewCard();
        PutTheme(card);
        PutFont(card);
        card.locked = FONT;
        assert(theme::Remove(card, failed) == 0xE02 && failed == FONT);
        assert(NothingAside(card));
        assert(card.FileExists(C + "0100000000001000/romfs/lyt/ResidentMenu.szs"));
        assert(card.FileExists(C + "0100000000001013/romfs/lyt/MyPage.szs"));
        assert(card.FileExists(C + "0100000000001007/romfs/lyt/Psl.szs"));
        card.locked.clear();
        card.Put(theme::AsidePath(0) + "/old.szs");
        assert(theme::Remove(card, failed) == 0);
        assert(!theme::AnyInstalled(card) && NothingAside(card));
    }

    stdfs::remove_all(base);
    std::puts("theme_files: ok");
}
