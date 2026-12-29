# [[Emulators]]

BIOS files for the emulators on your microSD card: Kefir Hub finds the installed emulators and downloads the system files each of them needs into its own folder.

**Where:** [[Tools]] → [[Game Tools]] → [[Emulators]]

<!-- shot: emulators-page | Emulators page with a Download BIOS for RetroArch row, its file count and folder -->

## Download BIOS
<!-- draft
- RetroArch on Switch uses the flat SGB1.sfc and SGB2.sfc files for bsnes. The plan omits same-named higan/nSide directory variants when the flat files are available.
- If a directory already uses either name, show its original path and a unique backup path. [[Back]] cancels; [[Skip]] continues without moving it; [[Move]] + [[Download]] moves it first. The user must confirm. No existing backup is overwritten. Apps that need the old path may stop finding the moved directory.
-->
<!-- shot: emulators-sgb-conflict | Existing SGB folders and the backup paths offered before downloading -->
<!-- shot: emulators-ask-retroarch | The question for RetroArch: only for the installed cores, or all, each with the file count and size -->
The page has one row for each emulator on the card, with the number of files, the size and the folder. If there is no emulator, you see [[No emulator found on the SD card]] and a list of the emulators that Kefir Hub knows.

1. Highlight an emulator and press **A**.
2. Choose what to download. Each answer shows the number of files and the size.
    * RetroArch: [[Only for the installed cores]] or [[All]].
    * Tico: [[Only for the systems it has]] or [[All]].
    * Other emulators: [[Download]].
3. Wait. The window shows the current file and the whole list. Files that are already there are skipped. Kefir Hub checks each file before it puts it into the folder.
4. Read the result: how many files were downloaded, [[already there]] and [[failed]]. If a file failed, run the download again. It gets only the missing files.

| Emulator | It is found by | The BIOS files go to |
|---|---|---|
| RetroArch | `/retroarch/cores` | `/retroarch/cores/system/` |
| Tico | `/tico` | `/tico/system/<system>/` |
| Flycast | its folder | `/flycast/data/` |
| melonDS | its folder | `/switch/melonds/` |
| DraStic | its folder | `/switch/drastic/system/` |
| NetherSX2 | its folder | `/switch/nethersx2/bios/` |
| DuckStation | its folder | `/switch/duckstation/bios/` |

The full set for RetroArch is about 650 MB. The files for PlayStation 2 are about 310 MB of it, and you get them only with [[All]].

