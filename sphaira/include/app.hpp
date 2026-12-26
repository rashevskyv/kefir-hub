#pragma once

#include "nanovg.h"
#include <source_location>
#ifdef __SWITCH2__
#include <EGL/egl.h>
#else
#include "nanovg/dk_renderer.hpp"
#endif
#include "ui/widget.hpp"
#include "ui/notification.hpp"
#include "ui/screensaver.hpp"
#include "owo.hpp"
#include "option.hpp"
#include "fs.hpp"
#include "log.hpp"
#include "app_paths.hpp"

#ifdef USE_NVJPG
#include <nvjpg.hpp>
#endif
#include <switch.h>
#include <vector>
#include <string>
#include <span>
#include <optional>
#include <utility>

namespace sphaira::ui::menu::dbi {
struct InstallSession;
}

namespace sphaira {

enum SoundEffect {
    SoundEffect_Focus,
    SoundEffect_Scroll,
    SoundEffect_Limit,
    SoundEffect_Startup,
    SoundEffect_Install,
    SoundEffect_Error,
};

struct AmsEmummcPaths {
    char file_based_path[0x80];
    char nintendo[0x80];
};

// todo: why is this global???
void DrawElement(float x, float y, float w, float h, ThemeEntryID id);
void DrawElement(const Vec4&, ThemeEntryID id);
auto GetThemeContainRect(const Vec4& dest, ThemeEntryID id) -> Vec4;
void DrawElementContain(const Vec4& dest, ThemeEntryID id);
class App {
public:
    App(const char* argv0);
    ~App();
    void Loop();

    static App* GetApp();

    static void Exit();
    // Exit() after a question when an install runs or waits: leaving mid install can leave half installed content behind.
    static void ConfirmExit();
    static void ExitRestart();
    static auto IsExiting() -> bool;
    static auto GetVg() -> NVGcontext*;
#ifndef __SWITCH2__
    // the GPU objects of the video player (Switch 1): it draws the picture below the nanovg pass.
    struct DkTarget {
        dk::Device device;
        dk::Queue queue;
        nvg::DkRenderer* renderer;
        dk::Image* frame; // the framebuffer being drawn, null outside App::Draw
        u32 width, height; // of the framebuffer
    };
    static auto GetDkTarget() -> DkTarget;
#endif

    static void Push(std::unique_ptr<ui::Widget>&&);

    template<ui::DerivedFromWidget T, typename... Args>
    static void Push(Args&&... args) {
        Push(std::make_unique<T>(std::forward<Args>(args)...));
    }

    // owns a single ProgressBox outside of the widget stack: it keeps running
    // and drawing (as a corner badge or, expanded via R3, a non-blocking
    // dialog) without ever consuming Update() from the active menu. used for
    // transfers triggered from outside the UI (e.g. MTP installs), where the
    // user should be able to keep navigating while it runs in the background.
    // reclaimed automatically once its worker thread finishes.
    // returns false if the slot is already taken (the box is then destroyed);
    // check HasActiveTransfer() first if the caller has state to unwind.
    static auto PushTransfer(std::unique_ptr<ui::ProgressBox>&& pbox) -> bool;
    static auto HasActiveTransfer() -> bool;

    static auto PushInstallSession(std::shared_ptr<ui::menu::dbi::InstallSession> session) -> bool;
    static auto GetActiveInstallSession() -> std::shared_ptr<ui::menu::dbi::InstallSession>;
    static auto HasActiveInstallSession() -> bool;
    static void CloseActiveInstallSession();
    static auto CloseInstallAdmissionAndGetSession() -> std::shared_ptr<ui::menu::dbi::InstallSession>;

    // Drop a click/drag that started before a blocking applet (swkbd) so the
    // same finger-up is not delivered to the menu underneath on return.
    static void ResetTouchAfterApplet();

    // pops all widgets above a menu
    static void PopToMenu();
    // a new main menu (labels are translated when a menu is built) under the open
    // widgets, which are all popped: the UI language changed without a restart.
    static void RebuildMenusForLanguage();
    static void Pop();

    // true if currently on the main screen (Homebrew menu)
    static auto IsMainScreen() -> bool;
    // pops all widgets above MainMenu and switches to Homebrew
    static void OpenMainScreen();
    // checks location: exits if on main screen, opens main screen otherwise
    static void HandleMinus();

