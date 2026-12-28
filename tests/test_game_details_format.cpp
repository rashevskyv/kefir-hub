#include "ui/menus/game/game_details_format.hpp"

#include <cassert>
#include <cstdio>

using sphaira::ui::menu::game::FormatSaveDataJournal;
using sphaira::ui::menu::game::FormatSaveRankIndex;
using sphaira::ui::menu::game::StripTrailingColon;

int main() {
    // StripTrailingColon: EN, UK, FR, ZH, whitespace, plain, empty
    assert(StripTrailingColon("Save ID: ") == "Save ID");
    assert(StripTrailingColon("ID збереження: ") == "ID збереження");
    assert(StripTrailingColon("ID de sauvegarde : ") == "ID de sauvegarde");
    assert(StripTrailingColon("Alloué : \t") == "Alloué");
    assert(StripTrailingColon("存档 ID：") == "存档 ID");
    assert(StripTrailingColon("已分配： ") == "已分配");
    assert(StripTrailingColon("Profile") == "Profile");
    assert(StripTrailingColon("") == "");
    assert(StripTrailingColon(": ： ") == "");

    // FormatSaveDataJournal: EN, UK, FR, ZH, fallbacks
    assert(FormatSaveDataJournal("Allocated: %s · Data: %s · Journal: %s", "16.00 MB", "3.00 MB") ==
           "Data: 16.00 MB · Journal: 3.00 MB");
    assert(FormatSaveDataJournal("Виділено: %s · Дані: %s · Журнал: %s", "16.00 MB", "3.00 MB") ==
           "Дані: 16.00 MB · Журнал: 3.00 MB");
    assert(FormatSaveDataJournal("Alloué : %s · Données : %s · Journal : %s", "5.00 MB", "2.00 MB") ==
           "Données : 5.00 MB · Journal : 2.00 MB");
    assert(FormatSaveDataJournal("已分配：%s · 数据：%s · 日志：%s", "1.00 MB", "512 KB") ==
           "数据：1.00 MB · 日志：512 KB");
    assert(FormatSaveDataJournal("No dot %s %s", "1 MB", "2 MB") == "Data: 1 MB · Journal: 2 MB");
    assert(FormatSaveDataJournal("Allocated: %s · OnlyOne: %s", "1 MB", "2 MB") == "Data: 1 MB · Journal: 2 MB");
    assert(FormatSaveDataJournal("", "1 MB", "2 MB") == "Data: 1 MB · Journal: 2 MB");

    // FormatSaveRankIndex: EN, UK, FR, ZH
    assert(FormatSaveRankIndex("Primary", "Index: ", 0) == "Primary · Index 0");
    assert(FormatSaveRankIndex("Основний", "Індекс: ", 0) == "Основний · Індекс 0");
    assert(FormatSaveRankIndex("Principal", "Indice : ", 2) == "Principal · Indice 2");
    assert(FormatSaveRankIndex("主", "索引：", 1) == "主 · 索引 1");

    std::puts("game_details_format: ok");
    return 0;
}
