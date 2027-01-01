# Troubleshooting

What to do when something goes wrong, and how to collect what a bug report needs.

## Get the log {#get-the-log}

The log records what Kefir Hub did. It is off by default because writing it slows the app down.

1. Open [[Tools]] → [[Settings]] → [[About Hub]] → [[For developers]] and turn [[Logging]] on.
2. Do the thing that fails again.
3. Copy `/config/kefir/log.txt` to a PC **before you start Kefir Hub again**.
4. Turn [[Logging]] off.

!!! warning
    `log.txt` is emptied every time Kefir Hub starts, and also when you turn [[Logging]] off and on again.
    Copy it first, then restart.

Ways to copy the file while Kefir Hub is still open: over [[MTP]] with a USB cable, or over [[FTP]]
(see [Share files with a PC](sharing.md)). Or exit Kefir Hub and read the microSD card in a PC: exiting keeps the file, only the next start empties it.

While [[Logging]] is on, every start shows [[Warning! Logs are enabled, Kefir Hub will run slowly!]]. This is expected.

<!-- shot: troubleshooting-logging | Settings, About Hub, For developers: Logging set to On -->

## The error list (errors.txt) {#the-error-list-errorstxt}

`/config/kefir/errors.txt` is written even when [[Logging]] is off. It keeps entries from earlier starts, each with
date and time, and starts over when it grows past about 256 KB.

Failed packages from the install queue are recorded there. When a queue finishes with failures, its summary
says how many errors were recorded; press **Y** to review them on the console. See [Install](install/index.md).

## Crash reports {#crash-reports}

**The whole console stops on an Atmosphère error screen.** The screen names the file it saved:
`/atmosphere/fatal_errors/report_<number>.bin`. Take a photo of the screen, then send that file.

**Kefir Hub closes and the console shows an error, but the console keeps working.** Atmosphère writes a crash report to
`/atmosphere/crash_reports/` (a `.log` file named with a time stamp). Send the newest one.

<!-- TODO(verify): does Atmosphère write a crash_reports entry for every Kefir Hub crash in both Applet Mode (Album) and as a HOME Menu title? -->

## Kefir Hub looks frozen during an install {#kefir-hub-looks-frozen-during-a-transfer}

**The progress bar stops moving and the screen barely updates while a game is installed or compressed.**
[[Speed up install and compression]] raises the processor speed and lowers the graphics speed, so the
screen can update only a few times per second. The work keeps going and finishes; the HOME button still works.

- Wait for the install or compression to finish.
- If you want a smooth screen, turn off [[Tools]] → [[Settings]] → [[Games]] → [[Space, speed and queue]] → [[Speed up install and compression]].
  Installs of compressed packages (NSZ, XCZ) can get slower.

## Common problems {#common-problems}