    // true if this widget owns the footer hint row, i.e. it is the top of the
    // widget stack (or the page a top-of-stack container delegates to). Every
    // other widget on the stack is covered and draws no hints. Child objects
    // that aren't on the stack at all are drawn by their parent and keep
    // theirs. See ui/layout.hpp for the chrome rules.
    static auto OwnsFooter(const ui::Widget* widget) -> bool;

    // union of the opaque regions claimed by the widgets stacked above the
    // active menu. The menu skips the header chrome that falls inside it so a
    // side panel owns that corner instead of being ghosted through.
    static auto GetChromeOcclusion() -> Vec4;

    // this is thread safe
    static void Notify(std::string text, ui::NotifEntry::Side side = ui::NotifEntry::Side::RIGHT);
    static void Notify(ui::NotifEntry entry);
    static void NotifyFlashLed();

    // if R_FAILED(rc), pushes error box. returns rc passed in.
    // `loc` is the call site: the box sends it with an error report.
    static Result PushErrorBox(Result rc, const std::string& message, std::source_location loc = std::source_location::current());

    static auto GetThemeMetaList() -> std::span<ThemeMeta>;
    static void SetTheme(s64 theme_index);
    static auto GetThemeIndex() -> s64;

    static auto GetDefaultImage() -> int;
    static auto GetDefaultImageData() -> std::span<const u8>;

    // returns argv[0]
    static auto GetExePath() -> fs::FsPath;
    // returns true if we are hbmenu.
    static auto IsHbmenu() -> bool;

    static auto GetMtpEnable() -> bool;
    static auto GetUsbInstallOnConnect() -> bool;
    static void SetUsbInstallOnConnect(bool enable);
    static auto GetMtpShowSd() -> bool;
    static auto GetMtpShowInstall() -> bool;
    // the install folders: false = the Install drive (default), true = "Install to SD/NAND" in the Games drive.
    static auto GetMtpInstallInGames() -> bool;
    static auto GetMtpShowSaves() -> bool;
    static auto GetMtpShowRawSaves() -> bool;
    static auto GetMtpShowRawSystemSaves() -> bool;
    static auto GetMtpShowGames() -> bool;
    // 0 = compatible (one merged NSP), 1 = separate files, 2 = both folders.
    static auto GetMtpGamesLayout() -> long;
    static auto GetMtpNameSd() -> std::string;
    static auto GetMtpNameInstall() -> std::string;
    // extra folders exposed as MTP storages (absolute SD paths).
    static auto GetMtpFolders() -> std::vector<std::string>;
    static auto GetFtpEnable() -> bool;
    static auto GetWebBackground() -> bool;
    static auto GetFtpAnon() -> bool;
    static auto GetFtpShowSaves() -> bool;
    static auto GetWebShowSaves() -> bool;
    static auto GetFtpUser() -> std::string;
    static auto GetFtpPass() -> std::string;
    static auto GetFtpPort() -> long;
    static auto GetNxlinkEnable() -> bool;
    static auto GetNtpEnable() -> bool;
    static auto GetHddEnable() -> bool;
    static auto GetWriteProtect() -> bool;
    static auto GetWebdavUrlName() -> std::string;
    static auto GetLogEnable() -> bool;
    // MTP was started because USB power appeared and no computer has answered yet (a charger-only cable looks the same)
    static auto IsMtpWaitingForPc() -> bool;
    static auto GetScriptInput() -> bool;
    // file name a PC install app writes over MTP to ask for PC Install (USB).
    static constexpr const char* PC_INSTALL_MARKER = "kefir-hub.pc-install";
    static auto GetAutoUpdateEnable() -> bool;
    static auto GetAutoUpdateMode() -> long;
    static void SetAutoUpdateMode(long mode);
    static auto GetAutoUpdateSkip() -> std::string;
    static void SetAutoUpdateSkip(std::string version);
    static auto GetAccountLinkPromptSkip() -> bool;
    static void SetAccountLinkPromptSkip(bool skip);
    static auto GetReplaceHbmenuEnable() -> bool;
    // installing on sysMMC can get the console banned: warn there before every install unless the user
    // chose "Don't show again". Runs `run` at once on emuMMC, after "Install" on sysMMC; "Back" cancels.
    // Switch 2: refused, except `update_files`, which the install queue gives to the system (update_share_net.hpp).
    static void ConfirmInstall(std::function<void()> run, bool update_files = false);
    static auto GetInstallSdEnable() -> bool;
    static auto GetInstallLocation() -> long;
    static auto GetInstallReserveMb() -> long;
    static auto GetInstallReserveSdMb() -> long;
    static auto GetForwarderOptions() -> ForwarderOptions;
    static auto GetForwarderAsk() -> bool;
    static auto GetForwarderAddressSpace() -> long;
    static void SetForwarderAddressSpace(long mode);
    static auto GetForwarderCpuCores() -> long;
    static void SetForwarderCpuCores(long cores);
    static auto GetAnimatedWavesEnable() -> bool;
    static auto GetAnimatedBackgroundEnable() -> bool;
    static auto GetSwitch2Cursor() -> bool;
    static auto GetWaveColorDark() -> std::string;
    static auto GetWaveColorLight() -> std::string;
    static auto Get12HourTimeEnable() -> bool;
    static auto GetLanguage() -> std::string;
    static auto NeedsLanguageSelection() -> bool;
    static void ShowInitialLanguageSelection();
    static void OpenLanguageSelectDialog(bool is_initial_setup = false);
    static void MarkLanguageChosen();
    static auto GetTextScrollSpeed() -> long;
    static auto GetGodModeEnabled() -> bool;
    static auto GetProgressActive() -> bool;
    static auto GetSaveSettingsGlobally() -> bool;
    static auto GetSaveShowInstalled() -> bool;
    static void SetSaveShowInstalled(bool enable);
    static auto GetSaveShowDeleted() -> bool;
    static void SetSaveShowDeleted(bool enable);
    static auto GetSaveShowBackups() -> bool;
    static void SetSaveShowBackups(bool enable);
    static auto GetSaveAutoBackupOnRestore() -> bool;
    static void SetSaveAutoBackupOnRestore(bool enable);
    static auto GetSaveCompressBackup() -> bool;
    static void SetSaveCompressBackup(bool enable);
    static auto GetSaveAutosync() -> bool;
    static void SetSaveAutosync(bool enable);
    static auto GetSaveRestoreIncludeRemote() -> bool;
    static void SetSaveRestoreIncludeRemote(bool enable);
    static auto GetSaveDefaultLocation() -> std::string;
    static void SetSaveDefaultLocation(std::string key);

