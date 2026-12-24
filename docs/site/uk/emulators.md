# [[Emulators]]

Файли BIOS для емуляторів на карті пам'яті: Kefir Hub знаходить встановлені емулятори й завантажує системні файли, які потрібні кожному з них, у його власну папку.

**Де:** [[Tools]] → [[Game Tools]] → [[Emulators]]

<!-- shot: emulators-page | Emulators page with a Download BIOS for RetroArch row, its file count and folder -->

## Download BIOS
<!-- shot: emulators-ask-retroarch | The question for RetroArch: only for the installed cores, or all, each with the file count and size -->
<!-- draft
- the page shows one row [[Download BIOS for ]]<emulator> per emulator found on the card; the row's description is the number of files, their size and the folder the files go to
- emulators and their folders: RetroArch `/retroarch/cores/system/`; Tico `/tico/system/<system>/`; Flycast `/flycast/data/`; melonDS `/switch/melonds/`; DraStic `/switch/drastic/system/` (DS files renamed to `nds_bios_arm7.bin`, `nds_bios_arm9.bin`, `nds_firmware.bin`); NetherSX2 `/switch/nethersx2/bios/`; DuckStation `/switch/duckstation/bios/`
- an emulator counts as installed when its folder exists (RetroArch: `/retroarch/cores`; Tico: `/tico`); with none of them the page shows [[No emulator found on the SD card]] and the list of known emulators
- press **A** on a row: for RetroArch the question offers [[Only for the installed cores]] (the systems the cores in `/retroarch/cores` emulate) or [[All]] (every system of the list); for Tico [[Only for the systems it has]] (the folders under `/tico/system` and `/tico/roms`) or [[All]]; the other emulators ask once with [[Download]]; each choice shows the file count and size; [[Back]] cancels
- the files are downloaded one by one; the progress window shows the file number and name, the bar of the current file and a second bar for the whole list (by bytes); a file that is already in place with the right size is skipped; each downloaded file is checked by its sha1 and only then moved into the folder
- at the end a message gives the counts: downloaded, [[already there]], [[failed]]; with a failure it also names the last file that failed, and a second run downloads only what is missing
- RetroArch needs its cores in `/retroarch/cores`; the arcade BIOS zips (`neogeo.zip`, `naomi.zip`, `awbios.zip`) stay zipped
- Tico folder names other than `psx` follow the HaulNX table and were not checked on a console yet
- the list is the libretro System.dat set as retrobios ships it: 63 systems, 510 files, about 650 MB in all; the biggest single system is PlayStation 2 (about 310 MB), which only [[All]] downloads
- source: github.com/Abdess/retrobios; the Hub ships no BIOS file and downloads only on your request; the files are console firmware owned by their makers (retrobios NOTICE: personal backup and interoperability)
- the list is built into the Hub and updates with a Hub release
-->

