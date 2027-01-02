cmake_minimum_required(VERSION 3.13)

set(sphaira_VERSION 0.15.002)
# project(VERSION) normalizes numeric components; keep the release label's padding.
set(sphaira_RELEASE_LABEL "${sphaira_VERSION}")

project(sphaira
    VERSION ${sphaira_VERSION}
    LANGUAGES C CXX
)
set(sphaira_VERSION "${sphaira_RELEASE_LABEL}")

find_package(Git REQUIRED)


execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE GIT_COMMIT
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

execute_process(
    COMMAND "${GIT_EXECUTABLE}" symbolic-ref --short HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE GIT_BRANCH
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

execute_process(
    COMMAND "${GIT_EXECUTABLE}" status --porcelain
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE GIT_DIRTY
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

set(sphaira_VERSION_HASH "${sphaira_VERSION} [${GIT_COMMIT}]")

add_executable(sphaira
    source/ui/menus/appstore.cpp
    source/ui/menus/appstore/appstore_repo.cpp
    source/ui/menus/appstore/appstore_ops.cpp
    source/ui/menus/appstore/appstore_direct.cpp
    source/ui/menus/appstore/appstore_github.cpp
    source/ui/menus/appstore/appstore_entry_menu.cpp
    source/ui/menus/appstore/appstore_filter.cpp
    source/ui/menus/file_viewer.cpp
    source/ui/menus/file_viewer/file_viewer_internal.cpp
    source/ui/menus/file_viewer/file_viewer_text.cpp
    source/ui/menus/file_viewer/file_viewer_text_layout.cpp
    source/ui/menus/file_viewer/file_viewer_text_index.cpp
    source/ui/menus/file_viewer/file_viewer_text_search.cpp
    source/ui/menus/file_viewer/file_viewer_image.cpp
    source/ui/menus/filebrowser.cpp
    source/ui/menus/filebrowser/filebrowser_internal.cpp
    source/ui/menus/filebrowser/filebrowser_view.cpp
    source/ui/menus/filebrowser/filebrowser_view_draw.cpp
    source/ui/menus/filebrowser/filebrowser_scan.cpp
    source/ui/menus/filebrowser/filebrowser_metadata.cpp
    source/ui/menus/filebrowser/filebrowser_options.cpp
    source/ui/menus/filebrowser/filebrowser_options_advanced.cpp
    source/ui/menus/filebrowser/filebrowser_properties.cpp
    source/ftpsrv_time.cpp
    source/media_info.cpp
    source/ui/menus/filebrowser/filebrowser_share.cpp
    source/ui/menus/filebrowser/filebrowser_title_folder.cpp
    source/ui/menus/filebrowser/filebrowser_sources.cpp
    source/ui/menus/filebrowser/sources_panel.cpp
    source/ui/menus/filebrowser/filebrowser_assoc.cpp
    source/ui/menus/filebrowser/filebrowser_forwarder.cpp
    source/ui/menus/filebrowser/filebrowser_ops.cpp
    source/ui/menus/filebrowser/filebrowser_ops_archive.cpp
    source/ui/menus/filebrowser/filebrowser_ops_paste.cpp
    source/ui/menus/filebrowser/filebrowser_ops_extract.cpp
    source/ui/menus/filebrowser/filebrowser_recursive_install.cpp
    source/ui/menus/filebrowser/filebrowser_romfs_pack.cpp
    source/ui/menus/file_picker.cpp
    source/ui/menus/file_picker_draw.cpp
    source/ui/menus/homebrew.cpp
    source/ui/menus/homebrew_scan.cpp
    source/ui/menus/homebrew_ops.cpp
    source/ui/menus/homebrew_folders.cpp
    source/ui/menus/homebrew_autosort.cpp
    source/ui/menus/homebrew_flight.cpp
    source/ui/menus/homebrew_tiles.cpp
    source/ui/menus/homebrew_delete.cpp
    source/ui/menus/install_share.cpp
    source/ui/menus/console_finder.cpp
    source/ui/menus/console_games_transfer.cpp
    source/ui/menus/console_games_pick.cpp
    source/ui/menus/console_games_mods.cpp
    source/ui/menus/console_games_cable.cpp
    source/ui/menus/console_games_send_cable.cpp
    source/ui/menus/console_games_saves.cpp
    source/ui/menus/console_games_extras.cpp
    source/ui/menus/console_updates_transfer.cpp
    source/ui/menus/console_files_transfer.cpp
    source/ui/menus/console_files_cable.cpp
    source/ui/menus/ownfoil.cpp
    source/ui/menus/ownfoil_servers.cpp
    source/ui/menus/ownfoil_catalog.cpp
    source/ui/menus/ownfoil_screenshot_viewer.cpp
    source/ui/menus/ownfoil_title.cpp
    source/ui/menus/ownfoil_title_install.cpp
    source/ui/menus/ownfoil_title_draw.cpp

    source/ui/menus/kefir_menu.cpp
    source/ui/menus/kefir/kefir_downgrade_box.cpp
    source/ui/menus/kefir/kefir_links.cpp
    source/ui/menus/kefir/kefir_draw.cpp
    source/ui/menus/kefir/kefir_ops.cpp
    source/ui/menus/kefir/kefir_changelog.cpp
    source/ui/menus/kefir/kefir_changelog_page.cpp
    source/ui/menus/kefir/kefir_apps.cpp
    source/ui/menus/kefir/kefir_apps_options.cpp
    source/ui/menus/kefir/kefir_apps_icons.cpp
    source/ui/menus/kefir/kefir_apps_translations.cpp
    source/ui/menus/kefir/kefir_sync.cpp
    source/ui/menus/kefir/kefir_apps_auto.cpp
    source/ui/menus/kefir/kefir_changelog_parser.cpp
    source/ui/menus/kefir/kefir_firmware.cpp
    source/ui/menus/kefir/kefir_firmware_store.cpp
    source/ui/menus/kefir/kefir_fw_watch.cpp
    source/ui/menus/kefir/kefir_firmware_ops.cpp
    source/ui/menus/main_menu.cpp
    source/ui/menus/menu_base.cpp
    source/ui/menus/menu_base_draw.cpp
    source/ui/menus/menu_base_title.cpp

    source/ui/menus/settings_menu.cpp
    source/ui/menus/settings/settings_menu_draw.cpp
    source/ui/menus/settings/settings_internal.cpp
    source/ui/menus/settings/settings_categories.cpp
    source/ui/menus/settings/settings_categories_items.cpp
    source/ui/menus/settings/settings_category_access.cpp
    source/ui/menus/settings/settings_category_games.cpp
    source/ui/menus/settings/settings_category_saves.cpp
    source/ui/menus/settings/settings_category_screen.cpp
    source/ui/menus/settings/settings_software.cpp
    source/ui/menus/settings/settings_dbi.cpp
    source/ui/menus/settings/settings_kefir.cpp
    source/ui/menus/settings/settings_openpak.cpp
    source/ui/menus/settings/settings_openpak_check.cpp
    source/ui/menus/settings/settings_openpak_account.cpp
    source/ui/menus/settings/settings_openpak_accounts.cpp
    source/ui/menus/settings/settings_themes.cpp
    source/ui/menus/settings/settings_translate.cpp
    source/ui/menus/settings/settings_sources.cpp
    source/ui/menus/settings/settings_fs_utils.cpp
    source/ui/menus/settings/settings_translations.cpp
    source/ui/menus/settings/settings_tweaks.cpp
    source/ui/menus/settings/settings_fancurve.cpp
    source/ui/menus/settings/settings_fancurve_draw.cpp
    source/ui/menus/settings/settings_fancurve_ops.cpp
    source/ui/menus/save_menu.cpp
    source/ui/menus/save/save_hub_menu.cpp
    source/ui/menus/save/save_paths.cpp
    source/ui/menus/save/save_discovery.cpp
    source/ui/menus/save/save_metadata_decoders.cpp
    source/ui/menus/save/save_archive_metadata.cpp
    source/ui/menus/save/save_backup_inspection.cpp
    source/ui/menus/save/save_folder_discovery.cpp
    source/ui/menus/save/save_locations.cpp
    source/ui/menus/save/save_menu_detail.cpp
    source/ui/menus/save/save_menu_draw.cpp
    source/ui/menus/save/save_badges.cpp
    source/ui/menus/save/save_menu_filters.cpp
    source/ui/menus/save/save_menu_options.cpp
    source/ui/menus/save/save_menu_scan.cpp
    source/ui/menus/save/save_menu_target.cpp
    source/ui/menus/save/save_menu_catalog.cpp
    source/ui/menus/save/save_menu_actions.cpp
    source/ui/menus/save/save_game_group.cpp
    source/ui/menus/save/save_backup_pub.cpp
    source/ui/menus/save/save_backup_writer.cpp
    source/ui/menus/save/save_long_paths.cpp
    source/ui/menus/save/save_deletion.cpp
    source/ui/menus/save/save_auto_backup.cpp
    source/ui/menus/save/save_folder_restore.cpp
    source/ui/menus/save/save_menu_ops.cpp
    source/ui/menus/save/save_game_restore.cpp
    source/ui/menus/save/save_remote_sync.cpp
    source/ui/menus/save/save_restore_route.cpp
    source/ui/menus/save/save_received.cpp
    source/ui/menus/save/save_restore_zip.cpp
    source/ui/menus/save/save_slot_backend.cpp
    source/ui/menus/save/save_slot_admission.cpp
    source/ui/menus/themezer.cpp
    source/ui/menus/themezer/themezer_api.cpp
    source/ui/menus/themezer/themezer_ops.cpp
    source/ui/menus/themezer/themezer_dialogs.cpp
    source/ui/menus/theme_creator.cpp
    source/ui/menus/tools_menu.cpp
    source/ui/menus/games_saves_menu.cpp
    source/ui/menus/translations_menu.cpp
    source/ui/menus/translation_page.cpp
    source/ui/menus/translation_page_draw.cpp
    source/ui/menus/emulators_menu.cpp
    source/ui/menus/emulators_games.cpp
    source/ui/menus/emulators_covers.cpp
    source/ui/menus/l_button.cpp
    source/ui/menus/system_tools_menu.cpp
    source/ui/menus/trash_menu.cpp
    source/ui/menus/preview_pane.cpp
    source/ui/menus/system_info_menu.cpp
    source/ui/menus/wifi_menu.cpp
    source/wifi_manager.cpp
    source/ui/menus/uninstaller_menu.cpp
    source/ui/menus/uninstaller_ops.cpp
    source/ui/menus/users_menu.cpp
    source/ui/menus/users/users_internal.cpp
    source/ui/menus/users/users_openpak.cpp
    source/ui/menus/users/users_profile.cpp
    source/ui/menus/users/users_profile_dialogs.cpp
    source/ui/menus/users/users_manage.cpp
    source/ui/menus/users/users_manage_backups.cpp
    source/ui/menus/users/users_manage_ops.cpp
    source/ui/menus/users/users_restore.cpp
    source/ui/menus/users/users_restore_worker.cpp
    source/ui/menus/users/users_restore_library.cpp
    source/ui/menus/users/users_restore_remote.cpp
    source/ui/menus/users/users_restore_remote_parser.cpp
    source/ui/menus/users/users_nand.cpp
    source/ui/menus/users/users_nand_library.cpp
    source/ui/menus/users/users_nand_library_ops.cpp
    source/account/account_link.cpp
    source/account/account_link_users.cpp
    source/account/account_link_donor.cpp
    source/account/account_link_pkg.cpp
    source/account/account_user.cpp
    source/account/account_user_export.cpp
    source/account/account_user_packs.cpp
    source/account/account_playtime.cpp
    source/account/account_restore.cpp
    source/account/account_restore_safety.cpp
    source/account/nand_transfer.cpp
    source/account/nand_transfer_archive.cpp
    source/account/nand_transfer_users.cpp
    source/meminfo.cpp
    source/ui/menus/cheats_menu.cpp
    source/ui/menus/cheats/cheats_game_scanner.cpp
    source/ui/menus/cheats/cheats_ops.cpp
    source/ui/menus/cheats/cheats_gfx_pack.cpp
    source/ui/menus/cheats/cheats_dmnt.cpp
    source/ui/menus/cheats/cheats_lookup.cpp
    source/ui/menus/cheats/cheats_db.cpp
    source/ui/menus/cheats/cheat_files_menu.cpp
    source/ui/menus/cheats/cheat_content_menu.cpp
    source/ui/menus/cheats/cheat_game_select_menu.cpp
    source/ui/menus/cheats/cheat_game_select_scan.cpp
    source/ui/menus/cheats/cheat_download_menu.cpp
    source/ui/menus/cheats/cheat_download_parsers.cpp
    source/ui/menus/cheats/cheat_download_net.cpp
    source/ui/menus/cheats/cheat_download_writer.cpp
    source/ui/menus/ghdl.cpp
    source/ui/menus/ghdl_api.cpp
    source/ui/menus/dbi_menu.cpp
    source/ui/menus/dbi/dbi_menu_options.cpp
    source/ui/menus/dbi/dbi_internal.cpp
    source/ui/menus/dbi/dbi_draw.cpp
    source/ui/menus/dbi/dbi_draw_transfer.cpp
    source/ui/menus/dbi/dbi_usb.cpp
    source/ui/menus/dbi/dbi_local.cpp
    source/ui/menus/dbi/dbi_plan.cpp
    source/ui/menus/dbi/dbi_session.cpp
    source/ui/menus/dbi/dbi_resolve.cpp

    source/ui/menus/gc_menu.cpp
    source/ui/menus/gc_menu_ops.cpp
    source/ui/menus/game_menu.cpp
    source/ui/menus/game/game_badges.cpp
    source/ui/menus/game/game_internal.cpp
    source/ui/menus/game/game_mods_folder.cpp
    source/ui/menus/game/game_details.cpp
    source/ui/menus/game/game_details_ops.cpp
    source/ui/menus/game/game_edit.cpp
    source/ui/menus/game/game_actions.cpp
    source/ui/menus/game/game_list_options.cpp
    source/ui/menus/game/game_compress.cpp
    source/ui/menus/game/game_details_delete.cpp
    source/ui/menus/game/game_details_mods.cpp
    source/mod_store.cpp
    source/mod_share.cpp
    source/mod_merge_store.cpp
    source/mod_install.cpp
    source/mod_install_targets.cpp
    source/mod_install_translation.cpp
    source/mod_update.cpp
    source/ui/menus/filebrowser/filebrowser_mod_install.cpp
    source/ui/menus/game/game_save_manager.cpp
    source/ui/menus/game/game_save_actions.cpp
    source/ui/menus/game/game_scan.cpp
    source/ui/menus/game/game_ops.cpp
    source/ui/menus/grid_menu_base.cpp
    source/ui/menus/install_stream_menu_base.cpp
    source/ui/menus/install_stream.cpp

    source/ui/error_box.cpp
    source/ui/error_box_codes.cpp
    source/ui/about_box.cpp
    source/ui/first_run_hint.cpp
    source/ui/first_start.cpp
    source/ui/notification.cpp
    source/ui/nvg_util.cpp
    source/ui/nvg_cursor_s2.cpp
    source/ui/nvg_onyx.cpp
    source/ui/offscreen.cpp
    source/ui/pages.cpp
    source/ui/topo_background.cpp
    source/ui/backdrop_blur.cpp
    source/ui/image_viewport.cpp
    source/ui/action_icon.cpp
    source/ui/option_box.cpp
    source/ui/openpak_link_box.cpp
    source/ui/popup_list.cpp
    source/ui/popup_multi_select.cpp
    source/ui/zip_extract_box.cpp
    source/ui/progress_box.cpp
    source/ui/install_queue.cpp
    source/ui/menus/remote_shop.cpp
    source/rom_files.cpp
    source/rom_thumbs.cpp
    source/rom_meta.cpp
    source/rom_collections.cpp
    source/nso_ui.cpp
    source/nso_source.cpp
    source/nso_cover.cpp
    source/nso_write.cpp
    source/utils/remote_shop_fetch.cpp
    source/ui/progress_box_draw.cpp
    source/ui/screensaver.cpp
    source/ui/screensaver_views.cpp
    source/ui/scrollable_text.cpp
    source/ui/hold_confirm_box.cpp
    source/ui/sidebar.cpp
    source/ui/sidebar_entries.cpp
    source/ui/widget.cpp
    source/ui/list.cpp
    source/ui/list_draw.cpp
    source/ui/list_touch.cpp
    source/ui/scrolling_text.cpp
    source/ui/forwarder_editor.cpp
    source/ui/image_crop.cpp
    source/ui/icon_source.cpp
    source/ui/folder_icon.cpp
    source/ui/file_icon.cpp
    source/ui/vector_icon.cpp
    source/ui/platform_icon.cpp
    source/ui/steamgriddb_icon.cpp
    source/ui/steamgriddb_widgets.cpp
    source/ui/remote_input.cpp

    source/markdown_lite.cpp
    source/markdown_html.cpp
    source/app.cpp
    source/app_startup.cpp
    source/app_loop.cpp
    source/app_frame.cpp
    source/app_idle_saver.cpp
    source/joycon_mouse.cpp
    source/app_ui_stack.cpp
    source/report.cpp
    source/app_usb.cpp
    source/usb_install_probe.cpp
    source/app_settings.cpp
    source/app_mtp_settings.cpp
    source/app_network_settings.cpp
    source/app_save_settings.cpp
    source/app_theme.cpp
    source/app_display_options.cpp
    source/download.cpp
    source/download_cache.cpp
    source/download_curl_callbacks.cpp
    source/download_curl_transfer.cpp
    source/download_parallel.cpp
    source/download_webdav.cpp
    source/dumper.cpp
    source/option.cpp
    source/evman.cpp
    source/fs.cpp
    source/fs_file_dir.cpp
    source/fs_diag.cpp
    source/image.cpp
    source/launcher_apps.cpp
    source/location.cpp
    source/log.cpp
    source/main.cpp
    source/ams_su.c
    source/hats_version.cpp
    source/net.cpp
    source/direct_link.cpp
    source/nro.cpp
    source/launch32.cpp
    source/ntp.cpp
    source/nxlink.cpp
    source/owo.cpp
    source/owo_romfs.cpp
    source/owo_nca.cpp
    source/forwarder_auto_install.cpp
    source/auto_update.cpp
    source/swkbd.cpp
    source/web_qr.cpp
    source/web_upload.cpp
    source/web_mdns.cpp
    source/web_fs.cpp
    source/web_upload_routes.cpp
    source/web_part_upload.cpp
    source/web_part_install.cpp
    source/web_file_routes.cpp
    source/web_router.cpp
    source/web_games.cpp
    source/web.cpp
    source/web_http.cpp
    source/web_screenshots.cpp
    source/hasher.cpp
    source/i18n.cpp
    source/ftpsrv_helper.cpp
    source/ftpsrv_socket.cpp
    source/ftpsrv_vfs.cpp
    source/ftpsrv_store.cpp
    source/ftpsrv_nand.cpp
    source/haze_helper.cpp
    source/haze_nand.cpp
    source/ui/menus/sd_inbox.cpp
    source/haze/haze_internal.cpp
    source/haze/haze_fs_proxy.cpp
    source/haze/haze_install_proxy.cpp
    source/haze/haze_save_proxy.cpp
    source/haze/haze_save_proxy_scan.cpp
    source/haze/haze_game_proxy.cpp
    source/haze/haze_game_proxy_catalog.cpp
    source/haze/haze_game_proxy_install.cpp
    source/threaded_file_transfer.cpp
    source/threaded_file_transfer_core.cpp
    source/threaded_file_transfer_preflight.cpp
    source/threaded_file_transfer_verify.cpp
    source/threaded_file_transfer_zip_io.cpp
    source/title_backup.cpp
    source/title_info.cpp
    source/title_move.cpp
    source/title_nacp.cpp
    source/update_share_net.cpp
    source/title_nsp.cpp
    source/sw2_dump.cpp
    source/sw2_nup.cpp
    source/archive_extract.cpp
    source/archive_extract_native.cpp
    source/rar_reader.cpp
    source/sd_bundle.cpp
    source/battery_page.cpp
    source/battery_write.cpp
    source/battery_charge.cpp
    source/openpak_apply.cpp
    source/openpak_check.cpp
    source/openpak_account.cpp
    source/openpak_refresh.cpp
    source/openpak/ed25519.c
    source/nextendo_cleanup.cpp
    source/ui/nextendo_cleanup_box.cpp
    source/battery_drain.cpp
    source/battery_drain_sample.cpp
    source/battery_drain_draw.cpp
    source/battery_calib.cpp
    source/battery_calib_report.cpp
    source/battery_zero_write.cpp
    source/battery_hop.cpp
    source/battery_cal0.cpp
    source/ui/menus/storage_menu.cpp
    source/fancontrol_cleanup.cpp
    source/emummc_marker.cpp
    source/forced_language.cpp
    source/zero_fill.cpp
    source/romfs_pack.cpp
    source/romfs_pack_layout.cpp
    source/repack/bktr_table.cpp
    source/repack/cnmt_patch.cpp
    source/repack/nca_build.cpp
    source/repack/program_romfs.cpp
    source/repack/repack.cpp
    source/repack/romfs_image.cpp
    source/repack/romfs_walk.cpp
    source/game_updates.cpp
    source/speed_test.cpp
    source/parental_controls.cpp
    source/bios_download.cpp
    source/download_jobs.cpp
    source/download_queue.cpp
    source/download_unpack.cpp
    source/rom_download.cpp
    source/rom_target.cpp
    source/ui/menus/save/save_orphans.cpp
    source/orphan_content.cpp
    source/pack_extras.cpp
    source/keys_dump.cpp
    source/demo/demo_input.cpp
    source/system_cleanup.cpp
    source/trash.cpp
    source/safe_swap.cpp
    source/system_info.cpp
    source/system_info_power.cpp
    source/system_info_storage.cpp
    source/control_patch.cpp
    source/minizip_helper.cpp
    source/sd_name.cpp
    source/fs_archive.cpp
    source/fs_virtual_tree.cpp
    source/fs_zip.cpp
    source/fs_ncm.cpp
    source/utils/utils.cpp
    source/utils/utils_payload.cpp
    source/utils/utils_reboot.cpp
    source/utils/devoptab_common.cpp
    source/utils/devoptab_common_ops.cpp
    source/utils/devoptab_buffered.cpp
    source/utils/devoptab_curl_thread.cpp
    source/utils/devoptab_curl_device.cpp
    source/utils/devoptab_curl_file.cpp
    source/utils/devoptab_curl_parts.cpp
    source/utils/devoptab_curl_dir.cpp
    source/utils/devoptab_romfs.cpp
    source/utils/devoptab_nca.cpp
    source/utils/devoptab_smb2.cpp
    source/utils/devoptab_nfs.cpp
    source/utils/devoptab_mtp.cpp
    source/utils/devoptab_mtp_usb.cpp
    source/utils/devoptab_mtp_proto.cpp
    source/utils/devoptab_mtp_ops.cpp
    source/utils/devoptab_saves.cpp
    source/utils/ownfoil.cpp
    source/utils/ownfoil_discovery.cpp
    source/utils/ownfoil_api.cpp
    source/utils/ownfoil_api_details.cpp
    source/utils/ownfoil_installed.cpp

    source/usb/base.cpp
    source/usb/usbds.cpp
    source/usb/usbhs.cpp
    source/usb/usb_uploader.cpp
    source/usb/usb_dumper.cpp

    source/yati/yati.cpp
    source/yati/yati_analysis.cpp
    source/yati/yati_pipeline.cpp
    source/yati/yati_metadata.cpp
    source/yati/container/nsp.cpp
    source/yati/container/xci.cpp
    source/yati/source/file.cpp
    source/yati/source/http.cpp
    source/yati/source/usb.cpp
    source/yati/source/usb_dbi.cpp
    source/yati/source/stream.cpp

    source/yati/nx/es.cpp
    source/yati/nx/es_save.cpp
    source/raw_save.cpp
    source/fat_file.cpp
    source/yati/nx/keys.cpp
    source/yati/nx/nca.cpp
    source/game_file.cpp
    source/yati/nx/ncz.cpp
    source/yati/nx/ncm.cpp
    source/yati/nx/ns.cpp
    source/yati/nx/nxdumptool_rsa.c
)

# the version and the git commit are in this one file only (include/app_version.hpp). As compile
# definitions they are in flags.make, and every new version or commit rebuilds the whole target.
configure_file(source/app_version.cpp.in ${CMAKE_CURRENT_BINARY_DIR}/app_version.cpp @ONLY)
target_sources(sphaira PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/app_version.cpp)

target_compile_definitions(sphaira PRIVATE
    -DCURL_NO_OLDIES=1
    -DENABLE_NETWORK_INSTALL=$<BOOL:${ENABLE_NETWORK_INSTALL}>
    -DBUILD_SMB2
)

# OpenPak online (docs/dev/OPENPAK.md). OFF hides it from the Hub.
option(KEFIR_OPENPAK "OpenPak online in the Hub" ON)
target_compile_definitions(sphaira PRIVATE KEFIR_OPENPAK=$<BOOL:${KEFIR_OPENPAK}>)

# waits for the server to release transfer memory before free() (main.cpp, crash 2026-12-04).
target_link_options(sphaira PRIVATE -Wl,--wrap=tmemClose)

# every path to the SD card gets Latin names (source/sd_name.cpp): the console cannot keep the others.
foreach(call CreateFile DeleteFile CreateDirectory DeleteDirectory DeleteDirectoryRecursively CleanDirectoryRecursively
             RenameFile RenameDirectory GetEntryType GetFileTimeStampRaw SetConcatenationFileAttribute OpenFile OpenDirectory)
    target_link_options(sphaira PRIVATE -Wl,--wrap=fsFs${call})
endforeach()
target_link_options(sphaira PRIVATE -Wl,--wrap=fsOpenSdCardFileSystem -Wl,--wrap=fsFsClose)

option(DOCS_DEMO "docs screenshot build" OFF)
target_compile_definitions(sphaira PRIVATE DOCS_DEMO=$<BOOL:${DOCS_DEMO}>)
if (DOCS_DEMO)
    # fictional demo content for docs screenshots (plan Phase S); never in release presets.
    target_sources(sphaira PRIVATE
        source/demo/demo_data.cpp
        source/demo/demo_http.cpp
        source/demo/demo_scene.cpp
        source/demo/demo_install.cpp
        source/demo/demo_wrap.cpp
    )
    target_link_options(sphaira PRIVATE
        -Wl,--wrap=nsListApplicationRecord
        -Wl,--wrap=nsGetApplicationControlData
        -Wl,--wrap=nsListApplicationContentMetaStatus
        -Wl,--wrap=ncmContentMetaDatabaseList
        -Wl,--wrap=ncmContentMetaDatabaseListContentInfo
        -Wl,--wrap=ncmContentMetaDatabaseGet
        -Wl,--wrap=ncmContentStorageGetRightsIdFromContentId
        -Wl,--wrap=nifmGetCurrentIpAddress
        -Wl,--wrap=nifmGetInternetConnectionStatus
    )
endif()

target_compile_options(sphaira PRIVATE
    -Wall
    -Wextra

    # first-party sources build warning-free (plan 1.2); keep it that way.
    # a compiler update may add new warnings: fix them, or drop this line for that build.
    -Werror
    # -Wfatal-errors

    # disabled as nx uses s64 for size and offset, however stl uses size_t instead, thus
    # there being a lot of warnings.
    -Wno-sign-compare
    # disabled as many overriden methods don't use the params.
    -Wno-unused-parameter
    # pedantic warning, missing fields are set to 0.
    -Wno-missing-field-initializers
    # disabled as it warns for strcat 2 paths together, but it will never
    # overflow due to fs enforcing a max path len anyway.
    -Wno-format-truncation

    # the below are taken from my gba emulator, they've served me well ;)
    -Wformat-overflow=2
    -Wundef
    -Wmissing-include-dirs
    -fstrict-aliasing
    -Wstrict-overflow=2
    -Walloca
    -Wduplicated-cond
    -Wwrite-strings
    -Wdate-time
    -Wlogical-op
    -Wpacked
    -Wcast-qual
    -Wcast-align
    -Wimplicit-fallthrough=5
    -Wsuggest-final-types
    -Wuninitialized
    # C++ only: the C compiler warns about this option (an error under -Werror).
    $<$<COMPILE_LANGUAGE:CXX>:-fdiagnostics-all-candidates>
)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/sphaira_dependencies.cmake)

find_package(ZLIB REQUIRED)
find_library(minizip_lib minizip REQUIRED)
find_path(minizip_inc minizip REQUIRED)

find_package(CURL REQUIRED)
find_path(mbedtls_inc mbedtls REQUIRED)
find_library(mbedcrypto_lib mbedcrypto REQUIRED)

if (NOT USE_NEW_ZSTD)
    find_path(zstd_inc zstd.h REQUIRED)
    find_library(zstd_lib zstd REQUIRED)
endif()

set_target_properties(sphaira PROPERTIES
    C_STANDARD 23
    C_EXTENSIONS ON
    CXX_STANDARD 26
    CXX_EXTENSIONS ON
)

target_link_libraries(sphaira PRIVATE
    ftpsrv_helper
    libhaze
    minIni
    nanovg
    stb
    yyjson
    # libusbhsfs
    libnxtc
    smb2
    nfs

    ${minizip_lib}
    ZLIB::ZLIB
    CURL::libcurl
    ${mbedcrypto_lib}
)

# rar / 7z / tar / gz / xz extraction in the file browser (switch-libarchive portlib).
find_library(archive_lib archive REQUIRED)
find_library(lzma_lib lzma REQUIRED)
find_library(lz4_lib lz4 REQUIRED)
find_library(expat_lib expat REQUIRED)
find_library(bz2_lib bz2 REQUIRED)
target_link_libraries(sphaira PRIVATE ${archive_lib} ${lzma_lib} ${lz4_lib} ${expat_lib} ${bz2_lib} ZLIB::ZLIB)

# WebP pictures (switch-libwebp portlib).
find_library(webp_lib webp REQUIRED)
target_link_libraries(sphaira PRIVATE ${webp_lib})

# rar (solid RAR4, RAR5, split sets) through UnRAR; see cmake/unrar/unrar.cmake.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/unrar/unrar.cmake)
target_link_libraries(sphaira PRIVATE unrar)
set_source_files_properties(source/rar_reader.cpp PROPERTIES
    INCLUDE_DIRECTORIES ${unrar_SOURCE_DIR}
    COMPILE_DEFINITIONS _UNIX
)

# compress installed games (NCA compression layer) through the hacBrewPackLZ engine; see cmake/hbp/hbp.cmake.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/hbp/hbp.cmake)
target_link_libraries(sphaira PRIVATE hbp)

if (USE_NEW_ZSTD)
    message(STATUS "USING UPSTREAM ZSTD")
    target_link_libraries(sphaira PRIVATE libzstd_static)
else()
    message(STATUS "USING LOCAL ZSTD")
    target_link_libraries(sphaira PRIVATE ${zstd_lib})
    target_include_directories(sphaira PRIVATE ${zstd_inc})
endif()

if (USE_NVJPG)
    target_link_libraries(sphaira PRIVATE nvjpg)
    target_compile_definitions(sphaira PRIVATE USE_NVJPG)
endif()

if (NINTENDO_SWITCH2)
    target_sources(sphaira PRIVATE source/app_gles.cpp source/kaihen_update.cpp source/kaihen_reload.cpp source/kaihen_plugins.cpp source/sw2_browse.cpp source/ui/menus/kefir/kefir_sw2.cpp source/ui/menus/games_menu.cpp source/ui/menus/nup_games.cpp source/ui/menus/save/save_file_games.cpp source/ui/menus/save/save_file_backup.cpp source/ui/menus/nup_games_icon.cpp source/ui/menus/nup_games_launch.cpp source/ui/menus/nup_games_folders.cpp source/ui/menus/nup_games_modules.cpp source/ui/menus/nup_games_view.cpp source/ui/menus/nup_games_files.cpp source/nsz_unpack.cpp source/ui/menus/nup_details.cpp source/mod_loader_store.cpp source/ui/menus/loader_mod_actions.cpp)
    target_link_libraries(sphaira PRIVATE EGL) # OunceVK: EGL + GLES3, the nanovg renderer
    target_link_options(sphaira PRIVATE -Wl,--wrap=nvIoctl) # app_gles.cpp: the driver must not use ZCULL

    # FFmpeg's decoder threads need more than libounce's 128 KB of stack.
    target_sources(sphaira PRIVATE source/music/thread_stack.c)
    target_link_options(sphaira PRIVATE -Wl,--wrap=__syscall_thread_create)

    # takes the place of libounce's usbhs.c, also for libusbhsfs.
    target_sources(sphaira PRIVATE source/usb/usbhs_sw2.cpp source/usb/usbhs_sw2_pipe.cpp)
endif()

# built-in music, both consoles: the decoders of KaiPlayer (MIT), not the app.
FetchContent_Declare(kaiplayer
    GIT_REPOSITORY https://github.com/mizuiroame/kaiplayer.git
    GIT_TAG ac0f9c7c7d40233fd238b60806b4779e82ebb16d
    SOURCE_SUBDIR source # no CMakeLists.txt there: fetch only.
)
FetchContent_MakeAvailable(kaiplayer)
set(kai ${kaiplayer_SOURCE_DIR}/source)
add_library(kaiaudio STATIC ${kai}/decoder.c ${kai}/codecs_impl.c ${kai}/dsd.c ${kai}/util.c ${kai}/resampler.c
    ${kai}/ffaudio.c ${kai}/tags_vorbis.c ${kai}/tags_text.c ${kai}/bookchap.c source/music/kai_glue.c)
target_include_directories(kaiaudio PUBLIC ${kai} PRIVATE ${kaiplayer_SOURCE_DIR}/third_party)
target_compile_options(kaiaudio PRIVATE -w -O2)
target_sources(sphaira PRIVATE source/ui/menus/music_menu.cpp)
set(ffmpeg_dir ${DEVKITPRO}/portlibs/switch)
target_include_directories(kaiaudio PRIVATE ${ffmpeg_dir}/include)
target_link_libraries(sphaira PRIVATE kaiaudio)

# the built-in video player, both consoles: devkitPro's switch-ffmpeg (built for Switch 1, the CPU code runs on Switch 2 too).
target_sources(sphaira PRIVATE source/ui/menus/video_menu.cpp source/ui/menus/video_pick.cpp source/ui/menus/video_osd.cpp source/video/video_engine.cpp source/video/video_decode.cpp source/video/video_subs.cpp source/video/video_resume.cpp source/video/video_engine_subs.cpp source/media_picture.cpp)
if (NINTENDO_SWITCH2)
    # Switch 2: the console's decoder (libounce) and the GLES3 drawing of its pictures.
    target_sources(sphaira PRIVATE source/video/video_hw2.cpp source/video/video_draw2.cpp)
    set_source_files_properties(source/video/video_hw2.cpp PROPERTIES COMPILE_OPTIONS "-idirafter;${DEVKITPRO}/portlibs/switch/include")
endif()
if (NOT NINTENDO_SWITCH2)
    # Switch 1: nvtegra hardware decode and the pictures for the GPU (video_gpu.hpp).
    target_sources(sphaira PRIVATE source/video/video_gpu.cpp source/video/video_renderer.cpp source/video/video_threads.cpp)
    # FFmpeg's decoder threads: a larger stack, every core (video_threads.cpp).
    target_link_options(sphaira PRIVATE -Wl,--wrap=pthread_create)
    # the shaders of the picture: yuv to rgb on the GPU (video_renderer.cpp embeds the .dksh).
    nx_add_shader_program(video_vsh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/video_vsh.glsl vert)
    nx_add_shader_program(video_fsh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/video_fsh.glsl frag)
    # the animated background of the Onyx theme (topo_background.cpp embeds the .dksh).
    nx_add_shader_program(topo_vsh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/topo_vsh.glsl vert)
    nx_add_shader_program(topo_field_fsh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/topo_field_fsh.glsl frag)
    nx_add_shader_program(topo_lines_fsh ${CMAKE_CURRENT_SOURCE_DIR}/shaders/topo_lines_fsh.glsl frag)
    add_dependencies(sphaira video_vsh video_fsh topo_vsh topo_field_fsh topo_lines_fsh)
    target_compile_options(sphaira PRIVATE $<$<COMPILE_LANGUAGE:C,CXX>:--embed-dir=${CMAKE_CURRENT_BINARY_DIR}>)
    set_source_files_properties(source/video/video_gpu.cpp PROPERTIES COMPILE_OPTIONS "-idirafter;${DEVKITPRO}/portlibs/switch/include")
endif()
set(ffmpeg_dir ${DEVKITPRO}/portlibs/switch)
# after the Switch 2 headers: the Switch 1 portlibs have their own EGL and friends.
set_source_files_properties(source/ui/menus/video_menu.cpp source/ui/menus/video_pick.cpp source/video/video_engine.cpp source/video/video_decode.cpp source/video/video_engine_subs.cpp PROPERTIES COMPILE_OPTIONS "-idirafter;${ffmpeg_dir}/include")
set_source_files_properties(source/media_info.cpp source/media_picture.cpp PROPERTIES COMPILE_OPTIONS "-idirafter;${ffmpeg_dir}/include")
target_link_libraries(sphaira PRIVATE
    ${ffmpeg_dir}/lib/libavformat.a ${ffmpeg_dir}/lib/libavcodec.a ${ffmpeg_dir}/lib/libswscale.a ${ffmpeg_dir}/lib/libswresample.a
    ${ffmpeg_dir}/lib/libavutil.a ${ffmpeg_dir}/lib/libdav1d.a bz2 z)

target_include_directories(sphaira PRIVATE
    include
    source
    ${minizip_inc}
    ${mbedtls_inc}
    ${libsmb2_SOURCE_DIR}/include
    ${libnfs_SOURCE_DIR}/include
    ${libnfs_SOURCE_DIR}/include/nfsc
    ${libnfs_SOURCE_DIR}/nfs
)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/sphaira_packaging.cmake)
