# Kefir Hub on Nintendo Switch 2

What Kefir Hub does on a Switch 2, what is different from a Switch 1, and what is not there.

<!-- shot: switch-2-tools | Switch 2, Tools tab: File Browser, Games, Saves, Updater, App Store, Settings, Console Transfer -->

## What is different
<!-- draft
- for a Switch 2 that runs kaiHEN, the custom firmware of Switch 2. There is no Atmosphère, no hekate, no payloads and no emuMMC
- the biggest difference: games cannot be installed (no NSP, NSZ, XCI, XCZ installation from any source). Game updates can be installed, see "Install a game update"
- there are three other ways to play and keep games: start games from files with a game loader, dump installed games, install game updates
- the [[Tools]] tab has these tiles: [[File Browser]], [[Games]], [[Saves]], [[Updater]], [[App Store]], [[Settings]], [[Console Transfer]]
- the header shows kaiHEN and its build date in place of the Atmosphère version (AMS)
- table of folders: mods = `/kaihen/contents/<Title ID>` (Switch 1: `/atmosphere/contents/<Title ID>`); games from files = `/Games`; dumps = `/dumps`; saved updates = `/config/kefir/update_backup`; settings and log of Kefir Hub = `/config/kefir` (the same as on Switch 1)
- most other pages of these docs are written for Switch 1; what works the same way: files, saves, themes of Kefir Hub itself ([[Settings]] → [[Appearance]] → [[Theme]]), the video and music player, MTP, FTP and web server for files
-->

## What is not there
<!-- draft
- game installation: from the microSD card, a USB drive, a PC, the network, the web page, FTP, a shop and a game card; so the category [[Install]] in [[Settings]] is not there
- network shop (Ownfoil), DBI menu and [[Software]] menu, [[Cheats]], [[Emulators]], home menu themes (Themezer), system tools with the [[Users]] menu in them, [[Kefir Settings]]
- the Kefir and firmware tabs of the [[Updater]]: Kefir and firmware updates are for Switch 1 only
- forwarders: [[Install Forwarder]] is not there, because a forwarder is an installed title
- payload launch, TegraExplorer, NXMP, OpenPak
- game actions that need Switch 1 keys: edit game data, [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]], sending a game to another console
- tickets: the [[Game Details]] screen shows the memory sizes of the game in place of the tickets
- cheats and patches of a mod package are skipped; mods work
- 32-bit homebrew does not start: [[Switch 2 cannot run 32-bit homebrew.]]
-->

## Install Kefir Hub {#install-kefir-hub}
<!-- draft
- what you need: a Switch 2 that already runs kaiHEN. Kefir Hub does not hack the console and does not start kaiHEN for the first time
1. open the latest release: https://github.com/rashevskyv/kefir-hub/releases/latest
2. download `hub-switch2.nro`. Do not take `kefir-hub.nro`: that file is for Switch 1
3. copy it to the microSD card as `/switch/kefir-hub/kefir-hub.nro`
4. start Kefir Hub from the Homebrew Menu
- after that Kefir Hub updates itself in the background, as on Switch 1 ([[Settings]] → [[General]] → [[Auto-update]]); it takes only `hub-switch2.nro`, so a release without this file is not offered on Switch 2
-->

## Update kaiHEN and apps {#update-kaihen}
**Where:** [[Tools]] → [[Updater]]

<!-- shot: switch-2-updater | Switch 2 Updater, kaiHEN tab with the four builds, one marked On the card -->

