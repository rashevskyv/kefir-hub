# [[Games]]

Список ігор, встановлених на консолі. Тут можна запустити гру, подивитися, що саме встановлено (основна гра, оновлення, DLC), перенести її між внутрішньою пам'яттю консолі (NAND) і картою пам'яті, вивантажити як файли NSP і видалити.

**Де:** [[Tools]] → [[Game Tools]] → [[Games]]

<!-- shot: games-list | Games list in the default Icon layout, one game focused, footer with A Details / L3 Launch / START Options -->

## Як читати список

Біля кожної гри є маленькі позначки:

| Позначка | Що означає |
|---|---|
| SD / NAND | Де лежить гра: на карті пам'яті чи у внутрішній пам'яті. Якщо гра розділена між ними, видно обидві. |
| GC | Частина гри — на вставленому картриджі. |
| Base, Update, DLC | Які частини встановлено. |
| LayeredFS | У папці модів гри є файли, тож Atmosphère завантажує для неї моди. |
| - | Основну гру не встановлено (лишилися тільки оновлення чи DLC). |

Ігри без встановленого вмісту або з даними, які не вдалося прочитати, теж показуються, доки ви не вимкнете [[Show unavailable games]] (див. [Параметри](#options)).

<!-- draft
- the list rescans by itself when a game was installed, updated or deleted while another screen was on top of it (a USB install that opened over the list, the installer, the file browser): on the way back the toast [[Updating application record list]] shows and the new game is in the list; [[Refresh]] is only needed when nothing changed in the console's records (a file copied by hand)
-->

## Запустити гру
<!-- draft
- since v0.14.469: a game that asks "update the game?" although its update is installed (the system raised the needed version after going online or a firmware update) stops asking after the next Kefir Hub start; the Hub sets it back at start-up, nothing to press
-->

1. Наведіть на гру.
2. Натисніть **L3** (натисніть лівий стік).

Запустити можна й з екрана подробиць: натисніть **L3** або **+** → [[Game actions]] → [[Launch]].

Щоб консоль вибрала гру за вас, натисніть **+**, виберіть [[Launch random game]], а потім [[Launch]] у вікні.

## Подробиці про гру
1. Наведіть на гру й натисніть **A**.
2. Відкриється екран [[Game Details]]. Угорі видно [[Title ID]], [[Version]], [[Languages]], [[Mods folder]], [[Play time]], [[Last played]], а також скільки в гри [[Components]], [[Tickets]] і [[Saves]].
3. Унизу три вкладки: [[Content]] (основна гра, оновлення, DLC), [[Saves]] і [[Mods]] (див. [Моди](#mods)). Перемикайте їх кнопками **L** і **R**.
4. Кнопками **ZL** / **ZR** можна перейти до попередньої чи наступної гри, не виходячи з екрана.
5. Щоб скористатися пунктами вгорі (наприклад, списком мов чи папкою модів), натисніть **Вгору** на першому рядку вкладки, а потім **A**.

<!-- shot: games-details | Game Details screen: header stats, Content tab with base game and one update -->

<!-- draft (v0.14.630): each base game and update row of the [[Content]] tab shows the number of the file and the version of the game, for example `v720896 (1.4.3)`; add-on content shows the number only; the question before [[Delete selected components]] shows the same -->

Що робить **A** на рядку вкладки:

- рядок [[Content]]: відкриває [[Component Actions]] — [[Dump]] (вивантажити тільки цей компонент), [[Move to SD]] або [[Move to NAND]], [[Open in file browser]] (перегляд файлів компонента, лише читання), [[Content information]], [[Delete selected components]]. Останній пункт, [[Game actions]], містить дії для всієї гри;
- вкладка [[Content]], щоб видалити один компонент: наведіть на нього курсор і натисніть **+** → [[Delete selected components]]. Щоб видалити кілька одразу: натисніть **X**, щоб позначити рядок, або **Y**, щоб позначити всі (ще раз **Y** знімає позначки). Потім натисніть **+** і виберіть той самий пункт. Запитання покаже, що буде видалено. Збереження залишаються;
- рядок на вкладці [[Mods]]: відкриває [[Mod Actions]] — див. [Моди](#mods);
- рядок [[Saves]]: відкриває [[Save Actions]] — див. [Слоти збережень](#manage-save-slots).

<!-- draft
- since 0.14.760 **+** on every tab opens the menu of the row under the cursor (or of the ticked rows), the same menu as **A**; its last entry [[Game actions]] opens the menu of the whole game; with the cursor in the header (name, version, mods folder) **+** opens [[Game actions]] at once
- order of [[Game actions]], the same as **+** on the Games list: [[Launch]], [[Dump]], [[Move to SD]] / [[Move to NAND]], [[Send to another console]] (Switch 1), edit name and icon, [[Create save]], [[Open mods folder]] or [[Create mods folder]], [[Tools]], [[Delete mods]] (only with mods), [[Archive]], [[Delete the whole game]] (on the list: [[Delete]])
- [[Tools]] in it holds what is done once: [[Reset required version]], [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]], [[List meta records]]; on Switch 2 only [[Reset required version]], [[List meta records]] and [[Restore update]] (one entry for each saved update)
- [[Archive]] and [[Delete the whole game]] on the details screen close it after they finish; the Games list then reads the library again
- [[Delete the whole game]] keeps the save data, as on the list; with mods it also offers [[Delete with mods]]
- two separate entries: [[Delete selected components]] (N) in the menu of a [[Content]] row deletes only the ticked rows, or the row under the cursor when none is ticked; [[Delete the whole game]] (last entry of [[Game actions]], before 0.14.757 a plain "Delete") deletes the base game, all updates and DLC, and its question lists them: base game and update with versions, number of DLC
- (v0.14.600) вкладка [[Content]], меню одного DLC → [[Restore required version]]: повертає версію гри, яку DLC вимагало, доки Hub не знизив її під час встановлення (старі значення Hub зберігає в `/config/kefir/dlc_required.txt`); для DLC, якого Hub не змінював, він каже [[The Hub did not lower this DLC. Nothing to restore.]]
-->

## Вибрати кілька ігор
- **X** — позначити гру під курсором або зняти позначку.
- **Y** — інвертувати вибір.
- **B** — зняти всі позначки (ще раз **B** — вийти).

Дії вгорі меню **+** застосовуються до всіх позначених ігор. Якщо нічого не позначено — до гри під курсором. Заголовок меню показує назву гри або кількість позначених ігор.

## Перенести гру між NAND і картою пам'яті
Під час перенесення вміст копіюється в інше сховище, гра перемикається на нову копію, і лише після цього стара копія видаляється.

**Одна гра, з екрана подробиць:**
1. Відкрийте гру кнопкою **A**, натисніть **+** і виберіть [[Game actions]].
2. Виберіть [[Move to SD]] або [[Move to NAND]]. Показується лише той напрямок, у якому є що переносити.
3. У зведенні видно кожну частину, що переїде, кожну, що залишиться, загальний розмір і вільне місце в обох сховищах до й після. Виберіть [[Move]].

<!-- shot: games-move-summary | Move summary dialog: base game NAND > SD with size, free space before and after, Back / Move buttons -->

**Кілька ігор, зі списку:**
1. Позначте ігри й натисніть **+**.
2. Виберіть [[Move to SD]] або [[Move to NAND]]. Перенесення почнеться одразу, без зведення.

**Лише одна частина (наприклад, тільки DLC):** на вкладці [[Content]] натисніть **A** на потрібній частині й виберіть [[Move to SD]] або [[Move to NAND]].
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
    Перенесення цілої гри не почнеться, якщо в цільовому сховищі замало вільного місця. Поки дані копіюються, перенесення можна скасувати; наприкінці, коли гра перемикається на нову копію, скасувати вже не можна. Не вимикайте консоль під час перенесення.

## Вивантажити гру як NSP (дамп)
1. Позначте ігри (або наведіть на одну), натисніть **+** і виберіть [[Dump]].
2. Виберіть, що вивантажити: [[Dump All]], [[Dump Application]] (основна гра), [[Dump Patch]] (оновлення), [[Dump AddOnContent]] (DLC) або [[Dump DataPatch]]. Пропонуються лише ті частини, що є в усіх позначених іграх.
3. У [[Select dump location]] виберіть, куди писати:
    - [[microSD card (/dumps/)]] — файли потраплять у `/dumps/NSP/` на карті пам'яті;
    - [[USB transfer (Switch 2 Switch)]] — передати на іншу консоль через USB;
    - [[/dev/null (Speed Test)]] — дані читаються й відкидаються, щоб перевірити швидкість;
    - тут також з'являються налаштовані мережеві розташування й USB-накопичувачі.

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

З екрана подробиць: **+** → [[Game actions]] → [[Dump]], або на вкладці [[Content]] **A** → [[Dump]] для однієї частини.

Налаштування дампів — у **+** → [[Advanced]] → [[Dump options]] (див. [Параметри дампу](#dump-options)).

## Зібрати один NSP (репак)
Репак складає основну гру, її найновіше оновлення і всі DLC в один файл NSP.

1. Відкрийте гру кнопкою **A**, натисніть **+** → [[Game actions]] → [[Tools]] → [[Create repack]].
2. Позначте, що включити: [[Application/BASE]], [[Patch/Update]], [[AddOnContent/DLC]].
3. Виберіть [[Create repack]] унизу.

Файл записується в `/games/` на карті пам'яті.

## Видалити гру
1. Позначте ігри (або наведіть на одну) і натисніть **+**.
2. Виберіть [[Delete]] і підтвердіть кнопкою [[Delete]]. Якщо в позначеної гри є моди, у питанні буде ще [[Delete with mods]]: моди гри теж видаляться (чіти залишаться).

Буде видалено встановлену основну гру, оновлення й DLC, і гра зникне зі списку. **Збереження залишаються** — після цього вони видні в [[Saves]] на вкладці [[Deleted Games]]. Щоб прибрати й збереження, видаліть їх у розділі [Збереження](saves.md#delete-a-save-from-the-console).

## Обмеження гри
Дозвольте грі запускатися без прив'язаного акаунта Nintendo або дозвольте знімки екрана й запис відео там, де гра це забороняє.

1. Відкрийте екран подробиць гри, натисніть **+** → [[Game actions]] → [[Tools]] → [[Restrictions]].
2. Перемкніть [[Linked Nintendo Account required]], [[Screenshots allowed]] чи [[Video capture allowed]]. Увімкнений запис відео дозволяє й знімки екрана.
3. Зміна діятиме з наступного запуску.

!!! warning
    Це переписує керівні дані гри (основної гри й оновлення), тож консолі потрібні сигпатчі (у Kefir є sys-patch).
    Повторне встановлення оновлення повертає початкові обмеження; тоді перемкніть їх знову.

## Примусова мова гри
Запускайте гру іншою мовою, ніж мова консолі, наприклад англійською для перекладу, що замінює англійський текст.

1. Відкрийте екран подробиць гри, натисніть **+** → [[Game actions]] → [[Tools]] → [[Force language]].
2. Виберіть мову (у списку лише мови самої гри) або [[Off]].
3. Мова діятиме з наступного запуску. [[Languages]] на екрані подробиць покаже «[[Forced: ]]…».

Пакети перекладу з файлом `kefir_lang.json` вмикають це самі під час встановлення.
Це налаштування Atmosphère `override_language` у `/atmosphere/contents/<Title ID>/config.ini`.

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

## Папка модів
Atmosphère завантажує моди гри з папки `/atmosphere/contents/<Title ID>/` на карті пам'яті (LayeredFS).

- На екрані подробиць [[Mods folder]] показує [[Not found]], [[Empty]] або [[Found]] з розміром модів.
- У списку ігор наведіть на гру й натисніть **+** → [[Open mods folder]]: папка відкриється у файловому менеджері. На екрані подробиць цей пункт лежить у **+** → [[Game actions]]. Якщо папки немає, пункт називається [[Create mods folder]]; підтвердіть кнопкою [[Create]].
- Зі списку **+** → [[Create mods folders]] створює папку для кожної позначеної гри.
- [[Delete mods]] у тому ж меню видаляє все в папці, крім `cheats/`; чіти керуються в розділі [Чіти](cheats.md).
- [[Tools]] → [[Pack into romfs.bin]] у тому ж меню з'являється, коли в папці модів гри є папка `romfs`. Ця функція запаковує `<Title ID>/romfs/` в один файл `<Title ID>/romfs.bin` без стиснення; Atmosphère читає його так само, але відкриває один файл замість тисяч.
- Спочатку з'являється діалогове вікно: [[Back]], [[Keep folders]] або [[Delete folders]]. Файли, залишені в `romfs/`, мають пріоритет над `romfs.bin`, тому збереження папки не дає жодної вигоди.
- Вільне місце перевіряється перед записом будь-яких даних. У разі вибору [[Delete folders]] має поміститися лише найбільший файл `romfs.bin`: ігри запаковуються від найбільшої до найменшої, і кожна папка `romfs/` видаляється одразу після запису її файлу. У разі вибору [[Keep folders]] усі файли мають поміститися разом. Завжди залишається вільними 64 МБ. Якщо місця недостатньо, нічого не запаковується, а в діалоговому вікні відображаються необхідний та вільний об'єм пам'яті.
- Назва, яка вже має файл `romfs.bin`, пропускається (старий файл не перезаписується); файл у процесі запису отримує назву `romfs.bin.part` і видаляється у разі скасування чи помилки.
- Підсумковий звіт містить перелік кожної назви: запаковано (розмір), пропущено (причина) або не вдалося запакувати (код помилки).

Порожня папка нічого не робить — скопіюйте в неї файли мода.

## Моди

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
- (v0.14.657) під час видалення мода вікно показує, який файл видаляється, скільки файлів готово з усіх і скільки файлів за секунду; довга назва гри в заголовку деталей прокручується.
- (v0.14.656) встановлення й видалення мода можна згорнути клавішею R3, вони показують графік швидкості; вікно «Мод встановлено» показує витрачений час, середню й максимальну швидкість; архіви, надіслані з ПК і розпаковані на консолі (inbox, пакети SD, Файли › Розпакувати), використовують швидший запис.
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
- (v0.14.602) якщо мод із такою назвою вже є, встановлення питає, що робити: [[Update: new files over the old ones, nothing is deleted]], [[Replace: delete the old mod, then install]], [[Rename: install under another name]] (пропонує назву з « 2» і питає знову, якщо й така є) або [[Back]]; на Switch 2 для мода, який іде в завантажувач, є лише заміна
-->

<!-- shot: games-mods-merge-question | The question after two mods that change the same archive are switched on: Not now, Yes -->

<!-- shot: games-mods-merged-row | Mods tab: two mods ON and the row "Merged files of mods" with [ON] and the count of merged files -->

## Слоти збережень
Ці дії працюють зі збереженнями гри на самій консолі. Щоб створити резервну копію чи відновити збереження, скористайтеся розділом [Збереження](saves.md).

Екран подробиць, вкладка [[Saves]]:

- **X** або [[Create save slot]] — створює порожнє збереження для користувача, у якого його ще немає:
    1. Виберіть користувача.
    2. Виберіть розмір: стандартний, +16 МіБ або +64 МіБ.
    3. Перевірте зведення й виберіть [[Create]].
- [[Increase save size]] — збільшує слот збереження (+16 МіБ або +64 МіБ). Зменшити збереження не можна. Підтвердіть кнопкою [[Increase]].
- [[Save information]] — показує користувача, тип, розмір і ID збереження.
- [[Backup and restore]] — відкриває [[Saves]] лише з цією грою.

<!-- draft
- replaces the list above; Game Details, tab [[Saves]]: **X** ticks a user's row, **Y** inverts the ticks; **+** or **A** = [[Save Actions]]; its last entry is [[Game actions]]
- (v0.14.618) while rows are ticked, **A** ticks or unticks; [[Save Actions]] opens with **+**
- a user without a save of the game has a grey row, [[No save yet. A restore creates it.]]; it can be ticked
- [[Save Actions]]: [[Create backup]] (the ticked saves); [[Restore]]: choose one backup of this game, made by any user; it goes to every ticked user, and missing saves are created; [[Backup and restore]]; [[Delete]] (a backup is made first)
- with one row only, after [[Restore]]: [[Create save slot]] on a grey row (no question about the user), or [[Increase save size]] and [[Save information]] on an existing save
- Switch 2, NUP game card, tab [[Saves]]: the same menu for the saves of the donor game; **+** on a launcher's save folder opens that folder in the file browser
-->

Зі списку **+** → [[Create save]] створює стандартне збереження для всіх позначених ігор для вибраного користувача. Ігри, у яких це збереження вже є, пропускаються.

Коли гра під курсором або кілька ігор позначено, рядок сховища пам'яті, де встановлена гра, показує «розмір гри / вільне місце» (наприклад, «6.2 ГБ / 41.3 ГБ») замість самого розміру гри; решта рядків показують вільне місце, як і раніше.

## Сортування, пошук і фільтри
Натисніть **+**:

- [[View]] → [[Layout]]: [[List]], [[Icon]], [[Grid]] або [[HB Menu]].
- [[View]] → [[Sort]]: [[Updated]], [[Alphabetical]], [[Publisher]], [[Storage]], [[Last played]], [[Play time]]; [[Order]]: [[Descending]] або [[Ascending]].
- [[View]] → [[Update play time]] — зчитує загальний час гри для кожної гри з журналу консолі й сортує за ним. Запустіть це перед сортуванням за [[Play time]].

[[Size]] з'являється після [[Play time]] як новий варіант сортування: це встановлений розмір гри (основна гра, оновлення та DLC на карті пам'яті, системній пам'яті й картриджі). [[Descending]] ставитиме найбільшу гру першою. Список може на мить призупинитися, поки зчитуються розміри всіх ігор (це стосується і [[Storage]]).
- [[Search]] — введіть частину назви, щоб лишилися тільки відповідні ігри. [[Clear search]] знову показує всі ігри.

## Параметри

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
У **+** → [[View]] і **+** → [[Advanced]]. [[List meta records]] — у **+** → [[Tools]].

| Параметр | Що робить | Типово |
|---|---|---|
| [[Layout]] | Вигляд списку ігор. | [[Icon]] |
| [[Sort]] / [[Order]] | Поле й напрямок сортування. | [[Updated]], [[Descending]] |
| [[Show unavailable games]] | Показує ігри без встановленого вмісту або з даними, які не вдалося прочитати. | Увімк. |
| [[Hide forwarders]] | Ховає ярлики-форвардери. | Вимк. |
| [[List meta records]] | Для однієї позначеної гри: усі встановлені записи (тип, сховище, версія). | — |
| [[Refresh]] | Пересканувати бібліотеку. | — |
| [[Title cache]] | Зберігає назви й іконки ігор, щоб список відкривався швидше. | Увімк. |
| [[Delete title cache]] | Очищає кеш; назви й іконки прочитаються заново. | — |

## Параметри дампу
**+** → [[Advanced]] → [[Dump options]]. Параметри XCI стосуються дампів картриджів (див. [Картридж](install/gamecard.md)).

| Параметр | Що робить | Типово |
|---|---|---|
| [[Created nested folder]] | Кладе кожен дамп в окрему папку з назвою гри. | Увімк. |
| [[Append folder with .xci]] | Додає до назви цієї папки розширення `.xci`. | Увімк. |
| [[Trim XCI]] | Обрізає невикористане місце в кінці XCI. | Вимк. |
| [[Label trimmed XCI]] | Додає «(trimmed)» до назви обрізаного XCI. | Вимк. |
| [[Convert to common ticket]] | Перетворює персональний квиток у дампі на загальний. | Увімк. |

## Проблеми
**Немає [[Move]] чи [[Move to SD]].** Гра вже повністю в цьому сховищі. Пропонуються лише напрямки, у яких є що переносити.

**[[Move failed!]] одразу після початку.** Найчастіше — бракує місця в цільовому сховищі. Звільніть місце або перенесіть лише одну частину: на вкладці [[Content]] натисніть на ній **A** і виберіть [[Move to SD]] або [[Move to NAND]].

**У меню немає [[Dump]].** В однієї з позначених ігор немає встановленого вмісту, який можна прочитати. Позначте лише встановлені ігри.

**[[No matching installed content to dump]].** У позначених іграх немає вибраної частини (наприклад, немає DLC).

**[[Play statistics are unavailable]].** Не вдалося прочитати журнал ігор консолі; [[Play time]] і [[Last played]] лишаються порожніми.

**У видаленої гри досі є збереження.** Так і задумано: [[Delete]] не чіпає збереження. Керуйте ними в розділі [Збереження](saves.md).