## ROMs from archive.org
<!-- shot: emulators-rom-item | A collection's file list: names, sizes, "on the card" on a downloaded one -->
<!-- draft
- below BIOS the page has the section [[ROMS]]: one row per collection you added (its title, the console, the archive.org item, the folder) and [[Add a collection]]
- a collection is an archive.org item you choose yourself; the Hub lists no sources; the files land in `/roms/<console>/`, the folder names Tico, HaulNX and RetroArch's scanner share (for example `/roms/snes`, `/roms/psx`)
- [[Add a collection]]: pick the console from the list (name and folder), then one of three ways: [[Popular on archive.org]] (the sets of that system, most downloaded first, 50 rows: the title names the system and calls it a set, a collection or a pack; items that need an archive.org login, emulators, BIOS packs and sets of other systems are left out), [[Search archive.org]] (the same list narrowed by the words you type, on the console or sent from a phone or a computer), or [[Enter an item id]] (the id or the `archive.org/details/...` address); a result row shows the title, the size, the number of downloads and the id; **A** on it reads the item and opens its files at once, without saving anything (a set opens into its games); [[Keep the collection]] in the options saves it; the lists show no ticks, and [[Back]] in the way list returns to the console list
- the catalogue is archive.org's own search: the Hub ships no list of items and no sources of its own
- an item whose files are all archive.org metadata (no content) is refused with [[The item has no files to download]]
- press **A** on a collection: the list of its files with sizes; the first row [[Filter by words]] asks for words from a name and shows only the files that hold all of them (any case; empty shows all; at most 1000 rows are drawn, the rest is reached by filtering), so one game is found among thousands; a file already in the folder is marked [[on the card]]; **A** on a file downloads it; **X** marks a file and moves the cursor to the next row, **Y** inverts the marks; **A** on a file while files are marked marks or unmarks it (like **X**); **START**: [[Download the marked files]], [[Download all]], [[Remove the collection]] (the downloaded files stay); the [[Filter by words]] row is shown only when the list has more than one file
- every download goes through the same window as BIOS: file number and name, a second bar for the whole list (by bytes), md5 check, a file already there with the right size is skipped, the counts at the end
- a downloaded archive is not extracted: RetroArch and Tico read zips; to avoid extracting, open a big set and take single files (below)
- the collections are kept in `/config/kefir/roms.txt`, one a line: console, item id, title, separated by tabs
- restricted items: archive.org lets only signed-in users download some items (a "login required" item, its metadata says `access-restricted-item`); the Hub cannot sign in; such an item is not offered: [[Add a collection]] shows [[This item is restricted: archive.org lets only signed-in users download it, and the Hub cannot sign in. Its files are not offered.]] with the item id and does not keep it; a collection added before it became restricted shows the same message and an empty file list; single files that archive.org marks private are left out of the list
-->

## One ROM out of a whole set
<!-- shot: emulators-rom-set | Inside a big zip set: the files of the archive with sizes, without downloading the set -->
<!-- draft
- many items are one big archive of a whole set (a zip, 7z or rar of hundreds of ROMs); archive.org lists the files inside such an archive and serves each of them on its own, so a single ROM is downloaded without the rest of the set
- in a collection's file list a zip, 7z or rar of 32 MB or more (or of 1 MB or more in an item of 20 archives or fewer) is marked [[a set: A picks files inside]]; **A** on it reads the list of its files from archive.org (a progress window, the list is a page of some 100 KB to 1 MB) and opens it as a page; an item that is only one such set opens straight into its files (**B** goes back past the item); a smaller archive is one game and is downloaded as it is
- inside: the row is the file name (the folder inside the archive is left out of the row; the filter still matches the whole path), with the size; [[on the card]] marks a file already in `/roms/<console>/`; **A** downloads that one file into `/roms/<console>/` (the folder inside the archive is dropped, so `Best NES Games/Contra (USA).nes` becomes `/roms/nes/Contra (USA).nes`); **X** marks a file, **Y** inverts the marks
- the first row [[Filter by words]] (the words must all be in the path, any case; empty shows every file; the page shows the first 1000 matches, then a row with "shown" and a hint to filter); **START**: [[Download the marked files]], [[Download the listed files one by one]] (every file of the current list as its own file, ready to run), [[Download the archive as one packed file]] (the zip, 7z or rar itself, as it lies on archive.org, not extracted), [[Keep the collection]] or [[Remove the collection]]
- the files are not unpacked on the console: archive.org serves each file as it is, so CD games with a cue and bin are two files you mark both; archive.org gives no checksum for a file inside an archive, so only the size is checked; two files of one set with the same name in different folders: only the first one is taken
- zip, 7z and rar work the same; a restricted item shows the restricted message before it opens; if archive.org answers 401 or 403 for the list the same message is shown, any other failure is [[Could not read the archive on archive.org]]
-->

