#pragma once

#include "fs.hpp"
#include "option.hpp"
#include "ui/list.hpp"
#include "ui/menus/menu_base.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace sphaira::ui::menu::kefir {

// how the downgrade fix (deleting system save 8000000000000073) is applied when
// installing a lower firmware. order matches the settings picker items.
enum DowngradeFixMode {
    DowngradeFixMode_Automatic, // apply automatically on a downgrade
    DowngradeFixMode_Optional,  // ask each time (Yes/No window)
    DowngradeFixMode_Off,       // never apply
};

enum class UpdaterEntryType {
    Section,
    Network,
    CustomLink,
    Kefir,
    Firmware,
    // "Install manually": opens the file browser as a folder picker so an
    // already-downloaded firmware dump on the SD card can be installed.
    FirmwareManual,
};

enum class UpdaterViewMode {
    List,
    Tiles,
};

// the tabs of the Updater, in the order of the tab bar
enum class UpdaterTab { Kefir, Firmware, Apps };
constexpr s64 UPDATER_TAB_COUNT = 3;

class KefirChangelogBox;
class AppsTab;

struct UpdaterEntry {
    UpdaterEntryType type{};
    std::string name;
    std::string url;
    bool pack{};
};

struct Menu final : MenuBase {
    // manual_firmware: a firmware folder to validate and install on first focus
    // (the File Browser passes a folder of firmware NCAs here).
    // tab: the one shown first (OpenPak sends an outdated console straight to Firmware).
    explicit Menu(std::optional<fs::FsPath> manual_firmware = std::nullopt, UpdaterTab tab = UpdaterTab::Kefir);
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "Updater"; }
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;

private:
    void FetchLinks();
    void SetIndex(s64 index);
    void OpenSelected();
    void DisplayOptions();
    void OnLayoutChange();
    bool IsInstalledFirmware(const UpdaterEntry& entry) const;
    void DrawList(NVGcontext* vg, Theme* theme);
    void DrawTiles(NVGcontext* vg, Theme* theme);
    void EnsureTileVisible();
    bool MoveTileSelection(s64 step);
    void InstallKefir(const UpdaterEntry& entry, std::function<void()> on_success = {});
    // the install itself, after the changelog was read: space check, network, download, reboot prompt
    void RunKefirInstall(const UpdaterEntry& entry, std::function<void()> on_success = {});
    void StartKefirInstall(const UpdaterEntry& entry, std::function<void()> on_success);
    void SetTab(UpdaterTab tab);
    void SyncKefirPage(); // the Kefir tab shows the changelog of the Kefir entry the links offer
    void DrawKefirTab(NVGcontext* vg, Theme* theme);
    void DownloadFirmware(const UpdaterEntry& entry);
    void OpenManualFirmwarePicker();
    void StartManualZipFirmware(const fs::FsPath& zip_path);
    // acked_downgrade_fix carries a downgrade already acknowledged before the
    // download started, so the warning is not shown a second time afterwards.
    void PromptInstallFirmware(const std::string& display_name, const fs::FsPath& path = "/firmware", std::optional<bool> acked_downgrade_fix = std::nullopt, std::optional<fs::FsPath> origin_zip = std::nullopt, bool is_manual_folder = false);
    // asks the downgrade warning + downgrade-fix question up front, then runs
    // on_ack with the chosen fix policy. returns false if not a downgrade.
    bool PromptDowngradeAck(const std::string& target_version, const std::string& confirm_label, std::function<void(bool)> on_ack, std::function<void()> on_cancel = {});
    void StartFirmwareDownload(const UpdaterEntry& entry, std::optional<bool> acked_downgrade_fix);
    void InstallFirmware(const std::string& display_name, const fs::FsPath& path = "/firmware", bool apply_downgrade_fix = false, std::optional<fs::FsPath> origin_zip = std::nullopt, bool is_manual_folder = false, std::optional<bool> known_use_exfat = std::nullopt);
    void UpdateSubheading();
    void RefreshSystemInfo();
    bool IsDowngrade(const std::string& target_version) const;
    bool IsFirmwareSupported(const std::string& target_version) const;
    bool IsKefirUpdate(const UpdaterEntry& entry) const;
    bool FindKefirUpdate(UpdaterEntry& out) const;
    // the firmware is newer than this Kefir supports: update Kefir first (and come back after the reboot) or block
    void PromptKefirThenFirmware(const std::string& target_version);

private:
    std::vector<UpdaterEntry> m_entries; // the Firmware tab
    std::vector<UpdaterEntry> m_kefir_entries;
    UpdaterTab m_tab{UpdaterTab::Kefir};
    std::unique_ptr<KefirChangelogBox> m_kefir_page;
    std::unique_ptr<AppsTab> m_apps; // made when the Apps tab is first opened: its check reads the whole card
    std::vector<s64> m_tile_entries;
    s64 m_index{};
    s64 m_tile_index{};
    std::unique_ptr<List> m_list;
    option::OptionLong m_view_mode{"updater", "view_mode", static_cast<s64>(UpdaterViewMode::List)};
    option::OptionLong m_downgrade_fix_mode{"updater", "downgrade_fix_mode", DowngradeFixMode_Automatic};
    bool m_loading{};
    bool m_loaded{};
    bool m_retry_on_connect{};
    std::string m_error_message;
    std::string m_current_kefir;
    std::string m_current_firmware;
    std::string m_supported_firmware;
    std::string m_console_revision;
    std::string m_latest_kefir;
    // folder or zip chosen in manual install, consumed on refocus.
    std::optional<fs::FsPath> m_pending_manual_firmware;
    bool m_pending_manual_firmware_is_zip{};
};

} // namespace sphaira::ui::menu::kefir