    // Minus-key screen blanking during the install queue, see ui/screensaver.hpp.
    static auto GetBlankMode() -> long;
    static auto GetBlankBrightness() -> long;
    static auto GetBlankTimeout() -> long;
    static auto GetSaverOled() -> bool;
    static auto GetSaverFields() -> long;
    // seconds without input on the plain Hub before the screensaver (clock) starts by itself, 0 = off
    static auto GetIdleSaverTimeout() -> long;
    static void SetIdleSaverTimeout(long timeout_sec);
    static void SetBlankMode(long mode);
    static void SetBlankBrightness(long percent);
    static void SetBlankTimeout(long timeout_sec);
    static void SetSaverOled(bool enable);
    static void SetSaverField(long field, bool enable);

    // the folders the file browser has mounted, exposed by *every* network share
    // next to the microSD card: as root devices over FTP, as entries of the web
    // server's root page. one set shared by all transports -- picking FTP in the
    // "Mount over" popup chooses which server to bring up, not which server gets
    // to see them. empty when nothing is mounted.
    //
    // deliberately not persisted: a mount lasts for the session, so a reboot
    // never leaves a share pointing at a folder the user has forgotten about.
    static auto GetMountedFolders() -> std::vector<fs::FsPath>;
    static void SetMountedFolders(std::vector<fs::FsPath> paths);