<!-- draft
- two tabs: kaiHEN and [[Apps]]; **L** / **R** or a tap switches them
- kaiHEN tab, four builds: ouncebrew/kaihen (official); SeanHeuc/kaihen (fixes for starting Switch 1 and Switch 2 Edition games with R, optional log on the card); Olmectron/nx2-flow (SeanHeuc's kaiHEN with the nx2-flow fork: smooth videos, quick starts and large games for NX2 Flow); Ben216k/kaihen (mods for system programs and applets, force quit with **L** + **R** + **ZL** + **ZR** + **+**, reload without a restart)
- the build on the card has [[On the card:]] and its version
- install or change the build: put the cursor on it, press **A**, confirm. The Hub downloads the newest release of that build and puts it on the microSD card
- after it the Hub asks to reload kaiHEN: [[Reload]] or [[Later]]. After the reload the Hub closes to the HOME Menu; open it again. If this kaiHEN cannot reload, the Hub asks to restart the console
- the nx2-flow build always needs a console restart
- the nx2-flow build installs only kaiHEN with the fork; the NX2 Flow app itself is separate
- **+**: [[Reload kaiHEN]] (only when kaiHEN can reload; for example after you copied kaiHEN from a PC), [[Add fork link]] (a GitHub repository whose releases have a kaiHEN zip), [[Remove fork link]]
- at start the Hub offers a new version of the build that is on the card; you can skip that version with [[Skip this update]]
- important: [[If your exploit tool copies kaiHEN to the card by itself, update the tool instead.]] If not, the tool puts its older kaiHEN back
- [[Apps]] tab: updates apps from the Switch 2 catalogs only; **A** updates one app, **Y** [[Update all]], **X** [[Refresh]]; [[Add folder sync]] keeps a GitHub folder on the card in step. Details: page updater.md
- new apps: [[Tools]] → [[App Store]]; it lists Switch 2 homebrew from brewstore, IZ2S Cheese and Emu Radar Store
-->

## Install a game update {#install-a-game-update}
<!-- draft
- only updates (a Patch), only as an `.nsp` file; not a base game, not DLC. For all other packages the Hub says [[Games cannot be installed on Switch 2.]]
- the console itself checks and installs the update, so no keys are needed; it rejects a changed or repacked update. An `.nsz` must be unpacked first
- what you need: the game is on the console, and the console has a network connection (the console takes the file from its own network address)
- it is experimental; the speed can be low: some consoles limit it to 40 KiB/s
- four ways:
  - from the microSD card: [[File Browser]], cursor on the `.nsp`, **A** → [[Install]] (not from a network folder: copy the file to the card first)
  - from a PC over MTP: copy the `.nsp` to the microSD drive; the Hub asks [[Install the game update copied over MTP?]]
  - from a PC over USB: [[PC Install (USB)]] with DBI Backend, see install/usb.md
  - from another console, also from a Switch 1: [[Tools]] → [[Console Transfer]] → [[Receive game update]] here and [[Send game update]] there, see console-transfer.md#send-a-game-update
- if the way from a PC is slow or fails: install the update on a Switch 1 and send it from there
- a game that has a separate Switch 2 version may not start with an update from the other kind of console: error 2211-0520
-->

## Go back to an older version of a game {#remove-a-game-update}
<!-- draft
1. [[Tools]] → [[Games]], open the game with **A**, tab [[Content]], cursor on the update
2. **A** → [[Back up and delete update]]: the Hub copies the update to `/config/kefir/update_backup/` on the microSD card, deletes it and resets the required version; the game then starts in its older version
- it is refused for the game that Kefir Hub runs inside
- a save made by the newer version may not load in the older one: make a save backup first
- put the update back: game options → [[Tools]] → [[Restore update]] (one line for each saved version). The game must be installed and must have no update. The saved copy stays on the card
- the game asks for an update but there is none: game options → [[Tools]] → [[Reset required version]]; this does not remove an update
-->

## Dump a game {#dump-a-game}
<!-- draft
- [[Tools]] → [[Games]], cursor on the game, **+** → [[Dump]]; the Hub asks for the [[Dump format]]
- [[Extracted]]: ExeFS and RomFS files in folders, `/dumps/<game>/<part>/exefs` and `/romfs`; for making mods. Files whose names the microSD card does not accept are skipped, and the Hub says so
- [[NUP]]: the whole game (base, update, DLC) as one file `/dumps/<game>.nup`; a game loader can start it, see "Start games from files"
- the dump goes only to the microSD card; check the free space first
- it needs kaiHEN: without it the Hub says [[Dump needs kaiHEN (fsp-ldr is not available).]]
- the system gives the files of a digital game only with the game's license. If it refuses, start Kefir Hub from that game (hold **R** when you start the game) and dump it again
- NUP files over MTP: the Games drive on the PC lists one `.nup` for each prepared game (a game card, the game Kefir Hub was started from, a game you already dumped as [[NUP]]); the badge [[Preparing games for MTP (NUP)]] shows the work. Details: sharing.md
-->

## Start games from files {#games-from-files}
**Where:** [[Tools]] → [[Games]] → **R** ([[Games from files]])

<!-- shot: switch-2-games-from-files | Switch 2, Games from files: list with NUP games and a Switch 1 dump, memory pills Fits and Too big -->

<!-- draft
- Kefir Hub lists the game files on the microSD card and starts them with a game loader; the loader runs the game, Kefir Hub does not install anything
- files: `.nup` (a Switch 2 game, whole or split) and `.nsp`, `.nsz`, `.xci` (a Switch 1 game, whole or split as `.001`)
- put them in `/Games`. The Hub also looks in `/dumps`, `/nx2`, `/nx2-relink`, `/nx2-flow/games`, `/nx2-brerun/games`, `/switch/nx2-brerun`, `/switch/nx2-relink`, `/iz2s/modules/nx2-brerun`
- the donor is the installed game that Kefir Hub was started from: the file game uses its memory. [[Fits]] = the game fits the donor's memory, [[Too big]] = it does not; start Kefir Hub from a larger game then
- start: **A** on the game, then the loader. The list shows only the loaders that are on the card:
  - NX2 Flow (`/switch/nx2-flow/nx2-flow.nro`): [[NX2 Flow: start this game]] or [[Open NX2 Flow]]. For a Switch 1 `.nsp` / `.xci` it also needs `/switch/prod.keys` and `/nx2-flow/compat/` (NX2 Flow makes this folder the first time you open it); it does not take `.nsz`
  - N Launcher (`/switch/n-launcher.nro` or `/switch/n-launcher/n-launcher.nro`): [[N Launcher: start this game]] or [[Open N Launcher]]; `.nup` only
  - NX2 BreRun (`/switch/nx2-brerun/nx2-brerun.nro`): [[NX2 BreRun]] for `.nup`, [[NX2 BreRun: game library]] for a Switch 1 file (then choose the game in BreRun). When it is not on the card: [[NX2 BreRun (download)]]
- [[Details]]: the game card with content, mods and saves
- **+**: sort, layout, search, [[Open in file browser]], [[Delete]] (deletes the file and all parts of a split one)
- more about the list: games.md
-->

## Mods {#mods}
<!-- draft
- kaiHEN reads the mods of an installed game from `/kaihen/contents/<Title ID>`; the ID folder has `romfs` and `exefs` inside
- manage them in the game card, tab [[Mods]]: the same buttons as on Switch 1, see games.md
- the tab also lists mods of the loaders (NX2 Flow, N Launcher, BreRun); the right column says who reads the mod. NX2 Flow and N Launcher use one mod set at a time: turning one on turns the others off
- [[Install as mod]] on a mod package or folder: when a loader is on the card the Hub asks [[Where to install the mod?]]: [[kaiHEN: installed game]] or a loader. A loader gets only the RomFS files
- cheats and patches in a package are skipped
- mods copied from a PC into the Mods folder of a game (MTP, Games drive) go to `/kaihen/contents/<Title ID>`
- a mod archive sent to the console may only write into `/switch`, `/kaihen/contents` and `/kaihen/exefs_patches`. A Switch 1 archive with `atmosphere/...` inside is not written, and the Hub says how many files it left out
- [[A game loader is using this game's mods folder. Open the loader so it puts the files back.]]: the loader has put another game's files there; the Hub changes nothing in that folder until the loader takes them back
-->

## Saves
<!-- draft
- backup and restore work as on Switch 1, see saves.md; creating a save and a larger save size work too
- [[Auto backup of changed saves]] is off by default on Switch 2
- a game started from a file: its loader keeps its saves in its own folder; they are in the game card, tab [[Saves]]
-->

## Connect to a PC {#connect-to-a-pc}
<!-- draft
- MTP, FTP and the web server work for files, see sharing.md; the PC shows the console as "Nintendo Switch 2"
- games copied over MTP, FTP or the web page are not installed; only a game update `.nsp` copied over MTP is offered for installation
- MTP does not work with some cables or ports: [[Settings]] → [[Network]] → [[USB 3.0]] → off, then restart the console. The port then works as USB 2.0. This is the console's own setting; it is on by default
-->

## Problems {#problems}
<!-- draft
- "[[Games cannot be installed on Switch 2.]]": this is a base game or DLC. Use "Start games from files", or buy the game
- a game update is not installed: check that the game is on the console, the console has a network connection, the file is a clean `.nsp`; restart the console and try again
- Kefir Hub is not updated, or the wrong file was copied: the Switch 2 file is `hub-switch2.nro`
- a mod does not work: check the folder `/kaihen/contents/<Title ID>` (not `/atmosphere/contents`) and that kaiHEN is running
- kaiHEN returns to an older version after each start: the exploit tool copies its own kaiHEN to the card; update the tool
- [[kaiHEN did not reload. Restart the console to use the new version.]]: restart the console and start kaiHEN again
- send a report: `/config/kefir/log.txt` and `/config/kefir/errors.txt`, see troubleshooting.md
-->
