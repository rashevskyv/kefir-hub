# [[Updater]]

Update Kefir, install system firmware (update or downgrade), and keep Kefir Hub itself up to date.

**Where:** [[Tools]] → [[Updater]]

<!-- draft
- since v0.14.743, at the start (and when the network returns) the Hub looks for a new official firmware that the installed Kefir does not support: a box [[New official firmware]] says "do not update the system firmware yet"; when a newer Kefir supports it, the box says to update Kefir first and has an [[Updater]] button
- shown once per firmware; no box on a console without Kefir (no Kefir version file)
-->

<!-- draft
- since v0.14.742, firmware newer than this Kefir supports (since v0.14.744 the list of Kefir releases and their newest firmware comes from the server, nx-links.json; line 2 of the Kefir version file is the fallback) cannot be installed from any path (list, manual folder, manual zip, file browser): the Hub checks the real version of the package, not its name
- a newer Kefir exists: box with [[Update Kefir]]; Kefir installs, console reboots, the Ultrahand notice says to open Kefir Hub, and the Hub then says the firmware can be updated in the Firmware tab (or that this Kefir still does not support it)
- no newer Kefir: error box, "do not update the firmware yet: the console may not start"
- not Kefir (no version file): the Hub does not judge the firmware
-->

<!-- draft
- since v0.14.740, [[Apps]] tab without internet: it shows [[No internet. Waiting for a connection...]] and a button [[Internet settings]] (**A** or a tap) that opens the Wi-Fi list; no "Checking for updates" and no requests are sent
- when the console gets a connection the button goes and the check starts by itself
-->

