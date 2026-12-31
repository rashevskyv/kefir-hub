#pragma once

#include "ui/menus/settings_menu.hpp"
#include "option.hpp"
#include "ui/types.hpp"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace sphaira::ui::menu::settings {

inline constexpr std::array TEXT_SCROLL_SPEED_ITEMS{
    "Slow",
    "Normal",
    "Fast",
};

// marks a Sources row as a user-added network location, so the per-location
// options menu is only offered on rows that actually are one.
inline constexpr const char* NETWORK_LOCATION_ID = "network_location";

auto ClampIndex(long index, long count) -> long;
auto OnOff(bool enabled) -> std::string;
auto SettingsValueColour(Theme* theme, const std::string& value, bool selected) -> NVGcolor;

auto MakeHeader(std::string label) -> SettingsItem;
auto MakeSeparator() -> SettingsItem;
auto MakeFolderItem(std::string label, std::string description, std::function<std::vector<SettingsItem>()> builder) -> SettingsItem;
auto MakeBoolItem(std::string label, std::string description, std::function<bool()> get, std::function<void(bool)> set) -> SettingsItem;
auto MakeOptionItem(std::string label, std::string description, option::OptionBool& option) -> SettingsItem;
auto ResolveItemIndex(const std::vector<SettingsItem>& items, s64 index, s64 from) -> s64;

// switch or lamp of the row (if any) at the right edge; true when drawn. `value_text` is drawn left of a lamp.
auto DrawSettingsIndicator(NVGcontext* vg, Theme* theme, Vec4 v, const SettingsItem& item, bool selected, const std::string& value_text) -> bool;
// the lamp of a folder row, after its label (`label_w` is the room the label has)
void DrawLabelLamp(NVGcontext* vg, const SettingsItem& item, float text_x, float cy, float label_w);
auto SettingsItemTextX(const SettingsItem& item, float x) -> float;
void DrawSettingsItemKindIcon(NVGcontext* vg, Theme* theme, const SettingsItem& item, Vec4 v, bool selected);
void DrawActionListItem(NVGcontext* vg, Theme* theme, Vec4 v, const SettingsItem& item, bool selected);
// row height for DrawActionListItem rows so that every description fits (a long one makes all rows taller)
auto ActionListRowHeight(NVGcontext* vg, const std::vector<SettingsItem>& items, float row_w) -> float;
// call before Draw() of a full-width page list: a row height that does not fit the descriptions means a new list
void FitActionList(NVGcontext* vg, std::unique_ptr<List>& list, const std::vector<SettingsItem>& items, s64 index);

auto ThemeValue() -> std::string;
auto BuildAutoUpdateItems() -> std::vector<SettingsItem>;
auto BuildHomebrewSearchPathsItems() -> std::vector<SettingsItem>;
auto BuildSaveBackupSearchPathsItems() -> std::vector<SettingsItem>;
auto BuildSavesCategoryItems() -> std::vector<SettingsItem>;
auto BuildAutoBackupItems() -> std::vector<SettingsItem>; // save_auto_backup.cpp: it owns the options
auto MakeServerUploadItem() -> SettingsItem; // save_auto_backup.cpp
auto BuildForwarderItems() -> std::vector<SettingsItem>;
auto BuildScreensaverItems() -> std::vector<SettingsItem>;
auto BuildLongWorkScreenItems() -> std::vector<SettingsItem>;
auto BuildPcAccessCategoryItems() -> std::vector<SettingsItem>;
#ifndef __SWITCH2__
auto BuildGamesCategoryItems() -> std::vector<SettingsItem>;
#endif
#ifdef __SWITCH2__
auto MakeUsb30DeviceItem() -> SettingsItem; // settings_kefir.cpp
auto Usb30DeviceEnabled() -> bool; // the console's own flag (set:sys); the status bar shows it too
#endif

} // namespace sphaira::ui::menu::settings
