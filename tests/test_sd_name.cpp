// Latin names for the SD card (sd_name.hpp): the table, the rules for a word start, and which part of a path changes.
#include "sd_name.hpp"

#include <iostream>
#include <set>

using namespace sphaira::sd_name;

static int g_failed = 0;

static void Expect(const std::string& got, const std::string& want) {
    if (got != want) {
        g_failed++;
        std::cerr << "got '" << got << "', want '" << want << "'\n";
    }
}

int main() {
    // the names the console refused (0x202) or lost, 2026-12-24
    Expect(ToLatin("enabled_Українізація"), "enabled_Ukrainizatsiia");
    Expect(ToLatin("Українська"), "Ukrainska");
    Expect(ToLatin("Український переклад"), "Ukrainskyi pereklad");

    // examples of the official table
    Expect(ToLatin("Згурський Розгон Гадяч Ґалаґан"), "Zghurskyi Rozghon Hadiach Galagan");
    Expect(ToLatin("Єнакієве Їжакевич Кадиївка Йосипівка Стрий"), "Yenakiieve Yizhakevych Kadyivka Yosypivka Stryi");
    Expect(ToLatin("Юрій Крюківка Яготин Костянтин Знам’янка Щербухи"), "Yurii Kriukivka Yahotyn Kostiantyn Znamianka Shcherbukhy");
    Expect(ToLatin("Объём Ты Эхо"), "Obiom Ty Ekho");

    // other scripts
    Expect(ToLatin("Pokémon – Édition «Émeraude»™"), "Pokemon - Edition Emeraude");
    Expect(ToLatin("Żółć gęślą jaźń ŁŹ"), "Zolc gesla jazn LZ");
    Expect(ToLatin("Cafe\xCC\x81"), "Cafe");
    Expect(ToLatin("日本.txt"), "u65e5u672c.txt");
    Expect(ToLatin("😀"), "u1f600");
    Expect(ToLatin("№5"), "No5");

    // never empty, never ends with a dot or a space; a byte that is not UTF-8 gives its code
    Expect(ToLatin("ь"), "_");
    Expect(ToLatin("Гра…"), "Hra");
    Expect(ToLatin("Гра «»"), "Hra");
    Expect(ToLatin("a\xD0"), "axd0");
    Expect(ToLatin("\xFF\x80z"), "xffx80z");
    Expect(ToLatin("plain name.ini"), "plain name.ini");

    // every letter of both tables gives ASCII
    for (std::uint32_t cp = 0x80; cp < 0x800; cp++) {
        const std::string s{static_cast<char>(0xC0 | cp >> 6), static_cast<char>(0x80 | (cp & 0x3F))};
        if (!IsAscii(ToLatin(s)) || ToLatin(s).empty()) {
            g_failed++;
            std::cerr << "not ASCII: " << std::hex << cp << "\n";
        }
    }

    // a path: only a name that is not on the card changes, and what is below it follows
    std::set<std::string> card{"/старе"};
    int asked = 0;
    const auto exists = [&](const std::string& p) { asked++; return card.contains(p); };
    Expect(CardPath("/switch/hub/a.txt", exists), "/switch/hub/a.txt");
    Expect(std::to_string(asked), "0");
    Expect(CardPath("/switch/Гра/мод/a.txt", exists), "/switch/Hra/mod/a.txt");
    Expect(CardPath("/старе/нове.txt", exists), "/старе/nove.txt");
    Expect(CardPath("/старе", exists), "/старе");
    Expect(CardPath("/Гра/", exists), "/Hra/");
    Expect(CardPath("/", exists), "/");

    if (!g_failed) {
        std::cout << "sd_name: ok\n";
    }
    return g_failed != 0;
}