    static void SetMtpEnable(bool enable);
    static void SetMtpShowSd(bool enable);
    static void SetMtpShowInstall(bool enable);
    static void SetMtpInstallInGames(bool enable);
    static void SetMtpShowSaves(bool enable);
    static void SetMtpShowRawSaves(bool enable);
    static void SetMtpShowRawSystemSaves(bool enable);
    static void SetMtpShowGames(bool enable);
    static void SetMtpGamesLayout(long layout);
    static void SetMtpNameSd(std::string value);
    static void SetMtpNameInstall(std::string value);
    static void SetMtpFolders(const std::vector<std::string>& folders);
    static void AddMtpFolder(const std::string& path);
    static void RemoveMtpFolder(const std::string& path);
    static void SetFtpEnable(bool enable);
    static void SetWebBackground(bool enable);
    static void SetFtpAnon(bool enable);
    static void SetFtpShowSaves(bool enable);
    static void SetWebShowSaves(bool enable);
    static void SetFtpUser(std::string value);
    static void SetFtpPass(std::string value);
    static void SetFtpPort(long port);
    static void SetNxlinkEnable(bool enable);
    static void SetNtpEnable(bool enable);
    static void SetHddEnable(bool enable);
    static void SetWriteProtect(bool enable);
    static void SetWebdavUrl(std::string value);
    static void SetLogEnable(bool enable);
    static void SetScriptInput(bool enable);
    static void SetAutoUpdateEnable(bool enable);
    static void SetReplaceHbmenuEnable(bool enable);
    static void SetInstallLocation(long location);
    static void SetInstallReserveMb(long reserve_mb);
    static void SetInstallReserveSdMb(long reserve_mb);
    static void SetAnimatedWavesEnable(bool enable);
    static void SetAnimatedBackgroundEnable(bool enable);
    static void SetSwitch2Cursor(bool enable);
    static void Set12HourTimeEnable(bool enable);
    static void SetLanguage(const std::string& code, bool prompt_restart = true);
    static void SetTextScrollSpeed(long index);
    static void SetProgressActive(bool active);

    static auto Install(OwoConfig& config) -> Result;
    static auto Install(ui::ProgressBox* pbox, OwoConfig& config) -> Result;

    static void PlaySoundEffect(SoundEffect effect);

    static void DisplayInstallOptions(bool left_side = true);
    static void DisplayForwarderOptions(bool left_side = true);
    static void DisplayDumpOptions(bool left_side = true);

    void Draw();
    // per frame timing summary + stall reporting into the log.
    void LogFrame(double delta_ms);
    void Update();
    void Poll();

    auto LoadElementImage(std::string_view value) -> ElementEntry;
    auto LoadElementColour(std::string_view value) -> ElementEntry;
    auto LoadElement(std::string_view data, ElementType type) -> ElementEntry;

    void LoadTheme(const ThemeMeta& meta);
    void CloseTheme();
    void ScanThemes(const std::string& path);
    void ScanThemeEntries();
    void InitDefaultImage();

    // helper that converts 1.2.3 to a u32 used for comparisons.
    static auto GetVersionFromString(const char* str) -> u32;
    static auto IsVersionNewer(const char* current, const char* new_version) -> u32;

    static auto IsApplication() -> bool {
        const auto type = appletGetAppletType();
        return type == AppletType_Application || type == AppletType_SystemApplication;
    }

    static auto IsApplet() -> bool {
        return !IsApplication();
    }

    static void ShowTitleModeHelp(const std::string& feature = {});

    // the panel is an OLED: the "Screen type" setting (0 auto, 1 OLED, 2 LCD; an aftermarket panel is not seen by the Hub),
    // on Auto the hardware type (Aula)
    static auto IsOledModel() -> bool;
    static auto GetScreenType() -> long;
    static void SetScreenType(long type);
#ifdef __SWITCH2__ // no emuMMC on Switch 2: constants, so the code behind these questions is not built in
    static constexpr auto IsEmummc() -> bool { return false; }
    static constexpr auto HasEmummc() -> bool { return false; }
    static constexpr auto IsParitionBaseEmummc() -> bool { return false; }
    static constexpr auto IsFileBaseEmummc() -> bool { return false; }
    static auto GetEmummcNintendoPath() -> std::string { return {}; }
#else
    static auto IsEmummc() -> bool;
    static auto HasEmummc() -> bool;
    static auto IsParitionBaseEmummc() -> bool;
    static auto IsFileBaseEmummc() -> bool;
    // absolute sd path of the nand folder of the booted emummc, empty if not emummc.
    static auto GetEmummcNintendoPath() -> std::string;
#endif