<!-- draft
- since v0.14.545, Nintendo Switch 2 build: [[Tools]] screen has the [[Updater]] tile again; it has two tabs, kaiHEN and [[Apps]] (**L**/**R** switch); no Kefir and no firmware tabs
- kaiHEN tab: a list of builds with a description each: ouncebrew/kaihen (official), SeanHeuc/kaihen (fixes for starting Switch 1 and Switch 2 Edition games with R, a log on the card), Ben216k/kaihen (mods for system programs, force quit with L+R+ZL+ZR+Plus, reload without restart); the one on the card shows [[On the card:]] and its version
- (v0.14.751) one more build in that list: Olmectron/nx2-flow = SeanHeuc's kaiHEN with the two files of the nx2-flow fork over it (for games started with NX2 Flow: smooth videos, quick starts, large games from the card, a USB drive or a PC). The Hub downloads both: the SeanHeuc release the fork was made for, then the fork; pre-releases of nx2-flow count too. It can be an older kaiHEN than the newest one: the question shows both versions. Always needs a console restart, no reload. The card row shows the version + nx2
- limit: this installs only kaiHEN with the fork, not the NX2 Flow launcher itself
- **A** on a build: asks, downloads the newest release of that build, puts it on the card; restart the console after it; this is also how you switch between builds
- **+** → [[Add fork link]] (a GitHub repository whose releases have a kaiHEN zip; its GitHub description is shown) and [[Remove fork link]]
- at start the Hub offers a newer version of the build that is on the card; (v0.14.752) for the nx2-flow build it does not offer a fork made for an older kaiHEN than the one on the card (**A** on the build still installs it)
- [[Apps]] tab: the same as on Switch 1: A updates one, **Y** [[Update all]] updates all at once (not Kefir Hub itself: press A on it), top row [[Add folder sync]], **+** is the menu of the selected row
- on Switch 2 the [[Apps]] tab takes updates only from the Switch 2 app catalogs: DBI, RetroArch and the Switch 1 GitHub apps are not updated from their Switch 1 releases
-->

<!-- draft
- since v0.14.579, Switch 2: kaiHEN can be reloaded without a console restart. It needs a kaiHEN release with hot reload both running and on the card (merged into kaiHEN on 2026-12-07, after release 20261201.1); the first installation of such a release still needs one console restart
- after an update the Hub asks to reload now: [[Reload]] or [[Later]]; with an older kaiHEN it asks for a console restart, as before
- kaiHEN tab: **+** → [[Reload kaiHEN]] (only shown when it can work), for example after you copied kaiHEN to the card from a PC; plugins restart too
- after the reload the Hub closes to the HOME Menu; open it again as usual
-->

<!-- draft
- the [[Homebrew]] tab has a Kefir Updater tile with its own icon and the line [[Run to update Kefir]], for users of the old Kefir Updater
- **A** on that tile shows the way here: the **R** button in the footer is framed and pressed, the page slides to [[Tools]], the [[Updater]] tile pulses, then this Updater opens; **A** or **B** skips the animation
- after that the Kefir Updater tile is gone from the list for good; [[Options]] (**+**) on the tile → [[Remove]] removes it without the animation
-->

<!-- shot: updater-main | Updater opened on the Kefir tab: tabs Kefir / Firmware / Apps, the state line, Available and Installed lines, the changelog -->

<!-- draft
- the Updater has three tabs at the top: [[Kefir]], [[Firmware]] and [[Apps]]; **L** ([[Previous tab]]) and **R** ([[Next tab]]) switch them, a tap on a tab opens it
- [[Kefir]] tab: one line with the state ([[A Kefir update is available]], [[Kefir is not installed]] or [[You have the latest Kefir installed]]), then [[Available:]] with the Kefir version on offer and [[Installed:]] with the installed version, each on its own line; at the right: [[Scroll the changelog down to install.]]
- below them the Kefir changelog fills the page; the button at the end of the text is [[Install]] (Kefir not installed), [[Update]] (newer Kefir on offer) or [[Reinstall]] (same version)
- [[Firmware]] tab: the header lines [[Current Firmware:]] and [[Console:]], and the FIRMWARE list as before, with [[Install manually]]
- [[Apps]] tab: see "Update apps" below
- without internet the Kefir tab shows [[No internet connection. The list loads when the console connects.]] and loads by itself once the console connects
- the old KEFIR list section is gone; the header above the tabs shows only [[Current Firmware:]] and [[Console:]]; [[Current Kefir:]] and [[Latest Kefir:]] are no longer shown (fix the "four lines" list and the KEFIR section text below)
-->


## What the screen shows

The top of the screen shows four lines:

- [[Current Kefir:]] — the Kefir version installed on the memory card.
- [[Latest Kefir:]] — the newest Kefir version on the download list.
- [[Current Firmware:]] — the system firmware the console runs now.
- [[Console:]] — Erista (v1) or Mariko (v2).

Below are two sections:

- **KEFIR** — Kefir versions you can download. A newer version than yours is tagged **UPDATE**.
- **FIRMWARE** — firmware versions you can download, plus [[Install manually]] for a firmware you already have on the memory card.
  A version lower than yours is tagged **DOWNGRADE**. A version the installed Kefir cannot run is tagged
  **Unsupported** (with the highest supported version, when known).

The list is downloaded each time you open the Updater, so the console needs an internet connection.
If it is not connected yet, the list loads by itself once it connects. Press **X** ([[Refresh]]) to load it again.

| Button | Action |
|---|---|
| **A** | [[Open]] the selected entry |
| **X** | [[Refresh]] the list and the version info |
| **+** | [[Options]] |
| **B** | [[Back]] |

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

<!-- draft
- replaces steps 1-4: open the [[Kefir]] tab (it opens first); the changelog is the page itself
- scroll with **D-pad**, the sticks, **L**/**R** page keys, or drag the text with a finger
- the button ([[Install]] / [[Update]] / [[Reinstall]]) sits at the very end of the text and turns green when you reach it; press **A** or tap it
- **A** before the end shows: [[Read the changelog to the end, then press]] «button» [[at the very bottom.]]
- steps 5-6 (warning, download, unpack, automatic reboot) stay the same
- before the download a message with one button appears: [[After Kefir is downloaded and unpacked, the console reboots automatically.]] [[Continue]] starts it, **B** cancels
- there is no reboot question at the end any more: the console reboots by itself right after unpacking
-->

<!-- draft
- when a firmware needs a newer Kefir first ([[Update Kefir]] in the firmware prompt), Kefir installs without the warning and without a reboot; the reboot comes after the firmware
-->

1. In the **KEFIR** section, select the version you want and press **A**.
2. A changelog window opens. It lists the changes between your version and the selected one (in Ukrainian when the interface language is Ukrainian).
3. Scroll to the bottom with **D-pad** down (**L** / **R** scroll a page). [[Install]] unlocks only after you reach the end.
4. Press **D-pad** down once more to select [[Install]], then press **A**.
5. The message "[[After Kefir is downloaded and unpacked, the console reboots automatically.]]" appears. Press [[Continue]] to start, or **B** to cancel.
6. Kefir Hub downloads the package and unpacks it to `/kefir` on the memory card. It also updates `payload.bin` and the bootloader files. Then the console reboots by itself.

After the reboot the update finishes by itself. You do not need to do anything.

In the changelog window:

- **Up** and **Down** scroll one line. Hold the button to repeat.
- **Left**, **Right**, **L** and **R** scroll one page, at most about four times a second. One line of the old page stays in sight.
- The sticks glide: the harder you push, the faster the text scrolls. A light touch is slow; a full push is about 20 lines a second at most. This way you cannot skip the notes in a blink.
- Choose [[Install]] with **Down** at the bottom.

<!-- shot: updater-changelog | Kefir tab scrolled to the end of the changelog, the green Install / Update / Reinstall button -->

Press **B** in the changelog window to cancel. Nothing is downloaded until you press [[Install]].

The new Kefir is unpacked next to the old one first. The old `/kefir` is replaced only when the archive unpacked completely. A broken download, or **B** during unpacking, leaves the previous Kefir to install at the next reboot.

## Update the firmware

1. In the **FIRMWARE** section, select a version and press **A**.
2. If the installed Kefir does not support that firmware, Kefir Hub offers [[Update Kefir]] first. Choose it to install Kefir; the firmware download continues after that.
3. If the version is lower than yours, the downgrade warning opens first. See [Downgrade the firmware](#downgrade-the-firmware).
4. Confirm [[Download]]. The archive is saved to `/config/kefir-updater/firmware.zip` and unpacked to `/firmware`.
5. Kefir Hub checks the firmware files ("Validating"). If the check fails, nothing is installed.
6. The install prompt shows the version, the target (sysMMC or emuMMC) and whether exFAT is supported. Choose [[Install]].
7. Wait. Do not power off the console.
8. When it finishes, a message tells you that custom themes and translations were removed. Choose [[Reboot]].

<!-- draft
- (v0.14.741) replaces steps 4, 6 and 8: one question before the download, [[Cancel]] or [[Update]]; then the Hub downloads, checks and installs the firmware and restarts the console with no more questions
- a message comes before the restart only when the Hub could not remove the custom themes and translations, because you must remove them by hand
- an install from the memory card (folder or archive) has no install question after the check either
- the warnings stay: a lower version still opens the downgrade warning, and an unsupported version still offers [[Update Kefir]] first
- (v0.14.592) a Kefir update keeps your own `hekate_ipl.ini`: the Hub saves it to `/config/kefir/keep/` before the update, and the update puts it back
-->

<!-- shot: updater-firmware-confirm | Install firmware prompt with version, sysMMC/emuMMC target, FAT32 + exFAT line, Cancel / Install buttons -->

The downloaded firmware files (`/firmware` and the archive) are deleted after a successful install.

**B** (Stop) works while the update is being prepared ("Preparing system update..."). Nothing on the console changes then. Once "Applying system update..." starts, Stop waits for the end, because a firmware cut off half-way would not boot.

## Install a firmware from the memory card

Use this when you already copied a firmware to the memory card, as a folder or as a `.zip` archive.

1. In the **FIRMWARE** section, select [[Install manually]] and press **A**.
2. A file browser opens with the title [[Select firmware folder]].
3. Pick the firmware:
    - **A folder:** open the folder that contains the firmware files, then select the top row, [[Select current folder]]. Opening any file in a folder also selects that folder.
    - **A `.zip` archive:** select the archive and press **A**.
4. Confirm with [[Select]] ("[[Install firmware from this folder?]]" or "[[Install firmware from this archive?]]").
5. An archive is unpacked to `/config/kefir-updater/firmware_manual` first.
6. The same check, prompt and install as in [Update the firmware](#update-the-firmware) follow.
7. After the install finishes:
    - If you installed from a folder, Kefir Hub asks whether to delete the firmware folder ("[[Delete firmware folder?]]"): [[Keep]] or [[Delete]]. [[Keep]] is selected by default; choosing [[Keep]] or pressing **B** leaves the folder untouched.
    - If you installed from an archive, Kefir Hub asks whether to delete the original archive: [[Keep]] or [[Delete]].

Only the selected folder is deleted. Parent folders and neighboring files stay on the memory card. A failed or cancelled installation keeps the folder. If deletion fails, an error appears; the firmware installation remains successful. Close the error to return to the reboot prompt.

<!-- shot: updater-firmware-folder-delete | Successful manual folder install: Keep selected, Delete available; USER console capture -->

<!-- shot: updater-manual-picker | File browser in firmware picker mode, "Select current folder" row at the top -->

## Downgrade the firmware

A downgrade (installing a lower firmware than the current one) shows the [[Firmware downgrade warning]] before anything is downloaded or installed.

<!-- shot: updater-downgrade-warning | Firmware downgrade warning box: Current/Target versions, downgrade fix note, Maintenance Mode steps, QR code, Cancel / confirm buttons -->

The warning shows the current and target versions and what to do if the console does not boot afterwards.

!!! warning
    In the warning box the confirm button is selected when it opens. Pressing **A** right away continues
    the downgrade. Press **B** to cancel.

What happens next depends on the [[Downgrade fix]] option (press **+** in the Updater):

| Value | What it does |
|---|---|
| [[Automatic]] | Prepares the downgrade fix without asking. |
| [[Optional (ask)]] | Asks "Apply downgrade fix?" each time. |
| [[Off]] | Never applies the fix. |

The downgrade fix deletes the system save `8000000000000073` after the install. It runs in TegraExplorer:
after a downgrade with the fix, the reboot prompt starts TegraExplorer instead of a normal reboot.
After the reboot the TegraExplorer screen appears, does its work by itself and returns to the firmware.
The fix is not guaranteed to work.

You can also run the fix on its own: **+** → [[Apply downgrade fix]] → [[Apply]]. The console reboots into TegraExplorer.

### If the console does not boot after a downgrade

If the firmware still does not boot, Maintenance Mode is the only way:

1. Turn the console on. After the Kefir logo, the trident appears.
2. From the trident, press and hold both volume buttons (**+** and **−**) and keep holding them. The Atmosphère
   logo (blue and yellow) appears, then the sloth logo, then Maintenance Mode.
3. Select "Initialize Console Without Deleting Save Data". The wording depends on the console's system language.

All games are removed and must be installed again. Profiles, most settings and all saves stay. The console then
reports that the `Nintendo` folder on the memory card is invalid and offers to delete it. Agree; this does not
affect your saves.

The warning box also has a QR code that opens a manual downgrade guide.

## Update apps

<!-- draft
- the [[Apps]] tab lists Kefir Hub, DBI and every app from the [[Homebrew]] tab, with [[Installed:]] and [[Newest:]] versions; while it loads: [[Checking for updates...]]; empty: [[No apps found.]]
- the tag per app: [[UPDATE]], [[Up to date]] or [[No update info]]
- **A** on an app with [[UPDATE]] downloads the new version: Kefir Hub from its GitHub release, DBI from DBIPatcher, UAModDownloader, UAPlay, ModCD and SimpleModDownloader (the apps of [Software](software.md)) from their own GitHub release, RetroArch from the libretro buildbot nightly, other apps from the [[Homebrew App Store]] sources; then "<app>: [[updated]]"
- RetroArch: [[Installed:]] and [[Newest:]] are build dates (the nightly has no version number); a RetroArch installed before this version, or not by the Hub, shows [[UPDATE]] once
- Kefir Hub: the row shows the download percent, then [[Press A to restart]]; on error [[Failed, press A to try again]]
- DBI: if the DBI language is not known, the Hub asks [[Which language does your DBI use?]]; with no choice it says [[Choose the DBI language in Additional programs → DBI.]]
- Wind Waker HD (SwitchWakerHD, `/switch/wwhd/wwhd.nro`): the tag is [[New version]], not [[UPDATE]]; each user builds the game on a computer from their own copy, so the Hub only compares the version with the GitHub release; **A** shows how to update and the address of the release; **Y** and the check at the start leave it out
- **A** on an app without an update: [[Already the newest version.]] or [[No source knows this app.]]
- **X** ([[Refresh]]) checks again
- links (folder sync, fork link) first ask [[Manual (Keyboard)]] or [[From Phone / PC]] (QR code / web page); the card folder asks [[Browse]] (folder picker, has [[Create folder with Title ID]]) or [[Type the path]]
- the last question of folder sync is [[Name shown in the Updater]] (the repository name is offered)
- [[Apps]] tab: the top row [[Add folder sync]] adds a folder (A). **+** is the menu of the selected row only: [[Update]]; a folder sync also has [[Rename]], [[Edit]] (the GitHub link or the card folder; a new folder gets all files, the old files stay) and [[Delete]] (asks; the files stay on the card)
- folder sync: the Hub asks [[GitHub folder link]] (for example https://github.com/user/repo/tree/main/folder, the repo alone also works) and then [[Folder on the card]] (default /switch/<folder name>)
- the folder is a row of the tab: [[Installed:]] and [[Newest:]] are the short ids of its last commit, [[UPDATE]] when the folder changed; **A** (or **Y**) copies only the new and changed files, and removes files that the folder dropped and an earlier sync wrote; other files in the card folder stay
- the list is /config/kefir/folder_sync.json, a JSON array of name, repo, branch, remote_dir, local_dir; it can be edited on a PC
- a mod can add itself: a .json file in /config/kefir/folder_sync.d/ (one entry or an array) is moved into the list when the [[Apps]] tab loads; existing entries stay, a deleted one does not come back
-->

<!-- draft
- [[Apps]] tab: each app row has the icon of the app (from its .nro on the card); a folder sync row has a folder icon
-->

<!-- shot: updater-apps | Updater Apps tab: Kefir Hub, DBI and homebrew apps with Installed/Newest versions and UPDATE tags -->

## Update Kefir Hub

Kefir Hub checks for its own new version when it starts. The behaviour is set in
[[Settings]] → [[General]] → [[Auto-update]] (see [Settings](settings.md)).

| Option | What it does | Default |
|---|---|---|
| [[When to install]] | [[Off]]: never check. [[Silent]]: download in the background; the next launch uses the new version. [[Ask]]: show a prompt when a new version is found. | [[Silent]] |
| [[Update now]] | Downloads a waiting release, or retries a failed download. When the new version is ready, select it to restart Kefir Hub. | — |
| [[Skipped version]] | Shown only after you skip a version. Select it to be asked about that version again. | — |

<!-- draft
- [[Apps and folders]] in [[Settings]] → [[General]] → [[Auto-update]] (separate from [[When to install]], which is only for Kefir Hub): [[Off]] (default), [[Silent]] (at the start, after the console is online, every app and folder with an update is updated without a question), [[Ask]] (a box [[Updates are available:]] lists them: [[Later]] asks again at the next start, [[Skip this update]] hides that version until a newer one, [[Update]]); Kefir Hub and a DBI without a chosen language are never part of it
- [[Update now]] is no longer in [[Settings]] → [[General]] → [[Auto-update]]: update Kefir Hub by hand in [[Updater]] → [[Apps]] → Kefir Hub (**A**, the row shows the percent, then [[Press A to restart]]); see "Update apps"
-->

With [[Ask]], this prompt appears once per launch when a new version exists:
"[[A new version is available. Update now?]]"

- [[Later]] — ask again next launch.
- [[Skip this update]] — do not ask about this version again.
- [[Update]] — download and install now. When it finishes, restart Kefir Hub.

<!-- draft (v0.14.395): What's new in the update prompt
- The prompt shows "<installed> -> <new>" under the question. Upper row: [[Skip this update]] | [[What's new]]; lower row: [[Later]] | [[Update]].
- **Y** (or [[What's new]] + **A**) opens the [[What's new]] screen: the release notes of every version after the installed one up to the new one, newest first. Subtitle: [[Installed: ]] <version> and [[Update]]: <version>. **X** reloads the notes.
- **B** on that screen returns to the same prompt. The notes are in English (GitHub release notes).
-->

<!-- shot: updater-hub-update-prompt | "A new version is available. Update now?" prompt with Skip this update / What's new on the upper row and Later / Update on the lower row (retake) -->

The update replaces the Kefir Hub file you started. If [[Replace hbmenu on exit]] is on, `/hbmenu.nro` is replaced too.

The downloaded Kefir Hub file is checked before it replaces the running one: it must be a complete NRO. An interrupted download or a full memory card leaves the current Kefir Hub working.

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
