# Troubleshooting

What to do when something goes wrong, and how to collect what a bug report needs.

## Get the log {#get-the-log}

The log records what Kefir Hub did. It is off by default because writing it slows the app down.

1. Open [[Tools]] → [[Settings]] → [[General]] and turn [[Logging]] on.
2. Do the thing that fails again.
3. Copy `/config/kefir/log.txt` to a PC **before you start Kefir Hub again**.
4. Turn [[Logging]] off.

!!! warning
    `log.txt` is emptied every time Kefir Hub starts, and also when you turn [[Logging]] off and on again.
    Copy it first, then restart.

Ways to copy the file while Kefir Hub is still open: over [[MTP]] with a USB cable, or over [[FTP]]
(see [Share files with a PC](sharing.md)). Or exit Kefir Hub and read the microSD card in a PC: exiting keeps the file, only the next start empties it.

While [[Logging]] is on, every start shows [[Warning! Logs are enabled, Kefir Hub will run slowly!]]. This is expected.

<!-- shot: troubleshooting-logging | Settings, General category, Logging option set to On -->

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

## Kefir Hub looks frozen during a transfer {#kefir-hub-looks-frozen-during-a-transfer}

**The progress bar stops moving and the screen barely updates while installing or copying.**
During a transfer [[Boost CPU during transfer]] raises the processor speed and lowers the graphics speed, so the
screen can update only a few times per second. The transfer keeps going and finishes; the HOME button still works.

- Wait for the transfer to finish.
- If you want a smooth screen, turn off [[Tools]] → [[Settings]] → [[Install]] → [[Boost CPU during transfer]].
  Installs of compressed packages (NSZ, XCZ) can get slower.

## Common problems {#common-problems}

**Kefir Hub is slow overall.** Check that [[Logging]] is off.

*[[Applet Mode has limited memory. NSZ packages are unlikely to install. Use Title Mode for reliable installation.]]*
Kefir Hub was started from the Album and has little memory. Start it from its HOME Menu icon instead. To create the
icon, open [[Tools]], press **+** ([[Install & Share]]) and choose [[Install Title Mode forwarder]]. See [Getting started](getting-started.md).
Over MTP and FTP, games do not install there at all. Kefir Hub refuses the file. If there is no HOME Menu icon
yet, it offers to add one (on sysMMC it first asks if this is your main system). Then press HOME, open the icon and
send the file again. If you answer no, start any game while holding **R** and open Kefir Hub from there.

*[[Install failed: another installation is in progress.]]* Only one install runs at a time. Wait for the current one to finish.

*[[There is not enough free space on the selected storage.]]* Free up space, or choose another
[[Install location]] in [[Settings]] → [[Install]].

**A USB drive is not seen, or MTP disappears when you plug a drive in.** MTP and USB drives share the console's
USB port, so only one works at a time. Kefir Hub says [[MTP turned off to free the USB port]] or
[[USB storage turned off to free the USB port]]. Choose [[MTP]] in [[Settings]] → [[Network]], or [[USB storage]]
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
- an error box for an unexpected error can send a report to the developer; boxes for explained errors (no internet, not enough space, a failed download and similar) do not offer it
- the old line "If this message appears repeatedly, please open an issue." is gone from the box
- the first time such a box appears, Kefir Hub asks once: [[Ask each time]] (focused; **B** also picks it), [[Never]], [[Always]]; the answer is saved in [[Send error reports]]
- [[Ask each time]]: the box shows [[Press X to send a report to the developer.]]; **X** sends the report
- [[Always]]: Kefir Hub sends the report by itself when the box appears; the same error is sent at most once per session; no retry by itself
- [[Never]]: the box offers nothing
- while sending the box shows [[Sending the report...]]
- after sending the box shows the report code, `KH-` and five characters (the line "Report sent. Code: KH-XXXXX"); give this code to the developer in the support chat (t.me/xhrxhrxhr, also printed in the box) instead of looking for log files
- if the error is already fixed, the box says in which version and asks to update (the line "This error is fixed in <version>. Update Kefir Hub."); see [Update Kefir Hub](settings.md#update-kefir-hub)
- if sending fails, the box shows [[The report was not sent.]]; with [[Ask each time]] **X** sends again; with [[Always]] there is no second try by itself
- sent: error code and text, the versions (Kefir Hub, system firmware, Atmosphère, Kefir), the mode (applet or app, emuMMC or sysMMC), the interface language, the end of `/config/kefir/errors.txt`; the end of `/config/kefir/log.txt` only while [[Logging]] is on
- removed on the console before sending: addresses of private servers, logins and passwords, IP addresses, e-mail addresses, the console serial number and device ID, account IDs, profile nicknames in backup file names
- change the choice later: [[Settings]] → [[General]] → [[Send error reports]]
- STATE (v0.14.733): the receiving server is not switched on yet; until it is, every send ends with [[The report was not sent.]]
-->

<!-- TODO(verify): the owner confirms when the receiving server is switched on; until then do not publish this section as working -->

<!-- shot: troubleshooting-report-consent | The one-time question "Send error reports to the developer?" over an error box, three options Ask each time / Never / Always (console only: needs a real error) -->
<!-- shot: troubleshooting-report-offer | Error box with the line "Press X to send a report to the developer." (console only) -->
<!-- shot: troubleshooting-report-sent | Error box with the line "Report sent. Code: KH-XXXXX" (console only; needs the relay switched on) -->
<!-- shot: settings-send-error-reports | Settings, General category, the Send error reports option with its value -->

## Report a bug {#report-a-bug}

<!-- draft
- first choice: send the report from the error box (see [Send an error report](#send-an-error-report)) and tell the developer the report code
- for a problem without an error box, or when the report was not sent: GitHub issues as before, with the files below
-->

Report bugs on GitHub: <https://github.com/rashevskyv/kefir-hub/issues>

Include:

1. **Kefir Hub version.** It is shown in the top-left corner of the screen, above the screen title, and in
   [[Settings]] → [[General]] → [[About]].
2. **How you started Kefir Hub:** from the Album, or from its HOME Menu icon. And whether you run sysMMC or emuMMC.
3. **Steps:** what you did, what you expected, what happened instead. Exact error text or a screenshot.
4. **Files:** `log.txt` (see [Get the log](#get-the-log)), `errors.txt`, and a crash report if there was one.

<!-- shot: troubleshooting-version | Top-left corner of the main screen with the version number -->
