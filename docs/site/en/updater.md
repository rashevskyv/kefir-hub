# [[Updater]]

Update Kefir, install system firmware (update or downgrade), and keep Kefir Hub and your apps up to date.

**Where:** [[Tools]] → [[Updater]]

On Nintendo Switch 2 the Updater has other tabs: kaiHEN and [[Apps]]. See [Update kaiHEN and apps](switch-2.md#update-kaihen). The rest of this page is about Switch 1.

<!-- shot: updater-main | Updater opened on the Kefir tab: tabs Kefir / Firmware / Apps, the state line, Available and Installed lines, the changelog -->

If you used the old Kefir Updater app, you see its tile on the [[Homebrew]] tab with the line [[Run to update Kefir]]. Press **A** on it once: Kefir Hub shows the way to this Updater, opens it and removes the old tile.

## What the screen shows

The Updater has three tabs. Press **L** and **R**, or tap a tab, to switch.

- [[Kefir]]: the state of Kefir ([[A Kefir update is available]], [[You have the latest Kefir installed]] or [[Kefir is not installed]]), the lines [[Available:]] and [[Installed:]], and the changelog. The install button is at the end of the changelog.
- [[Firmware]]: the firmware that the console runs now ([[Current Firmware:]]), the console revision ([[Console:]], Erista is v1 and Mariko is v2), and the list of firmware versions. A version lower than yours is tagged **DOWNGRADE**. A version that the installed Kefir cannot run is tagged **Unsupported**. [[Install manually]] installs a firmware that you already have on the memory card.
- [[Apps]]: Kefir Hub, DBI and your other apps. See [Update apps](#update-apps).

The lists come from the internet. Without a connection the tab says so, and it loads by itself when the console connects. On the [[Apps]] tab, press **A** on [[Internet settings]] to open the list of Wi-Fi networks.

| Button | Action |
|---|---|
| **A** | [[Open]] the selected entry |
| **L** / **R** | [[Previous tab]] / [[Next tab]] |
| **X** | [[Refresh]] the list |
| **Y** | [[Update all]] (only on the [[Apps]] tab) |
| **+** | [[Options]] |
| **B** | [[Back]] |

### Protection from a firmware that is too new

After a firmware update that Kefir does not support yet, the console may not start. Kefir Hub protects you from this:

- It does not install such a firmware from any place: the list, a folder, an archive or the file browser. It checks the real version of the files, not their name.
- If a newer Kefir supports the firmware, Kefir Hub offers [[Update Kefir]] first.
- When Nintendo releases a firmware that your Kefir does not support, a window [[New official firmware]] tells you at the start not to update yet. It appears once for each firmware version.

On a console without Kefir, Kefir Hub makes no such checks.

## Before you start

!!! warning
    A firmware install writes to the console's system storage. Read this list first.

- Keep the console on the charger, or make sure the battery is well charged. Do not power it off during the install.
- Check the target. The install prompt names it: sysMMC (internal storage) or emuMMC (emuNAND). The firmware goes to the one you are running now.
- Back up your saves first ([Saves](saves.md)).
- Custom system themes and system interface translations are **deleted** on every firmware install, update or downgrade. Re-install them afterwards ([Themes](themes.md), [Kefir Settings](kefir-settings.md#translate-the-system-interface)).
- Do not keep your own files in the `/firmware` folder on the memory card. A downloaded firmware replaces that folder and it is deleted after the install.
- If the firmware is tagged **Unsupported**, update Kefir first (the Updater offers this).
- Leave enough free space on the memory card for the firmware archive and its unpacked copy: at least 300 MB
  free in addition to the archive.

## Update Kefir

1. Open the [[Kefir]] tab. It opens first and shows the changelog.
2. Scroll to the end of the text with **D-pad**, the sticks, **L** and **R**, or with a finger. The button at the bottom turns green. If you press **A** earlier, Kefir Hub asks you to read the changelog to the end.
3. Press **A**, or tap the button: [[Install]], [[Update]] or [[Reinstall]].
4. Kefir Hub tells you that the console reboots by itself after the download. Choose [[Continue]] to start, or press **B** to cancel.
5. Kefir Hub downloads the package, unpacks it to `/kefir` on the memory card and updates `payload.bin` and the bootloader files. Then the console reboots.

After the reboot the update finishes by itself. You do not need to do anything.

If a firmware update needs a newer Kefir first, choose [[Update Kefir]] in its question. Kefir is installed and the console reboots. Then open Kefir Hub again: it offers the firmware update.

How to scroll the changelog:

- **Up** and **Down** scroll one line. Hold the button to repeat.
- **Left**, **Right**, **L** and **R** scroll one page.
- The sticks scroll smoothly: the harder you push, the faster the text moves.

<!-- shot: updater-changelog | Kefir tab scrolled to the end of the changelog, the green Install / Update / Reinstall button -->

The new Kefir is unpacked next to the old one. The old `/kefir` is replaced only when the archive is unpacked completely. After a damaged download, or if you press **B** while it unpacks, the previous Kefir stays.

## Update the firmware

1. On the [[Firmware]] tab, select a version and press **A**.
2. If the installed Kefir does not support that firmware, Kefir Hub offers [[Update Kefir]]. Choose it. Kefir installs and the console restarts. Then open Kefir Hub again and go on with the firmware.
3. If the version is lower than yours, the downgrade warning opens. See [Downgrade the firmware](#downgrade-the-firmware).
4. Kefir Hub asks one question. Check the version and choose [[Update]].
5. Wait. Kefir Hub downloads the firmware, checks the files and installs them. Do not power off the console.
6. The console restarts by itself.

<!-- shot: updater-firmware-confirm | The question before a firmware update: the new version, Cancel / Update buttons -->

If the check of the files fails, nothing is installed.

Kefir Hub removes custom themes and system translations during the install. If it could not remove them, a message appears before the restart. Remove them by hand then, see [Problems](#problems).

The downloaded files (`/firmware` and `/config/kefir-updater/firmware.zip`) are deleted after a successful install.

You can stop with **B** while the screen shows "Preparing system update...". Nothing on the console has changed then. After "Applying system update..." starts, Kefir Hub finishes the install, because a console with half of a firmware does not start.

## Install a firmware from the memory card

Use this when you already copied a firmware to the memory card, as a folder or as a `.zip` archive.

1. On the [[Firmware]] tab, select [[Install manually]] and press **A**.
2. A file browser opens with the title [[Select firmware folder]].
3. Pick the firmware:
    - **A folder:** open the folder that contains the firmware files, then select the top row, [[Select current folder]]. Opening any file in a folder also selects that folder.
    - **A `.zip` archive:** select the archive and press **A**.
4. Confirm with [[Select]] ("[[Install firmware from this folder?]]" or "[[Install firmware from this archive?]]").
5. Kefir Hub unpacks an archive to `/config/kefir-updater/firmware_manual`, checks the files and installs them. It asks again only for a downgrade: [[Continue]] or [[Cancel]].
6. After the install, Kefir Hub asks whether to delete your firmware folder or your archive: [[Keep]] or [[Delete]]. [[Keep]] is selected.
7. The console restarts.

Only the selected folder is deleted. Parent folders and neighbouring files stay on the memory card. If the install fails or you cancel it, the folder stays.

<!-- shot: updater-firmware-folder-delete | Successful manual folder install: Keep selected, Delete available; USER console capture -->

<!-- shot: updater-manual-picker | File browser in firmware picker mode, "Select current folder" row at the top -->

## Downgrade the firmware

<!-- draft
- after downgrade fix, a Mariko console restarts fully after Hekate is restored to payload.bin
-->

A downgrade installs a lower firmware than the current one. Kefir Hub shows the [[Firmware downgrade warning]] before it downloads or installs anything.

<!-- shot: updater-downgrade-warning | Firmware downgrade warning box: Current/Target versions, downgrade fix note, Maintenance Mode steps, QR code, Cancel / confirm buttons -->

The warning shows the current and the target version, and what to do if the console does not start afterwards. The QR code opens a guide for a manual downgrade.

!!! warning
    The confirm button is already selected when the warning opens. If you press **A** at once, the downgrade goes on. Press **B** to cancel.

What happens next depends on the option [[Downgrade fix]] (press **+** in the Updater):

| Value | What it does |
|---|---|
| [[Automatic]] | Prepares the downgrade fix without asking. |
| [[Optional (ask)]] | Asks "Apply downgrade fix?" each time. |
| [[Off]] | Never applies the fix. |

The downgrade fix deletes the system save `8000000000000073`. After the install the console restarts into TegraExplorer. TegraExplorer does the work by itself and then starts the console. The fix does not help in every case.

You can also run the fix on its own: **+** → [[Apply downgrade fix]] → [[Apply]]. The console reboots into TegraExplorer.

### If the console does not boot after a downgrade

If the firmware still does not start, Maintenance Mode is the only way:

1. Turn the console on. After the Kefir logo, the trident appears.
2. From the trident, press and hold both volume buttons (**+** and **−**) and keep holding them. The Atmosphère
   logo (blue and yellow) appears, then the sloth logo, then Maintenance Mode.
3. Select "Initialize Console Without Deleting Save Data". The wording depends on the console's system language.

All games are removed and must be installed again. Profiles, most settings and all saves stay. The console then
reports that the `Nintendo` folder on the memory card is invalid and offers to delete it. Agree; this does not
affect your saves.

## Update apps

The [[Apps]] tab lists Kefir Hub, DBI and every app from the [[Homebrew]] tab, showing [[Installed:]] and [[Newest:]] versions. While loading, the tab shows [[Checking for updates...]]; when empty, it shows [[No apps found.]]. Each app row shows the icon of the app from its .nro on the card; a folder sync row shows a folder icon. Each app shows a tag: [[UPDATE]], [[Up to date]] or [[No update info]]. Press **X** ([[Refresh]]) to check again.

Press **A** on an app with [[UPDATE]] to download the new version:

1. Kefir Hub downloads from its GitHub release. The row shows the download percent, then [[Press A to restart]]; on error, it shows [[Failed, press A to try again]].
2. DBI downloads from DBIPatcher. If the DBI language is not known, the Hub asks [[Which language does your DBI use?]]; with no choice, it says [[Choose the DBI language in Additional programs → DBI.]].
3. UAModDownloader, UAPlay, ModCD and SimpleModDownloader (the apps of [Software](software.md)) download from their own GitHub release.
4. RetroArch downloads from the libretro buildbot nightly. [[Installed:]] and [[Newest:]] are build dates because the nightly has no version number; a RetroArch that the Hub did not install shows [[UPDATE]] once.
5. Other apps download from the [[Homebrew App Store]] sources.

When finished, the result is `<app>: [[updated]]`. Pressing **A** on an app without an update shows [[Already the newest version.]] or [[No source knows this app.]].

Wind Waker HD (SwitchWakerHD, `/switch/wwhd/wwhd.nro`) shows [[New version]], not [[UPDATE]]. Each user builds the game on a computer from their own copy, so the Hub only compares the version with the GitHub release. Pressing **A** shows how to update and the address of the release; **Y** and the check at the start leave it out.

<!-- draft v0.14.987: game translations in the Updater. Only with the Ukrainian interface.
- The [[Apps]] tab also has a row for each installed game translation that has a newer version: the name of the game, the name of the translation, [[Installed:]] and [[Newest:]] (the versions of the translation), and [[UPDATE]]. The icon of the row is the icon of the translations.
- **A** downloads the new version and installs it in place of the old one. **Y** ([[Update all]]) updates it together with the apps.
- The check at the start ([[Apps and folders]]) leaves translations out: the translation news (page Games) tells about them.
-->

<!-- draft v0.14.872: Kefir Shell (our version of the home screen Onyx Shell; before: also named Onyx Shell):
- it has its own row "Kefir Shell" in the [[Apps]] tab; the newest version comes from the releases of Kefir Shell, not from the original Onyx Shell
- it installs its updates itself: on the HOME screen open the Kefir Shell settings, Shell → Check for updates. **A** on the row says this; **Y** leaves it out
- the original Onyx Shell of the App Store no longer shows [[UPDATE]] over Kefir Shell; installing it there asks first, because it replaces Kefir Shell
-->

The top row of the [[Apps]] tab, [[Add folder sync]], adds a folder sync with **A**. Links (folder sync, fork link) first ask [[Manual (Keyboard)]] or [[From Phone / PC]] (QR code or web page). For folder sync, the Hub asks [[GitHub folder link]] (for example [https://github.com/user/repo/tree/main/folder](https://github.com/user/repo/tree/main/folder); the repo alone also works), then asks [[Folder on the card]] (default `/switch/<folder name>`). Choosing the card folder asks [[Browse]] (folder picker, which has [[Create folder with Title ID]]) or [[Type the path]]. The last question of folder sync is [[Name shown in the Updater]], offering the repository name.

A synced folder appears as a row in the tab. [[Installed:]] and [[Newest:]] are the short ids of its last commit, and it shows [[UPDATE]] when the folder changed. Pressing **A** (or **Y**) copies only the new and changed files, and removes files that the folder dropped and an earlier sync wrote; other files in the card folder stay. The list is `/config/kefir/folder_sync.json`, a JSON array of `name`, `repo`, `branch`, `remote_dir`, `local_dir`, and can be edited on a PC. A mod can add itself: a `.json` file in `/config/kefir/folder_sync.d/` (one entry or an array) is moved into the list when the [[Apps]] tab loads; existing entries stay, and a deleted one does not come back.

<!-- draft v0.14.949
- Before a download the Hub compares the file on the card with the repository (size, then SHA-1; the progress box says [[Checking...]]). An equal file is not downloaded. So the first sync after the translation's ZIP was unpacked by hand downloads only what differs
- A sync that was cancelled or failed keeps the files it finished. The row still shows [[UPDATE]], [[Installed:]] shows "-", and the next **A** fetches only the rest
- A file found equal counts as written by the sync: it is removed when the folder drops it
-->

Press **+** to open the menu of the selected row only: [[Update]]. A folder sync row also has [[Rename]], [[Edit]] (the GitHub link or the card folder; a new folder gets all files, and the old files stay) and [[Delete]] (asks; the files stay on the card).

<!-- shot: updater-apps | Updater Apps tab: Kefir Hub, DBI and homebrew apps with Installed/Newest versions and UPDATE tags -->

## Update Kefir Hub

Kefir Hub looks for its own new version when it starts. If the console was offline, it looks again when the network comes up. Set the behaviour in [[Settings]] → [[About Hub]] → [[Auto-update]] (see [Settings](settings.md)).

| Option | What it does | Default |
|---|---|---|
| [[When to install]] | [[Off]]: never check. [[Silent]]: download in the background, then ask to restart. [[Ask]]: show a window when a new version is found. | [[Silent]] |
| [[Apps and folders]] | The same choice for your other apps and synced folders, see below. | [[Off]] |
| [[Skipped version]] | Appears only after you skipped a version. Press **A** to be asked about it again. | — |

To update Kefir Hub by hand, open [[Updater]] → [[Apps]], press **A** on Kefir Hub and wait. Then press **A** again on [[Press A to restart]].

**With [[Silent]]**, Kefir Hub asks when the update is ready: [[The new version runs after a restart. Restart now?]] Choose [[Restart Kefir Hub]] or [[Later]]. After [[Later]] the next start uses the new version.

**With [[Ask]]**, the window [[A new version is available. Update now?]] shows the installed and the new version:

- [[Update]]: download, install and restart.
- [[Later]]: ask again at the next start.
- [[Skip this update]]: do not ask about this version again.
- [[What's new]] (**Y**): show the release notes of all versions after yours, newest first. The notes are in English. Press **B** to go back to the question.

<!-- shot: updater-hub-update-prompt | "A new version is available. Update now?" prompt with Skip this update / What's new on the upper row and Later / Update on the lower row -->

**[[Apps and folders]]** does not include Kefir Hub, or a DBI whose language is not chosen yet:

- [[Off]]: no check at the start.
- [[Silent]]: update every app and folder at the start, without a question.
- [[Ask]]: the window [[Updates are available:]] lists them. [[Later]] asks again at the next start, [[Skip this update]] hides these versions, [[Update]] installs them.

The update replaces the Kefir Hub file that you started. If [[Replace hbmenu on exit]] is on, `/hbmenu.nro` is replaced too. Kefir Hub checks the downloaded file first. A broken download or a full memory card leaves the current version in place.

## Options

Press **+** in the Updater.

| Option | What it does | Default |
|---|---|---|
| [[Layout]] | [[List]] or [[Grid]] view of the entries. | [[List]] |
| [[Downgrade fix]] | What to do about the system save when installing a lower firmware. See [Downgrade the firmware](#downgrade-the-firmware). | [[Automatic]] |
| [[Apply downgrade fix]] | Runs the downgrade fix now (reboots into TegraExplorer). | — |

## Problems

**"Failed to load updater lists."** The list could not be downloaded. Check the internet connection and press **X**.

**The firmware is tagged Unsupported.** The installed Kefir is too old for it. Choose [[Update Kefir]] when asked, or update Kefir first.

**"Firmware validation failed".** The files in the folder or archive are not a complete firmware, or they do not suit this console. Download the firmware again.

**A downgrade stops with "Firmware update failed" before installing.** With the downgrade fix on, the install stops if a file `/startup.te` already exists in the root of the memory card (another TegraExplorer job is pending, for example from [[8GB DRAM status]]). Let that job finish or remove the file, then try again. Or set [[Downgrade fix]] to [[Off]].

**A message warns that themes and translations could not be removed.** This should not normally happen. Incompatible
themes or translations can cause Atmosphère error 2162-0002 on the next boot, so remove them before you boot the new firmware:

1. Start TegraExplorer (hekate → **Payloads** → `TegraExplorer.bin`) and run **Kefir Helper**. It removes them at a lower
   level.
2. After Kefir Helper, reinstall Kefir. Kefir Helper turns off many Kefir parts to prevent errors.
3. If Kefir Helper fails too, check the memory card for errors.

<!-- TODO(verify): exact place of Kefir Helper in the TegraExplorer menu; link a page on checking the memory card for errors -->

**The console does not boot after a downgrade.** Follow [If the console does not boot after a downgrade](#if-the-console-does-not-boot-after-a-downgrade).
