# [[Games]]

The list of games installed on the console. From here you launch a game, see what is installed (base game, updates, DLC), move it between the console's internal memory (NAND) and the microSD card, export it as NSP files and delete it.

**Where:** [[Tools]] → [[Game Tools]] → [[Games and Saves]], tab [[Installed Games]]. On Nintendo Switch 2: [[Tools]] → [[Games]].

<!-- shot: games-list | Games list in the default Icon layout, one game focused, footer with A Details / L3 Launch / START Options -->

<!-- draft v0.14.899
- Nintendo Switch 1: this list is the [[Installed Games]] tab of [[Games and Saves]]. The other tabs are [[Deleted Games]] and [[Backups]], see [Saves](saves.md). **L** / **R** or a tap change the tab
- Nintendo Switch 1: **+** has a new entry [[Saves]] under [[Launch]]. It gives the save actions for the focused or ticked games: [[Create backup]], [[Restore]], [[Delete]], WebDAV sync
- Nintendo Switch 1: **+** → [[Saves]] on a forwarder shortcut that has no save data opens its [[Game Details]] on the [[Saves]] tab, which says [[No save data found for this title]]. With several forwarder shortcuts ticked and no save data in any of them, the console says [[No matching saves found.]]
-->

## Read the list

Each game shows small badges:

| Badge | Meaning |
|---|---|
| SD / NAND | Where the game's content is stored: microSD card or internal memory. A game split between both shows both. |
| GC | Part of the game is on the inserted game card. |
| Base, Update, DLC | Which parts are installed. |
| LayeredFS | The game has a mod. The badge is grey when every mod is off. |
| - | No base game is installed (only an update or DLC is left). |

<!-- draft
- Each game also shows its size. In the [[Icon]] and [[Grid]] layouts it is at the foot of the cover, with the SD, NAND and GC badges of the storages it uses. In the [[List]] layout it is in the right column.
- The size includes the game's mods folder on the microSD card. A game on a card with a mod shows SD and GC.
- The mods folder is measured in the background, so its size is added a moment after the list opens.
- The [[Title ID]] is under the badges in the [[List]] layout, at the foot of the cover in the [[Icon]] layout, and in the text of the [[Grid]] layout. The header no longer shows it.
- The header shows free / total space of NAND and microSD. The storage bar shows how much the focused game takes; with several games ticked it shows their combined size.
- Switch 2, the [[All games]] tab: only its [[List]] layout shows the size and the [[Title ID]] this way. Its other layouts look as before, with the [[Title ID]] in the header.
-->

