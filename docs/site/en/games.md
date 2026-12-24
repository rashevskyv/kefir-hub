# [[Games]]

The list of games installed on the console. From here you launch a game, see what is installed (base game, updates, DLC), move it between the console's internal memory (NAND) and the microSD card, export it as NSP files and delete it.

**Where:** [[Tools]] → [[Game Tools]] → [[Games]]

<!-- shot: games-list | Games list in the default Icon layout, one game focused, footer with A Details / L3 Launch / START Options -->

## Read the list

Each game shows small badges:

| Badge | Meaning |
|---|---|
| SD / NAND | Where the game's content is stored: microSD card or internal memory. A game split between both shows both. |
| GC | Part of the game is on the inserted game card. |
| Base, Update, DLC | Which parts are installed. |
| LayeredFS | The game's mods folder has files in it, so Atmosphère loads mods for it. |
| - | No base game is installed (only an update or DLC is left). |

Games with no installed content or unreadable data also appear, unless you turn off [[Show unavailable games]] (see [Options](#options)).

<!-- draft
- the list rescans by itself when a game was installed, updated or deleted while another screen was on top of it (a USB install that opened over the list, the installer, the file browser): on the way back the toast [[Updating application record list]] shows and the new game is in the list; [[Refresh]] is only needed when nothing changed in the console's records (a file copied by hand)
-->

## Launch a game
<!-- draft
- since v0.14.469: a game that asks "update the game?" although its update is installed (the system raised the needed version after going online or a firmware update) stops asking after the next Kefir Hub start; the Hub sets it back at start-up, nothing to press
-->

1. Focus the game.
2. Press **L3** (press the left stick in).

You can also launch from the details screen: press **L3**, or press **+** → [[Game actions]] → [[Launch]].

To let the console pick for you, press **+** and choose [[Launch random game]], then [[Launch]] in the dialog.

## See a game's details
1. Focus the game and press **A**.
2. The [[Game Details]] screen opens. The top shows [[Title ID]], [[Version]], [[Languages]], [[Mods folder]], [[Play time]], [[Last played]], and how many [[Components]], [[Tickets]] and [[Saves]] the game has.
3. The bottom has three tabs: [[Content]] (base game, updates, DLC), [[Saves]] and [[Mods]] (see [Mods](#mods)). Switch tabs with **L** and **R**.
4. Press **ZL** / **ZR** to go to the previous or next game without leaving the screen.
5. To use the items at the top (for example the language list or the mods folder), press **Up** on the first row of the tab, then **A**.

<!-- shot: games-details | Game Details screen: header stats, Content tab with base game and one update -->

<!-- draft (v0.14.630): each base game and update row of the [[Content]] tab shows the number of the file and the version of the game, for example `v720896 (1.4.3)`; add-on content shows the number only; the question before [[Delete selected components]] shows the same -->

What **A** does on a tab row:

- [[Content]] row: opens [[Component Actions]] — [[Dump]] (export only this component), [[Move to SD]] or [[Move to NAND]], [[Open in file browser]] (browse the component's files, read-only), [[Content information]], [[Delete selected components]]. The last entry, [[Game actions]], has the actions for the whole game.
- [[Content]] tab, to delete one component: put the cursor on it and press **+** → [[Delete selected components]]. To delete several at once: press **X** to tick the row, or **Y** to tick all rows (**Y** again clears them). Then press **+** and choose the same entry. A question lists what will go. The save data stays.
- [[Mods]] row: opens [[Mod Actions]] — see [Mods](#mods).
- [[Saves]] row: opens [[Save Actions]] — see [Manage save slots](#manage-save-slots).

<!-- draft
- since 0.14.760 **+** on every tab opens the menu of the row under the cursor (or of the ticked rows), the same menu as **A**; its last entry [[Game actions]] opens the menu of the whole game; with the cursor in the header (name, version, mods folder) **+** opens [[Game actions]] at once
- order of [[Game actions]], the same as **+** on the Games list: [[Launch]], [[Dump]], [[Move to SD]] / [[Move to NAND]], [[Send to another console]] (Switch 1), edit name and icon, [[Create save]], [[Open mods folder]] or [[Create mods folder]], [[Tools]], [[Delete mods]] (only with mods), [[Archive]], [[Delete the whole game]] (on the list: [[Delete]])
- [[Tools]] in it holds what is done once: [[Reset required version]], [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]], [[List meta records]]; on Switch 2 only [[Reset required version]], [[List meta records]] and [[Restore update]] (one entry for each saved update)
- [[Archive]] and [[Delete the whole game]] on the details screen close it after they finish; the Games list then reads the library again
- [[Delete the whole game]] keeps the save data, as on the list; with mods it also offers [[Delete with mods]]
- two separate entries: [[Delete selected components]] (N) in the menu of a [[Content]] row deletes only the ticked rows, or the row under the cursor when none is ticked; [[Delete the whole game]] (last entry of [[Game actions]], before 0.14.757 a plain "Delete") deletes the base game, all updates and DLC, and its question lists them: base game and update with versions, number of DLC
- (v0.14.600) [[Content]] tab, menu of one DLC → [[Restore required version]]: puts back the game version that the DLC asked for before the Hub lowered it at install (the Hub keeps the old values in `/config/kefir/dlc_required.txt`); for a DLC that the Hub did not change it says [[The Hub did not lower this DLC. Nothing to restore.]]
-->

## Select several games
- Press **X** to select or unselect the focused game.
- Press **Y** to invert the selection.
- Press **B** to clear the selection (press **B** again to leave).

The actions at the top of the **+** menu apply to every selected game. With nothing selected they apply to the focused game. The title of the menu shows the name of the game or the number of selected games.

## Move a game between NAND and microSD
Moving copies the content to the other storage, switches the game over to the new copy, and only then deletes the old copy.

**One game, from the details screen:**
1. Open the game with **A**, press **+** and choose [[Game actions]].
2. Choose [[Move to SD]] or [[Move to NAND]]. Only the direction that has something to move is shown.
3. A summary lists each part that moves, each part that stays, the total size, and the free space on both storages before and after. Choose [[Move]].

<!-- shot: games-move-summary | Move summary dialog: base game NAND > SD with size, free space before and after, Back / Move buttons -->

**Several games, from the list:**
1. Select the games, press **+**.
2. Choose [[Move to SD]] or [[Move to NAND]]. This starts at once, without a summary.

**One part only (for example only the DLC):** on the [[Content]] tab press **A** on the part and choose [[Move to SD]] or [[Move to NAND]].
<!-- draft
- Several games, mixed storage: [[Move to NAND]] is shown when at least one selected game has a part on microSD; [[Move to SD]] when at least one has a part on NAND; both are shown for a mixed selection
- each game moves only its parts that are on the other storage; parts already on the target stay where they are
- the free-space check runs per game: a long selection can move the first games and stop with a not-enough-space error on a later one
-->

## Send a game to another console
<!-- draft
- new in v0.14.299: [[Send to another console]] in the list menu (select games, press **+**) and in [[Game actions]] of one game (open with **A**, press **+** → [[Game actions]])
- it asks [[How is the other console connected?]]: [[USB cable]] or [[Wi-Fi (same network)]]; the games skip the [[Choose games]] step
- then the same flow as [[Console Transfer]] → [[Send installed games]]: see the console-transfer page, section Move installed games
- base game, updates and DLC of each selected game are sent
-->

!!! warning
    Moving a whole game is refused before it starts if the target storage does not have enough free space. You can cancel while data is copied; near the end, when the game is switched to the new copy, cancelling is no longer possible. Do not turn the console off during a move.

## Export a game as NSP (dump)
1. Select the games (or focus one), press **+** and choose [[Dump]].
2. Choose what to export: [[Dump All]], [[Dump Application]] (base game), [[Dump Patch]] (update), [[Dump AddOnContent]] (DLC) or [[Dump DataPatch]]. Only the parts that all selected games have are offered.
3. In [[Select dump location]] choose where to write:
    - [[microSD card (/dumps/)]] — files go to `/dumps/NSP/` on the microSD card.
    - [[USB transfer (Switch 2 Switch)]] — sends to another console over USB.
    - [[/dev/null (Speed Test)]] — reads the data and throws it away, to test speed.
    - Network locations and USB drives you have set up also appear here.

<!-- draft (v0.14.505): USB export to a PC
- new place in [[Select dump location]]: [[USB export to PC (usb_export.py)]] — sends the NSP files to a PC over the USB cable
- on the PC: Python 3, `pip install pyusb crc32c`, on Windows the libusbK driver (Zadig); run `python usb_export.py <folder>` from `tools/usb/` of the Kefir Hub repo
- `--library <folder>` (more than once allowed): a file whose title id and version (or newer) is already there or in the export folder is skipped; the progress shows [[Skipped, already on the PC]]
- the console waits with [[Waiting for USB connection...]] until the script runs; MTP is off during the export and on again after it
- a file arrives as `.temp` and gets its name when it is complete
-->

<!-- draft (v0.14.500): Switch 2 game actions
- Switch 2 now shows: move to microSD/NAND (whole game and single components), delete components, delete the game, archive, create save, mods folder and delete mods
- still hidden on Switch 2 (they need keys or sigpatches): edit game data, send to another console, create repack, compress, force language, restrictions, pack into romfs.bin, open the content in the file browser
-->
<!-- draft (v0.14.613): Switch 2 reset required version
- Switch 2 now also has [[Reset required version]] in the game options (one game: in [[Tools]]; several games: in the **+** menu itself)
- it sets the version the console asks for at game start to zero, and lowers the game's newest-version entry to the installed update; use it after deleting an update to start the older version; an online check can bring the question back
- it does not remove the update, does not back anything up, and does not change DLC (on Switch 2); a save made by a newer version may not load in an older one
-->
<!-- draft (v0.14.635): reset required version for several games
- with several games selected, [[Reset required version]] resets the ones it can and skips the others without an error
-->
<!-- draft (v0.14.640): required versions are reset after a system software update
- when Kefir Hub starts and the system software is newer than at its previous start (updated by the Hub or in any other way), it runs [[Reset required version]] for every installed game by itself; a progress window shows the game names, [[Stop]] cancels
- it does not ask; games that cannot be reset are skipped; a DLC whose demand was lowered is listed afterwards, as with the manual action
- the first start of this Kefir Hub version only remembers the system software version; a downgrade does nothing; sysMMC and emuMMC are counted separately
-->

<!-- draft (v0.14.614): Switch 2 update backup
- Switch 2: [[Game Details]], content tab, on an update: [[Back up and delete update]] copies the update to `/config/kefir/update_backup/` on the memory card, deletes it and resets the required version; the game then starts in its older version
- the older version may not read saves made after the update; back up saves first
- the game options then show [[Restore update]] with the version number; it installs the saved update again, only when the game is installed and has no update; the backup stays on the card
- both are refused for the game the Hub was started from
-->
<!-- draft (v0.14.507): Switch 2 NUP games tab
- pills like installed games: [[Base]], [[DLC]] (with a count when more than one), [[Update]] (an update inside the .nup, or an update-only .nup of the same game beside it), LayeredFS (the game has mod sets in NX2 BreRun's folder `nup-<title id>/modsets/`, with a count when more than one); RM and SR as two pills, one under the other
- List layout: taller rows, bigger icon; name, path (scrolls), the pills under them; on the right RM over SR, [[Fits]] / [[Too big]], and the size always last (it no longer scrolls with the path)
- Icon / Grid layouts: the same pills on the icon (top: Base/DLC/Update/LayeredFS, bottom: RM/SR), the green/red fit dot stays in the corner
- A opens [[Start with]] (N Launcher / NX2 BreRun / [[Details]]); Y and START → [[Details]] open the details: Title ID, version, content (base, update version, DLC count), RM/SR, donor and fit, path, size (and file count of a split dump), mod set names, BreRun or N Launcher save folder with its size, [[Last played]] (time of BreRun's log.txt of the game)
- the option "Default launcher" is gone: A always asks
- (v0.14.513) [[Details]] is a full-screen [[Game Details]] card like the installed games' one, not a side panel: cover with the pills, publisher, Title ID, version (update version), Memory, [[Mods]]; right: [[Last played]], [[Donor]] and fit, [[Components]], [[Size]], [[Saves]] count and size, [[Update]]; the path under them; tabs [[Content]] (each package of the .nup: Application / Patch / AddOnContent with version and Title ID) and [[Saves]] (each launcher save folder with size and file count); L/R switch tabs, A opens [[Start with]], B goes back
- (v0.14.517) mods and saves are read from every launcher's folder of the game: NX2 BreRun `nup-<title id>/`, N Launcher `/switch/n-launcher/<title id>/`, NX2 Flow `/nx2-flow/<title id>/`; mods = `mods/` (the default set, when not empty) and each folder of `modsets/`; the LayeredFS pill counts all of them
- the card has three tabs: [[Content]], [[Mods]] (each mod set: the launcher in brackets, the set name, its path, size and file count; empty tab: [[No mods found for this game]]) and [[Saves]]
- [[Saves]] tab: each launcher's `save/` and `saves/<slot>/`, and the donor game's own saves on the console (account, Save ID, size); rows grouped and sorted by the program they belong to, shown in brackets
- [[Mods]] row: the number of mod sets and the launchers that hold them, e.g. "3 (BreRun, N Launcher)"
- [[Donor]] takes two lines: the donor name, then [[Fits]] / [[Too big]] and the donor's RM / SR; [[Last played]] moved to the lower right group (newest log.txt of any launcher), [[Components]] left the stats (the [[Content]] tab shows the count)
- long values (game name, path, mods, donor) scroll inside their column; the tab rows scroll with Up/Down and touch
- (v0.14.518) Switch 1 dumps are listed too: `.nsp`, `.nsz`, `.xci` and 7-Zip split `.001` (later parts and `*.update.nsp` are not separate rows; the size counts all parts) from the same folders as the NUPs; pill "Switch 1"; no RM/SR, fit, mods or [[Details]]
- (v0.14.529) A on a Switch 1 dump offers [[NX2 BreRun: game library]]: BreRun opens its library (it takes no path of a Switch 1 game), and A on the game's card there starts it through LayeredFS (with a donor; RomFS mod sets apply)
- (v0.14.583, replaces the Y button above) list buttons as in Installed Games: **X** ticks a game, **Y** inverts the ticks, **B** drops them; **A** = [[Actions]]: the launchers and [[Details]]; **+**: [[ACTIONS]]: [[Open in file browser]] (one game) and [[Delete]] (the ticked games, or the one under the cursor), then the view options
- (v0.14.583) [[Sort]]: [[Alphabetical]], [[Size]], [[Enough memory]] (games that fit the donor's memory first), [[Switch 2 / Switch 1]] (NUP games first, then Switch 1 dumps)
- (v0.14.584) every icon has a number in its corner: **2** = a Switch 2 game, **1** = a Switch 1 dump. A Switch 1 `.nsp` / `.nsz` / `.xci` shows its own icon; this needs `/switch/prod.keys` on the card. A split `.001` dump has no icon
- (v0.14.753) the tab is now called [[Games from files]] (was "NUP games"), because it lists NUP, NSP, NSZ and XCI files; the empty tab says [[No games found.]] and [[Put .nup / .nsp / .nsz / .xci files (or all parts of a split one) in /Games on the card.]]
- (v0.14.753) [[Start with]] has NX2 Flow when `/switch/nx2-flow/nx2-flow.nro` is on the card: [[NX2 Flow: start this game]] starts the file at once, with the options and mods set for the game in NX2 Flow, and closing the game goes back to NX2 Flow; [[Open NX2 Flow]] opens its menu. A Switch 1 `.nsp` / `.xci` starts at once only when `/switch/prod.keys` and NX2 Flow's Switch modules (`/nx2-flow/compat/`) are on the card; NX2 Flow takes the modules out itself the first time. `.nsz` is not offered: NX2 Flow does not read it. 32-bit Switch 1 games start only from the NX2 Flow menu
-->

From the details screen: press **+** → [[Game actions]] → [[Dump]], or on the [[Content]] tab **A** → [[Dump]] for a single part.

Settings for dumps are in **+** → [[Advanced]] → [[Dump options]] (see [Dump options](#dump-options)).

## Create one merged NSP (repack)
A repack puts the base game, its newest update and all DLC into one NSP file.

1. Open the game with **A**, press **+** → [[Game actions]] → [[Tools]] → [[Create repack]].
2. Tick what to include: [[Application/BASE]], [[Patch/Update]], [[AddOnContent/DLC]].
3. Choose [[Create repack]] at the bottom.

The file is written to `/games/` on the microSD card.

## Delete a game
1. Select the games (or focus one), press **+**.
2. Choose [[Delete]] and confirm with [[Delete]]. If a selected game has mods, the question also offers [[Delete with mods]]: it removes the game's mods too (cheats stay).

This removes the installed base game, updates and DLC and drops the game from the list. **Save data is kept** — the saves then appear in [[Saves]] under [[Deleted Games]]. To remove saves too, delete them in [Saves](saves.md#delete-a-save-from-the-console).

## Game restrictions
Let a game start without a linked Nintendo Account, or allow screenshots and video capture where the game forbids them.

1. Open the game's details screen, press **+** → [[Game actions]] → [[Tools]] → [[Restrictions]].
2. Switch [[Linked Nintendo Account required]], [[Screenshots allowed]] or [[Video capture allowed]]. Turning video on also allows screenshots.
3. The change applies on the next launch.

!!! warning
    This rewrites the game's control data (base game and update), so the console needs sigpatches (Kefir includes
    sys-patch). Installing the update again brings the original restrictions back; switch them again then.

## Force a game's language
Start a game in another language than the console's, for example English for a translation that replaces the English text.

1. Open the game's details screen, press **+** → [[Game actions]] → [[Tools]] → [[Force language]].
2. Pick a language (only the game's own languages are listed) or [[Off]].
3. The next launch uses it. [[Languages]] on the details screen then shows "[[Forced: ]]…".

Translation packs that carry a `kefir_lang.json` file set this automatically when you install them.
The setting is Atmosphère's `override_language` in `/atmosphere/contents/<Title ID>/config.ini`.

## Edit a game's name and icon

<!-- shot: games-edit-name-icon | Edit name and icon screen of an installed game: Name, publisher, version, icon, Language and Restrictions rows -->

<!-- draft
- open: on the Games list press **+** → [[Edit name and icon]]; or on the details screen press **+** → [[Game actions]] → [[Edit name and icon]]; or tap the game icon on the details screen
- one screen: [[Name]], publisher, version, icon, [[Language]] (only when the game lists its languages; opens the same list as [[Force language]]) and [[Restrictions]] (the same switches as Game restrictions)
- icon: a picture from SteamGridDB or from the file browser; [[Current icon]] keeps the game's own icon
- after the icon was changed once, the icon dialog ([[Choose Icon Source]]) has a third button, [[Default icon]]: it puts the game's own icon into the preview; [[Save]] writes it
- [[Save]] writes the change into the game's control data ("[[Saved]]"); the Hub then pushes the game record to the system again, so the HOME menu reads the new name and icon without a restart (switch: pending); the Games list and the details screen show the new icon at once
- 0.14.440: on firmware 19.0.0+ the HOME menu keeps the name and icon in a second system cache that also survives a reboot; [[Save]] and Restore now clear it too; a game edited with an older Hub keeps its old HOME icon until it is saved once more
- needs sigpatches (Kefir includes sys-patch), like Game restrictions
- a big picture is saved at lower JPEG quality until it fits the game's icon slot; if it still does not fit: "[[This picture does not fit in the game's icon slot, even at low quality. Try a simpler picture.]]"
- some games keep their name in a newer format (for example Zelda: Breath of the Wild): only the icon and version change, the Hub says "[[This game keeps its name in a newer format: only the icon and version change]]"
- the first change keeps a copy of the original control data in `/config/kefir/control_original/`; after that **+** shows [[Restore original name and icon]]: it puts back the name, publisher, version and icon; restrictions stay as they are
- installing the update again brings the game's own name and icon back (the update has its own control data)
-->

## Mods folder
Atmosphère loads mods for a game from `/atmosphere/contents/<Title ID>/` on the microSD card (LayeredFS).

- On the details screen, [[Mods folder]] shows [[Not found]], [[Empty]] or [[Found]] with the size of the mods.
- On the Games list, focus the game and press **+** → [[Open mods folder]] to open it in the file browser. On the details screen the entry is in **+** → [[Game actions]]. If it does not exist the entry is called [[Create mods folder]]; confirm with [[Create]].
- From the list, **+** → [[Create mods folders]] creates the folder for every selected game.
- [[Delete mods]] in the same menu removes everything in the folder except `cheats/`; cheats are managed in [Cheats](cheats.md).

[[Tools]] → [[Pack into romfs.bin]] in the same menu is shown when the game has a `romfs` folder in its mods folder. It packs `<Title ID>/romfs/` into one file, `<Title ID>/romfs.bin`, without compression. Atmosphère reads it the same way, but opens one file instead of thousands.

1. A dialog asks what to do with the folders: [[Back]], [[Keep folders]] or [[Delete folders]]. Files left in `romfs/` take priority over `romfs.bin`, so keeping the folder gives no gain.
2. The Hub checks the free space before it writes anything. With [[Delete folders]], only the largest `romfs.bin` must fit: titles are packed largest first, and each `romfs/` folder is deleted right after its file is written. With [[Keep folders]], all files together must fit. 64 MB always stay free. If the files do not fit, nothing is packed and the dialog shows the space needed and the space free.
3. A title that already has a `romfs.bin` is skipped, and the old file is not overwritten. A half-written file is named `romfs.bin.part` and is removed when you cancel or an error occurs.
4. The end report lists each title as packed (with the size), skipped (with the reason) or failed (with the error code).

An empty folder does nothing; copy the mod's files into it.

## Mods

<!-- shot: games-mods | Game Details, Mods tab: one mod on, one off, the Cheats row -->

<!-- draft
- Game Details, tab [[Mods]]: the game's mods marked ON or OFF; the last row [[Cheats]] opens the cheat files
- **X** ticks a mod, **Y** inverts the ticks; **Right** = [[Enable]] and **Left** = [[Disable]] for the ticked mods, or for the focused mod when none is ticked
- **+** or **A** = [[Mod Actions]]: [[Enable]] or [[Disable]], [[Rename]], [[Open mods folder]], [[Delete]]; with several mods ticked: [[Enable]], [[Disable]], [[Open mods folder]], [[Delete]]; the last entry is [[Game actions]]
- (v0.14.618) while mods are ticked, **A** ticks or unticks; [[Mod Actions]] opens with **+**
- enabling several ticked mods of which only one can be on changes nothing and says [[Only one of these mods can be on at a time.]]
- one LayeredFS mod per game is on at a time: turning one on turns the other off; a mod made only of patches is independent
- switching renames folders only (disabled_<name> inside atmosphere/contents/<Title ID>, patch files get .ips.off); applies at the next start of the game
- files that were already in the mods folder show as [[Unnamed mod]]
- FIX = a switch was interrupted; **A** → [[Finish enabling]] or [[Finish disabling]]
- install: in Files select an archive or a folder, **+** → [[Install as mod]]; or open the archive and press **A** on the [[Install as mod]] row at the top; pick the game if asked; type a name or keep the offered one; the new mod is turned on
- (v0.14.657) while a mod is deleted the box names the file being removed and shows the files done, the total and the files per second; a long game name in the details header scrolls.
- (v0.14.656) installing and deleting a mod can be minimised with R3 and show the speed plot; the "Mod installed" window shows the time spent, average and max speed; archives sent from the PC and unpacked on the console (inbox, SD bundles, Files › Extract) use the faster writer.
- (v0.14.654) deleting a mod, and cleaning what an aborted install left, shows a bar and the file count; it deletes file by file, so **B** cancels it and the console answers while it works
- (v0.14.647) the game choice of [[Install as mod]] lists the installed games only (an archived game is not installed); the last row [[Not installed games]] opens the others; **B** there goes back to the installed games; **B** on the first list asks [[Stop installing the mod?]]
- cheats inside the package are added; existing cheat files are not replaced
- IPS patch folders put into atmosphere/exefs_patches by hand appear after the tab is opened; they can be switched, not renamed or deleted
- [[Delete mods]] also removes mods that are off, DLC mods and the patch folders the Hub installed
- badge: the [[Mods]] / LayeredFS pill shows only when the mods folder holds a mod (config.ini or cheats alone do not count); it is grey when every mod is off
- Switch 2: the tab works with kaiHEN mods in kaihen/contents/<title id>; no Cheats row; patches and cheats in a package are skipped
- Switch 2: when a game loader (NX2 Flow, BreRun, N Launcher) has put a game's files into that folder, the tab lists nothing and says to open the loader; the Hub changes nothing there
- Switch 2: the tab also lists the mods of the loaders (NX2 Flow, N Launcher, BreRun); the right column says who reads the mod: kaiHEN or the loader; on / off writes the same file the loader uses, so both show the same; loaders that take one mod at a time switch the others off
- Switch 2, tab NUP games: the game card, tab [[Mods]]: the same buttons (**X**, **Y**, **Left** / **Right**, **+** = [[Mod Actions]]); a Switch 1 dump has a card when its file name holds the title id
- (v0.14.626) a translation mod can show its version in the right column, after the reader (for example "kaiHEN · v9"): it comes from `kefir_translation.json` in the mod's folder, written by the translation package; a missing or broken file shows the mod as before
- Switch 2, [[Install as mod]] with a loader on the card asks [[Where to install the mod?]]: [[kaiHEN: installed game]] or a loader; for a loader it then asks the game (from the NUP games on the card) and copies only the RomFS files
- (v0.14.586) Switch 1, with [[Low-memory mod loading]] on in [[Kefir Settings]]: the right column of a LayeredFS mod that is ON also says how Kefir loaded the mods at the game's last start: [[low memory]] and the time in seconds (the new loading worked); only the time (the old loading was used, normal for a `romfs.bin` mod); [[not loaded]] (the game ran without its mods)
- it is read from `romfs_build_info.txt` in the game's mods folder; while the switch is on, Kefir writes that file at every start of the game with mods; the file is not a mod and the Hub does not change it; [[Delete mods]] removes it
- (v0.14.587) Switch 1, several mods at once: on a Kefir that has it (patch core 0040) and with [[Low-memory mod loading]] on, a LayeredFS mod that holds only a `romfs` folder is switched on next to the other mods; nothing is switched off; **A** on each mod, or tick several mods and choose [[Enable]]
- a mod with any other part (`exefs`, `exefs.nsp`, `romfs.bin`, `manual_html`, `romfslite`, `romfsliteex`) is still one per game: switching it on switches off only the other mod of that kind ([[Turned off: ]]), the `romfs`-only mods stay on
- (v0.14.627) the `romfsliteex` / `romfslite` folders (RomFSLite, a lighter `romfs` for big mods) are parts of a mod: they go to disabled_<name> and back together with `exefs` and `romfs`
- when two mods that are on hold the same file, the game sees one of them: the mod that was on in the old way (files at the top of the mods folder) wins, then the mods by name, A before B; the Hub can merge such files (see v0.14.589 below); after the next start of the game the right column of a mod that is ON says how many files were hidden: [[files overlap]]
- at most 30 such mods on per game; mods of DLC are one at a time
- with [[Low-memory mod loading]] off, or on Atmosphère without it: one LayeredFS mod per game as before; mods left on together show `[FIX]` ([[Interrupted. Press A.]]): [[Finish enabling]] makes that mod the active one and switches the others off, [[Finish disabling]] switches it off; no file is lost
- (v0.14.589) Switch 1, files that several mods change: nothing to look for in a menu; after a mod is switched, renamed, deleted or installed, and when the Mods tab opens, the Hub looks through the mods that are on ([[Checking...]]); when several of them hold the same archive it asks once: [[Several of the mods that are on change the same files. Kefir Hub can merge these files so that the mods work together. Your mods are not changed. You can switch this off in the list of mods. Merge?]] with [[Yes]] and [[Not now]]
- after [[Yes]] the Hub merges ([[Merging]]) and the list of mods gets the row [[Merged files of mods]] with `[ON]` and the count of files ([[merged]], [[first mod wins]]); from then on the Hub merges again by itself after every change of the mods of that game, without asking
- to switch it off: **A** on the row [[Merged files of mods]] → [[Disable]]; the merged files are removed, the row stays as `[OFF]` and the Hub does not ask again; [[Enable]] on the same row merges again; [[Not now]] in the question gives the same `[OFF]` row; the row is not a mod: it cannot be ticked, renamed or deleted
- **A** on the row → [[Shared files]]: each file, the mods that hold it, and [[merged]] or [[first mod wins]]; a row with `[FIX]` and [[Out of date. Press A.]] means a merge was stopped or failed: **A** → [[Enable]] tries again
- it merges archives (SARC: `.pack`, `.sarc`, `.szs`, `.sbactorpack` and the like, also inside zstd `.zs` and Yaz0) and the resource size table (Breath of the Wild, Tears of the Kingdom): inner files that different mods changed all get in; an inner file that two mods changed differently comes from the first mod; any other shared file stays with the first mod ([[first mod wins]])
- the merged copies are in the folder `enabled_!merged` in the game's mods folder; the mods themselves are never changed; an update of the game makes the Hub merge again; with fewer than two such mods on, the row and the merged files go away; mods changed from a PC (not in the Hub) are seen only when the Mods tab of the game is opened
- needs `prod.keys`: the Hub reads the game's own files to see which mod changed what; from the Album only small archives (about 7 MB) are merged, start the Hub over a game (hold **R**) for big ones; [[Merge failed!]] = close the game and try again
- a merge that was stopped (cancelled, failed, or the Hub closed in it) is not started again by itself: the row shows `[FIX]` until **A** → [[Enable]] or [[Disable]]
- (v0.14.602) installing a mod whose name is already there asks what to do: [[Update: new files over the old ones, nothing is deleted]], [[Replace: delete the old mod, then install]], [[Rename: install under another name]] (offers the name with " 2" and asks again if that one exists too) or [[Back]]; on Switch 2, for a mod that goes to a loader, only the replace choice is offered
-->

<!-- shot: games-mods-merge-question | The question after two mods that change the same archive are switched on: Not now, Yes -->

<!-- shot: games-mods-merged-row | Mods tab: two mods ON and the row "Merged files of mods" with [ON] and the count of merged files -->

## Manage save slots
These actions work on the game's save data on the console. To back up or restore saves, use [Saves](saves.md).

On the details screen, [[Saves]] tab:

- **X** or [[Create save slot]]: creates an empty save for a user who does not have one yet.
    1. Pick the user.
    2. Pick the size: default, +16 MiB or +64 MiB.
    3. Check the summary and choose [[Create]].
- [[Increase save size]]: makes a save slot larger (+16 MiB or +64 MiB). A save cannot be made smaller. Confirm with [[Increase]].
- [[Save information]]: shows user, type, size and save ID.
- [[Backup and restore]]: opens [[Saves]] showing only this game.

<!-- draft
- replaces the list above; Game Details, tab [[Saves]]: **X** ticks a user's row, **Y** inverts the ticks; **+** or **A** = [[Save Actions]]; its last entry is [[Game actions]]
- (v0.14.618) while rows are ticked, **A** ticks or unticks; [[Save Actions]] opens with **+**
- a user without a save of the game has a grey row, [[No save yet. A restore creates it.]]; it can be ticked
- [[Save Actions]]: [[Create backup]] (the ticked saves); [[Restore]]: choose one backup of this game, made by any user; it goes to every ticked user, and missing saves are created; [[Backup and restore]]; [[Delete]] (a backup is made first)
- with one row only, after [[Restore]]: [[Create save slot]] on a grey row (no question about the user), or [[Increase save size]] and [[Save information]] on an existing save
- Switch 2, NUP game card, tab [[Saves]]: the same menu for the saves of the donor game; **+** on a launcher's save folder opens that folder in the file browser
-->

From the list, **+** → [[Create save]] creates a default save for all selected games for the user you pick. Games that already have a save for that user are skipped.

When a game is under the cursor (or several are ticked), the storage row of the memory where it is installed shows "<game size> / <free space>" (for example "6.2 GB / 41.3 GB"), not the game size alone; the other row keeps showing free space.

## Sort, search and filter
Press **+**:

- [[View]] → [[Layout]]: [[List]], [[Icon]], [[Grid]] or [[HB Menu]].
- [[View]] → [[Sort]]: [[Updated]], [[Alphabetical]], [[Publisher]], [[Storage]], [[Last played]], [[Play time]]; [[Order]]: [[Descending]] or [[Ascending]].
- [[View]] → [[Update play time]]: reads the total play time of every game from the console's play log, then sorts by it. Run it before sorting by [[Play time]].

The installed size of the game (base game, updates and DLC on the memory card, system memory and game card); [[Descending]] puts the biggest game first; the list may pause a moment while the sizes of all games are read (also for [[Storage]]).
- [[Search]]: type part of a name to show only matching games. [[Clear search]] shows all games again.

## Options

<!-- draft
- one game focused or selected: **+** on the Games list has the same entries in the same order as [[Game actions]] on the details screen; [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]] and [[List meta records]] are in [[Tools]]
- several games selected: [[Dump]], [[Move to SD]], [[Move to NAND]], [[Send to another console]], [[Create save]], [[Create mods folders]], [[Reset required version]], [[Archive]], [[Delete]]
- after them the section [[LIBRARY]] for the list itself: [[Launch random game]], [[Search]], [[Clear search]], [[View]], [[Advanced]]
-->

<!-- draft
- [[Compress game]] checks before it reads the game: firmware 12.0.0+ (else [[Compressed games need firmware 12.0.0 or newer. Update the console first.]]); console keys /switch/prod.keys present and good (else [[The console keys (prod.keys) are missing, outdated or do not fit this console. Kefir Hub needs them to read and rebuild the game.]] and the offer [[Yes, dump the keys]]: the console restarts, Lockpick_RCM dumps the keys, the console starts again by itself; no Lockpick_RCM.bin in /bootloader/payloads = says so)
- after the estimate it checks free space on the game's storage (microSD or console memory): the new copy + 2% of the storage (at least 64 MB); not enough = [[Not enough free space to compress this game.]] with needed / free / how much to free, nothing is written
- an engine error about keys during the estimate or the compress also gives the dump offer; other errors show [[Compress failed!]] with the engine's words
- engine hacBrewPackLZ 1.5.6
-->
In **+** → [[View]] and **+** → [[Advanced]]. [[List meta records]] is in **+** → [[Tools]].

| Option | What it does | Default |
|---|---|---|
| [[Layout]] | How games are shown. | [[Icon]] |
| [[Sort]] / [[Order]] | Sort field and direction. | [[Updated]], [[Descending]] |
| [[Show unavailable games]] | Shows games that have no installed content or unreadable data. | On |
| [[Hide forwarders]] | Hides forwarder shortcuts. | Off |
| [[List meta records]] | One game selected: lists every installed record (type, storage, version). | — |
| [[Refresh]] | Rescans the library. | — |
| [[Title cache]] | Keeps game names and icons so the list opens faster. | On |
| [[Delete title cache]] | Clears the cache; names and icons are read again. | — |

## Dump options
**+** → [[Advanced]] → [[Dump options]]. The XCI options apply to game card dumps (see [Game card](install/gamecard.md)).

| Option | What it does | Default |
|---|---|---|
| [[Created nested folder]] | Puts each dump in a folder named after the game. | On |
| [[Append folder with .xci]] | Names that folder with the `.xci` extension too. | On |
| [[Trim XCI]] | Cuts unused space from the end of an XCI. | Off |
| [[Label trimmed XCI]] | Adds "(trimmed)" to the name of a trimmed XCI. | Off |
| [[Convert to common ticket]] | Converts a personalised ticket to a common one in the dump. | On |

## Problems
**[[Move]] or [[Move to SD]] is missing.** The game is already completely on that storage. Only directions with something to move are offered.

**[[Move failed!]] right after starting.** Usually not enough free space on the target. Free space or move one part only: on the [[Content]] tab press **A** on it and choose [[Move to SD]] or [[Move to NAND]].

**[[Dump]] is not in the menu.** One of the selected games has no readable installed content. Select only installed games.

**[[No matching installed content to dump]].** The selected games do not have the part you chose (for example no DLC).

**[[Play statistics are unavailable]].** The console's play log could not be read; [[Play time]] and [[Last played]] stay empty.

**A deleted game still shows saves.** This is intended: [[Delete]] keeps save data. Manage it in [Saves](saves.md).
