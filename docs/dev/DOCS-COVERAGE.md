# User docs coverage

Map of user-visible features to the page in `docs/site/en/` that documents them. It was built from the code
in October 2026 (agents read `sphaira/source/ui/menus/*` and the `"..."_i18n` strings).
Status values: **doc** = documented, **partial** = documented with gaps (see TODO(verify) in the page),
**none** = not documented, with the reason.
When a feature ships or changes, update its row and its page (skill `.agents/skills/update-docs/SKILL.md`).

## Features under review
The owner may remove these. Keep them documented as they are, but do not expand them or build other pages
around them. When a decision is made, follow the skill: "removed" or drop it from this list.

| Feature | Pages and places that mention it | Since |
|---|---|---|
| Console Transfer (Tools hub tile, Install & Share entries, profile packs) | console-transfer, index (Tools tile table), users (Manage Backups, receive), saves (Share Save Backups), video 07, site /usage, /hbl | 2026-10-02 |

## Settings, troubleshooting
| Feature | UI | Code | Page | Status |
|---|---|---|---|---|
| Settings navigation, entry points | Tools → Settings | settings_menu.cpp, tools_menu.cpp:202 | settings | doc |
| Auto-update (when, update now, skipped version) | About Hub → Auto-update | settings_categories_items.cpp | settings#update-kefir-hub | partial: check timing |
| L button on the main screen (picker of Tools menus and Install & Share actions) | General → L button on the main screen | l_button.cpp, l_button_targets.hpp, main_menu.cpp AddOnLRPress | settings#l-button | draft (v0.14.407) |
| Language, 12h time, clock sync, first-run hints; restart/exit, logging | General; About Hub (→ For developers) | app_settings.cpp, app_network_settings.cpp, log.cpp | settings#general, settings#about-hub | doc |
| About box | About Hub → About | about_box.cpp | settings#update-kefir-hub | doc |
| Homebrew search paths, replace hbmenu on exit | Homebrew | settings_categories_items.cpp, app_settings.cpp:362 | settings#homebrew | doc |
| Forwarder defaults | Homebrew → Forwarders | settings_categories_items.cpp | settings#forwarder-defaults | doc |
| Saves options (folders Auto backup, Server copies, What to show, Backup folders) | Saves | settings_category_saves.cpp | settings#saves → saves | doc (names + link) |
| Theme, waves, cursor, scroll speed | Appearance | settings_categories.cpp | settings#appearance → themes | doc |
| FTP, Web server, MTP folders (server lamp), PC Install on connect, Nxlink | PC access | settings_category_access.cpp | settings#network → sharing | doc (link) |
| Network locations, USB storage read-only | Sources | settings_sources.cpp | settings#sources | partial: remount behaviour |
| Install options, reserve space | Games (Switch 1) | settings_category_games.cpp | settings#install → install/index | doc (names + link) |
| Screensaver; screen during long work | Appearance → Screensaver / Screen during long work | settings_category_screen.cpp | settings#screen-off-during-installs | doc |
| Dump options | Games → Dump | settings_category_games.cpp | settings#dump | doc |
| Config location, legacy migration, reset | — | app_paths.hpp, app_startup.cpp:265, app.cpp:333 | settings#where-settings-are-stored | doc |
| errors.txt, log, crash reports | — | log.cpp, dbi_draw_transfer.cpp:391 | troubleshooting | partial: crash report coverage |
| Frozen UI during transfer | — | progress_box.cpp:29 | troubleshooting | doc |
| Common error strings | various | — | troubleshooting#common-problems | doc |
| Bug reporting | header, About | menu_base_draw.cpp:439 | troubleshooting#report-a-bug | doc |
| Error report from an error box | error box, Settings | report.cpp, error_box.cpp | troubleshooting#send-an-error-report, settings | draft (shots pending; relay not deployed) |