Games with no installed content or unreadable data also appear, unless you turn off [[Show unavailable games]] (see [Options](#options)).

The list updates itself when you install, update, move or delete a game, and when you put a game card in or take it out. If something is still missing, use [[Refresh]] in **+** → [[Advanced]].

## Launch a game
<!-- draft v0.14.899
- On the [[Game Details]] screen, the menu of the base game row (**A** on the row, [[Component Actions]]) also has [[Launch game]]
- A launch closes Kefir Hub and starts the game
- If installs or transfers still run, Kefir Hub first asks [[Installs are still running. Exit anyway?]]
-->

1. Focus the game.
2. Press **L3** (press the left stick in).

You can also launch from the details screen: press **L3**, or press **+** → [[Game actions]] → [[Launch]].

To let the console pick for you, press **+** and choose [[Launch random game]], then [[Launch]] in the dialog.

A game that asks to update even when its update is installed (after going online or updating firmware raised the needed version) stops asking after the next Kefir Hub start. Kefir Hub resets this at start-up with nothing to press.

## See a game's details
<!-- draft
- In [[Game Details]], the language and mods cells each include a short hint inside their focus frame.
- The [[Saves]] tab shows user, type, full save ID and allocated size in four columns; rank, index, data and journal sizes stay with their related values.
-->
<!-- shot: games-saves-table | Game Details saves tab with four aligned columns -->
1. Focus the game and press **A**.
2. The [[Game Details]] screen opens. The top shows [[Title ID]], [[Version]], [[Languages]], [[Mods folder]], [[Play time]], [[Last played]], and how many [[Components]], [[Tickets]] and [[Saves]] the game has.
3. The bottom has three tabs: [[Content]] (base game, updates, DLC), [[Saves]] and [[Mods]] (see [Mods](#mods)). Switch tabs with **L** and **R**.
4. Press **ZL** / **ZR** to go to the previous or next game without leaving the screen.
5. To use the items at the top (for example the language list or the mods folder), press **Up** on the first row of the tab, then **A**.

<!-- shot: games-details | Game Details screen: header stats, Content tab with base game and one update -->

On the [[Content]] tab, each base game and update row shows the file number and the game version, such as `v720896 (1.4.3)`. Add-on content rows show the file number only. The confirmation question before [[Delete selected components]] shows the same format.

What **A** does on a tab row:

- [[Content]] row: opens [[Component Actions]] — [[Dump]] (export only this component), [[Move to SD]] or [[Move to NAND]], [[Open in file browser]] (browse the component's files, read-only), [[Content information]], [[Delete selected components]]. The last entry, [[Game actions]], has the actions for the whole game.
- [[Content]] tab, to delete one component: put the cursor on it and press **+** → [[Delete selected components]]. To delete several at once: press **X** to tick the row, or **Y** to tick all rows (**Y** again clears them). Then press **+** and choose the same entry. A question lists what will go. The save data stays.
- [[Mods]] row: opens [[Mod Actions]] — see [Mods](#mods).
- [[Saves]] row: opens [[Save Actions]] — see [Manage save slots](#manage-save-slots).

Since 0.14.760, pressing **+** on any tab opens the menu for the row under the cursor or for the ticked rows, matching **A**. Its last entry, [[Game actions]], opens the menu for the whole game. When the cursor is in the header (name, version, mods folder), pressing **+** opens [[Game actions]] directly.

The entries in [[Game actions]] follow the same order as **+** on the Games list: [[Launch]], [[Dump]], [[Move to SD]] / [[Move to NAND]], [[Send to another console]] (on Switch 1), edit name and icon, [[Create save]], [[Open mods folder]] or [[Create mods folder]], [[Tools]], [[Delete mods]] (shown only when mods exist), [[Archive]], and [[Delete the whole game]] (shown as [[Delete]] on the list).

Inside [[Game actions]], [[Tools]] holds actions done once: [[Reset required version]], [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]], and [[List meta records]]. On Switch 2, [[Tools]] has only [[Reset required version]], [[List meta records]], and [[Restore update]] (with one entry for each saved update).

Running [[Archive]] or [[Delete the whole game]] on the details screen closes the details screen after finishing, and the Games list reads the library again. [[Delete the whole game]] keeps save data just as on the list, and when mods exist it also offers [[Delete with mods]].

[[Delete selected components]] in the menu of a [[Content]] row deletes only the ticked rows, or the row under the cursor if no row is ticked. [[Delete the whole game]] is the last entry of [[Game actions]] and deletes the base game, all updates, and DLC; its confirmation question lists the base game and updates with their versions, and the number of DLC items.

Opening the menu of a DLC item on the [[Content]] tab and choosing [[Restore required version]] restores the game version that the DLC required before the Hub lowered it during install (the Hub stores prior values in `/config/kefir/dlc_required.txt`). If the Hub did not lower that DLC, it shows [[The Hub did not lower this DLC. Nothing to restore.]].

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
2. Choose [[Move to SD]] or [[Move to NAND]]. This starts at once, without a summary. [[Move to NAND]] appears when at least one selected game has a part on microSD, and [[Move to SD]] appears when at least one has a part on NAND. If the selection has parts on both storages, both options appear.
3. Each game moves only its parts located on the other storage. Parts already on the target storage stay where they are.
4. Free space is checked per game. Moving a long selection can complete the first games and stop with a not-enough-space error on a later game.

**One part only (for example only the DLC):** on the [[Content]] tab press **A** on the part and choose [[Move to SD]] or [[Move to NAND]].

!!! warning
    Moving a whole game is refused before it starts if the target storage does not have enough free space. You can cancel while data is copied; near the end, when the game is switched to the new copy, cancelling is no longer possible. Do not turn the console off during a move.

## Send a game to another console

[[Send to another console]] is available in the list menu (select games, press **+**) and in [[Game actions]] of one game (open with **A**, press **+** → [[Game actions]]).

It asks [[How is the other console connected?]]: [[USB cable]] or [[Wi-Fi (same network)]]; the games skip the [[Choose games]] step. Then follow the same flow as [[Console Transfer]] → [[Send installed games]], see [Move installed games](console-transfer.md#move-installed-games). Base game, updates, DLC, mods and saves of each selected game are sent.

## Export a game as NSP (dump)
1. Select the games (or focus one), press **+** and choose [[Dump]].
2. Choose what to export: [[Dump All]], [[Dump Application]] (base game), [[Dump Patch]] (update), [[Dump AddOnContent]] (DLC) or [[Dump DataPatch]]. Only the parts that all selected games have are offered. On Switch 2 the dump has the base game, the update and the DLC, and Kefir Hub asks for the format next.
3. In [[Select dump location]] choose where to write:
    - [[microSD card (/dumps/)]] — files go to `/dumps/NSP/` on the microSD card.
    - [[USB transfer (Switch 2 Switch)]] — sends to another console over USB.
    - [[USB export to PC (usb_export.py)]] — sends the files to a PC over the USB cable, see below.
    - [[/dev/null (Speed Test)]] — reads the data and throws it away, to test speed.
    - Network locations and USB drives you have set up also appear here.

To export one part of a game, open its details, press **A** on the part on the [[Content]] tab and choose [[Dump]].

Settings for dumps are in **+** → [[Advanced]] → [[Dump options]] (see [Dump options](#dump-options)).

### Export to a PC over USB

1. On the PC, install Python 3, then run `pip install pyusb crc32c`. On Windows, also install the libusbK driver with Zadig.
2. Take the script `usb_export.py` from the folder `tools/usb/` of the Kefir Hub repository.
3. On the console choose [[USB export to PC (usb_export.py)]]. The console shows [[Waiting for USB connection...]]
4. On the PC run `python usb_export.py <folder>`.

A file has the ending `.temp` until it is complete. With `--library <folder>` the script skips a game version that you already have in that folder. MTP is off during the export and turns on again afterwards.

## Reset the required version

After you delete an update, the console can refuse to start the game and ask for the update again. [[Reset required version]] removes this demand. It is in **+** → [[Tools]] for one game, and directly in the **+** menu when several games are selected.

- It does not delete the update and makes no backup.
- An online check can bring the question back.
- A save made by a newer version may not work in an older one.

After an update of the system firmware, Kefir Hub does this by itself for every installed game at its next start. A window shows the progress, and [[Stop]] cancels it. Kefir Hub skips the games that cannot be reset.

### Go back to the version without the update (Nintendo Switch 2)

1. Back up the saves of the game.
2. Open [[Game Details]], select the update on the [[Content]] tab and choose [[Back up and delete update]].

Kefir Hub copies the update to `/config/kefir/update_backup/`, deletes it and resets the required version. To get the update back, choose [[Restore update]] in the options of the game. Both actions are refused for the game that Kefir Hub was started from.

## Games from files (Nintendo Switch 2) {#games-from-files}

On Switch 2 the first tab of the list of games is [[Games from files]]. It shows the `.nup`, `.nsp`, `.nsz` and `.xci` files on the memory card. Kefir Hub does not install them: a game loader starts them. For the folders, the loaders and the donor game, see [Start games from files](switch-2.md#games-from-files).

<!-- draft
- Nintendo Switch 2: the [[Games]] screen has three tabs, in this order: [[Games from files]], [[Installed Games]], [[All games]]. **L** and **R** switch them, or tap a tab
- [[All games]] shows installed games and games from files in one list; its sort order can put files first ([[Games from files first]]) or installed games first ([[Installed games first]])
- in [[All games]], **A** does what it does in the tab the game comes from
-->

Each game shows:

- a number in the corner of the icon: **2** for a Switch 2 game, **1** for a Switch 1 game;
- the badges [[Base]], [[DLC]], [[Update]] and LayeredFS;
- the memory that the game needs (RM and SR), with [[Fits]] or [[Too big]];
- the path and the size.

A Switch 1 file shows its own icon only when `/switch/prod.keys` is on the card.

| Button | Action |
|---|---|
| **A** | [[Actions]]: choose a loader, or open [[Details]] |
| **X** | [[Select]] a game |
| **Y** | [[Invert]] the marks |
| **+** | [[Options]]: [[Open in file browser]] (for one game), [[Delete]], the sort order and the layout |
| **L** / **R** | Change the tab |

You can sort the list by name, by size, by [[Enough memory]] (games that fit first) or by [[Switch 2 / Switch 1]].

[[Details]] opens the card of the game with [[Last played]], [[Donor]], [[Size]], [[Saves]] and [[Update]]. **L** and **R** switch its tabs:

- [[Content]]: the packages in the file.
- [[Mods]]: the mods of every loader. See [Mods](#mods).
- [[Saves]]: the saves in the folders of the loaders.

### What is not there on Nintendo Switch 2

These actions need functions that Switch 2 does not have yet, so they are hidden: [[Send to another console]], [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]] and [[Dump options]].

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
<!-- draft
- In Ukrainian, [[British English]] starts with a capital letter, matching [[American English]].
-->
Start a game in another language than the console's, for example English for a translation that replaces the English text.

1. Open the game's details screen, press **+** → [[Game actions]] → [[Tools]] → [[Force language]].
2. Pick a language (only the game's own languages are listed) or [[Off]].
3. The next launch uses it. [[Languages]] on the details screen then shows "[[Forced: ]]…".

Translation packs that carry a `kefir_lang.json` file set this automatically when you install them.
Translation makers: see [what to put into a translation](translation-format.md).
The setting is Atmosphère's `override_language` in `/atmosphere/contents/<Title ID>/config.ini`.

## Edit a game's name and icon

<!-- shot: games-edit-name-icon | Edit name and icon screen of an installed game: Name, publisher, version, icon, Language and Restrictions rows -->

On the Games list, press **+** and select [[Edit name and icon]]. On the details screen, press **+** and select [[Game actions]] → [[Edit name and icon]], or tap the game icon.

The screen shows rows for [[Name]], publisher, version, icon, [[Language]], and [[Restrictions]]. The [[Language]] row appears only when the game lists its languages and opens the same list as [[Force language]]. The [[Restrictions]] row uses the same switches as Game restrictions.

Choose an icon from SteamGridDB or the file browser, or select [[Current icon]] to keep the game's own icon. Once you change the icon, the [[Choose Icon Source]] dialog adds a third option, [[Default icon]]. Selecting [[Default icon]] puts the game's own icon into the preview; select [[Save]] to write it.

Select [[Save]] to write the change to the game's control data, which displays "[[Saved]]". The Hub then pushes the game record to the system again so the HOME menu reads the new name and icon without a restart. The Games list and the details screen update with the new icon right away.

On firmware 19.0.0 and newer, the HOME menu stores the name and icon in a second system cache that survives a reboot. Saving and Restore clear this cache as well. A game edited with an older version of the Hub keeps its old HOME icon until you save it again.

Editing requires sigpatches. Kefir includes them (sys-patch).

If a picture is large, it is saved at lower JPEG quality until it fits the game's icon slot. If it still does not fit, the Hub shows "[[This picture does not fit in the game's icon slot, even at low quality. Try a simpler picture.]]".

Some games keep their name in a newer format, such as Zelda: Breath of the Wild. For those games, only the icon and version change, and the Hub shows "[[This game keeps its name in a newer format: only the icon and version change]]".

<!-- draft v0.14.954: a game that has no icon file of its own (some games made on a PC) cannot get one: the Hub shows [[This game has no icon of its own, so its icon cannot be changed]] and still saves the name and the version -->

Your first change saves a copy of the original control data in `/config/kefir/control_original/`. After that, pressing **+** shows [[Restore original name and icon]], which restores the name, publisher, version, and icon while leaving restrictions as they are.

Installing the game update again restores the game's own name and icon because the update carries its own control data.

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

The [[Mods]] tab of [[Game Details]] lists the mods of the game with the mark ON or OFF. The last row, [[Cheats]], opens the cheat files.

### Turn mods on and off

- **Right** turns the mod under the cursor on, **Left** turns it off. The change works at the next start of the game.
- **X** ticks a mod, **Y** inverts the ticks. **Right** and **Left** then work on all ticked mods.
- **A** or **+** opens [[Mod Actions]]: [[Enable]] or [[Disable]], [[Rename]], [[Open mods folder]], [[Delete]]. While mods are ticked, **A** ticks and unticks, and only **+** opens the actions.

Kefir Hub only renames folders: a mod that is off is in `disabled_<name>` inside `atmosphere/contents/<Title ID>`. Files that were in the mods folder before appear as [[Unnamed mod]].

If the row shows `FIX`, a change was interrupted. Press **A** and choose [[Finish enabling]] or [[Finish disabling]].

### Install a mod

1. In the [File Browser](file-browser.md), select an archive or a folder, press **+** and choose [[Install as mod]]. Or open the archive and press **A** on the row [[Install as mod]] at the top.
2. Pick the game if Kefir Hub asks. The list has the installed games; [[Not installed games]] opens the others.
3. Type a name, or keep the offered one.

The new mod is turned on by itself. You can minimise the window with **R3** while it works. Cheats in the package are added, but they do not replace the cheats that you have.

<!-- draft v0.14.863: a game file (NSP or NSZ) can hold a translation as a mod.
- The game is installed first and stays clean. When all installs end, Kefir Hub installs the mod and turns it on. It asks first only on a conflict: [[The mod from this package may conflict. Turn it on?]]
- The mod then is in the Mods tab: the user can turn it off, delete it, or install a newer package to update it.
- Works for a file on the card, MTP, FTP and USB.
- Later, without installing the game again: in the File Browser select the file, press **+** and choose [[Install the mod from this package]].
- If the package sets a game language, Kefir Hub turns on [[Force language]] together with the mod. Turning the mod off does not change the language back.
- Other installers (DBI and others) install only the clean game and say nothing about the mod.
-->

<!-- draft v0.14.952: a translation archive that holds `translation.json` (the archives of SWUK and EmuRadar) is installed as a mod without questions about its name.
- [[Install as mod]] on such an archive shows one dialog: [[Install this translation?]], the name of the translation, the game, [[Made for game version]] and [[Installed game version]].
- If the two versions differ, the dialog says whether the game is older or newer and that the translation may not work. The user can still install it.
- The same translation that is already in the game is replaced, whatever its folder is called; one that was off stays off.
- Only one translation of a game is on: another one is listed under [[Will be turned off]] and is turned off, not deleted.
- If the translation names the game language it replaces, Kefir Hub turns on [[Force language]] with it (Switch 1).
- v0.14.956: switching such a translation on in the Mods tab turns it on too. Switching the translation off does not change the language back.
- [[Mod Actions]] of such a translation has [[Check for a new version]]: Kefir Hub reads the catalogs and opens the page of the translation (below); **A** there downloads the new version, checks it and puts it in place of the old one. Needs the internet.
- If the new version changes the program of the game and is made for another game version, it is installed turned off.
-->

<!-- draft v0.14.955: the page [[Game translations]] in [[Game Tools]] (Switch 2: a tile of the Tools tab). It is there only when the language of Kefir Hub is Ukrainian. Needs the internet.
- It shows the installed games that have a Ukrainian translation in one of two catalogs, with the size of the download: EmuRadar (it also holds the translations of GameShelf) and SWUK. Games without one are not shown. When one catalog does not answer, the other one is still shown, and the title says [[No answer from]] and its name.
- Marks on the cover: [[Updates]] = a newer version of the installed translation; [[Installed]] = the newest version is installed; [[Other version]] = the translation is made for another version of the game. No mark: it fits and is not installed.
- The same mark [[Updates]] is on the row of the translation in the [[Mods]] tab of the game. Kefir Hub looks for updates when this page is opened, with [[Check for a new version]], and with the Ukrainian interface also once at the start and in the [[Apps]] tab of the Updater.
-->
<!-- draft v0.14.987: news about translations and updating all of them. Only with the Ukrainian interface.
- Once per start, with the internet connected, Kefir Hub reads the catalogs in the background. If there is news, one window appears with the buttons [[Later]] and [[Open]] ([[Open]] opens [[Game translations]]):
  - [[The translation you asked for is updated:]] and the games: after [[Request an update]], a catalog now has the translation for the game version of the request.
  - [[New translations for the installed games:]] and the games: a catalog has a translation for an installed game that it did not have before.
- Each piece of news is told once.
- [[Game translations]]: the button **Y** ([[Update all]]) is there only when an installed translation has a newer version. It asks [[Updates are available:]] with the games, then downloads and installs them one after the other, and says which were updated and which failed.
-->
<!-- draft v0.14.996: Kefir Hub asks the catalogs of translations once and keeps the answer while it runs. It asks again only after a change: a game, an add-on, a port or an app was installed, or a computer wrote to the card (MTP, FTP, the web page). So a page of translations opened again shows at once.
- [[Game translations]] → **+** ([[Options]]) → [[Refresh the list]] looks for something new by hand. It installs nothing.
- **+** ([[Options]]) → [[Update all translations]] asks the sites again, then shows [[Updates are available:]] with every installed translation that has a newer version, or [[Everything is up to date.]].
- **X** [[Refresh]] in the [[Apps]] tab of the Updater, [[Check for a new version]] and a failed download of a translation also ask the sites again.
- The lists of games ([[Installed Games]], [[Games from files]] and both together) read the card again on screen, a second after the copy is done and its progress window is closed. A mod or a game file copied over MTP shows up without leaving the screen. While games are ticked, the list stays as it is. -->
<!-- draft v0.15.003
- Translation page: the update number "(vN)" of "[[Required game version]]" and "[[Your game version]]" is on its own line.
- If the game is older than the translation needs, the page and the install question also say "[[Update the game to the required version.]]".
-->

<!-- draft v0.15.002: all translations at once, and the install queue.
- [[Game translations]] → **+** ([[Options]]) → [[Download all translations]] takes every installed game that has no translation, and for each one the translation that fits the version of the game. It asks [[Translations to download:]] with the number, the size and the names. [[Skipped, made for another game version:]] counts the games it leaves out.
- [[Download all translations]], [[Update all translations]] and **A** on the page of a translation no longer refuse while another install runs: the translations wait in the [[Install queue]]. **R3** sends the progress window to the corner. [[Game translations]] → **+** → [[Install queue]] shows what runs and what waits.
- At the end one window lists what was installed or updated and what failed.
-->
<!-- shot: games-translations | Game translations: covers of the games, sizes at the bottom, one with the mark Other version -->

<!-- draft v0.14.955: the page of one translation. **A** on a game in [[Game translations]] opens it, and so does [[Check for a new version]] in [[Mod Actions]] of an installed translation (in every language of the interface).
- Left: pictures of the game, the text about it, what is new in this version, the notes of the author, and links as QR codes for the phone. **Up**, **Down** or the right stick scrolls, **Left** and **Right** change the picture, **Y** ([[Enlarge]]) shows the picture on the whole screen.
- Right: [[Translated by]] (the author), a person, AI or both, text only or text with voice, [[Required game version]], [[Your game version]] (green = it fits, red = it does not), the source and the size.
- A game with several translations has one tab for each: **L** and **R**.
- **A** installs at once. Kefir Hub downloads the archive, checks it and installs it as a mod of the game. It asks first only when the game has another version than the translation needs, or when another translation of this game will be turned off.
- The same translation can be on two sites: the row [[Also on]] names the other one, and **X** ([[Source]]) chooses the site to take it from. By itself Kefir Hub takes the copy that fits the version of the game.
- No copy of the translation fits the version of the game, and the game is not older than the version that any of them is made for (old game versions are not supported): [[Request an update]] (button **+**) asks the developer of Kefir Hub for a new version of the translation. Kefir Hub shows what it sends before it sends it: the name and the version of the game, the name of the translation, the versions of Kefir Hub and of the console software, the language, and the emuMMC and applet mode state. One request for one version of the game.
-->
<!-- draft v0.14.993: a translation can have one archive for each version of the game.
- Kefir Hub offers the archive made for the installed version of the game. Example (Sonic Racing: CrossWorlds): the game 1.4.1 gets translation 1.2, the game 2.0 gets 1.3, the game 2.0.1 gets 1.6.
- Where the catalog gives the number of the update (v851968), Kefir Hub compares the numbers; else the names. A catalog that writes 2.01 means the game version 2.0.1.
- The page shows both with the number: [[Required game version]] 2.01 (v851968), [[Your game version]] 2.0.1 (v851968).
- No archive for the installed version: Kefir Hub offers the one for the newest version of the game and warns that the version differs.
-->
<!-- shot: games-translation-page | The page of a translation: picture and text at the left, author, versions, source and the Install button at the right -->
<!-- shot: games-translation-other-version | The page of a translation that is made for an older version of the game: red warning and the button Request an update -->

If a mod with this name exists, choose one of these:

- [[Update: new files over the old ones, nothing is deleted]]
- [[Replace: delete the old mod, then install]]
- [[Rename: install under another name]]

A deleted mod does not go to the Trash. **B** stops the delete.

### How many mods can work at the same time

On Switch 1, normally one mod per game is on. When you turn on another one, the first is turned off and you see [[Turned off: ]] with its name. A mod that has only patches does not count.

Several mods work together when all of this is true:

- [[Low-memory mod loading]] is on in [[Kefir Settings]], and the console was restarted after that;
- your Kefir supports it;
- each mod has only a `romfs` folder.

Up to 30 such mods can be on. A mod with other parts (`exefs`, `exefs.nsp`, `romfs.bin`, `manual_html`, `romfslite`, `romfsliteex`) stays one per game. If you tick several mods that cannot work together and choose [[Enable]], Kefir Hub shows [[Only one of these mods can be on at a time.]] and changes nothing.

With [[Low-memory mod loading]] on, the right column also shows how the mod was loaded at the last start of the game: `low memory` and the time, only the time (loaded in the old way), or `not loaded`.

### Mods that change the same files

<!-- shot: games-mods-merge-question | The question after two mods that change the same archive are switched on: Not now, Yes -->

When several mods that are on hold the same file, the game sees the file of the first mod only. The order is by name, A before B. Kefir Hub finds such mods by itself and asks once whether to merge the files. Choose [[Yes]] or [[Not now]].

<!-- shot: games-mods-merged-row | Mods tab: two mods ON and the row "Merged files of mods" with [ON] and the count of merged files -->

After [[Yes]] the list has the row [[Merged files of mods]]. From then on Kefir Hub merges again by itself after each change of the mods or an update of the game. Your mods are not changed: the merged copies are in the folder `enabled_!merged`.

- **A** on the row → [[Shared files]]: each file, the mods that have it, and the result, [[merged]] or [[first mod wins]].
- **A** on the row → [[Disable]] removes the merged files and stops the question. [[Enable]] merges again.
- `FIX` on the row means that a merge was stopped or failed. Press **A** and choose [[Enable]].

Kefir Hub merges archives (`.pack`, `.sarc`, `.szs`, `.sbactorpack`, also inside `.zs`) and the size tables of *Breath of the Wild* and *Tears of the Kingdom*. When two mods change the same file inside an archive, the version of the first mod stays. For any other file, the first mod wins.

The merge needs `/switch/prod.keys`. In Applet Mode only small archives are merged, about 7 MB; for larger ones start Kefir Hub from its HOME Menu icon. If you see [[Merge failed!]], close the game and try again.

### Mods on Nintendo Switch 2

- The tab shows the mods of kaiHEN (`kaihen/contents/<title id>`) and of the game loaders (NX2 Flow, N Launcher, BreRun). The right column names the one that reads the mod.
- One mod per game can be on.
- There is no [[Cheats]] row. Patches and cheats in a package are skipped.
- When a loader has put the files of a game into the kaiHEN folder, the tab lists nothing. Open the loader to manage these mods.
- [[Install as mod]] asks [[Where to install the mod?]] when a loader is on the card: [[kaiHEN: installed game]] or a loader.
<!-- draft
- Switch 2: the places are a tick list, one or more (NX2 Flow, N Launcher, NX2 Relink, kaiHEN). See the Switch 2 page, Mods.
-->

## Manage save slots
These actions work on the game's save data on the console. To back up or restore many games, use [Saves](saves.md).

Open the details of a game and go to the [[Saves]] tab. Each row is a user or a type of save. A grey row, [[No save yet. A restore creates it.]], is a user who has no save of this game.

- **X** ticks a row, **Y** inverts the ticks.
- **A** or **+** opens [[Save Actions]]. While rows are ticked, **A** ticks and unticks, and only **+** opens the actions.

| Action | What it does |
|---|---|
| [[Create backup]] | Backs up the ticked saves. |
| [[Restore]] | Pick one backup of this game. Every ticked user gets it; a missing save is created. |
| [[Backup and restore]] | Opens [[Saves]] with only this game. |
| [[Create save slot]] | On a grey row: creates an empty save for this user. Pick the size: default, +16 MiB or +64 MiB. |
| [[Increase save size]] | Makes the save larger by 16 MiB or 64 MiB. A save cannot be made smaller. |
| [[Save information]] | Shows the user, the type, the size and the save ID. |
| [[Delete]] | Deletes the ticked saves. Kefir Hub makes a backup first. |

To create a save for several games, select them in the list and choose **+** → [[Create save]]. Games that already have a save for that user are skipped.

On Switch 2, the [[Saves]] tab of a game from a file shows the save folders of its loaders. Press **+** on a folder to open it in the file browser.

## Sort, search and filter
Press **+**:

- [[View]] → [[Layout]]: [[List]], [[Icon]] or [[Grid]].
- [[View]] → [[Sort]]: [[Updated]], [[Alphabetical]], [[Publisher]], [[Storage]], [[Last played]], [[Play time]], [[Size]]; [[Order]]: [[Descending]] or [[Ascending]].
- [[View]] → [[Update play time]]: reads the total play time of every game from the console's play log, then sorts by it. Run it before sorting by [[Play time]].
- [[Size]] sorts by the installed size: base game, updates and DLC. [[Descending]] puts the biggest game first. The list can pause for a moment while the Hub reads the sizes (also for [[Storage]]).
- [[Search]]: type part of a name to show only matching games. [[Clear search]] shows all games again.

## Options

Press **+** on the list of games. With one game you see the same entries as in [[Game actions]] on its details screen. [[Tools]] in this menu has [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]] and [[List meta records]].

With several games you see [[Dump]], [[Move to SD]], [[Move to NAND]], [[Send to another console]], [[Create save]], [[Create mods folders]], [[Reset required version]], [[Archive]] and [[Delete]].

Below them, [[LIBRARY]] has the options of the list itself: [[Launch random game]], [[Search]], [[Clear search]], [[View]] and [[Advanced]].

| Option | Where | What it does | Default |
|---|---|---|---|
| [[Layout]] | [[View]] | How games are shown. | [[Icon]] |
| [[Sort]] / [[Order]] | [[View]] | Sort field and direction. | [[Updated]], [[Descending]] |
| [[Show unavailable games]] | [[View]] | Shows games that have no installed content or unreadable data. | On |
| [[Hide forwarders]] | [[View]] | Hides forwarder shortcuts. | Off |
| [[Refresh]] | [[Advanced]] | Scans the library again. | — |
| [[Title cache]] | [[Advanced]] | Keeps game names and icons so the list opens faster. | On |
| [[Delete title cache]] | [[Advanced]] | Clears the cache; names and icons are read again. | — |
| [[List meta records]] | [[Tools]] | One game: lists every installed record (type, storage, version). | — |

### Compress a game

[[Compress game]] makes the installed game smaller. Kefir Hub checks these things first:

- The firmware is 12.0.0 or newer. An older one cannot start compressed games.
- `/switch/prod.keys` is on the card and fits this console. If not, choose [[Yes, dump the keys]]: the console restarts, saves the keys and starts again.
- There is enough free space for the new copy. If not, Kefir Hub shows how much to free, and writes nothing.

If something else goes wrong, you see [[Compress failed!]] with the reason.

## Dump options
**+** → [[Advanced]] → [[Dump options]]. The XCI options apply to game card dumps (see [Game card](install/gamecard.md)).

| Option | What it does | Default |
|---|---|---|
| [[Create nested folder]] | Puts each dump in a folder named after the game. | On |
| [[Name XCI folder like the file]] | Names that folder with the `.xci` extension too. | On |
| [[Trim XCI]] | Cuts unused space from the end of an XCI. | Off |
| [[Label trimmed XCI]] | Adds "(trimmed)" to the name of a trimmed XCI. | Off |
| [[Convert ticket on dump]] | Converts a personalised ticket to a common one in the dump. | On |

## Problems
**[[Move]] or [[Move to SD]] is missing.** The game is already completely on that storage. Only directions with something to move are offered.

**[[Move failed!]] right after starting.** Usually not enough free space on the target. Free space or move one part only: on the [[Content]] tab press **A** on it and choose [[Move to SD]] or [[Move to NAND]].

**[[Dump]] is not in the menu.** One of the selected games has no readable installed content. Select only installed games.

**[[No matching installed content to dump]].** The selected games do not have the part you chose (for example no DLC).

<!-- draft v0.14.931: a fact for the dump section and a Problems entry. Games bought in the eShop can now be dumped, sent and repacked: Hub reads their personalized ticket from the console and converts it to a common one (setting [[Convert ticket on dump]], on by default). This needs /switch/prod.keys made on the same console. When Hub cannot read the ticket it shows [[This game cannot be copied: the console has no ticket for it that apps can read.]]. When the ticket of the base game fails, Hub copies nothing of that game (an update or DLC can still be exported alone). When only an update or a DLC fails, Hub leaves that part out and copies the rest. -->

**[[Play statistics are unavailable]].** The console's play log could not be read; [[Play time]] and [[Last played]] stay empty.

**A deleted game still shows saves.** This is intended: [[Delete]] keeps save data. Manage it in [Saves](saves.md).