    static void SetAutoSleepDisabled(bool enable) {
        static Mutex mutex{};
        static int ref_count{};
        static bool media_playback_active{};

        mutexLock(&mutex);
        ON_SCOPE_EXIT(mutexUnlock(&mutex));

        if (enable) {
            if (ref_count++ != 0) {
                return;
            }

            const auto set_rc = appletSetAutoSleepDisabled(true);
            bool disabled{};
            const auto check_rc = appletIsAutoSleepDisabled(&disabled);
            if (R_SUCCEEDED(set_rc) && R_SUCCEEDED(check_rc) && disabled) {
                log_write("[power] auto sleep disabled and verified\n");
            } else {
                log_write("[power] auto sleep set failed (set=0x%X check=0x%X value=%u)\n",
                    set_rc, check_rc, disabled);
            }

            const auto media_rc = appletSetMediaPlaybackState(true);
            media_playback_active = R_SUCCEEDED(media_rc);
            if (!media_playback_active) {
                log_write("[power] appletSetMediaPlaybackState(true) failed: 0x%X\n", media_rc);
            }
        } else {
            if (!ref_count || --ref_count != 0) {
                return;
            }

            const auto set_rc = appletSetAutoSleepDisabled(false);
            if (R_FAILED(set_rc)) {
                log_write("[power] failed to restore auto sleep: 0x%X\n", set_rc);
            }
            if (media_playback_active) {
                const auto media_rc = appletSetMediaPlaybackState(false);
                if (R_FAILED(media_rc)) {
                    log_write("[power] failed to release media playback state: 0x%X\n", media_rc);
                }
                media_playback_active = false;
            }
        }
    }

    static void SetBoostMode(bool enable, bool force = false) {
#ifdef __SWITCH2__
        // Switch 2: CPU boost is not researched there and "Normal" (cmd 66) keeps the request alive.
        (void)enable; (void)force;
        return;
#endif
        static Mutex mutex{};
        static int ref_count{};

        mutexLock(&mutex);
        ON_SCOPE_EXIT(mutexUnlock(&mutex));

        if (enable) {
            ref_count++;
            appletSetCpuBoostMode(ApmCpuBoostMode_FastLoad);
        } else {
            if (ref_count) {
                ref_count--;
            }
        }

        if (!ref_count || force) {
            ref_count = 0;
            appletSetCpuBoostMode(ApmCpuBoostMode_Normal);
        }
    }

    static auto GetAccountList() -> std::vector<AccountProfileBase>;

    static inline const auto CONFIG_PATH = paths::CONFIG.c_str();
    static inline const auto PLAYLOG_PATH = paths::PLAYLOG.c_str();
    static constexpr inline auto INI_SECTION = "config";
    static constexpr inline auto DEFAULT_THEME_PATH = "romfs:/themes/onyx_theme.ini";

    fs::FsPath m_app_path;
    u64 m_start_timestamp{};
    int m_default_image{};

    bool m_is_launched_via_sphaira_forwader{};

    NVGcontext* vg{};
    PadState m_pad{};
    TouchInfo m_touch_info{};
    Controller m_controller{};
    std::vector<ThemeMeta> m_theme_meta_entries;

    Vec2 m_scale{1, 1};

    std::vector<std::unique_ptr<ui::Widget>> m_widgets;
    ui::NotifMananger m_notif_manager{};
    std::unique_ptr<ui::ProgressBox> m_active_transfer_pbox{};
    Mutex m_install_session_mutex{};
    std::shared_ptr<ui::menu::dbi::InstallSession> m_active_install_session{};
    bool m_install_sessions_closed{false};

    AppletHookCookie m_appletHookCookie{};

    // usb plug watch: once a second, decide whether the cable is a flash drive
    // (usbhsfs mounted something) or a PC (LowPower VBUS, no mass-storage).
    // Flash: offer to open it in the file browser. PC: start MTP (the port
    // cannot be host and device at once). Auto-MTP is undone on unplug.
    void PollUsbStorage();
    void OfferOpenUsbDrive(std::string name, std::string mount, u32 flags);
    // MTP got the PC_INSTALL_MARKER file: offer to stop MTP and probe for the USB install app.
    static void OfferPcInstallSwitch();
    void CloseFileBrowsersOnUsbMount(const std::string& mount);
    void TryStartAutoMtp();
    void RestoreUsbAfterAutoMtp();
    void ApplyMtpEnable(bool enable, bool notify_conflict);
    TimeStamp m_usb_poll_ts{};
    std::vector<std::string> m_usb_mounts{};
    bool m_usb_poll_primed{};
    PsmChargerType m_usb_charger{PsmChargerType_Unconnected};
    bool m_usb_pending_mtp{};
    TimeStamp m_usb_pending_mtp_ts{};
    bool m_usb_auto_mtp{};
    bool m_usb_auto_mtp_restore_hdd{};

    Theme m_theme{};
    fs::FsPath theme_path{};
    s64 m_theme_index{};