## Users, console transfer
| Feature | UI | Code | Page | Status |
|---|---|---|---|---|
| Profile list and link status | Tools → Tools → Users | users_menu.cpp | users#the-profile-list | doc (official and donor links look the same in the UI) |
| Create, rename, avatar, delete | Users options | users/users_profile*.cpp | users | doc; rename: max length unclear |
| Per-profile backup/restore, user backup library | **unreachable** | users_profile.cpp:78, users_restore*.cpp, users_manage*.cpp | — | none: no menu reaches it (dead code) |
| Link / unlink Nintendo Account (donor) | Users options | account/account_link_*.cpp | users#link-profiles-to-a-nintendo-account-offline | partial: online/eShop risk |
| Startup link reminder | launch | main_menu.cpp:51 | users#the-link-reminder-at-startup | partial (draft) |
| OpenPak account (sign-up QR, Sign in, switch-on) | Kefir Settings → OpenPak → OpenPak account | openpak_link_box.cpp | kefir-settings#openpak | partial: [USER] console check |
| Profiles and play hours backup/restore (TegraExplorer) | Users → CONSOLE MOVE | users/users_nand*.cpp, account/nand_transfer*.cpp | users#back-up, users#restore | doc; unfinished dump choices documented; users-unfinished-dump: [USER] Switch shot pending |
| Manage backups, receive from another console | Users → Manage Backups | users_nand_library*.cpp, install_share.cpp:374 | users#manage-backups, console-transfer | doc |
| Undo profile restore | hekate → TegraExplorer | account_restore.cpp | console-transfer#undo-a-profiles-restore | doc |
| Console Transfer server and shares | Tools → Console Transfer | install_share.cpp:57-238 | console-transfer | doc |
| Share Save Backups | Console Transfer | save/save_paths.cpp:357 | console-transfer#move-save-backups | partial: receiving via HTTP location |
| Share User Backups | Console Transfer | install_share.cpp:362 | console-transfer#what-you-can-move | partial: nothing restores them |