<!-- draft
- Themezer distinguishes a storage failure while downloading from a network failure; the error tells the user to check the microSD card or available space.
- A path over about 255 characters (folders and file name together): extracting there fails and the error says to use a folder closer to the root or shorter names. Deleting such files in the File Browser works.
- Restoring a backup larger than the save on the console: the error says to use [[Increase save size]] on the [[Saves]] tab of the game, then restore again.
- A failed NRO launch shows its path. A missing file can be restored or the app reinstalled; an invalid or incomplete NRO should be downloaded or copied again.
- If the app store cannot resolve a download server, the error suggests checking the console's DNS settings or trying later.
- If the system cannot find a game during removal, the error suggests refreshing the game list or restarting the console.
- App Store removes a stale package record when its NRO is already absent; other errors removing the NRO or package record are reported.
- Canceling a theme, Themezer screenshot or cheats-pack download stops it without a network error dialog.
- A timed-out app download reports the timeout and suggests checking the connection or trying later; interrupted HTTP GETs downloaded into memory are retried.
- If deleting homebrew fails, the error shows the file or folder path that failed, including a non-empty app folder.
- v0.14.963: a locked file (for example a file that cannot be deleted): the error also says [[If a restart does not help, clear the file's Read-only attribute on a PC.]] A file copied from a PC can carry this attribute, and the console cannot remove it.
- Deleting: when the console cannot open a folder inside the selection, the error now names that folder. The items before it are already deleted.
- If the file system reports too many open files, the error suggests closing other apps or restarting the console.
- If a file and folder need the same path during a download queue, the queue skips the conflict, continues the remaining downloads and shows the conflicting path.
- A USB drive pulled out while its folder is open: the File Browser says [[USB drive removed]], it does not blame the microSD card.
- A zip file that exists but cannot be opened is reported as a damaged archive, not as a missing path.
- Firmware validation on damaged files says [[This folder does not contain a valid Nintendo Switch firmware package. Select the folder with the .nca files inside, or download the firmware again.]]
- Sharing a folder that does not exist yet (no backup, no screenshot) shows a notification, not an error box.
- On sysMMC, turning on [[Replace hbmenu on exit]] shows no error about the Kefir Hub icon: the Hub writes the icon only on emuMMC.
-->

**Kefir Hub is slow overall.** Check that [[Logging]] is off.

*[[Applet Mode has limited memory. NSZ packages are unlikely to install. Use Title Mode for reliable installation.]]*
Kefir Hub was started from the Album and has little memory. Start it from its HOME Menu icon instead. To create the
icon, open [[Tools]], press **+** ([[Install & Share]]) and choose [[Install Title Mode forwarder]]. See [Getting started](getting-started.md).

**A game does not install over MTP or FTP.** In Applet Mode Kefir Hub refuses the file. If there is no HOME Menu icon yet, it offers to add one. On sysMMC it first asks if this is your main system. Then press HOME, open the icon and
send the file again. If you do not want the icon, start any game while holding **R** and open Kefir Hub from there.

*[[Install failed: another installation is in progress.]]* Only one install runs at a time. Wait for the current one to finish.

*[[There is not enough free space on the selected storage.]]* Free up space, or choose another
[[Install location]] in [[Settings]] → [[Games]].

**A USB drive is not seen, or MTP disappears when you plug a drive in.** MTP and USB drives share the console's
USB port, so only one works at a time. Kefir Hub says [[MTP turned off to free the USB port]] or
[[USB storage turned off to free the USB port]]. Choose [[MTP]] in [[Settings]] → [[PC access]] → [[MTP]], or [[USB storage]]
in [[Settings]] → [[Sources]].

**Copying a folder to the microSD card over MTP does nothing.** Known problem. Open the folder on the PC and copy the files inside it instead. See [MTP install](install/mtp.md).

*A network location does not open: [[Connection test failed!]], [[Failed to connect to network storage!]], or
[[The server is reachable but the listing failed. Check the credentials and the shared folder path.]]*
Check the server address, share name, user name and password in [[Settings]] → [[Sources]] → the location →
**+** ([[Options]]) → [[Edit]]. The console and the server must be on the same network. See [File browser](file-browser.md).

*The release notes in [[About]] do not load.* They come from GitHub and need an internet connection. Press **X** ([[Refresh notes]]) to try again.

**The Album opens Kefir Hub instead of the Homebrew Menu.** [[Replace hbmenu on exit]] is on. Turn it off in
[[Settings]] → [[Homebrew]] and choose [[Restore]] at [[Restore hbmenu?]]. If Kefir Hub says it cannot find
`/switch/hbmenu.nro`, install the Homebrew Menu again first.

*[[Web listener started, but its local self-test failed; check the log or use Title Mode]]* Start Kefir Hub from
its HOME Menu icon, or get the log. See [Share files with a PC](sharing.md).

**The console shows error 2162-0002 after a firmware update.** Custom themes and system translations made for the old
firmware can cause it. The firmware update removes them; if it warned that it could not, remove them by hand. See [Updater](updater.md).

*[[An earlier firmware install attempt is still held by the system. Only a restart clears it. Restart the console, then install the firmware again.]]* An earlier firmware install failed or was stopped, and the console was not restarted after that. The error code is 0x24410 (2016-0290). Restart the console and install the firmware again.

**Cheats: Kefir Hub says `prod.keys` was not found.** Dump the console keys with Lockpick_RCM. See [Cheats](cheats.md).

## Problems sections on other pages {#problems-sections-on-other-pages}

- [Install](install/index.md#problems)
- [USB install](install/usb.md#problems), [MTP install](install/mtp.md#problems), [Network install](install/network.md#problems)
- [Saves](saves.md#problems)
- [Share files with a PC](sharing.md#problems)
- [Updater](updater.md#problems)
- [Settings](settings.md#problems)

## Send an error report {#send-an-error-report}

<!-- draft
- a download that fails because of DNS or a timeout counts as a connection problem: Kefir Hub does not offer an error report for it (app store, Kefir apps, themes)
- when a file is locked, errors.txt (and so the report) also gets the last starts and exits of games, HOME Menu icons and the Album, and the sleeps of the console, with date and time
-->

When something unexpected goes wrong, a window with an error code appears. Kefir Hub then sends a report to the developer by itself. You do not need to press anything. Close the window with **A**, **B** or a tap on [[OK]].

- After the report is sent, the window shows a code such as `KH-7Q2M4`. You can give this code to the developer in the support chat, `t.me/xhrxhrxhr`.
- If a newer version already fixes the error, the window tells you to update Kefir Hub. See [Update Kefir Hub](settings.md#update-kefir-hub).
- If the window shows nothing about a report, the report was not sent: there was no internet, or the server did not answer. In this case [report the bug yourself](#report-a-bug).

Errors with a clear cause, such as no internet, not enough space or a failed download, send no report. The same error is sent once until you close Kefir Hub.

The report has:

* The error code and text.
* Versions of Kefir Hub, system firmware, Atmosphère and Kefir.
* The mode (Applet Mode or Title Mode) and the system (emuMMC or sysMMC).
* The language of the interface.
* The end of `/config/kefir/errors.txt`.
* The end of `/config/kefir/log.txt`, only while [[Logging]] is on.

Before sending, the console removes server addresses, logins and passwords, IP addresses, e-mail addresses, the serial number and the ID of the console, account IDs and names of profiles.

To turn the reports off, turn off [[Send error reports]] in [[Settings]] → [[About Hub]].

<!-- shot: troubleshooting-report-sent | Error box with the line "Error report sent (KH-XXXXX). It will be fixed in the next update." (console only; needs the receiving server switched on) -->

## Report a bug {#report-a-bug}

If an error window shows a report code, Kefir Hub has already sent the report (see [Send an error report](#send-an-error-report)). Give this code to the developer.

If there was no error window, or it shows no report code, report the bug on GitHub: [github.com/rashevskyv/kefir-hub/issues](https://github.com/rashevskyv/kefir-hub/issues)

Include:

1. **Kefir Hub version.** It is in the top-left corner of the screen, above the screen title, and in
   [[Settings]] → [[About Hub]] → [[About]].
2. **How you started Kefir Hub:** from the Album, or from its HOME Menu icon. Write also whether you run sysMMC or emuMMC.
3. **Steps:** what you did, what you expected, what happened instead. Exact error text or a screenshot.
4. **Files:** `log.txt` (see [Get the log](#get-the-log)), `errors.txt`, and a crash report if there was one.

<!-- shot: troubleshooting-version | Top-left corner of the main screen with the version number -->