    AmsEmummcPaths m_emummc_paths{};
    bool m_is_emummc{false};
    u32 m_emummc_type{0}; // 0 = None (SysNAND), 1 = Partition, 2 = File
    bool m_quit{};

    // network
    option::OptionBool m_nxlink_enabled{INI_SECTION, "nxlink_enabled", true};
    option::OptionBool m_ntp_enabled{INI_SECTION, "ntp_enabled", true};
    option::OptionBool m_mtp_enabled{INI_SECTION, "mtp_enabled", true};
    // PC plugged in: ask for a USB install app before MTP takes the port.
    option::OptionBool m_usb_install_on_connect{INI_SECTION, "usb_install_on_connect", true};
    option::OptionBool m_mtp_show_sd{INI_SECTION, "mtp_show_sd", true};
    option::OptionBool m_mtp_show_install{INI_SECTION, "mtp_show_install", true};
    option::OptionBool m_mtp_install_in_games{INI_SECTION, "mtp_install_in_games", false};
    option::OptionBool m_mtp_show_saves{INI_SECTION, "mtp_show_saves", true};
    option::OptionBool m_mtp_show_raw_saves{INI_SECTION, "mtp_show_raw_saves", false};
    option::OptionBool m_mtp_show_raw_system_saves{INI_SECTION, "mtp_show_raw_system_saves", false};
    option::OptionBool m_mtp_show_games{INI_SECTION, "mtp_show_games", true};
    option::OptionLong m_mtp_games_layout{INI_SECTION, "mtp_games_layout", 2};
    option::OptionString m_mtp_name_sd{INI_SECTION, "mtp_name_sd", ""};
    option::OptionString m_mtp_name_install{INI_SECTION, "mtp_name_install", ""};
    // extra MTP storage folders, '|'-separated absolute paths ('|' is illegal in FAT names).
    option::OptionString m_mtp_folders{INI_SECTION, "mtp_folders", ""};
    option::OptionBool m_ftp_enabled{INI_SECTION, "ftp_enabled", true};
    option::OptionBool m_web_background{INI_SECTION, "web_background", false};
    option::OptionBool m_ftp_anon{INI_SECTION, "ftp_anon", true};
    // a writable "saves" folder over the network; off by default (FTP is anonymous by default).
    option::OptionBool m_ftp_show_saves{INI_SECTION, "ftp_show_saves", false};
    option::OptionBool m_web_show_saves{INI_SECTION, "web_show_saves", false};
    option::OptionString m_ftp_user{INI_SECTION, "ftp_user", ""};
    option::OptionString m_ftp_pass{INI_SECTION, "ftp_pass", ""};
    option::OptionLong m_ftp_port{INI_SECTION, "ftp_port", 5000};
    option::OptionBool m_hdd_enabled{INI_SECTION, "hdd_enabled", true};
    option::OptionBool m_hdd_write_protect{INI_SECTION, "hdd_write_protect", false};
    option::OptionString m_webdav_url{INI_SECTION, "webdav_url", ""};

    option::OptionBool m_log_enabled{INI_SECTION, "log_enabled", true}; // on while in development; the owner turns it off for the release
    // debug: button presses from /config/kefir/demo/input.txt (demo_cmd.hpp), for tests over MTP.
    option::OptionBool m_script_input{INI_SECTION, "script_input", false};
    option::OptionLong m_auto_update{INI_SECTION, "auto_update", 1}; // Silent; 0=Off, 2=Ask; old 3 (On demand) maps to Silent
    option::OptionString m_auto_update_skip{INI_SECTION, "auto_update_skip", ""};
    option::OptionBool m_account_link_prompt_skip{INI_SECTION, "account_link_prompt_skip", false};
    option::OptionBool m_replace_hbmenu{INI_SECTION, "replace_hbmenu", false};
    option::OptionString m_theme_path{INI_SECTION, "theme", DEFAULT_THEME_PATH};
    option::OptionBool m_animated_waves{INI_SECTION, "animated_waves", true};
    option::OptionBool m_animated_background{INI_SECTION, "animated_background", true};
    option::OptionBool m_switch2_cursor{INI_SECTION, "switch2_cursor", false};
    option::OptionString m_wave_color_dark{INI_SECTION, "wave_color_dark", ""};
    option::OptionString m_wave_color_light{INI_SECTION, "wave_color_light", ""};
    option::OptionBool m_12hour_time{INI_SECTION, "12hour_time", false};
    option::OptionString m_language{INI_SECTION, "language", ""};
    bool m_language_chosen{false};
    option::OptionString m_left_menu{INI_SECTION, "left_side_menu", "FileBrowser"};
    option::OptionString m_right_menu{INI_SECTION, "right_side_menu", "Appstore"};
    option::OptionBool m_progress_boost_mode{INI_SECTION, "progress_boost_mode", true};
    option::OptionBool m_god_mode{INI_SECTION, "god_mode", false};

