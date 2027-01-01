# Kefir Hub on Nintendo Switch 2

What Kefir Hub does on a Switch 2, what is different from a Switch 1, and what is not there.

<!-- shot: switch-2-tools | Switch 2, Tools tab: File Browser, Games, Saves, Updater, App Store, Settings, Console Transfer -->

## What is different

This applies to a Switch 2 running kaiHEN, the custom firmware for Switch 2. It uses no Atmosphère, no hekate, no payloads, and no emuMMC.

The main difference is that games cannot be installed from any source (no NSP, NSZ, XCI, or XCZ installation). You can still install game updates (see "Install a game update") and use three other ways to play and keep games:

* Start games from files using a game loader.
* Dump installed games.
* Install game updates.

On the [[Tools]] tab, Kefir Hub shows these tiles: [[File Browser]], [[Games]], [[Saves]], [[Updater]], [[App Store]], [[Settings]], and [[Console Transfer]]. In the header, it shows kaiHEN and its build date instead of the Atmosphère version (AMS).

| Purpose | Folder on Switch 2 (kaiHEN) | Switch 1 note |
|---|---|---|
| Mods | `/kaihen/contents/<Title ID>` | Switch 1 uses `/atmosphere/contents/<Title ID>` |
| Games from files | `/Games` | — |
| Dumps | `/dumps` | — |
| Saved updates | `/config/kefir/update_backup` | — |
| Kefir Hub settings and log | `/config/kefir` | Same as on Switch 1 |

Most other pages in these docs are written for Switch 1. File management, saves, Kefir Hub themes under [[Settings]] → [[Appearance]] → [[Theme]], the video and music player, and MTP, FTP, and the web server for files work the same way.

## What is not there

Game installation covers the microSD card, a USB drive, a PC, the network, the web page, FTP, a shop, and a game card, so the category [[Games]] in [[Settings]] is not there.

Network shop (Ownfoil), DBI menu and [[Software]] menu, [[Cheats]], [[Emulators]], home menu themes (Themezer), system tools with the [[Users]] menu in them, and [[Kefir Settings]].

<!-- draft
- a USB drive works from v0.14.797 when [[USB storage]] in [[Settings]] → [[Sources]] is on: it is in [[File Browser]] → [[Sources]]. A card reader with several slots shows only the first one
- from v0.14.875 up to four drives work at the same time, through a hub too, and copies are faster
- after a read or write error the Hub resets the drive, and it comes back by itself in a few seconds. If it does not come back (three resets in a minute is the limit), unplug it and plug it in again. Wait two seconds after a copy before you unplug it
- a phone connected to the console by cable is not available. [[MTP]] (the console connected to a PC) works
-->

The Kefir and firmware tabs of the [[Updater]] apply to Switch 1 only.

[[Install Forwarder]] is not there because a forwarder is an installed title.

Payload launch, TegraExplorer, NXMP, and OpenPak.

Game actions that need Switch 1 keys include edit game data, [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]], and sending a game to another console.

The [[Game Details]] screen shows the memory sizes of the game in place of tickets.

Cheats and patches of a mod package are skipped; mods work.

32-bit homebrew does not start: [[Switch 2 cannot run 32-bit homebrew.]]

## Install Kefir Hub {#install-kefir-hub}

You need a Switch 2 that already runs kaiHEN. Kefir Hub does not hack the console and does not start kaiHEN for the first time.