<!-- draft
- the ROMS section is grouped by system, in the order of the console table: a header with the system name (for example "Nintendo - NES"), its collections, then a row [[On the card]] with the number of files and their size in `/roms/<console>/`; a system with neither is not shown
- [[On the card]] opens the files the Hub downloaded: a filter row, the files with their sizes; **A** on a game opens the list of emulators that run it (one emulator starts at once; none: [[No emulator found for this file]]), on a folder it asks to delete it; the right pane shows the cover (box art, else the screenshot) found by the loose file name: "Aladdin (U).smc" finds "Aladdin (USA)" on thumbnails.libretro.com, the list of names is read once per system and kept in `/config/kefir/cache/thumbs/index/`; **X** marks a file, **Y** inverts the marks, **START** opens [[Delete the marked files]] (the marks, or the file under the cursor when none is marked) and [[Delete all shown]]; a question with [[Delete]] always comes first and says it cannot be undone
- a folder in `/roms/<console>/` is listed with a slash and is deleted with everything in it
- (v0.14.735) рядок [[Games go to]] на сторінці ROMS (Tico: `/tico/roms/<система>/`, RetroArch: `/roms/<система>/`), вибір зберігається в `/config/kefir/roms_target.txt`; системи, для яких Tico не має папки, ідуть у `/roms/<система>/`. Після завантаження Hub розпаковує rar, 7z, tar (не zip: його читає Tico) паралельно із завантаженням наступних файлів, лишає тільки файли гри (.iso, .bin+.cue, .chd...; nfo й картинки відкидає), єдиний файл гри називає так само, як архів, і видаляє архів, коли файли на місці; файл понад 4 ГіБ на FAT32 записується як великий файл Horizon; архів у архіві (rar із частин rar), брак місця або помилка лишають архів, і Hub про це каже (причина в журналі)
- (v0.14.736) запитання [[Where should the games go?]] з'являється щоразу, коли відкриваєте колекцію: Tico і RetroArch (ті, що є на карті) та власна папка (вибір папки; Hub створює підпапку для кожної системи); якщо скасувати, колекція не відкриється
- (v0.14.736) архів із частин (`Game.part1.rar`, `Game.rar` з `Game.r00`, `Game.7z.001`) розпаковується як один набір, коли завантажено останню частину; частини видаляються, коли файли на місці; перевірка вільного місця враховує всі частини
- (v0.14.722) завантаження, яке перервало вимкнення або збій, не пропадає: під час наступного запуску Hub показує [[The download was not finished]] з кнопками [[Ask next time]] (також **B**), [[Continue the download]] (вибрано) і [[Delete unfinished files]]; список, який завершився або який ви скасували, не пропонується; список лежить у `/config/kefir/pending_downloads.txt`
- (v0.14.719) сортування списку файлів колекції в її параметрах (**+**): [[Keep archive.org's order]], [[Sort by name]], [[Sort by size: biggest first]], [[Sort by size: smallest first]], [[Sort by date added: newest first]], [[Sort by date added: oldest first]]
- (v0.14.720) список [[Popular on archive.org]] має такі самі варіанти сортування, а замість порядку archive.org — [[Most downloaded first]]
- (v0.14.719) обкладинки тепер мають також ігри PS2, PS1, PSP, GameCube, Wii, DS, 3DS, Dreamcast і Saturn
- the game list has a pane with the cover and facts (size, system, [[Year]], [[Publisher]], [[Developer]], [[Players]], [[Genre]] from the libretro database; no description, no free source); the facts appear after the first picture of a system is fetched; **R** moves to the cover (left / right turn the list by pages), **A** opens it full screen, **B** closes; the cover cache is capped at 1 GB (oldest removed first)
- the Emulators page has [[Get RetroArch]] and [[Get Tico]] rows when that emulator is not on the card; **A** opens the Homebrew App Store, **B** returns to the Emulators page; the game facts appear in the pane by themselves when they have been downloaded
- the file manager (SD, folder `/roms/<console>`) offers [[Add to RetroArch]] and [[Add to Tico]] in the START options for the marked files
- (v0.14.618) ROM lists and [[On the card]]: while files are marked, **A** marks or unmarks (it no longer downloads or starts, and no longer asks "all marked or only this file"); download marked files with **+** → [[Download the marked files]]
- **START** on files: [[Add to RetroArch]] (writes the game into the RetroArch playlist of its system with the downloaded cover, no duplicates), [[Add to Tico]] (copies only the cover for Tico; Tico must have `/roms` as a game folder); shown only when the frontend is on the card
-->

## Див. також
- [Ігри](games.md)
- [Homebrew](homebrew.md): встановлення RetroArch, Tico та інших емуляторів