    // what Minus does while the install queue runs, and how the screensaver
    // page it can raise is laid out.
    option::OptionLong m_blank_mode{INI_SECTION, "blank_mode", (long)ui::BlankMode::Screensaver};
    option::OptionLong m_blank_brightness{INI_SECTION, "blank_brightness", 10}; // percent
    option::OptionLong m_blank_timeout{INI_SECTION, "blank_timeout", 0}; // seconds (0 = off)
    option::OptionLong m_idle_saver_timeout{INI_SECTION, "idle_saver_timeout", 180}; // seconds (0 = off)
    option::OptionBool m_saver_oled{INI_SECTION, "saver_oled", true};
    option::OptionLong m_screen_type{INI_SECTION, "screen_type", 0};
    option::OptionLong m_saver_fields{INI_SECTION, "saver_fields", ui::SaverField_ALL};

    // install options
    option::OptionBool m_install_ban_warning{INI_SECTION, "install_ban_warning", true};
    option::OptionLong m_install_location{INI_SECTION, "install_location", 4};
    // forwarder npdm address space: 0 = auto, 1 = 36-bit, 2 = 39-bit. see owo.cpp.
    option::OptionLong m_forwarder_address_space{INI_SECTION, "forwarder_address_space", 0};
    option::OptionBool m_forwarder_profile_select{INI_SECTION, "forwarder_profile_select", false};
    option::OptionBool m_forwarder_screenshot{INI_SECTION, "forwarder_screenshot", true};
    option::OptionBool m_forwarder_video_capture{INI_SECTION, "forwarder_video_capture", true};
    // svcDebug kac bit: 0 = auto (follow the ams version), 1 = on, 2 = off.
    option::OptionLong m_forwarder_svc_debug{INI_SECTION, "forwarder_svc_debug", 0};
    // forwarder cpu cores: 3 = 3 cores (default), 4 = 4 cores.
    option::OptionLong m_forwarder_cpu_cores{INI_SECTION, "forwarder_cpu_cores", 3};
    // when set, forwarder creation opens the editor instead of using the defaults above.
    option::OptionBool m_forwarder_ask{INI_SECTION, "forwarder_ask", false};
    // free space kept back on each target; NAND and SD are set separately.
    option::OptionLong m_install_reserve_mb{INI_SECTION, "install_reserve_mb", 500};
    option::OptionLong m_install_reserve_sd_mb{INI_SECTION, "install_reserve_sd_mb", 500};
    option::OptionBool m_allow_downgrade{INI_SECTION, "allow_downgrade", false};
    option::OptionLong m_skip_if_already_installed{INI_SECTION, "skip_if_already_installed", 1};
    option::OptionBool m_save_settings_globally{INI_SECTION, "save_settings_globally", true};
    // Saves menu defaults. Same [saves] keys the save menu used to own, so
    // existing configs keep their values.
    option::OptionBool m_save_show_installed{"saves", "show_installed", true};
    option::OptionBool m_save_show_deleted{"saves", "show_deleted", true};
    option::OptionBool m_save_show_backups{"saves", "show_backups", false};
    option::OptionBool m_save_auto_backup_on_restore{"saves", "auto_backup_on_restore", true};
    option::OptionBool m_save_compress_backup{"saves", "compress_save_backup", true};
    option::OptionBool m_save_autosync{"saves", "save_autosync", true};
    option::OptionBool m_save_restore_include_remote{"saves", "restore_include_remote", false};
    option::OptionString m_save_default_location{"saves", "default_backup_location", ""};
    option::OptionBool m_ticket_only{INI_SECTION, "ticket_only", false};
    option::OptionBool m_skip_base{INI_SECTION, "skip_base", false};
    option::OptionBool m_skip_patch{INI_SECTION, "skip_patch", false};
    option::OptionBool m_skip_addon{INI_SECTION, "skip_addon", false};
    option::OptionBool m_skip_data_patch{INI_SECTION, "skip_data_patch", false};
    option::OptionBool m_skip_ticket{INI_SECTION, "skip_ticket", false};
    option::OptionBool m_skip_nca_hash_verify{INI_SECTION, "skip_nca_hash_verify", true};
    option::OptionBool m_skip_rsa_header_fixed_key_verify{INI_SECTION, "skip_rsa_header_fixed_key_verify", true};
    option::OptionBool m_skip_rsa_npdm_fixed_key_verify{INI_SECTION, "skip_rsa_npdm_fixed_key_verify", true};
    option::OptionBool m_ignore_distribution_bit{INI_SECTION, "ignore_distribution_bit", false};
    option::OptionBool m_convert_to_common_ticket{INI_SECTION, "convert_to_common_ticket", true};
    option::OptionBool m_convert_to_standard_crypto{INI_SECTION, "convert_to_standard_crypto", false};
    option::OptionBool m_lower_master_key{INI_SECTION, "lower_master_key", false};
    option::OptionBool m_lower_system_version{INI_SECTION, "lower_system_version", true};