1. Open [the latest release](https://github.com/rashevskyv/kefir-hub/releases/latest).
2. Download `hub-switch2.nro`. Do not download `kefir-hub.nro`, which is for Switch 1.
3. Copy the file to the microSD card as `/switch/kefir-hub/kefir-hub.nro`.
4. Open Kefir Hub from the Homebrew Menu.

After setup, Kefir Hub updates itself in the background, as on Switch 1 ([[Settings]] → [[About Hub]] → [[Auto-update]]). It uses only `hub-switch2.nro`, so a release without that file is not offered on Switch 2.

## Update kaiHEN and apps {#update-kaihen}
**Where:** [[Tools]] → [[Updater]]

<!-- shot: switch-2-updater | Switch 2 Updater, kaiHEN tab with the four builds, one marked On the card -->

The updater has two tabs: kaiHEN and [[Apps]]. Press **L** or **R**, or tap a tab, to switch between them.

### kaiHEN

The kaiHEN tab has four builds:

- **ouncebrew/kaihen**: the official build.
- **SeanHeuc/kaihen**: fixes for starting Switch 1 and Switch 2 Edition games with **R**, and an optional log on the card.
- **Olmectron/nx2-flow**: SeanHeuc's kaiHEN with changes for NX2 Flow: smooth videos, quick starts and large games. It installs only kaiHEN; the NX2 Flow app itself is separate.
- **Ben216k/kaihen**: mods for system programs and applets, force quit with **L** + **R** + **ZL** + **ZR** + **+**, reload without a restart.

The build on the card shows [[On the card:]] and its version.
<!-- draft v0.14.884: the kaiHEN build that is on the card is always the first row of the list, and the cursor starts on it -->

To install or change a build:

1. Move the cursor to the build and press **A**.
2. Choose [[Install]]. The Hub downloads the newest release of that build and puts it on the microSD card.
<!-- draft v0.14.965: when the card has a newer kaiHEN than the chosen build, the question says so ([[The kaiHEN on the card is newer than this one. Replace it with the older one?]]) and [[Back]] is the default button -->
3. Start the new kaiHEN. What you do depends on the build:
    - If the Hub asks whether to reload kaiHEN now, choose [[Reload]]. The Hub closes to the HOME Menu. Open it again.
    - If the Hub tells you to restart the console, restart it. The Olmectron/nx2-flow build always needs a restart.

<!-- draft v0.14.943: the Hub installs kaiHEN 1.0.0 and later (new zip name) and can reload it; an install that fails half way puts the earlier files back; bootstrap.bin on the card is replaced only where the card already has one (/kaihen/ or /kaihen/bin/) -->

Press **+** to open the options:

- [[Reload kaiHEN]]: starts the kaiHEN that is on the card, for example after you copied it from a PC. The option is there only when kaiHEN can reload.
- [[Add fork link]]: adds a GitHub repository whose releases have a kaiHEN zip.
- [[Remove fork link]]: removes such a repository.

<!-- draft v0.14.946: with kaiHEN 1.0.0 or later, the + menu also has [[kaiHEN settings]] and [[kaiHEN plugins]]. Settings: [[Game mods (LayeredFS)]], [[Plugin access to games]] and [[kaiHEN crash reports]] (both need game mods on), [[kaiHEN log file]] (/kaihen/hen-log.txt), [[Homebrew menu button]]; they go to /kaihen/config/kaihen.ini and apply after a kaiHEN reload or a console restart. Plugins: every plugin in /kaihen/plugins with its state; A opens [[Start]] / [[Stop]] / [[Restart]] and [[Start with kaiHEN]] / [[Do not start with kaiHEN]] (the file flags/manual.flag); if a plugin does not close, the Hub asks to stop it at once. -->

<!-- draft v0.14.862: during a kaiHEN reload the HOME button does nothing; if the reload does not end in 2 minutes, Kefir Hub shows an error and asks to restart the console; if the screen does not change at all, hold POWER and restart the console -->

At start, the Hub offers a new version of the build that is on the card. Select [[Skip this update]] to skip that version.

!!! warning
    Some exploit tools copy their own kaiHEN to the card. In this case update the tool, not kaiHEN in the Hub. If you do not, the tool puts its older kaiHEN back.

### Apps

The [[Apps]] tab updates apps from the Switch 2 catalogs only. Press **A** to update one app, press **Y** for [[Update all]], or press **X** for [[Refresh]]. Use [[Add folder sync]] to keep a GitHub folder on the card in step. See [Updater](updater.md) for details.

To get new apps, open [[Tools]] → [[App Store]]. It lists Switch 2 homebrew from brewstore, IZ2S Cheese and Emu Radar Store.

## Install a game update {#install-a-game-update}
Install a game update (a Patch) from an `.nsp` file on a game already on the console. Base games and DLC are not supported; other packages show [[Games cannot be installed on Switch 2.]].

The console checks and installs the update itself, so no keys are needed. A changed or repacked update is rejected. Unpack an `.nsz` file before installing.

You need the base game on the console and a network connection, because the console pulls the file from its own network address. This feature is experimental, and speed can be low, with some consoles limited to 40 KiB/s. If installing from a PC is slow or fails, install the update on a Switch 1 and send it to this console.

1. **From the microSD card:** Open [[File Browser]], move the cursor to the `.nsp` file, press **A** and choose [[Install as a game update]]. Do not install from a network folder; copy the file to the microSD card first.
2. **From a PC over MTP:** Copy the `.nsp` file to the microSD drive. The Hub asks [[Install the game update copied over MTP?]].
3. **From a PC over USB:** Use [[PC Install (USB)]] with DBI Backend. See [PC Install (USB)](install/usb.md).
4. **From another console (including a Switch 1):** Open [[Tools]] → [[Console Transfer]] → [[Receive game update]] on this console and [[Send game update]] on the other console. See [Send game update](console-transfer.md#send-a-game-update).

A game with a separate Switch 2 version may fail to start if it uses an update from the other kind of console, resulting in error 2211-0520.

## Go back to an older version of a game {#remove-a-game-update}
1. Open [[Tools]] → [[Games]], select the game, and press **A**.
2. Open the [[Content]] tab and move the cursor to the update.
3. Press **A** and choose [[Back up and delete update]]. Kefir Hub copies the update to `/config/kefir/update_backup/` on the microSD card, deletes the installed update, and resets the required version so the game can start in its older version.

!!! warning
    A save created on a newer game version may not load in an older version. Back up the save first.

Kefir Hub refuses this action for the game that Kefir Hub runs inside.

To put the update back later, open the game options, select [[Tools]] → [[Restore update]], and choose the saved version (each saved version appears as its own line). The game must be installed and must not already have an update. The backup stays on the microSD card.

If the game asks for an update that is not installed, open the game options and select [[Tools]] → [[Reset required version]]. This option does not remove an update.

## Dump a game {#dump-a-game}

1. Go to [[Tools]] → [[Games]], place the cursor on the game, press **+**, and select [[Dump]].
2. Choose the format when the Hub asks for [[Dump format]]:
    - [[Extracted]] saves ExeFS and RomFS files in folders under `/dumps/<game>/<part>/exefs` and `/romfs` for making mods. The Hub skips files with names the microSD card does not accept and reports that they were skipped.
    - [[NUP]] saves the whole game (base, update, and DLC) as a single `/dumps/<game>.nup` file that a game loader can start (see "Start games from files").

Dumps are written only to the microSD card, so check free space before you start. Dumping requires kaiHEN; without it, the Hub shows [[Dump needs kaiHEN (fsp-ldr is not available).]].

For a digital game, the system provides the files only when the game's license is active. If it refuses, launch Kefir Hub from that game by holding **R** while starting the game, then dump it again.

Over MTP, the Games drive on the PC lists one `.nup` file for each prepared game: a game card, the game Kefir Hub was launched from, or a game already dumped as [[NUP]]. The badge [[Preparing games for MTP (NUP)]] indicates this work in progress. See [sharing.md](sharing.md) for details.

<!-- draft v0.14.946: on the game card, [[Content]] tab, A on a base game, update or DLC has [[Open in file browser]]: a read-only view of its ExeFS and RomFS, decrypted by the system (no keys). A digital game needs an active license, as for a dump. An update's RomFS can be read (in the browser, in a dump and on the MTP Games drive) only for the game Kefir Hub was started from by holding R; a game whose prepared .nup holds an update RomFS is listed on the Games drive only then. -->

## Start games from files {#games-from-files}
**Where:** [[Tools]] → [[Games]] → [[Games from files]]

<!-- shot: switch-2-games-from-files | Switch 2, Games from files: list with NUP games and a Switch 1 dump, memory pills Fits and Too big -->

<!-- draft
- Keep numbered `.nup`, `.xci`, `.nsp` and `.nsz` parts together. [[Games from files]] reads the total size and available icon across the parts; NUP memory details are read too.
-->

Kefir Hub lists game files from the microSD card and starts them through a game loader. The loader runs the game; Kefir Hub does not install anything.

Supported files are `.nup` (a Switch 2 game, whole or split) and `.nsp`, `.nsz` and `.xci` (a Switch 1 game, whole or split as `.001`). Put game files in `/Games`. Kefir Hub also checks `/dumps`, `/nx2`, `/nx2-relink`, `/nx2-flow/games`, `/nx2-brerun/games`, `/switch/nx2-brerun`, `/switch/nx2-relink` and `/iz2s/modules/nx2-brerun`.

<!-- draft v0.14.920, v0.14.921: your own folders of games (the Game folders page works on the console)
- [[Games from files]] → **+** → [[Game folders]] opens a page with every folder that is searched for games
- [[Add folder]] opens the folder picker: open the folder with the games and press **Y**. Games of that folder and of its subfolders (four levels down) are listed. microSD card only
- select your folder: [[Open in file browser]], [[Change folder]] or [[Remove from the list]]. The files stay on the card. A folder that is gone from the card shows [[Not found]]
- under [[ALWAYS SEARCHED]] are the standard folders that exist on the card; they cannot be removed, selecting one opens it
- also from [[Tools]] → [[File Browser]]: highlight a folder (or open it), press **+**, choose [[Search for games here]]; [[Stop searching for games here]] removes it
- NSP, NSZ, XCI and NUP files can be together in one folder
-->

The game from which you started Kefir Hub is the donor: the game from the file uses the memory of the donor. [[Fits]] means that the memory is enough. [[Too big]] means that it is not: start Kefir Hub from a larger installed game.

1. Highlight a game and press **A**.
2. Choose a loader. The list has the loaders that are on the microSD card.

| Loader | File on the card | What you choose | Which games |
|---|---|---|---|
| NX2 Flow | `/switch/nx2-flow/nx2-flow.nro` | [[NX2 Flow: start this game]] or [[Open NX2 Flow]] | `.nup`, `.nsp`, `.xci`. Not `.nsz`. |
| N Launcher | `/switch/n-launcher.nro` or `/switch/n-launcher/n-launcher.nro` | [[N Launcher: start this game]] or [[Open N Launcher]] | `.nup`. For Switch 1 files there is only [[Open N Launcher]]. |
| NX2 BreRun | `/switch/nx2-brerun/nx2-brerun.nro` | [[NX2 BreRun]] for a `.nup` file. For a Switch 1 file choose [[NX2 BreRun: game library]] and pick the game inside BreRun. | `.nup` and Switch 1 files |

If NX2 BreRun is not on the card, the list has [[NX2 BreRun (download)]] instead.

For a Switch 1 file, NX2 Flow also needs `/switch/prod.keys` and the Switch 1 modules in `/nx2-flow/compat/`.

<!-- draft v0.14.919: one press starts a game; the steps 1-2 and the table above change (not yet checked on the console)
- press **A** on a game: NX2 Flow starts it at once, the NX2 Flow screen does not show; when the game closes, Kefir Hub opens again
- [[Details]] and [[Start with]] (the launcher list) are in the **+** menu
- if NX2 Flow is not on the card, Kefir Hub downloads its latest stable release, then starts the game
- Switch 1 games need `/switch/prod.keys`. Kefir Hub takes the Switch 1 modules (`/nx2-flow/compat/`) itself; the user does nothing in NX2 Flow
- Kefir Hub can take them only while it runs over a Switch 1 game, because the console loads these modules only into a Switch 1 game (a Switch 2 game does not have them). One time only: close the game (HOME, then X) and start a Switch 1 game while you hold **R**, which opens Kefir Hub. If the message comes again, use another Switch 1 game
- kaiHEN can start the game itself the first time (NX2 Flow wiki): close it and start it again with **R**
- a `.nsz` starts when its unpacked folder `<file>.nxbrerun` (made by NX2 BreRun) is beside it; without it A shows the launcher list
- a 32-bit Switch 1 game does not start this way (NX2 Flow wiki): choose [[Start with]], then [[Open NX2 Flow]]
-->

[[Details]] in the same menu opens the card of the game with its content, mods and saves. Press **+** to sort the list, change the layout, open the folder of the file, or select [[Delete]]. [[Delete]] removes the file and all parts of a split file. For more about the list, see [Games](games.md#games-from-files).

<!-- draft
- the content tab of the card of a Switch 1 file now lists the base game, updates and DLC: type of file (NSP / NSZ / XCI), version, Title ID, size and file name
- it reads the game's own file and the other files of the same game in the same folder (an update `.update.nsp`, separate update or DLC files with the game's Title ID or name)
- it needs `/switch/prod.keys`; without them the tab shows [[Could not read the contents. Check /switch/prod.keys.]]
-->

<!-- draft: a Switch 1 game with its update and DLC, NSZ unpacking (not yet checked on the console)
- [[Games from files]] shows a Switch 1 game, its update and its DLC that lie in the same folder as one row with badges; the update and the DLC have no rows of their own
- Kefir Hub knows which file is which by the ticket inside it, else by the Title ID in the file name
- if the files are in different folders, or Kefir Hub cannot tell them: mark the game, the update and the DLC, press **+**, choose [[Combine into one game]]; the files move into the folder of the game
- [[Delete]] on such a game also deletes its update and DLC files
- **+** → [[Unpack NSZ to NSP]] (also in the loader list of the game) makes an NSP beside the NSZ; the NSZ is deleted after every checksum matches
- if the checksums do not match (a converted or damaged file), the NSP is made too and Kefir Hub asks [[Keep]] or [[Delete]] for the NSZ
- NX2 Flow does not read NSZ: if the update or a DLC of a game is NSZ, Kefir Hub asks [[Unpack]] or [[Start]] before the start
- [[File Browser]]: the list of a `.nsz` on the card (**A** or [[Copy to a launcher]]) has [[Unpack NSZ to NSP]] as well
- a game file that is not copied completely does not start: [[This file is not complete. Copy it again.]]
- while a copy or an install runs, the loaders do not start
-->

### Copy a Switch 1 game to a launcher {#copy-to-launcher}

<!-- draft v0.14.917: File Browser on Switch 2 and a Switch 1 game file
- press **A** on a `.nsp`, `.nsz`, `.xci` or split `.xci.001` file in [[File Browser]]: the Hub does not try to install it. A base game that NX2 Flow reads starts. From the microSD card it starts where it is; from a USB drive or a network share the Hub copies it to the NX2 Flow folder first. A `.nup` file on the microSD card starts the same way
- [[Copy to a launcher]] in the options, or **A** on any other game file: the Hub asks for a launcher and copies the file there, with its split parts and its `.update.nsp`
- destinations: NX2 Flow = `games=` in `/nx2-flow/menu.cfg`, else `/nx2-flow/games`; NX2 BreRun = `/Games/Switch1`; N Launcher = `games=` in its `menu.cfg`, else `/Games`. Only launchers on the card are in the list
- NX2 Flow does not read `.nsz`; NX2 BreRun and N Launcher read it. No launcher takes `.xcz`
- a file already in the launcher's folder is not copied. A file with the same name and another size is never overwritten
- after the copy the Hub offers to start the game (NX2 Flow) or to open the launcher
- an update `.nsp` can still be installed: the same list has [[Install as a game update]]
-->

The file stays where it was. The launcher gets a copy in its games folder.

## Mods {#mods}
kaiHEN reads an installed game's mods from `/kaihen/contents/<Title ID>`, with `romfs` and `exefs` inside the Title ID folder.

Manage mods in the game card on the [[Mods]] tab using the same buttons as on Switch 1; see [Games](games.md). The [[Mods]] tab also lists mods for the loaders NX2 Flow, N Launcher, and BreRun, and the right column shows which loader reads each mod. NX2 Flow and N Launcher use one mod set at a time: enabling one disables the others.

Select [[Install as mod]] on a mod package or folder to install it. If a loader is on the card, the Hub prompts [[Where to install the mod?]] to choose [[kaiHEN: installed game]] or a loader; a loader receives only RomFS files. Cheats and patches in a package are skipped.
<!-- draft
- Switch 2: [[Where to install the mod?]] is a tick list: [[kaiHEN: installed game]], NX2 Flow, N Launcher, NX2 Relink, and BreRun when it is on the card. Tick one or more places, then select [[Install to selected]].
- A place that is not on the card is grey.
- A release packed for the loaders (`nx2-flow/<Title ID>/mods/`, `switch/n-launcher/<Title ID>/mods/`) goes into the game's `mods/` folder in NX2 Flow and N Launcher, and into `/nx2-relink/<folder>/mods/`. No name is asked. Files with the same name are replaced.
- Other mods get a named set in NX2 Flow and N Launcher, as before. NX2 Relink always gets the files in its `mods/` folder.
- NX2 Relink folder: the one whose `port.json` names the game. Otherwise the Hub asks which folder.
- When the release brings update entries (`config/kefir/folder_sync.d`), the Hub adds them for the chosen places to Updater, Apps tab.
-->

Mods copied from a PC into a game's Mods folder over MTP or the Games drive are placed in `/kaihen/contents/<Title ID>`. A mod archive sent to the console may write only to `/switch`, `/kaihen/contents`, and `/kaihen/exefs_patches`. Any files in a Switch 1 archive under `atmosphere/...` are not written, and the Hub reports how many files were skipped.

If the Hub shows [[A game loader is using this game's mods folder. Open the loader so it puts the files back.]], the loader has placed another game's files in that folder. The Hub makes no changes in that folder until you open the loader and let it restore its files.

## Saves
Backup and restore work as on Switch 1, see [Saves](saves.md). You can also create a save and use a larger save size. On Switch 2, [[Auto backup of changed saves]] is off by default. For a game started from a file, its loader keeps its saves in its own folder, and you can find them in the game card under the [[Saves]] tab. The game also has its own tile in [[Saves]] → [[Installed Games]].

<!-- draft
- the tile of a game from a file in [[Saves]] → [[Installed Games]] has [[Create backup]], [[Restore]] and [[Delete]]; the backups have the usual format, so a save moves between the file game, the installed game and a Nintendo Switch 1 (see saves.md)
-->

## Connect to a PC {#connect-to-a-pc}
MTP, FTP and the web server transfer files; see [Sharing](sharing.md). The PC shows the console as "Nintendo Switch 2".

Games copied over MTP, FTP or the web page are not installed. Only a game update `.nsp` copied over MTP is offered for installation.

MTP does not work with some cables or ports. Open `[[Settings]] → [[PC access]] → [[USB 3.0]]` and turn it off, then restart the console. The port then works as USB 2.0. This is the console's own setting and is on by default.

## Problems {#problems}
**[[Games cannot be installed on Switch 2.]]** This is a base game or DLC. Use "Start games from files", or buy the game.
**A game update is not installed.** Check that the game is on the console, the console has a network connection, the file is a clean `.nsp`; restart the console and try again.
**Kefir Hub is not updated, or the wrong file was copied.** The Switch 2 file is `hub-switch2.nro`.
**A mod does not work.** Check the folder `/kaihen/contents/<Title ID>` (not `/atmosphere/contents`) and that kaiHEN is running.
**kaiHEN returns to an older version after each start.** The exploit tool copies its own kaiHEN to the card; update the tool.
**[[kaiHEN did not reload. Restart the console to use the new version.]]** Restart the console and start kaiHEN again.
**Send a report.** See troubleshooting.md and check `/config/kefir/log.txt` and `/config/kefir/errors.txt`.