## Install
| Feature | UI | Code | Page | Status |
|---|---|---|---|---|
| Install enable switch (Enable sysMMC/emuMMC) | Settings → Install | — | — | removed in v0.14.090 |
| Ban warning on sysMMC (before each install, Don't show again) | Settings → Games → Space, speed and queue; sidebar Menu (Y) → Advanced → Install options | app_settings.cpp (ConfirmInstall), app_display_options.cpp | install/index#ban-warning | doc (TODO verify: network share installs) |
| Methods, formats, Applet Mode NSZ limit | — | filebrowser_assoc.hpp:43, yati.cpp:403 | install/index#methods, #formats | doc |
| Install location (5 modes), auto balancing, reserve space, per-package target | Settings → Games; queue options | install_plan.hpp, dbi_menu_options.cpp | install/index#location | doc |
| Install options (folders) | Settings → Games | settings_category_games.cpp | install/index#install-options | doc |
| Automatic launch-required version reset after game updates | All installation sources | yati.cpp, yati_metadata.cpp | install/index#problems | draft; HOME launch and downgrade checks pending on Switch |
| Keys check at start + "Dump the keys now?" (hekate autokeys runs Lockpick_RCM), result on the next start, MTP Games readme note | Hub start; after a failed install or dump | keys_dump.cpp, app_startup.cpp, title_nsp.cpp, haze_game_proxy_catalog.cpp, yati.cpp | install/index#problems (draft, shot install-keys-dump [USER]) | draft (v0.14.369, start-up check v0.14.399); switch pending |
| Install one/several files, all from folder (packages, ports, mods, saves) | File Browser | filebrowser_view.cpp, filebrowser_recursive_install.cpp | install/sd-card | doc |
| Install queue: review, buttons, progress, skip, cancel, summary, errors.txt | Install queue | dbi_*.cpp | install/sd-card#queue | doc |
| Minimize to badge | R3 | app_frame.cpp:169-230 | install/sd-card#minimize | R3 from any menu since v0.13.962 (was L3); Package target moved to L3 |
| Screen off during install | − | dbi_menu_options.cpp:249-334, screensaver.cpp | install/sd-card#screen-off | doc |
| PC Install (USB): DBI Backend/Qt, ns-usbloader, Fluffy; live queue both ways, queue plan to the PC, sort keys | Tools + → PC Install (USB) | dbi_usb.cpp, dbi_plan.cpp, yati/source/usb_dbi.cpp (QueuePlan) | install/usb#live-queue | draft (v0.14.026); backend version for live queue still open |
| PC Install on connect (USB probe before auto MTP) | cable plug-in, Settings → PC access | usb_install_probe.cpp, app_usb.cpp | install/usb#auto-open, settings | draft (v0.14.023) |
| MTP install: auto start, storages, progress, cancel, .nro → /switch | PC Explorer | app_usb.cpp, install_stream*.cpp, haze_helper.cpp | install/mtp | partial: Windows-side behaviour |
| Dump game card to NSP | Games → Dump | game_menu.cpp:217-244 | install/gamecard#dump | partial: card-only content |
| Game card install / XCI dump menu | **unreachable** | gc_menu.cpp, gc_menu_ops.cpp | install/gamecard | none: no entry point (says "not available") |

## Games, saves, cheats
| Feature | UI | Code | Page | Status |
|---|---|---|---|---|
| Games list, badges, launch, random | Game Tools → Games | game_menu.cpp | games#read-the-list, #launch-a-game | doc |
| Nextendo Online badge (player count) | Game Tools → Games | game_internal.cpp, nextendo_refresh.cpp | — | removed in v0.14.574 |
| Game details (Content/Tickets/Saves tabs, component actions) | A on game | game_details*.cpp | games#see-a-games-details | doc |
| Move NAND↔SD | + / Details + → Game actions | title_move.cpp, game_details_ops.cpp | games#move-a-game-between-nand-and-microsd | doc |
| Dump NSP, dump locations, dump options | + → Dump | game_ops.cpp, dumper.cpp | games#export-a-game-as-nsp-dump, #dump-options | doc |
| Create repack | Details + → Game actions → Tools | game_details_ops.cpp:190 | games#create-one-merged-nsp-repack | doc |
| Delete game (keeps saves) | + → Delete | game_internal.cpp:458 | games#delete-a-game | doc |
| Mods folder | details / + | game_details_ops.cpp:167 | games#mods-folder | doc |
| Edit name, publisher, version, icon (+ restore) | Games + / details + / tap icon | game_edit.cpp, control_patch.cpp | games#edit-a-games-name-and-icon (draft, shot games-edit-name-icon) | draft (v0.14.424); switch pending |
| Delete the /switch Hub copy when running as hbmenu | Hub start | homebrew_ops.cpp (OfferDeleteHubNro) | index#make-kefir-hub-open-instead-of-the-homebrew-menu (draft) | draft (v0.14.425); switch pending |
| Pack mods into romfs.bin | details / + ; file browser /atmosphere/contents / + | romfs_pack.cpp, filebrowser_romfs_pack.cpp | games#mods-folder, file-browser | draft |
| Save slots: create, increase size, info | Details → Saves | game_save_manager.cpp | games#manage-save-slots | doc |
| Sort, search, filters, options | + | game_menu.cpp, game_scan.cpp | games#sort-search-and-filter, #options | doc |
| Saves tabs, filters, per-game view, save-type badges | Game Tools → Saves | save_menu*.cpp | saves#find-your-way-around | doc |
| Backup (options, if newer, R3 badge), storage paths | A | save_backup_pub.cpp, save_paths.cpp | saves#back-up-a-save | doc |
| Required versions reset after a system software update | on Hub start | game_actions.cpp | games | draft |
| DBI/JKSV/Checkpoint backups, search paths | Backups tab | save_menu_catalog.cpp | saves#backups-made-by-other-apps | doc |
| Restore (game bundles, source picker, slot target, new slot, batch) | A → Restore | save_restore_route.cpp, save_slot_backend.cpp | saves#restore-a-save | doc |
| Undo restore (recovery.zip) | — | save_restore_zip.cpp | saves#undo-a-restore | partial: instructed flow is broken |
| Delete save / backups | A → Delete | save_deletion.cpp | saves#delete-a-save-from-the-console | doc |
| WebDAV sync | + → Sync with remote | save_remote_sync.cpp | saves#sync-backups-with-webdav | doc |
| Restore save from file browser | File browser + | filebrowser_options.cpp:185 | — | none: broken for .zip |
| SaveHubMenu | **unreachable** | save_hub_menu.cpp | — | none: dead code |
| Cheat packs, exact cheats, import, view, Fix BID, delete, cache | Game Tools → Cheats | cheats/*.cpp | cheats | doc |
| In-game cheat toggling | overlay | — | cheats#how-cheats-work | partial: which overlay |
| Emulators: folders of the systems, covers of the games, collections (v0.14.912) | Game Tools → Emulators | emulators_menu.cpp, emulators_games.cpp, rom_games.hpp | emulators | draft |
| Download BIOS for the installed emulators (RetroArch, Tico, Flycast, melonDS, DraStic, NetherSX2, DuckStation) | Game Tools → Emulators → + | bios_download.cpp, bios_plan.hpp | emulators | draft (v0.14.245) |
| 3DS (Toronja), GameCube, Wii and Wii U (Cachalote) games start from a file; the Hub downloads the program (v0.14.894) | File browser, Emulators → On the card | assets/romfs/assoc | emulators | draft |
| CheatSlips | **unreachable** | cheat_download_menu.cpp:84 | — | none: dead code |

## Updater, Kefir settings, system tools, themes, software
| Feature | UI | Code | Page | Status |
|---|---|---|---|---|
| Updater tabs (Kefir / Firmware / Apps), Kefir tab page, update Kefir, changelog | Tools → Updater | kefir_menu.cpp, kefir/kefir_changelog_page.cpp | updater#update-kefir | draft (v0.14.364): tabs, Kefir tab lines, touch scroll; partial: reboot behaviour |
| Updater Apps tab: update Kefir Hub, DBI, homebrew apps | Updater → Apps | kefir/kefir_apps.cpp | updater#update-apps | draft (v0.14.364); shot updater-apps pending |
| Kefir Updater tile: guide to Tools → Updater, then hidden; Options → Remove | Apps tab, Kefir Updater tile | first_run_hint.cpp, main_menu.cpp, homebrew_ops.cpp | updater, homebrew | draft (v0.14.403); switch: pending |
| Firmware download/install, manual from folder/zip | Updater → FIRMWARE | kefir_ops.cpp, kefir_firmware*.cpp | updater#update-the-firmware | doc |
| Manual firmware folder deletion: Keep/Delete, default Keep, B keeps source | Updater manual folder install success | kefir_ops.cpp | updater | doc; [USER] updater-firmware-folder-delete capture pending |
| Downgrade warning, downgrade fix modes, recovery | Updater | kefir_downgrade_box.cpp | updater#downgrade-the-firmware | partial: TegraExplorer step |
| Theme/translation cleanup after firmware | automatic | kefir_firmware_ops.cpp:94,496 | updater, themes#remove-a-theme | doc |
| Kefir Hub self-update | Settings → About Hub → Auto-update | auto_update.cpp | updater#update-kefir-hub | doc |
| Overclock, 40MB, USB 3.0, redirect saves, 8GB DRAM | Tools → Kefir Settings | settings_kefir.cpp, settings_tweaks.cpp | kefir-settings#settings | partial: defaults, 40MB meaning |
| Low-memory mod loading (Kefir with patch core 0039 only) and its result on the Mods tab | Tools → Kefir Settings; Game Details → Mods | settings_kefir.cpp, game_details_mods.cpp, mod_build_info.hpp | kefir-settings#settings, games#mods | draft (v0.14.586) |
| Several LayeredFS mods of a game on together (Kefir with patch core 0040 only), files overlap count | Game Details → Mods; Tools → Kefir Settings | mod_plan.hpp, mod_store.cpp, game_details_mods.cpp, game_mods_folder.cpp | games#mods, kefir-settings#settings | draft (v0.14.587) |
| Files several mods change: asked once after a change of the mods, then merged by itself (SARC archives, size tables) into `enabled_!merged`; row `Merged files of mods` switches it off and lists the files | Game Details → Mods | mod_merge*.hpp, mod_merge_store.cpp, game_details_mods.cpp | games#mods | draft (v0.14.589) |
| Translation with a passport (`translation.json`): one dialog with the game version check, one translation on, update from the catalog | File Browser → Install as mod; Game Details → Mods → Mod Actions → Check for a new version | mod_translation.hpp, mod_install_translation.cpp, mod_update.cpp | games#mods | draft (v0.14.948) |
| Game translations: installed games with a translation in the EmuRadar or SWUK catalog, page of the translation, install, update mark, request for an update (list: Ukrainian interface only) | Tools → Game Tools → Game translations; Switch 2: Tools tab | translations_menu.cpp, translation_page.cpp, mod_update.cpp, game_details_mods.cpp | games#mods | draft (v0.14.955), shots games-translations, games-translation-page, games-translation-other-version |
| Translate system interface | Kefir Settings | settings_translate*.cpp | kefir-settings#translate-the-system-interface | doc |
| OpenPak (emuMMC, sysNAND option in Semi-stock) | Kefir Settings > OpenPak | settings_openpak.cpp, openpak_apply.cpp | kefir-settings#openpak | doc (shot kefir-settings-openpak [USER]) |
| Check OpenPak (result list, error codes) | Kefir Settings > OpenPak > Check OpenPak | settings_openpak_check.cpp, openpak_check.cpp | kefir-settings#openpak | partial: draft text, no shot; [USER] console check |
| Module Manager | Tools → Tools | uninstaller_menu.cpp | system-tools#module-manager | doc |
| Fan curve | Tools → Tools | settings_fancurve*.cpp | system-tools#fan-curve | doc |
| Wi-Fi manager | Tools → Tools | wifi_menu.cpp, wifi_manager.cpp | system-tools#wi-fi | doc |
| Chromium NX launcher (experimental) | Tools → Tools | chromium_nx.cpp | system-tools#chromium | draft (v0.14.330) |
| Tools → Tools captions (Diagnostics / Settings / Maintenance) | Tools → Tools | tools_menu.cpp (SystemToolsMenu) | system-tools | draft (v0.14.018) |
| System information: grouped parameter → value tables, serial source | Tools → Tools → System information | system_info*.cpp, ui/menus/system_info_menu.cpp | system-tools#system-information | draft (v0.14.019) |
| Fill free SD space with zeros | Tools → Tools (Maintenance) | zero_fill.cpp, tools_menu.cpp | system-tools#fill-free-sd-space-with-zeros | doc |
| Fill free NAND space with zeros | Tools → Tools | — | — | removed in v0.14.018 |
| Remove parental controls | Tools → Tools (Maintenance) | parental_controls.cpp (Remove) | system-tools#parental-controls | draft (v0.14.404) |
| Manage parental controls (NS Parental Control download) | Tools → Tools (Maintenance) | parental_controls.cpp (OpenManager) | system-tools#parental-controls | draft (v0.14.404) |
| Clean system junk | Tools → Tools | system_cleanup.cpp | system-tools#clean-system-junk | doc |
| Game transfer between consoles: Send installed games / Receive games | Console Transfer | web_games.cpp, ui/menus/console_games_transfer.cpp | console-transfer#move-installed-games, #choose-the-parts-of-a-game, #saves-on-the-receiving-console | draft (v0.15.001) |
| Theme packs, favorites, Themezer, NXThemes Installer | Tools → Themes | settings_themes.cpp, themezer*.cpp | themes | doc |
| Theme creator | File Browser → + → Create Switch Theme | theme_creator.cpp | themes#make-a-theme-from-a-picture | doc |
| Remove system theme | Tools → Themes → Uninstall theme | settings_themes.cpp, theme_files.hpp | themes#remove-a-theme | draft (v0.14.840.6); switch: pending |
| Switch 2 build: what differs, install, game updates, dumps, games from files, mods | Switch 2: whole app | `__SWITCH2__` branches; tools_menu.cpp, sw2_dump.cpp, nup_launch.hpp, kaihen_update.cpp | switch-2 | draft; [USER] shots switch-2-tools, switch-2-updater, switch-2-games-from-files (Eden cannot run Switch 2); switch: pending |
| Switch 2 Updater: kaiHEN builds and own links, Apps tab | Switch 2: Tools → Updater | kefir/kefir_sw2.cpp, kaihen_update.cpp | updater | draft (v0.14.545); [USER] no shots, Eden cannot run Switch 2; switch: pending |
| Kefir Hub appearance | Settings → Appearance | app_theme.cpp | themes#change-the-look-of-kefir-hub | doc |
| App Store | Tools → Software | appstore*.cpp | software#homebrew-app-store | doc |
| DBI submenu (translations, reset config) | Software → DBI | settings_dbi.cpp | software#dbi | doc |
| Mod downloaders, Custom Link | Software | settings_software.cpp, ghdl_api.cpp | software#mod-downloaders, #download-from-a-link | doc |
| GitHub releases browser | **unreachable** | ghdl.cpp, kefir_links.cpp:205 | — | none: dead code |

## Basics, homebrew, file browser
| Feature | UI | Code | Page | Status |
|---|---|---|---|---|
| Launch (applet vs title mode), replace hbmenu, Title Mode forwarder | Homebrew Menu, Settings → Homebrew | app.cpp, install_share.cpp:112 | index#start-kefir-hub | partial: does Kefir ship Hub as hbmenu |
| First run (first-start page, language, account prompt), tabs, Tools grid | main | ui/first_start.cpp, app_settings.cpp, main_menu.cpp, tools_menu.cpp | index#first-start, #the-two-tabs | draft (v0.14.025) |
| Header, buttons, tabs, sidebars, dialogs, touch, keyboard + phone input | all | menu_base*.cpp, option_box.cpp, swkbd.cpp, remote_input.cpp | getting-started | doc |
| Language change | Settings → General | app_settings.cpp:481, i18n.cpp | getting-started#change-the-language | doc |
| Progress, minimize, screen off | transfers | progress_box*.cpp, app_frame.cpp | getting-started#long-tasks-and-background-tasks | doc |
| Homebrew list, launch, sort, star, select, delete, edit, forwarder, search paths | Homebrew tab | homebrew*.cpp, forwarder_editor.cpp | homebrew | doc |
| Homebrew virtual folders: new, copy/move/remove app, rename, icon, delete (v0.14.230) | Homebrew tab | homebrew_folders.cpp, homebrew_vfolders.hpp | homebrew#folders | draft |
| Sort by category: first tidy and its question, new apps, menu sort, switch (not released) | Homebrew tab, Options → VIEW | homebrew_autosort.cpp, homebrew_autosort.hpp | homebrew#sort-by-category | draft |
| Download tiles for NXLoad, TorrentShopNX, pipensx (not in the Kefir package) | Homebrew tab | homebrew_tiles.cpp, kefir_apps_state.hpp | homebrew#download-tiles | draft; switch pending |
| File Browser navigation, open by type, select, copy/move/delete/rename/create | File Browser | filebrowser/*.cpp | file-browser | doc |
| View options, split screen, sources, USB, MTP host, network locations | File Browser | filebrowser_sources.cpp, settings_sources.cpp | file-browser#switch-sources, #add-a-network-share | doc |
| List of sources on the left, copy/move to the other pane, Same folder (v0.14.773) | File Browser, L3 | filebrowser/sources_panel.cpp, filebrowser_ops_paste.cpp | file-browser#use-two-panes, #switch-sources | draft |
| Memory layout and 4 cores for 3DS and PS Vita emulators (v0.14.778) | Homebrew Menu, forwarder editor | launch32.cpp, owo.cpp | homebrew | draft |
| Error box: B and touch close it (v0.14.779) | any error | ui/error_box.cpp | troubleshooting | draft |
| ZIP browse/extract/compress, image viewer, text editor | File Browser | fs_zip.cpp, file_viewer*.cpp | file-browser | doc |
| Create folder with Title ID (installed / all games) | File Browser + > Advanced | filebrowser_title_folder.cpp | file-browser | draft |
| File associations, forwarder for .nro/ROM, folder picker | File Browser | filebrowser_assoc.cpp, filebrowser_forwarder.cpp | file-browser#open-a-file-in-another-app, #make-a-forwarder | doc |
| Own icon of a folder: picture, NRO, video frame, song cover, SteamGridDB (v0.14.914) | File Browser, Emulators, Homebrew → + → Change icon | ui/folder_icon.cpp, ui/icon_source.cpp, video_pick.cpp | file-browser#folder-icon, emulators, homebrew | draft |
| Pictures of video and music files, cover in the music player (v0.14.914) | File Browser | media_picture.cpp, music_menu.cpp | file-browser#open-a-file | draft |
| Icons of game files (v0.14.919) | File Browser, Choose a file | game_file.cpp, media_picture.cpp, ui/file_icon.cpp | file-browser#open-a-file | draft; switch: pending |
| One press starts a game file, NX2 Flow downloaded and prepared by the Hub (v0.14.919) | Switch 2: Games from files, File Browser | nup_games_launch.cpp, nup_games_modules.cpp, nx2_compat.hpp | switch-2#games-from-files | draft; switch: pending |
| The user's own folders of games, their page (add, change, remove; v0.14.920–921); the message when Switch 1 modules are missing | Switch 2: Games from files + → Game folders, File Browser + | nup_games_folders.cpp, filebrowser_options_advanced.cpp, nup_games_modules.cpp | switch-2#games-from-files | draft; switch: page verified |
| Image System memory / microSD sources | god mode | filebrowser_internal.hpp:17 | — | none: debug |
| File picker sub-dialog | icon/avatar pickers | file_picker*.cpp | — | none: covered by caller pages |

## Network install, sharing
| Feature | UI | Code | Page | Status |
|---|---|---|---|---|
| Install & Share panel, Web Server (QR, kefir.local, ports), applet-mode prompt | Tools → + | install_share.cpp, web.cpp | install/network#browser, sharing#web | doc |
| Web upload install, .nro to /switch | browser | web_upload_routes.cpp | install/network#browser | doc |
| Web file manager, album page, server stop rules | browser | web_file_routes.cpp, web_screenshots.cpp, web.cpp | sharing#web-page, #album, #web-stop | doc |
| FTP server + settings, FTP install, progress | Settings → PC access → FTP | ftpsrv_*.cpp | sharing#ftp, install/network#ftp | partial: top-level names, cancel on console |
| Ownfoil servers, catalog, title install | Install & Share / Software → Ownfoil | ownfoil*.cpp | install/network#ownfoil-add, #ownfoil-install | doc |
| Install from network shares | Settings → Sources, File Browser | settings_sources.cpp | install/network#network-share | partial (short, links out) |
| MTP start, drives, storages options | Install & Share, Settings | app_usb.cpp, haze_helper.cpp | sharing#mtp-start, #mtp-drives | doc |
| Single mounted folder (MTP/FTP/HTTP) | File Browser → + | filebrowser_share.cpp | sharing#mount | doc |
| NX-Link | Settings → PC access | nxlink.cpp | sharing#nxlink | doc |