Kefir Hub contains no BIOS files. It downloads them from [github.com/Abdess/retrobios](https://github.com/Abdess/retrobios) only when you ask for it. BIOS files belong to the makers of the consoles. Use only files that you have the right to use.

## ROMs from archive.org
<!-- shot: emulators-rom-item | A collection's file list: names, sizes, "on the card" on a downloaded one -->

Below BIOS, the page has the [[ROMS]] section. It shows one row per added collection (with its title, console, archive.org item, and folder) and [[Add a collection]].

A collection is an archive.org item that you choose yourself. The Hub ships no list of items or sources of its own; results come from archive.org's own search. Downloaded files go to `/roms/<console>/` (for example, `/roms/snes` or `/roms/psx`), using the folder names shared by Tico, HaulNX, and RetroArch's scanner. Added collections are stored in `/config/kefir/roms.txt`, one per line, with the console, item id, and title separated by tabs.

Select [[Add a collection]] to pick a console from the list (showing name and folder), then choose one of three methods:

1. [[Popular on archive.org]] lists up to 50 sets for that system, ordered from most downloaded first. Titles name the system and call it a set, collection, or pack. Items requiring an archive.org login, emulators, BIOS packs, and sets for other systems are left out.
2. [[Search archive.org]] narrows that list by words you type on the console or send from a phone or computer.
3. [[Enter an item id]] takes an item id or an `archive.org/details/...` address.

Result rows show the title, size, download count, and id. In the method list, press [[Back]] to return to the console list; the lists show no checkmarks. Pressing **A** on a result reads the item and opens its files right away without saving the collection (a set opens into its games). Choosing [[Keep the collection]] in the options saves it.

If an item has only archive.org metadata and no content files, the Hub refuses it with [[The item has no files to download]]. If archive.org marks an item as restricted (requiring a signed-in user, with metadata `access-restricted-item`), [[Add a collection]] does not offer it, does not keep it, and shows [[This item is restricted: archive.org lets only signed-in users download it, and the Hub cannot sign in. Its files are not offered.]] along with the item id. A collection that becomes restricted after you add it shows the same message and an empty file list. Individual files marked private by archive.org are left out of the file list.

Press **A** on a collection to view its files and their sizes. When the list has more than one file, the first row is [[Filter by words]]. Enter words from a name to show only files containing all of them (case-insensitive; leaving it empty shows all files). Up to 1000 rows are drawn; use filtering to reach the rest. Files already in the folder are marked [[on the card]].

* Press **A** on a file to download it. When files are already marked, pressing **A** marks or unmarks the file like **X** instead.
* Press **X** to mark a file and move the cursor to the next row.
* Press **Y** to invert the marks.
* Press **+** (START) to open options for [[Download the marked files]], [[Download all]], and [[Remove the collection]] (removing a collection keeps already downloaded files).

Downloads use the same window as BIOS, showing the file number and name, a second progress bar for the whole list by bytes, an MD5 check, skipping files already present with the matching size, and final counts. Downloaded archives are not extracted because RetroArch and Tico read zip files directly; to avoid extracting large archives, open a set and download individual files.

## One ROM out of a whole set
<!-- shot: emulators-rom-set | Inside a big zip set: the files of the archive with sizes, without downloading the set -->
Many items on archive.org are one big archive with hundreds of ROMs. You can download a single ROM without the rest of the set.

In the file list of a collection, a big zip, 7z or rar has the mark [[a set: A picks files inside]]. Press **A** on it to see the files inside. An item with only one such set opens straight into its files. A small archive is one game and downloads as it is.

- **A** downloads the file under the cursor.
- **X** marks a file, **Y** inverts the marks. While files are marked, **A** also marks and unmarks. For a CD game mark both the `.cue` and the `.bin` file.
- [[Filter by words]], the first row, finds files by words from their path. The page shows the first 1000 matches.
- **+** has [[Download the marked files]], [[Download the listed files one by one]], [[Download the archive as one packed file]], [[Keep the collection]] and [[Remove the collection]].
- [[on the card]] marks a file that you already have.

### Where the games go

When you open a collection, Kefir Hub asks [[Where should the games go?]]: Tico (`/tico/roms/<system>/`), RetroArch (`/roms/<system>/`) or your own folder. The row [[Games go to]] on the ROMS page shows the current choice.

After the download Kefir Hub unpacks rar, 7z and tar archives, also archives in several parts. It keeps all files except text files, pictures and other extras. Then it deletes the archive. A zip stays packed, because the emulators can read it. If there is not enough space or the archive is damaged, the archive stays and Kefir Hub tells you.

If the console switches off during a download, Kefir Hub shows [[The download was not finished]] at the next start. Choose [[Continue the download]], [[Delete unfinished files]] or [[Ask next time]].

### The games on the card

The ROMS section has a group for each system. The row [[On the card]] in a group shows the games that you have.

- **A** on a game starts it, or asks which emulator to use. **A** on a folder asks to delete it.
- **X** marks a game, **Y** inverts the marks. While games are marked, **A** marks and unmarks.
- **+** has [[Delete the marked files]], [[Delete all shown]], [[Add to RetroArch]] and [[Add to Tico]].

[[Add to RetroArch]] puts the game into the RetroArch playlist of its system, with the cover. [[Add to Tico]] copies only the cover: add `/roms` as a game folder in Tico first. The file browser has both options too, in the folder `/roms/<console>`.

### Covers and facts

The right side shows the cover of the game under the cursor and its size, [[Year]], [[Publisher]], [[Developer]], [[Players]] and [[Genre]]. Kefir Hub downloads the covers and the facts by itself when the console is online. Press **R** to go to the cover and **A** to open it full screen. The covers take up to 1 GB on the card; the oldest are removed first.

### Sort the lists

**+** in a collection sorts the files: [[Keep archive.org's order]], [[Sort by name]], [[Sort by size: biggest first]], [[Sort by size: smallest first]], [[Sort by date added: newest first]] or [[Sort by date added: oldest first]]. The list [[Popular on archive.org]] also has [[Most downloaded first]].

### If something goes wrong

- **[[No emulator found for this file]]**: install an emulator for this system. [[Get RetroArch]] and [[Get Tico]] on the Emulators page open the Homebrew App Store.
- **[[Could not read the archive on archive.org]]**: try again later. Some items are restricted, and archive.org does not give them without an account.

## 3DS, GameCube and Wii games {#card-3ds-gc-wii}
<!-- draft
- A on a game file opens it in the emulator that is on the card. New in this version: Toronja for Nintendo 3DS, Cachalote for GameCube and Wii. The Hub does not download them.
- Put the games in a folder named after the system: `3ds`, `gc` or `wii` (for example `/roms/3ds`).
- Files: 3DS = .3ds .cci .cxi .3dsx .zcci .zcxi .z3dsx (a .cia is installed inside Toronja, not started). GameCube and Wii = .rvz .wia .iso .gcm .ciso .wbfs .wad .dol .elf.
- Program names: the Hub finds `toronja.nro` and `cachalote.nro` in the homebrew list. Download: github.com/Olmectron/toronja, github.com/Olmectron/cachalote.
- Wii .iso and .wbfs with encrypted contents need the user's own key file `/cachalote/common.key`; .rvz and .wia do not.
- Install from the release zip (`switch/toronja.nro`). The separate release files are named `toronja-switch1.nro` / `toronja-switch2.nro`: rename to `toronja.nro`, else the Hub does not see it.
- Open the Hub with full memory, not from the Album.
-->

## See also
- [Games](games.md)
- [Homebrew](homebrew.md): installing RetroArch, Tico and the other emulators
