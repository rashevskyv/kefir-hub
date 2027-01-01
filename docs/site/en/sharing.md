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
3. The [[Web Sharing Server]] window shows a QR code and the address of the console, for example `http://192.168.50.69`. If port 80 is taken, the address also has a port, for example `http://192.168.50.69:8080`.
4. Scan the QR code with a phone, or type the address into a browser on a PC on the same network.

<!-- shot: sharing-web-server | Web Sharing Server window: QR code, the console IP address, "Press B to Stop Server" -->

### What the page can do {#web-page}

What the page **Kefir Hub Files** shows first depends on what you share:

- Only the microSD card: the page opens on the card.
- One mounted folder (see [Share one folder](#mount)): the page opens on that folder.
- Several sources: the page lists them, and you choose one. The sources are the mounted folders, USB drives, a phone, the saves (see below) and **sd**, the microSD card.

Network locations are not shown on the page.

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

### Game saves on the page

Turn on [[Saves in web server]] in [[Settings]] → [[PC access]] → [[Web server]]. It is off by default and is there only on Switch 1. You do not need to restart the server: reload the page.

The list of sources then has `Saves`. Inside it is a folder for each game, then a folder for each type of save, then the files. You can download, upload, replace and delete files inside a save. Each change is saved on the console at once. You cannot change the folders of the games and of the types.

Back up the save first (see [Saves](saves.md)).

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

**Where:** [[Tools]] → [[Settings]] → [[PC access]] → [[FTP]]

1. Turn [[FTP]] on. It stays on, and starts with Kefir Hub, until you turn it off.
2. Note the console's IP address at the top of the screen.
3. In the FTP program, connect to that address on port `5000`. With the default settings any user name and
   password work, also empty ones.

<!-- shot: sharing-ftp-settings | Settings, PC access, FTP folder: FTP, Anonymous, Username, Password, Port, Show Saves, Show NAND and contents -->

The top level of the server shows:

- `sdmc`: the microSD card;
- `install`: game files copied here are installed (see [Install over FTP](install/network.md#ftp));
- the mounted folder, if you mounted one (see [Share one folder](#mount));
- the system storage and the saves, only if you turn them on in the settings below.

!!! warning
    A game file (`.nsp`, `.nsz`, `.xci`, `.xcz`) or `.nro` copied to the top level of the server is installed, not
    saved. To store such a file on the microSD card, copy it into a folder.

<!-- draft v0.14.972
- FTP upload over an existing file: the new file is first written next to the old one as `<name>.hubtmp`; when the whole file is on the card, it takes the place of the old one. If the upload is cut (Wi-Fi lost, upload cancelled, Kefir Hub closed), the old file stays as it was. An empty `<name>.hubtmp` stays next to it: it tells Kefir Hub that the last upload of this file was cut. It goes away with the next complete upload; you can also delete it
- the microSD card needs free space for the old and the new file at the same time; if there is not enough, the upload fails and the old file stays
- after a cut upload over an existing file, send the whole file again: choose Overwrite in the FTP program, not Resume or Continue. Kefir Hub refuses to continue such an upload (error 550, "the last upload was cut and the old file is still here, send the whole file again"), because the card has the old file, not the start of the new one. This also works after a restart
- a cut upload of a new file can be continued, as before. Kefir Hub refuses to continue from a position that is not the end of the file
- without this protection: the `install` folder and the folder of [[Show Saves]]
- if the console loses power during an upload, `<name>.hubtmp` can have a part of the new file; the next complete upload replaces it. `<name>.hubbak` is the old file: if the file itself is missing after a power loss, give `<name>.hubbak` its name back
-->

### FTP settings {#ftp-settings}

**Where:** [[Tools]] → [[Settings]] → [[PC access]] → [[FTP]]

| Option | What it does | Default |
|---|---|---|
| [[Anonymous (no login)]] | Lets anyone connect with any user name and password. | On |
| [[Username]] | User name the FTP program must use when [[Anonymous (no login)]] is off. | Not set |
| [[Password]] | Password for that user name. | Not set |
| [[Port]] | Port the server listens on, 1–65535. | `5000` |
| [[Show Saves]] | Adds the folder `saves` with the game saves. Switch 1 only. | Off |
| [[Show NAND and contents]] | Adds the system storage: `bis_user`, `bis_system`, `content_user`, `content_system` and `content_sdcard`. | Off |

To require a login, set [[Username]] and [[Password]], then turn [[Anonymous (no login)]] off. If both are empty,
the server still lets anyone in, so you cannot lock yourself out. Each change restarts a running server; connect the
FTP program again.

!!! warning
    You can write to the folders of [[Show NAND and contents]]. A wrong change there can break the console. Turn this option on only when you know what you do.

<!-- draft v0.14.873: new switch [[NAND backup (read-only)]], off by default, in two places:
- [[Settings]] → [[PC access]] → [[FTP]]: adds the folder `bis` with one file for each partition of the internal memory
- [[Settings]] → [[PC access]] → [[MTP]]: adds the drive `NAND backup` with the same files
- a full backup is three files: BootPartition1Root.bin, BootPartition2Root.bin, UserDataRoot.bin (as large as the whole memory, 32 or 64 GB; 256 GB on Switch 2); the other files are parts of it
- the files can only be read: the console refuses a write, a delete and a rename, although Windows shows the drive as writable
- a partition that the system has locked is not in the list
- with emuMMC these are the partitions of the system that runs now, not of the sysMMC
- warning for the page: the files hold the identity of the console (PRODINFO) and the accounts; do not give them to anybody; with FTP and [[Anonymous (no login)]] on, everyone in the network can read them, so turn the switch off after the backup
-->

The folder `saves` has a folder for each game, then a folder for each type of save, then the files. You can read, upload, replace, rename and delete files inside a save, and each change is saved at once. You cannot change the folders of the games and of the types. A file that is too large for the save is not written, and the console shows [[A save file was not written]]. Back up the save first (see [Saves](saves.md)).

## Connect over MTP {#mtp}

With a USB cable the console appears on the PC like a phone or camera. You copy files in the PC's file manager.

### Start MTP {#mtp-start}

- **Handheld mode:** connect the console to the PC with a USB cable. After about two seconds MTP starts and the
  console shows [[Computer connected — MTP started]]. Unplug the cable to stop it. On a Switch 2, the PC names the console "Nintendo Switch 2" over MTP, while a Switch 1 stays "Nintendo Switch".
- **By hand:** open [[Tools]], press **+** and select [[Mount MTP]]. You see [[MTP started]] and the entry changes
  to [[MTP: Active]]. Select it again to stop ([[MTP stopped]]). Connect the cable first; without it you see
  [[Failed to start MTP]].
- **Always on:** turn on [[Tools]] → [[Settings]] → [[PC access]] → [[MTP]] → [[MTP]].

A phone on a USB-C cable that only gives power is not taken for a PC. The console does not start MTP for it and shows [[A USB device gives power to the console but shows no files. If it is a phone, unlock it and choose "File transfer" in its USB notification.]]. Over a C-to-C cable, the console sometimes does not see the phone at all; the cause is not known yet.

MTP and [[USB storage]] (USB drives connected to the console) use the same USB port. Turning MTP on turns USB storage
off, and the console shows [[USB storage turned off to free the USB port]].

<!-- shot: sharing-mtp-pc | Windows File Explorer showing the console with the drives microSD card and Games -->

### Drives the PC sees {#mtp-drives}

| Drive | What it holds | Shown by default |
|---|---|---|
| `microSD card` | The whole microSD card, read and write. | Yes |
| `Install (NSP, XCI, NSZ, XCZ)` | Game files copied here are installed. See [Install over MTP](install/mtp.md). Hidden when [[Install folders in Games]] is on. | Yes |
| `Saves` | Game saves, unpacked, read and write. | Yes |
| `NAND Saves (USER:/save)` | The raw save files of games in system memory, read and write. | No |
| `NAND System Saves (SYSTEM:/save)` | The raw save files of the system, read and write. | No |
| `Games` | Installed games, updates and DLC as NSP files (or `.nup` on Switch 2). Copying one to the PC makes a dump of it. Deleting a game removes it from the console. With [[Install folders in Games]] on, a game file copied into [[Install to SD]] or [[Install to NAND]] is installed there, see [Install over MTP](install/mtp.md). | Yes |
| `Contents (microSD card)` | Raw `.nca` folders of installed content on the microSD card, read and write. Hidden unless [[Show contents folders]] is on. | No |
| `Contents (NAND user)` | Raw `.nca` folders of installed content in user NAND, read and write. Hidden unless [[Show contents folders]] is on. | No |
| `Contents (NAND system)` | Raw `.nca` folders of installed content in system NAND, read and write. Hidden unless [[Show contents folders]] is on. | No |
| A folder you added | That folder of the microSD card as its own drive. | — |
| A mounted folder | The folder you mounted from the File Browser (see [Share one folder](#mount)). | — |

Inside the `Saves` drive, a game folder holds folders for each user or for `Device`, `BCAT`, or `Cache`, which contain the save files. On the PC you can copy files into a save folder, overwrite, rename, delete and create folders, and each change is saved on the console at once. You cannot change the game or save-type folders, and you cannot move a file to another save. If the console cannot open a save for writing—such as when a game is running—it opens read-only and changes fail on the PC; close the game first. If saving a copied file on the console fails, the PC still shows the copy as finished, and the console shows [[MTP: a save file was not written]]. Back up saves first (see [Saves](saves.md)).

When a copy to the `microSD card` drive ends and the [[Copying via MTP]] dialog closes, the console checks the files that arrived (other drives such as `Install`, `Saves` and `Games` are not checked):

- **One archive (`zip`, `rar`, `7z`, `tar`, `gz`, `xz`, `bz2`):** the console asks [[Extract the archive copied over MTP?]]. Press **A** on [[Extract]] to open the file browser choices: [[Show contents]] (lists files in the archive), [[Replace existing files]] (when off, existing files are kept), [[Extract here]] (extracts into the archive's folder), extracting to a folder named after the archive, [[Extract to root]], and [[Extract to...]] (opens the file browser; pick a folder and confirm [[Extract to this folder?]]).
- **Multiple archives:** the console shows [[Archives copied over MTP]]. Press **A** on an archive to open the same choices. A split archive (such as `name.part1.rar` or `name.7z.001`) counts as one entry.
- **microSD bundles (`*.kefir-sd.tar` or `*.kefir-sd.zip`, optionally with `.kefir/rules`):** installed at once with a progress dialog using the same rules as the DBI USB path. `Nintendo`, `emuMMC` and the bootloader are never written, and existing save data is kept. After installation, the console asks [[Delete the installed file?]] with [[Keep]] and [[Delete]] (pressing **B** keeps the file). A kept bundle is recorded with its name and size in `/config/kefir/inbox_kept.txt` and is not installed again at startup unless a new file with the same name has a different size. If a bundle fails to install, it stays and the error is shown. At startup, if `/_install/` contains bundles, the console asks [[Install the microSD bundles from /_install/?]] and installs them in name order.

!!! warning
    The two NAND drives give direct write access to save data in system memory, and the contents drives give direct write access to raw `.nca` folders. A wrong file copied there can break a game's saves, the system or the console. Back up saves first (see [Saves](saves.md)) and leave these drives off unless you know you need them.

### MTP storages {#mtp-storages}

**Where:** [[Tools]] → [[Settings]] → [[PC access]] → [[MTP]]

| Option | What it does | Default |
|---|---|---|
| [[Show microSD card]] | Shows the microSD card drive. | On |
| [[Show Install folder]] | Shows the install drive. | On |
| [[Install folders in Games]] | Puts [[Install to SD]] and [[Install to NAND]] into the `Games` drive and hides the install drive. | Off |
| [[Show Games]] | Shows the installed games drive. | On |
| [[Dump format]] | How the games drive lists games, see below. | [[Both]] |
| [[Show Saves]] | Shows the unpacked saves drive. | On |
| [[Show NAND Saves (USER:/save)]] | Shows the raw game saves drive (available on Switch 2 as well). | Off |
| [[Show NAND System Saves (SYSTEM:/save)]] | Shows the raw system saves drive (available on Switch 2 as well). | Off |
| [[Show contents folders]] | Shows `Contents (microSD card)`, `Contents (NAND user)` and `Contents (NAND system)`. | Off |
| [[microSD card name]] | Your own name for the microSD card drive. | `microSD card` |
| [[Install folder name]] | Your own name for the install drive. | `Install (NSP, XCI, NSZ, XCZ)` |
| *each added folder* | Select it and choose [[Remove]] at [[Remove this folder from MTP?]] to remove it. | |
| [[Add folder]] | Pick a folder on the microSD card; it becomes its own drive. | |

Changing an option restarts a running MTP connection so the PC sees the updated drives again. If every drive is off, MTP does not start and you see [[No MTP storages enabled]].

[[Dump format]] values:

| Value | What the games drive shows |
|---|---|
| [[Compatible dump]] | One NSP per game with base game, update and DLC together. |
| [[Separate files]] | A folder per game, with the base game, update and each DLC as separate NSP files. |
| [[Both]] | Three folders: `Merged` (as [[Compatible dump]]), `Separate` (as [[Separate files]]) and `Forwarders` (HOME Menu forwarders). |

With [[Separate files]] or [[Both]], each game folder also has a `Mods` folder. It is the game's
`/atmosphere/contents/<Title ID>/` folder on the microSD card (mods and cheats): copy mods into it or out of it, rename
or delete them, like on the SD card drive. The NSP files next to it stay read-only.

With [[Compatible dump]] or [[Both]], `Merged` (or the drive root when [[Compatible dump]] is selected) also contains a [[Mods]] folder. Inside it is one folder per installed game that has a `/atmosphere/contents/<Title ID>/` folder on the microSD card, named `<name> [Title ID]`, containing files such as `romfs`, `exefs` and `cheats`. You can copy, rename or delete these files just as in a `Separate` game's `Mods` folder. Copying the whole `Merged` folder to the PC gives you the merged dumps and their mods; copying it back into `Install (NSP, XCI, NSZ, XCZ)` installs the games and restores the mods and cheats to `/atmosphere/contents/<Title ID>/` (see [Install over MTP](install/mtp.md#install)).

Deleting a game's NSP in the drive root or `Merged`, a forwarder in `Forwarders`, or a game folder in `Separate` removes the game from the console just like deleting it in the Games menu, while keeping saves. Deleting a single NSP inside a `Separate` game folder removes only that component (base game, update or DLC) and keeps the rest of the game and its saves.

A game on a game card in the slot appears on the `Games` drive like an installed game: on Switch 1 as NSP files in `Merged` and `Separate`, and on Switch 2 as `.nup`. If you insert or remove a game card while MTP is running, open or refresh the drive on the PC to see the change. On Switch 2, the drive root has one `<game>.nup` per game (combining base game, update and DLC) and the [[Mods]] folder, with no `Separate` folder, no `Forwarders` folder and no [[Dump format]] setting. On Switch 2, a game appears once prepared: the [[Preparing games for MTP (NUP)]] corner badge prepares games on a game card (including one inserted while MTP runs) and the game from which Kefir Hub was launched. It does not prepare other digital games on Switch 2 because the system provides their files only with the game's license, and Kefir Hub requests a license only when you copy a game. Dump such a game once as [[NUP]] in [[Games]] so it appears afterward, and dump it again after an update. If the system also refuses the license for a dump, launch Kefir Hub from that game so the badge prepares it; a game the system refused is not retried automatically on every launch.

<!-- draft v0.14.899
- On Nintendo Switch 1 the [[Games]] tile is now [[Games and Saves]]: dump the game as [[NUP]] from its [[Installed Games]] tab
-->

<!-- shot: sharing-mtp-storages | Settings, PC access, MTP folder: MTP, the Show toggles, Dump format = Both -->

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

**Where:** [[Tools]] → [[Settings]] → [[PC access]] → [[Nxlink]] (on by default)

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
port from [[Settings]] → [[PC access]] → [[FTP]] (`5000` by default), and that both devices are on the same network.

**The FTP port stays closed.** An earlier homebrew app left the console's socket buffers in use, so the port stays closed while the Hub retries. The network log records the first failure in each outage.

**kefir.local is missing.** If the web server is reachable by IP but kefir.local is missing, use the IP shown by the Hub. The name can recover when socket buffers become available.

**The FTP login is refused.** [[Anonymous (no login)]] is off. Use the [[Username]] and [[Password]] from
[[Settings]] → [[PC access]] → [[FTP]], or turn [[Anonymous (no login)]] on.

**The PC does not show the console over MTP.** MTP starts by itself only in handheld mode. Start it with
[[Mount MTP]] after you connect the cable. Use a cable that carries data, not only power.

**[[No MTP storages enabled]]** Turn on at least one drive in [[Settings]] → [[PC access]] → [[MTP]].

**A USB drive disappeared when MTP started.** MTP and USB drives share the port. Turn MTP off to use the drive
again.

**The FTP program was disconnected.** Changing the [[FTP]] settings or mounting a folder over FTP restarts the server.
Connect again.

Every web window of the Hub (Web Sharing Server, Console Transfer, typing from a phone or PC, the SteamGridDB API key) shows the IP address that the QR code opens. Under it, a small line [[Or open:]] shows the name `kefir.local`, for example `kefir.local/input`. The IP address always works. The name works on a PC or an iPhone; on many Android phones it does not resolve.
