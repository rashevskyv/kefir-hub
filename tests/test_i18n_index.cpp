#include "i18n_index.hpp"
#include <cassert>

int main() {
    using sphaira::i18n::ParseLanguageIndex;

    const auto list = ParseLanguageIndex(
        "uk\tUkrainian \xE2\x80\x94 Y\n"
        "en\tEnglish\r\n"
        "ru\tRussian\n"
        "bad line without tab\n"
        "\tno code\n"
        "xx\t\n"
        "de\tGerman\n");

    assert(list.size() == 3);
    assert(list[0].code == "en" && list[0].name == "English");
    assert(list[1].code == "de" && list[1].name == "German");
    assert(list[2].code == "uk");
    assert(ParseLanguageIndex("").empty());
    return 0;
}
