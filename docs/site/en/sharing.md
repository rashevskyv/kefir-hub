# Share files with a PC

Reach the files on the console's microSD card from a PC or phone: in a browser, with an FTP program, or with a USB
cable over MTP. Use it to copy screenshots, backups, logs or homebrew without taking the memory card out.

| Way | Connection | On the PC or phone | Section |
|---|---|---|---|
| Browser | Wi-Fi or LAN | Any browser | [Open the files in a browser](#web) |
| FTP | Wi-Fi or LAN | An FTP program (for example FileZilla or WinSCP) | [Connect over FTP](#ftp) |
| MTP | USB cable | The file manager (on Windows: File Explorer) | [Connect over MTP](#mtp) |

To install games this way, see [Install over the network](install/network.md) and [Install over MTP](install/mtp.md).
To move data to a second console, see [Console Transfer](console-transfer.md).

!!! warning
    The browser page has no password, and FTP lets anyone in with the default settings. While a server runs, anyone
    on the same network can read, upload and delete files on the whole microSD card. Use these servers only on your
    home network, stop the web server when you are done, and set an FTP login (see [FTP settings](#ftp-settings)).

## Open the files in a browser {#web}

**Where:** [[Tools]] → **+** → [[Install & Share]] → [[Web Server]]

1. Connect the console to Wi-Fi or LAN.
2. Open [[Tools]], press **+** and select [[Web Server]]. In Applet Mode, choose [[Start anyway]] in the panel that
   opens first (see [Install from a browser](install/network.md#browser)).
3. The [[Web Sharing Server]] window shows a QR code and the console's IP address, for example `http://192.168.50.69` (with a port when 80 is taken, for example `http://192.168.50.69:8080`), the address the QR code opens.
4. Scan the QR code with a phone, or type the address into a browser on a PC on the same network.

<!-- shot: sharing-web-server | Web Sharing Server window: QR code, the console IP address, "Press B to Stop Server" -->

If the address does not open, use the address shown in the window.

### What the page can do {#web-page}

The page **Kefir Hub Files** opens on the microSD card. If one folder is mounted (see [Share one folder](#mount)),
it opens on that folder. If USB drives are connected or several folders are mounted, it first lists these sources
and **sd** (the microSD card) to choose from.

<!-- shot: sharing-web-files | Browser: Kefir Hub Files page in list view, folder crumbs, toolbar with Add to Upload, Select All, Download Selected, Delete Selected, Queue -->

- Click a folder to open it. The path at the top takes you back.
- Click a file to download it. Pictures open in the browser.
- Tick files and folders, or use **Select All**. Then:
    - **Download Selected** adds them to the queue and downloads them one by one. A folder is downloaded file by
      file; the browser may ask whether to allow several downloads.
    - **Delete Selected** deletes them after you confirm.
- The **×** next to an item deletes it after you confirm.
- **Grid View** / **List View** switches the layout.
- **Add to Upload** picks files from the PC; **Queue** → **Start transfers** uploads them into the open folder.
  Game files are installed instead, unless you untick **Install directly** (see
  [Install from a browser](install/network.md#browser)).
- **Screenshots** opens the album page.

!!! tip
    For a very large file, click its name instead of using **Download Selected**. **Download Selected** keeps the
    whole file in the browser's memory until it is complete.

The page is in English only.

<!-- draft (v0.14.485): Saves section on the web page (Switch 1)
- new option [[Saves in web server]] in [[Settings]] → [[Network]], default Off
- On: the start page lists a source `Saves` (Game saves) next to `sd`; inside it game → save type → files, as on the MTP `Saves` drive
- inside a save: download, upload, replace and delete files and folders; each change is saved on the console at once; the game and save-type folders cannot be changed
- the option takes effect on the next page load, no restart
- with the option on (and no shared folder), the page opens on the source list instead of the microSD card
- back up the save first (see [Saves](saves.md))
-->

### Screenshots and videos {#album}

Click **Screenshots** on the page. The page **Kefir Hub Album** shows the console's album: `/Nintendo/Album` on
the microSD card, or the album of the emuMMC you booted.

- **All Screenshots** lists every picture and video with the game name, title ID, date and size.
- **Browse by Date** shows the album folders by year, month and day.
- Click a picture to open it full size and save it from the browser. Videos play on the page.
- **Delete** under an item, or **Select All** and **Delete Selected**, removes them from the console.
- **File Browser** goes back to the file page.

<!-- shot: sharing-web-album | Browser: Kefir Hub Album, All Screenshots tab, grid of screenshots with game names -->

### Stop the web server {#web-stop}

Press **B** on the [[Web Sharing Server]] window. Press **R3** to shrink the window to a badge and keep using
Kefir Hub while the server runs; press **R3** again to bring it back.

The server also stops by itself when the console goes offline or gets a new IP address
([[Web server stopped: the console went offline]], [[Web server stopped: the console's IP address changed]]).

## Connect over FTP {#ftp}

The FTP server runs in the background while Kefir Hub is open.

**Where:** [[Tools]] → [[Settings]] → [[Network]] → [[FTP]]

1. Turn [[FTP]] on. It stays on, and starts with Kefir Hub, until you turn it off.
2. Note the console's IP address at the top of the screen.
3. In the FTP program, connect to that address on port `5000`. With the default settings any user name and
   password work, also empty ones.

<!-- shot: sharing-ftp-settings | Settings, Network: FTP on, FTP settings, MTP, MTP storages, Nxlink -->

The top level of the server shows:

- the microSD card;
- `install`: game files copied here are installed (see [Install over FTP](install/network.md#ftp));
- the mounted folder, if you mounted one (see [Share one folder](#mount)).

<!-- TODO(verify): exact names the FTP program shows at the top level (sdmc / sdmc: / install). -->

System storage (NAND) is not shown over FTP.

!!! warning
    A game file (`.nsp`, `.nsz`, `.xci`, `.xcz`) or `.nro` copied to the top level of the server is installed, not
    saved. To store such a file on the microSD card, copy it into a folder.

### FTP settings {#ftp-settings}

**Where:** [[Tools]] → [[Settings]] → [[Network]] → [[FTP settings]]

| Option | What it does | Default |
|---|---|---|
| [[Anonymous (no login)]] | Lets anyone connect with any user name and password. | On |
| [[Username]] | User name the FTP program must use when [[Anonymous (no login)]] is off. | Not set |
| [[Password]] | Password for that user name. | Not set |
| [[Port]] | Port the server listens on, 1–65535. | `5000` |

To require a login, set [[Username]] and [[Password]], then turn [[Anonymous (no login)]] off. If both are empty,
the server still lets anyone in, so you cannot lock yourself out. Each change restarts a running server; connect the
FTP program again.

<!-- draft (Fire 1.1.2 port): NAND and contents over FTP (Switch 1 and Switch 2)
- new option [[Show NAND and contents]] on the [[FTP settings]] page, default Off
- On: the FTP root also lists `bis_user` and `bis_system` (the NAND partitions USER and SYSTEM) and `content_user`, `content_system`, `content_sdcard` (the installed contents folders)
- read and write; changing files there can break the console
- changing the option restarts a running FTP server; connect the FTP program again
- the other NAND partitions (calibration, safe mode) are not shown
-->

<!-- draft (v0.14.485): saves folder over FTP (Switch 1)
- new option [[Show Saves]] on the [[FTP settings]] page, default Off
- On: the FTP root lists a folder `saves` next to `sdmc`; inside it one folder per game, then one folder per save type (same names as the MTP `Saves` drive), then the save files
- inside a save: read, upload, replace, rename and delete files and folders; each change is saved on the console at once; the game and save-type folders cannot be changed
- a rename or move works only inside one save
- changing the option restarts a running FTP server; connect the FTP program again
- the game list is read again each time the `saves` folder itself is opened
- a save file larger than the save's journal fails while it is written (same limit as MTP)
- when a save file cannot be written, the console shows [[A save file was not written]]
- back up the save first (see [Saves](saves.md))
-->

## Connect over MTP {#mtp}

With a USB cable the console appears on the PC like a phone or camera. You copy files in the PC's file manager.

### Start MTP {#mtp-start}

<!-- draft
- since v0.14.545 the PC names a Switch 2 "Nintendo Switch 2" over MTP (a Switch 1 stays "Nintendo Switch")
- (v0.14.726) a phone on a USB-C cable that only gives power is not taken for a PC: the Hub does not start MTP for it and says [[A USB device gives power to the console but shows no files. If it is a phone, unlock it and choose "File transfer" in its USB notification.]]
- known problem: over a C-to-C cable the console sometimes does not see the phone at all; the cause is not known yet
-->

- **Handheld mode:** connect the console to the PC with a USB cable. After about two seconds MTP starts and the
  console shows [[Computer connected — MTP started]]. Unplug the cable to stop it.
- **By hand:** open [[Tools]], press **+** and select [[Mount MTP]]. You see [[MTP started]] and the entry changes
  to [[MTP: Active]]. Select it again to stop ([[MTP stopped]]). Connect the cable first; without it you see
  [[Failed to start MTP]].
- **Always on:** turn on [[Tools]] → [[Settings]] → [[Network]] → [[MTP]].

MTP and [[USB storage]] (USB drives connected to the console) use the same USB port. Turning MTP on turns USB storage
off, and the console shows [[USB storage turned off to free the USB port]].

<!-- shot: sharing-mtp-pc | Windows File Explorer showing the console with the drives microSD card and Games -->

### Drives the PC sees {#mtp-drives}

| Drive | What it holds | Shown by default |
|---|---|---|
| `microSD card` | The whole microSD card, read and write. | Yes |
| `Install (NSP, XCI, NSZ, XCZ)` | Game files copied here are installed. See [Install over MTP](install/mtp.md). Hidden when [[Install folders in Games]] is on. | Yes |
| `Saves` | Game saves, unpacked, read and write. | No |
| `NAND Saves (USER:/save)` | The raw save files of games in system memory, read and write. | No |
| `NAND System Saves (SYSTEM:/save)` | The raw save files of the system, read and write. | No |
| `Games` | Installed games, updates and DLC as NSP files. Copying one to the PC makes a dump of it. Deleting a game removes it from the console. With [[Install folders in Games]] on, a game file copied into [[Install to SD]] or [[Install to NAND]] is installed there, see [Install over MTP](install/mtp.md). | Yes |
| A folder you added | That folder of the microSD card as its own drive. | — |
| A mounted folder | The folder you mounted from the File Browser (see [Share one folder](#mount)). | — |

<!-- draft (v0.14.393): Saves drive is writable
- Drive `Saves` (was read-only); toggle [[Show saves]] (was "Show Saves (read-only)").
- Inside a save folder (game → user or Device/BCAT/Cache → files) the PC can copy files in, overwrite, rename, delete and make folders. Each change is saved on the console at once.
- The game and save-type folders cannot be changed. A file cannot be moved to another save.
- A save the Hub cannot open for writing (likely: a game that is running) opens read-only, and changes to it fail on the PC. Close the game first. (switch: pending)
- If saving a copied file on the console fails, the PC still shows the copy as done; the console shows [[MTP: a save file was not written]].
- Back up the save first (see Saves).
-->

!!! warning
    The two NAND drives give direct write access to save data in system memory. A wrong file copied there can break
    a game's saves or the system. Back up saves first (see [Saves](saves.md)) and leave these drives off unless you
    know you need them.

### MTP storages {#mtp-storages}

**Where:** [[Tools]] → [[Settings]] → [[Network]] → [[MTP storages]]

| Option | What it does | Default |
|---|---|---|
| [[Show microSD card]] | Shows the microSD card drive. | On |
| [[Show Install folder]] | Shows the install drive. | On |
| [[Install folders in Games]] | Puts [[Install to SD]] and [[Install to NAND]] into the `Games` drive and hides the install drive. | Off |
| [[Show saves]] | Shows the unpacked saves drive. | On |
| [[Show NAND Saves (USER:/save)]] | Shows the raw game saves drive. | Off |
| [[Show NAND System Saves (SYSTEM:/save)]] | Shows the raw system saves drive. | Off |
| [[Show Games]] | Shows the installed games drive. | On |
| [[Dump format]] | How the games drive lists games, see below. | [[Both]] |
| [[microSD card name]] | Your own name for the microSD card drive. | `microSD card` |
| [[Install folder name]] | Your own name for the install drive. | `Install (NSP, XCI, NSZ, XCZ)` |
| [[Add folder]] | Pick a folder on the microSD card; it becomes its own drive. | |
| *each added folder* | Select it and choose [[Remove]] at [[Remove this folder from MTP?]] to remove it. | |

<!-- draft (Fire 1.1.2 port): contents drives over MTP; NAND saves drives on Switch 2
- new option [[Show contents folders]] on the MTP storages page, default Off
- On: three more drives: `Contents (microSD card)`, `Contents (NAND user)`, `Contents (NAND system)`, with the raw .nca folders of installed content
- read and write; changing files there can break the console
- [[Show NAND Saves (USER:/save)]] and [[Show NAND System Saves (SYSTEM:/save)]] are now on Switch 2 too
- changing an option restarts MTP; the PC sees the drives again
-->

A change restarts a running MTP connection. If every drive is off, MTP does not start and you see
[[No MTP storages enabled]].

[[Dump format]] values:

| Value | What the games drive shows |
|---|---|
| [[Compatible dump]] | One NSP per game with base game, update and DLC together. |
| [[Separate files]] | A folder per game, with the base game, update and each DLC as separate NSP files. |
| [[Both]] | Three folders: `Merged` (as [[Compatible dump]]), `Separate` (as [[Separate files]]) and `Forwarders` (HOME Menu forwarders). |

With [[Separate files]] or [[Both]], each game folder also has a `Mods` folder. It is the game's
`/atmosphere/contents/<Title ID>/` folder on the microSD card (mods and cheats): copy mods into it or out of it, rename
or delete them, like on the SD card drive. The NSP files next to it stay read-only.

<!-- draft (v0.14.401): mods folder in Merged
- With [[Compatible dump]] or [[Both]], `Merged` (with [[Compatible dump]]: the drive root) also has a folder [[Mods]].
- It has one folder per installed game that has a `/atmosphere/contents/<Title ID>/` folder on the microSD card, named like the game: `<name> [Title ID]`. Inside are that folder's files: `romfs`, `exefs`, `cheats` and so on. Copy, rename or delete them like in the `Mods` folder of a `Separate` game.
- Copy the whole `Merged` folder to the PC: you get the merged dumps and their mods. Copy it back into the drive `Install (NSP, XCI, NSZ, XCZ)`: the games install and the mods and cheats go back to `/atmosphere/contents/<Title ID>/`. See [Install over MTP](install/mtp.md#install).
-->

<!-- draft (v0.14.493): game cards and Switch 2 on the Games drive
- a game on the game card in the slot is listed like an installed game: Switch 1 in `Merged` and `Separate` (NSP), Switch 2 as `.nup`
- a card put in or taken out while MTP runs: open or refresh the drive on the PC to see the change
- Switch 2: the drive root has one `<game>.nup` per game (base, update and DLC) and the [[Mods]] folder; no `Separate`, no `Forwarders`, no [[Dump format]] option
- Switch 2: a game appears when it is prepared. The corner badge [[Preparing games for MTP (NUP)]] prepares a game on a game card (also a card put in while MTP runs) and the game Kefir Hub was started from
- Switch 2 (v0.14.780): the badge does not prepare another digital game: the system gives its files only with the game's license, and Kefir Hub asks for a license only when you copy a game. Dump that game once as [[NUP]] in [[Games]]; it is on the drive after that. After the game gets an update, dump it again. The system can refuse the license also for a dump; then start Kefir Hub from that game, and the badge prepares it
- Switch 2 (v0.14.780): a game the system refused is not tried again on every start
- (switch: pending)
-->

<!-- draft (v0.14.344): delete a game over MTP
- Drive `Games` (was `Games (read-only)`); toggle [[Show Games]] (was "Show Games (read-only)").
- Delete a game's NSP in the drive root or `Merged`, or a forwarder in `Forwarders`, or a game folder in `Separate`: the Hub removes the game from the console, like Delete in the Games menu. Saves stay.
- Delete a single NSP inside a `Separate` game folder: the Hub removes only that component (base, update or DLC) and keeps the rest of the game. Saves stay.
-->

<!-- draft (v0.14.534): archives and microSD bundles copied over MTP
- When a copy to the `microSD card` drive ends (the [[Copying via MTP]] box closes), the Hub looks at what arrived. Other drives (Install, Saves, Games) are not checked.
- One archive (zip, rar, 7z, tar, gz, xz, bz2): the Hub asks [[Extract the archive copied over MTP?]]. **A** on [[Extract]] opens the choices of the file browser: [[Show contents]] (lists the files in the archive), [[Replace existing files]] (off: files that are already there are kept), [[Extract here]] (the folder of the archive), Extract to a folder named after the archive, [[Extract to root]] and [[Extract to...]] (the file browser opens; pick the folder and confirm [[Extract to this folder?]]).
- Several archives: the list [[Archives copied over MTP]]; **A** on an archive opens the same choices for it. A split archive (name.part1.rar, name.7z.001) is one entry.
- A microSD bundle (a file `*.kefir-sd.tar` or `*.kefir-sd.zip`, optionally with `.kefir/rules`) is installed at once, with a progress box and the same rules as the DBI USB path; Nintendo, emuMMC and bootloader are never written, existing save data is kept. After the install the Hub asks [[Delete the installed file?]] ([[Keep]] / [[Delete]], B keeps). A kept bundle is listed in `/config/kefir/inbox_kept.txt` (name and size) and is not installed again at start; a new file with the same name and another size is. One that fails stays and the error is shown.
- At start the Hub asks [[Install the microSD bundles from /_install/?]] when that folder holds bundles (name order).
-->

<!-- shot: sharing-mtp-storages | Settings, MTP storages page with the Show toggles, Dump format = Both, names and Add folder -->

## Share one folder {#mount}

You can share one folder of the microSD card on its own. It then shows up as an extra drive over MTP, as an extra
folder at the top of the FTP server, and as the start page of the web server.

**Where:** [[Tools]] → [[File Browser]] → **+** → [[Mount]]

1. In the File Browser, highlight the folder (or select several with **X**). With nothing highlighted, the open
   folder is used.
2. Press **+** and select [[Mount]].
3. The [[Mount over...]] list names the folder and offers:
    - **MTP**: the folder appears as its own drive on the PC.
    - **FTP**: turns the FTP server on if it is off. The folder appears at the top level of the server. The
      console shows the FTP address, for example `ftp://192.168.1.5:5000 (games)`.
    - **HTTP**: starts the web server. Its page opens on that folder.

   A way that already serves a folder shows its name, for example **MTP: games**.

<!-- shot: sharing-mount-popup | File Browser, Mount over... list with MTP, FTP, HTTP for the folder "games" -->

There is one mounted folder for all three ways: mounting it over one shows it on the others too. To stop, press
**+** in the File Browser and select [[Unmount]]. The mount is also forgotten when Kefir Hub closes.

Over MTP you can also mount a game's content or a ZIP archive opened in the File Browser. FTP and the web server
can only share folders of the microSD card ([[Only microSD folders can be shared over FTP]]).

!!! warning
    Mounting does not hide the rest of the card. The web page and the FTP server still reach every folder on the
    microSD card.

The File Browser also has [[Advanced]] → [[StartWebServer]], which starts the web server on the open folder.

## Send homebrew with nxlink {#nxlink}

For homebrew developers: the `nxlink` tool from devkitPro sends a `.nro` from a PC to the console and starts it.

**Where:** [[Tools]] → [[Settings]] → [[Network]] → [[Nxlink]] (on by default)

1. Keep Kefir Hub open on the console.
2. On the PC, run `nxlink` with the `.nro` file. Use `-a` and the console's IP address if it does not find the
   console.
3. The console shows [[Nxlink Connected]], [[Nxlink Upload]] and [[Nxlink Finished]]. The file is saved to
   `/switch/` and started.

Anyone on your network can send and start an app this way. Turn [[Nxlink]] off if you do not use it.

## Problems {#problems}

**[[Web Server]] is grey.** The console has no network connection. Press it anyway: Kefir Hub says
[[The console has no internet connection.]] and offers to connect.

**The browser cannot open the address.** Type the address shown in the window instead.

**The page does not open at all.** The PC or phone is on another network, or on a guest Wi-Fi that keeps devices
apart. Connect both to the same home network. If Kefir Hub showed
[[Web listener started, but its local self-test failed; check the log or use Title Mode]], start Kefir Hub in Title
Mode and try again.

**The page stopped working.** The server stopped because the console went to sleep, lost Wi-Fi or got a new IP
address. Start [[Web Server]] again and use the new address.

**The FTP program cannot connect.** Check that [[FTP]] is on, that you use the console's current IP address and the
port from [[FTP settings]] (`5000` by default), and that both devices are on the same network.

<!-- draft
- If an earlier homebrew app leaves the console's socket buffers in use, the FTP port stays closed while the Hub retries. The network log records the first failure in each outage.
- If the web server is reachable by IP but kefir.local is missing, use the IP shown by the Hub. The name can recover when socket buffers become available.
-->

**The FTP login is refused.** [[Anonymous (no login)]] is off. Use the [[Username]] and [[Password]] from
[[FTP settings]], or turn [[Anonymous (no login)]] on.

**The PC does not show the console over MTP.** MTP starts by itself only in handheld mode. Start it with
[[Mount MTP]] after you connect the cable. Use a cable that carries data, not only power.

**[[No MTP storages enabled]]** Turn on at least one drive in [[MTP storages]].

**A USB drive disappeared when MTP started.** MTP and USB drives share the port. Turn MTP off to use the drive
again.

**The FTP program was disconnected.** Changing [[FTP settings]] or mounting a folder over FTP restarts the server.
Connect again.

Every web window of the Hub (Web Sharing Server, Console Transfer, typing from a phone or PC, the SteamGridDB API key) shows the IP address that the QR code opens. Under it, a small line [[Or open:]] shows the name `kefir.local`, for example `kefir.local/input`. The IP address always works. The name works on a PC or an iPhone; on many Android phones it does not resolve.
