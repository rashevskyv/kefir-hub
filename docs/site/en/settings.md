# [[Settings]]

Settings change how Kefir Hub itself behaves: language, updates, network servers, install and dump defaults.
Console-wide Kefir switches are a separate screen, see [Kefir settings](kefir-settings.md).

**Where:** [[Tools]] → [[Settings]]. Also: in [[Tools]] press **+** ([[Install & Share]]) → [[Settings]].

<!-- shot: settings-overview | Settings screen, General category selected on the left, its options on the right -->

## Move around the settings screen {#move-around-the-settings-screen}

The left column lists categories, the right column lists the options of the selected category.
Each option shows its name, a one-line description under it, and its current value on the right.

1. Press **D-pad** up and down to pick a category.
2. Press **D-pad** right (or **A**) to move into the options.
3. Press **A** on an option. An on/off option switches at once; other options open a list or a keyboard.
4. Options marked as folders open a sub-page in the right column. Press **B** to go back one level.
5. Press **D-pad** left or **B** to return to the categories, and **B** again to leave [[Settings]].

**L** and **R** jump a page, **ZL** and **ZR** jump to the first and last entry. Touch works too.

Changes are saved to the microSD card as soon as you make them. There is no Save button.

## [[General]] {#general}

| Option | What it does | Default |
|---|---|---|
| [[Language]] | Interface language. After a change Kefir Hub asks [[Restart Kefir Hub?]]; choose [[Restart]] to apply it everywhere. | Asked on first start |
| [[12 Hour Time]] | Shows the clock in 12-hour format. | Off |
| [[Clock sync]] | Corrects the console clock from an internet time server in the background. | On |
| [[L button on the main screen]] | What **L** opens or starts on the [[Homebrew]] tab. See [L button on the main screen](#l-button). | [[Off]] |
| [[Show first-run hints again]] | Shows the one-time hints for the main screen, [[Tools]] and [[Kefir Settings]] again. |  |

The [[Language]] list includes Hungarian (Magyar). That translation is not complete, so some texts appear in English.

### L button on the main screen {#l-button}

**Where:** [[Settings]] → [[General]] → [[L button on the main screen]]

This option chooses what **L** does on the [[Homebrew]] tab. With [[Off]], **L** turns the list one page back.

Press **A** to open the page of choices, then press **A** on a row to pick it. A green tick marks the current choice. **B** goes back without a change.

- [[Tools]]: any tile of the [[Tools]] tab. [[Game Tools]], [[Software]], [[Tools]] and [[Console Transfer]] each open a page of their rows, with [[The whole menu]] first.
- [[Install & Share]]: the panel itself, [[Web Server]], [[MTP]], [[FTP]], [[PC Install (USB)]] or [[Ownfoil]].

For [[MTP]] and [[FTP]], **L** turns the server on or off and shows a message. For [[Web Server]], Kefir Hub connects to the network first when the console is offline.

[[Remove parental controls]] is not in the list, because it works at once without a question. [[Kefir Settings]] is in the list only on a console with Kefir. A choice that your console does not have works as [[Off]].

The foot of the [[Homebrew]] tab shows **L** with the name of your choice. **R** still opens [[Tools]], and on the [[Tools]] tab **L** still goes back.

<!-- shot: settings-l-button | the L button page: Off ticked, the Tools tiles, Install & Share -->

## [[Appearance]] {#appearance}

| Option | What it does | Default |
|---|---|---|
| [[Theme]] | Picks the Kefir Hub theme from the installed ones. See [Themes](themes.md). | Onyx |
| [[Animated background (Onyx)]] | The moving topographic lines behind the menus. Only with the theme "Onyx". | On |
| [[Animated waves]] | Animated waves in the bottom bar. | On |
| [[Switch 2 cursor]] | Draws the selection cursor as a turning four colour ring, like on Switch 2. | Off |
| [[Text scroll speed]] | How fast long labels scroll: [[Slow]], [[Normal]], [[Fast]]. | [[Normal]] |
| [[Screensaver]] | When the screensaver starts and what it shows. Sub-page: see [[[Screensaver]]](#screensaver). |  |
| [[Screen during long work]] | What **−** and idle time do while a long task runs. Sub-page: see [[[Screen during long work]]](#screen-off-during-installs). |  |

### [[Screensaver]] {#screensaver}

**Where:** [[Settings]] → [[Appearance]] → [[Screensaver]]

| Option | What it does | Default |
|---|---|---|
| [[Idle screensaver]] | When nothing runs in Kefir Hub and you press nothing, shows a drifting clock with the date and battery. Set to [[Off]], 30 s, 1, 2, 3, 5 or 10 min. Any button wakes it; the console still goes to sleep by its own timer. | 3 min |
| [[Preview]] | Shows the screensaver at its real brightness. Any button exits. | |
| [[OLED mode]] | Leaves the empty part of the progress bar black, so only useful pixels are lit. | On |
| [[Screen type]] | Selects [[Auto]], OLED, or LCD. [[Auto]] only detects the Switch OLED hardware model and shows "[[Auto]] (OLED)" or "[[Auto]] (LCD)". Choose OLED for an aftermarket OLED panel such as Retro Remake SUPER7 OLED or SUPER5 OLED on a Lite, because Kefir Hub cannot read the panel. | [[Auto]] |
| [[Show on screensaver]] | One switch per item: [[Clock]], [[Status]], [[Package counter]], [[Current file]], [[Progress bar]], [[Average speed]], [[Time remaining]], [[Elapsed time]], [[Battery]], [[Errors]], [[Speed graph]]. | all On |

During battery calibration, the drain screensaver shows the readout page at full brightness and ignores [[Minus button]] and [[Brightness]]. On an OLED panel it lights the whole screen near white in slowly moving tints with a dark readout (a lit OLED pixel draws power), while on an LCD panel the screensaver stays black at 100 % brightness.

### [[Screen during long work]] {#screen-off-during-installs}

**Where:** [[Settings]] → [[Appearance]] → [[Screen during long work]]

While the install queue runs, press **−** to darken the screen. These options set what happens.

| Option | What it does | Default |
|---|---|---|
| [[Minus button]] | [[Lower brightness]], [[Turn off backlight]], or [[Screensaver]] (a black screen with a small moving readout). | [[Screensaver]] |
| [[Inactivity timeout]] | Starts the screen-off mode by itself after no input for [[Off]], 30 s, 1, 2, 3, 5 or 10 minutes during an install, or while a small transfer window is open (a copy over MTP to or from the PC, a queue install, or an update download). Any button brings the window back; a minimised window never starts it. After the queue has finished, the screen always turns off after 60 s without input. | [[Off]] |
| [[Brightness]] | Panel brightness while the screen is lowered: 1–50 %. Ignored when the backlight is off. | 10 % |

## [[Games]] {#install}

Install and dump defaults. Switch 1 only. What each option does is on the [Install](install/index.md) page.

!!! warning
    Installing games can get the console banned. On sysMMC, Kefir Hub warns before every install.

| Option | Default |
|---|---|
| [[Install location]] | [[Automatic]] |
| [[If already installed]] | [[Skip]] |
| [[What to install]] | sub-page |
| [[Verification and conversion]] | sub-page |
| [[Game restrictions]] | sub-page |
| [[Space, speed and queue]] | sub-page |
| [[Dump]] | sub-page |

### [[What to install]] {#what-to-install}

| Option | Default |
|---|---|
| [[Base game]] | On |
| [[Updates]] | On |
| [[DLC]] | On |
| [[DLC updates]] | On |
| [[Tickets]] | On |
| [[Install tickets only]] | Off |
| [[Several updates of one game]] | [[Newest]] |
| [[Allow downgrade]] | Off |

### [[Verification and conversion]] {#verification-and-conversion}

| Option | Default |
|---|---|
| [[Verify file integrity]] | Off |
| [[Verify Nintendo signature]] | Off |
| [[Ignore origin flag]] | Off |
| [[Convert ticket on install]] | On |
| [[Install without ticket]] | Off |
| [[Re-encrypt to master key 0]] | Off |
| [[Lower required firmware]] | On |

### [[Game restrictions]] {#game-restrictions}

| Option | Default |
|---|---|
| [[Start without linked account]] | Off |
| [[Allow screenshots]] | Off |
| [[Allow video capture]] | Off |

They patch each installed game's restrictions (see [Game restrictions](games.md#game-restrictions)); they need sigpatches.

### [[Space, speed and queue]] {#space-speed-and-queue}

| Option | What it does | Default |
|---|---|---|
| [[Reserve free space (system)]] | Free space to keep on system memory when an install is planned, in MB (0 to 32768). | 500 MB |
| [[Reserve free space (microSD)]] | Free space to keep on the microSD card when an install is planned, in MB (0 to 32768). | 500 MB |
| [[Speed up install and compression]] | Raises the CPU clock while games are installed or compressed. | On |
| [[Remember queue changes]] | Keeps options changed in the queue for later installs. | On |
| [[Ban warning on sysMMC]] | Warns before every install on sysMMC. | On |

[[Speed up install and compression]] lowers the graphics clock, so the screen can look frozen
while a game is installed or compressed. See [Kefir Hub looks frozen](troubleshooting.md#kefir-hub-looks-frozen-during-a-transfer).

### [[Dump]] {#dump}

How game dumps are named and sent. Dumping itself is described on [Games](games.md).

| Option | What it does | Default |
|---|---|---|
| [[Create nested folder]] | Puts each game dump in its own folder. | On |
| [[Name XCI folder like the file]] | Adds `.xci` to the dump folder name; some devices read the dump only when folder and file names match. | On |
| [[Trim XCI]] | Removes unused space from XCI dumps. | Off |
| [[Label trimmed XCI]] | Marks trimmed XCI files in their names. | Off |
| [[USB transfer stream]] | Streams the dump over USB. This one is not saved: it is back on after every start. | On |
| [[Convert ticket on dump]] | Converts a personalized ticket to a common one while dumping. | On |

## [[Saves]] {#saves}

Options for the [[Saves]] screen: what it lists, where backups go, and WebDAV sync.
All of them are explained on the [Saves](saves.md) page.

| Option | Default |
|---|---|
| [[Default location]] | first storage in the list |
| [[Compress backup]] | On |
| [[Auto backup]] | sub-page |
| [[Server copies]] | sub-page |
| [[What to show]] | sub-page |
| [[Backup folders]] (sub-page) | none |

### [[Server copies]] {#server-copies}

| Option | Default |
|---|---|
| [[Save sync location]] | [[None]] |
| [[Send to server]] | [[All new backups]] |
| [[Include remote backups]] | Off |

### [[What to show]] {#what-to-show}

| Option | Default |
|---|---|
| [[Installed game saves]] | On |
| [[Deleted game saves]] | On |
| [[Backups]] | Off |

## [[Homebrew]] {#homebrew}

| Option | What it does | Default |
|---|---|---|
| [[Program folders]] | Sub-page: extra microSD folders scanned for homebrew apps, besides `/switch`. [[Add folder]] picks one; select a folder to remove it. See [Homebrew](homebrew.md). | none |
| [[Forwarders]] | Sub-page: defaults for HOME Menu forwarders you create. See [Forwarder defaults](#forwarder-defaults). Switch 1 only. | |
| [[Replace hbmenu on exit]] | On exit, Kefir Hub copies itself over `/hbmenu.nro`, so the Album opens Kefir Hub. When you turn it off, Kefir Hub offers [[Restore hbmenu?]]; choose [[Restore]] to put the original hbmenu back from `/switch/hbmenu.nro`. | Off |

### Forwarder defaults {#forwarder-defaults}

**Where:** [[Settings]] → [[Homebrew]] → [[Forwarders]]

[[Address space]] or [[Address Space]] includes [[42-bit]], which is the widest option (called "42 Bit" in DBI). It requires firmware 23.0.0 or newer; on an older firmware, a 42-bit forwarder does not start. [[Automatic]] is the default and uses 39-bit. If a tile created with 42-bit does not open, delete it and create it again. In the forwarder editor, the value cycles through 42-bit, 39-bit, 36-bit, 32-bit, and 32-bit (no alias), then back to 42-bit. Selecting 42-bit is an explicit choice, and the hint notes that it may not start.

| Option | What it does | Default |
|---|---|---|
| [[Ask every time]] | Opens the forwarder editor each time you create a forwarder, instead of using the defaults below. | Off |
| [[Address space]] | [[Automatic]] (uses 39-bit), [[36-bit]] for compatibility, [[39-bit]], or [[32-bit]] / [[32-bit (no alias)]] for apps such as Wine-NX or Box64. | [[Automatic]] |
| [[CPU cores]] | [[3 cores]] or [[4 cores]]. Choosing 4 shows a warning: core 3 is shared with system services and some homebrew may lag. | [[3 cores]] |
| [[Profile selection]] | Asks for a user profile when the forwarder starts. | Off |
| [[Screenshots]] | Lets the Capture button take screenshots inside the forwarder. | On |
| [[Video capture]] | Lets holding Capture record video inside the forwarder. Needs [[Screenshots]] on. | On |
| [[svcDebug]] | Kernel debug permission: [[Automatic]] (on with Atmosphère 1.8.0 and newer), [[Enabled]], [[Disabled]]. | [[Automatic]] |
| [[SteamGridDB API key]] | Your key for looking up forwarder icons. The console shows a QR code; open it on a phone and paste the key there. When a key is set, **A** offers [[Remove]] or [[Replace]]. | [[Not set]] |

## [[PC access]] {#network}

Servers that let a PC reach the console. Details: [Share files with a PC](sharing.md).

| Option | What it does | Default |
|---|---|---|
| [[FTP]] | The FTP server. Sub-page: see [[[FTP]]](#settings-ftp). |  |
| [[Web server]] | The web server. Sub-page: see [[[Web server]]](#settings-web). |  |
| [[MTP]] | The MTP server (USB cable to a PC). Sub-page: see [[[MTP]]](#settings-mtp). |  |
| [[PC Install on connect]] | When a computer is plugged in, Kefir Hub first asks for a USB install app (DBI Backend, ns-usbloader, Goldleaf) for a few seconds and opens [[PC Install (USB)]] if one answers. Otherwise MTP starts as before. Since v0.14.754, also available on Switch 2 for game updates only. See [PC Install over USB](install/usb.md#auto-open). | On |
| [[USB 3.0]] | Switch 2 only, next to [[PC Install on connect]]: a switch that sets the console's own system flag for the USB port, not Atmosphère. [[Off]] connects the port to a PC at USB 2.0 only, for MTP problems with some cables and ports. After changing it, a dialog states the setting is saved and works only after a reboot, and asks to reboot now: [[Later]] or [[Reboot]]. | The console's own setting (On) |
| [[Nxlink]] | Lets you send `.nro` files from a PC with the nxlink tool (for homebrew developers). | On |

A dot on the [[FTP]], [[Web server]] and [[MTP]] folders is green while the server runs and red while it does not.

### [[FTP]] {#settings-ftp}

| Option | What it does | Default |
|---|---|---|
| [[FTP]] | Runs the FTP server in the background. | On |
| [[Anonymous (no login)]] | Allows a connection without a username or password. | On |
| [[Username]] | Used when anonymous access is off. |  |
| [[Password]] | Used when anonymous access is off. |  |
| [[Port]] | The port of the FTP server. | 5000 |
| [[Show Saves]] | A folder with decrypted game saves. Switch 1 only. See [FTP settings](sharing.md#ftp-settings). | Off |
| [[Show NAND and contents]] | The NAND partitions USER and SYSTEM and the installed contents folders. Changing files there can break the console. | Off |

### [[Web server]] {#settings-web}

| Option | What it does | Default |
|---|---|---|
| [[Web server]] | Runs the web server in the background. Off: it runs only while its window is open. See [Share files with a PC](sharing.md#web-page). | Off |
| [[Saves in web server]] | Adds the game saves to the web page. Switch 1 only. See [Share files with a PC](sharing.md#web-page). | Off |
| [[Upload connections]] | Press **A** to pick [[Off]], 2, 3, 4, 6, or [[Auto]]. Web server only: the browser sends one file in 1 MB parts over several connections at once, which can be faster over Wi-Fi. [[Auto]] picks 1 to 6 connections by measuring upload speed. [[Off]] uses one connection. Takes effect on the next upload. A game installed directly from the browser uses the same connections and reads its parts in order as they arrive. | [[Auto]] |

### [[MTP]] {#settings-mtp}

The drives the PC sees, their names, the dump format and your own folders are on the [Share files with a PC](sharing.md) page.

| Option | What it does | Default |
|---|---|---|
| [[MTP]] | Runs the MTP server (USB cable to a PC) in the background. Turning it on turns [[USB storage]] off, because both need the USB port. | On |

## [[Sources]] {#sources}

Network locations and USB drives you browse and install from. Details: [File browser](file-browser.md).

| Option | What it does | Default |
|---|---|---|
| [[+ Add network location]] | Adds an SMB, NFS, WebDAV, FTP or HTTP location. For FTP, the [[Server IP / Hostname]] field accepts "host:port" (for example 192.168.1.5:2121): the digits after the colon become the port and are written to the [[Port]] row, with the notice [[Port taken from the address:]]. A bare IPv6 address, a port of 0 or above 65535 stay as typed. The [[Port]] row asks with the console's number pad only (1 to 5 digits). WebDAV and HTTP keep the port inside the URL. | |
| *each saved location* | **A** opens it in the file browser (or its edit page if it is not set up yet). **+** ([[Options]]) offers [[Connect]], [[Edit]], [[Rename]], [[Test Connection]], [[Properties]], [[Delete]]. | |
| [[USB storage]] | Mounts USB drives connected to the console next to the microSD card. Turning it on turns [[MTP]] off. | On |
| [[USB storage read-only]] | Protects connected USB drives from changes. Turn it off to write, rename, delete and install to them. | Off |
| *each connected drive* | Shows whether the drive is mounted read-only or writable. | |

By default both [[MTP]] and [[USB storage]] are on: a computer on the cable gets MTP, a USB drive gets mounted.

<!-- draft
- from v0.14.864 [[USB storage]] off is a full off: Hub does not open a connected drive and does not show it in [[File Browser]] → [[Sources]]. Before, a drive could still mount
- a phone connected by cable still shows when [[USB storage]] is off (Switch 1)
-->

<!-- TODO(verify): does changing USB storage read-only apply to a drive that is already connected, or only after reconnecting it? -->

<!-- shot: settings-sources | Sources category with one network location and one USB drive listed -->

## [[About Hub]] {#about-hub}

<!-- shot: settings-about-hub | Settings, About Hub category: About, Auto-update, error reports, For developers -->

| Option | What it does | Default |
|---|---|---|
| [[About]] | Shows the installed version and the release notes of the latest version. | |
| [[Auto-update]] | How new versions are installed. Sub-page: see [[[Auto-update]]](#update-kefir-hub). |  |
| [[Do not send error reports]] | Stops Kefir Hub from sending a report to the developer when an unexpected error appears. See [Send an error report](troubleshooting.md#send-an-error-report). | Off |
| [[For developers]] | Logging and scripted input. Sub-page: see [[[For developers]]](#for-developers). |  |
| [[Restart Kefir Hub]] | Closes and reopens Kefir Hub. | |
| [[Exit]] | Closes Kefir Hub. | |

<!-- shot: settings-do-not-send-error-reports | Settings, About Hub category, the Do not send error reports toggle (no PNG needed) -->

### Update Kefir Hub {#update-kefir-hub}

**Where:** [[Settings]] → [[About Hub]] → [[Auto-update]]

| Option | What it does | Default |
|---|---|---|
| [[When to install]] | [[Off]]: never check. [[Silent]]: download in the background, then ask to restart. [[Ask]]: show a window with [[Later]], [[Skip this update]] and [[Update]] when a new version is found. | [[Silent]] |
| [[Apps and folders]] | The same choice for your other apps and synced folders. | [[Off]] |
| [[Skipped version]] | Appears only after you skipped a version. Press **A** to be asked about it again. | |

Kefir Hub looks for a new version at the start. If the console was offline, it looks again when the network comes up. For the questions and the update by hand, see [Updater](updater.md).

The [[About]] window shows the version and the release notes. When a newer version exists, it has the button [[Update Kefir Hub]] or [[Restart Kefir Hub]]. Press **X** ([[Refresh notes]]) if the notes did not load.

<!-- shot: settings-about | About Kefir Hub window with version and release notes -->

### [[For developers]] {#for-developers}

| Option | What it does | Default |
|---|---|---|
| [[Logging]] | Writes a log to `/config/kefir/log.txt`. Slows Kefir Hub down; turn it on only to report a problem. See [Get the log](troubleshooting.md#get-the-log). | Off |
| [[Scripted input]] | For developers: Kefir Hub presses the buttons listed in `/config/kefir/demo/input.txt`. Leave it off in normal use. | Off |

## Where settings are stored {#where-settings-are-stored}

All options on this page are kept in one file on the microSD card: `/config/kefir/config.ini`.
Other files in `/config/kefir/`:

| File or folder | What it holds |
|---|---|
| `locations.ini` | Your network locations from [[Sources]]. |
| `themes/`, `i18n/` | Installed themes and translations. |
| `log.txt`, `errors.txt` | Logs, see [Troubleshooting](troubleshooting.md#get-the-log). |

The rest of the card is described in [What is on the microSD card](card-contents.md).

If you used Sphaira before, Kefir Hub moves an old `/config/sphaira/` folder to `/config/kefir/` on first start,
unless `/config/kefir/` already exists.

## Reset settings to defaults {#reset-settings-to-defaults}

There is no reset button. Delete the settings file instead.

1. Open [[Settings]] → [[About Hub]] → [[Exit]].
2. Turn the console off, put the microSD card into a PC and delete `/config/kefir/config.ini`.
3. Put the card back and start Kefir Hub. It asks for the language again; every other option is back at its default.

Network locations survive this, because they are in `locations.ini`.

!!! warning
    Delete only `config.ini`. Do not delete the whole `/config/kefir/` folder: it also holds data that
    account and profile restores need.

Deleting the file from Kefir Hub's own file browser does not work reliably: Kefir Hub writes to `config.ini` when it closes.

## Problems {#problems}

**An option has no effect after I change it.** [[Language]] needs a restart; choose [[Restart]] when asked.
[[MTP]] and [[USB storage]] switch each other off: Kefir Hub shows [[MTP turned off to free the USB port]] or
[[USB storage turned off to free the USB port]]. Pick the one you need.

**Every install asks for confirmation.** The console runs sysMMC and [[Ban warning on sysMMC]] is on. Choose [[Install]] to install. Choose [[Don't show again]] to stop the warning. See [Install](install/index.md#ban-warning).

*Kefir Hub shows [[Warning! Logs are enabled, Kefir Hub will run slowly!]] at every start.* Turn [[Logging]] off.

**The web server does not start by itself.** [[Settings]] → [[PC access]] → [[Web server]] → [[Web server]] runs it in the background, but not in Applet Mode. Start Kefir Hub from its HOME Menu icon. The server starts a few seconds after the console goes online, and a **WEB** badge appears in the top bar. Open `http://kefir.local` or the console's IP address in a browser.