    // dump options
    option::OptionBool m_dump_app_folder{"dump", "app_folder", true};
    option::OptionBool m_dump_append_folder_with_xci{"dump", "append_folder_with_xci", true};
    option::OptionBool m_dump_trim_xci{"dump", "trim_xci", false};
    option::OptionBool m_dump_label_trim_xci{"dump", "label_trim_xci", false};
    option::OptionBool m_dump_usb_transfer_stream{"dump", "usb_transfer_stream", true, false};
    option::OptionBool m_dump_convert_to_common_ticket{"dump", "convert_to_common_ticket", true};

    // todo: move this into it's own menu
    option::OptionLong m_text_scroll_speed{"accessibility", "text_scroll_speed", 1}; // normal

#ifdef USE_NVJPG
    nj::Decoder m_decoder;
#endif

    double m_delta_time{};

    // frame accounting, see App::LogFrame().
    double m_frame_accum_ms{};
    double m_frame_worst_ms{};
    u32 m_frame_count{};
    // time Draw() spent blocked in acquireImage, ie waiting on the display
    // rather than doing work. Without it every frame reads as one vsync period
    // and there is no telling headroom from a cpu bound frame.
    double m_frame_wait_accum_ms{};

private: // from nanovg decko3d example by adubbz
    // triple buffered: with two, acquireImage blocks at the top of Draw() until
    // the display releases the other buffer, so the cpu can never run ahead and
    // a frame that overruns by a hair costs a whole vsync period. The third
    // image is ~8MB at 1080p, which applet mode can spare.
    static constexpr unsigned NumFramebuffers = 3;
    static constexpr unsigned StaticCmdSize = 0x1000;
    unsigned s_width{1280};
    unsigned s_height{720};
#ifdef __SWITCH2__
    // Switch 2: GLES3 through OunceVK's EGL on the default NWindow; app_gles.cpp.
    EGLDisplay egl_display{EGL_NO_DISPLAY};
    EGLContext egl_context{EGL_NO_CONTEXT};
    EGLSurface egl_surface{EGL_NO_SURFACE};
    void GlesInit();
    void GlesBeginFrame();
    void GlesEndFrame();
    void GlesExit();
#else
    dk::UniqueDevice device;
    dk::UniqueQueue queue;
    std::optional<CMemPool> pool_images;
    std::optional<CMemPool> pool_code;
    std::optional<CMemPool> pool_data;
    dk::UniqueCmdBuf cmdbuf;
    CMemPool::Handle depthBuffer_mem;
    CMemPool::Handle framebuffers_mem[NumFramebuffers];
    dk::Image depthBuffer;
    dk::Image* m_frame{}; // the framebuffer of the current Draw
    dk::Image framebuffers[NumFramebuffers];
    DkCmdList framebuffer_cmdlists[NumFramebuffers];
    dk::UniqueSwapchain swapchain;
    DkCmdList render_cmdlist;
    std::optional<nvg::DkRenderer> renderer;
#endif
    void createFramebufferResources();
    void destroyFramebufferResources();
    void recordStaticCommands();
};

// MTP, FTP or HTTP moved file data or changed a file: an atomic store, safe per packet on any thread.
void NoteFileActivity();
// main loop: auto sleep stays off while file activity was seen in the last minute, whatever the system setting.
void TickFileActivityAwake();

} // namespace sphaira
