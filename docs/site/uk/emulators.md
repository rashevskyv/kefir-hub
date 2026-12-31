# [[Emulators]]

Ігри для ваших емуляторів: кожна платформа — це папка з іграми. Kefir Hub запускає їх, завантажує з колекцій archive.org, які ви обираєте, і завантажує файли BIOS, потрібні встановленим емуляторам.

**Де:** [[Tools]] → [[Game Tools]] → [[Emulators]]

<!-- draft
- The page has two tabs, **L** / **R**: [[On the card]] and [[Collections]]. It looks like [[Games and Saves]].
- [[On the card]]: one folder for each system that has games in the folder for games. A folder shows the icon of the system, the number of games and their size. Systems without games are not shown. The page reads only the chosen [[Folder for games]]: with Tico chosen, games in `/roms/` are not here until you choose RetroArch again (and the other way round).
- **A** opens a folder: the games of the system with their covers.
- [[Collections]]: one folder for each system that has archive.org collections, with their number, and the tile [[Add a collection]]. **A** on a folder shows the collections of that system.
- No games on the card: the page says [[No games yet]] and shows the tiles [[Get RetroArch]] and [[Get Tico]] (only the ones that are not installed; they open the Homebrew App Store) and [[Add a collection]].
- **+** ([[Options]]): [[Layout]] ([[List]], [[Icon]], [[Grid]]), [[Add a collection]], [[Folder for games]], and one row [[BIOS for ]] + name for each emulator on the card. On a collection also [[Remove the collection]].
- v0.14.914: на платформі **+** має [[Change icon]] і, коли є власна іконка, [[Remove icon]]. Іконка належить платформі, а не одному емулятору: її видно на обох вкладках. Малий знак платформи лишається на плитці. Підпапка з іграми має ті самі два пункти. Джерела такі самі, як для [папки у файловому браузері](file-browser.md#folder-icon).
-->
<!-- shot: emulators-page | Emulators page, tab On the card: folders of the systems with the number of games -->
<!-- shot: emulators-collections | Emulators page, tab Collections: folders of the systems and the tile Add a collection -->
<!-- shot: emulators-options | START panel of the Emulators page: layout, folder for games, BIOS for RetroArch -->

## Завантажити BIOS
<!-- draft
- RetroArch on Switch uses the flat SGB1.sfc and SGB2.sfc files for bsnes. The plan omits same-named higan/nSide directory variants when the flat files are available.
- If a directory already uses either name, show its original path and a unique backup path. [[Back]] cancels; [[Skip]] continues without moving it; [[Move]] + [[Download]] moves it first. The user must confirm. No existing backup is overwritten. Apps that need the old path may stop finding the moved directory.
-->
<!-- shot: emulators-sgb-conflict | Existing SGB folders and the backup paths offered before downloading -->
<!-- shot: emulators-ask-retroarch | The question for RetroArch: only for the installed cores, or all, each with the file count and size -->
У параметрах (**+**) є рядок [[BIOS for ]] для кожного емулятора на карті пам'яті з розміром файлів. Текст нижче показує кількість файлів і папку.

1. Натисніть **+**, виділіть емулятор і натисніть **A**.
2. Оберіть, що завантажити. Кожен варіант показує кількість файлів і розмір.
    * RetroArch: [[Only for the installed cores]] або [[All]].
    * Tico: [[Only for the systems it has]] або [[All]].
    * Інші емулятори: [[Download]].
3. Зачекайте. Вікно показує поточний файл і весь список. Файли, які вже є на місці, пропускаються. Kefir Hub перевіряє кожен файл перед тим, як покласти його в папку.
4. Прочитайте результат: скільки файлів завантажено, [[already there]] та [[failed]]. Якщо завантаження файла не вдалося, запустіть його ще раз. Воно завантажує лише відсутні файли.

| Емулятор | Як він визначається | Куди йдуть файли BIOS |
|---|---|---|
| RetroArch | `/retroarch/cores` | `/retroarch/cores/system/` |
| Tico | `/tico` | `/tico/system/<system>/` |
| Flycast | за його папкою | `/flycast/data/` |
| melonDS | за його папкою | `/switch/melonds/` |
| DraStic | за його папкою | `/switch/drastic/system/` |
| NetherSX2 | за його папкою | `/switch/nethersx2/bios/` |
| DuckStation | за його папкою | `/switch/duckstation/bios/` |

Повний набір для RetroArch — це приблизно 650 МБ. Файли для PlayStation 2 становлять приблизно 310 МБ з нього, і ви отримуєте їх лише з [[All]].

Kefir Hub не містить жодних файлів BIOS. Він завантажує їх із [github.com/Abdess/retrobios](https://github.com/Abdess/retrobios) лише тоді, коли ви про це попросите. Файли BIOS належать виробникам консолей. Використовуйте лише ті файли, на використання яких маєте право.

## ROM-и з archive.org
<!-- shot: emulators-rom-item | A collection's file list: names, sizes, "on the card" on a downloaded one -->
Вкладка [[Collections]] має папку для кожної платформи з колекціями та плитку [[Add a collection]]. У папці кожна плитка — це одна колекція. Колекцію ви обираєте самостійно: це елемент archive.org, а Kefir Hub не містить власного переліку джерел і не постачає список елементів чи власні джерела — каталог формується пошуком самого archive.org. Завантажені файли потрапляють у `/roms/<console>/` — ті самі назви тек, які використовують Tico, HaulNX і сканер RetroArch (наприклад, `/roms/snes`, `/roms/psx`). Завантажені архіви не розпаковуються: RetroArch і Tico читають zip-файли, тому щоб уникнути розпакування, відкрийте великий набір і візьміть окремі файли (див. нижче). Список колекцій зберігається у файлі `/config/kefir/roms.txt` — по одній на рядок: консоль, ідентифікатор елемента та назва, розділені табуляцією.

Щоб додати колекцію, виберіть [[Add a collection]] і вкажіть консоль зі списку (назва та папка; у папці платформи цього кроку немає). Далі доступні три способи: [[Popular on archive.org]] (набори для цієї системи, спочатку найзавантажуваніші, 50 рядків; у назві вказано систему та слова на кшталт набору, колекції або пака; елементи, що потребують входу в archive.org, емулятори, паки BIOS і набори для інших систем відфільтровані), [[Search archive.org]] (той самий список, звужений словами, які ви введете на консолі або надішлете з телефону чи комп'ютера) або [[Enter an item id]] (ідентифікатор або адреса виду `archive.org/details/...`). У списку результатів для кожного рядка показано назву, розмір, кількість завантажень та ідентифікатор. Натискання **A** на результаті зчитує елемент і одразу відкриває його файли без збереження (набір відкривається до окремих ігор). Пункт [[Keep the collection]] у параметрах зберігає колекцію. Списки не показують позначок, а [[Back]] у меню вибору способу повертає до списку консолей. Якщо елемент має лише метадані archive.org без вмісту, він відхиляється з повідомленням [[The item has no files to download]].

Деякі елементи archive.org дозволяє завантажувати лише авторизованим користувачам (елементи з вимогою входу, у метаданих яких зазначено `access-restricted-item`). Kefir Hub не вміє входити в обліковий запис, тому такі елементи не пропонуються: під час додавання [[Add a collection]] показує [[This item is restricted: archive.org lets only signed-in users download it, and the Hub cannot sign in. Its files are not offered.]] разом з ідентифікатором елемента і не зберігає його. Колекція, додана до того, як елемент став обмеженим, показує це ж повідомлення та порожній список файлів. Окремі файли, позначені archive.org як приватні, не потрапляють до списку.

Натисніть **A** на колекції, щоб відкрити список її файлів із розмірами. Перший рядок [[Filter by words]] запитує слова з назви та залишає лише файли, що містять їх усі (у будь-якому регістрі; порожній запит показує всі; малюється щонайбільше 1000 рядків, до решти веде фільтрація), завдяки чому потрібну гру можна знайти серед тисяч. Файл, який уже є в папці, має позначку [[on the card]]. Натискання **A** на файлі завантажує його. Кнопка **X** позначає файл і переміщує курсор на наступний рядок, а **Y** інвертує позначки. Натискання **A** на файлі, коли вже є позначені файли, позначає або знімає позначку з нього (як **X**). Кнопка **START** відкриває меню з пунктами [[Download the marked files]], [[Download all]] та [[Remove the collection]] (завантажені файли залишаються). Рядок [[Filter by words]] з'являється лише тоді, коли в списку більше одного файлу.

<!-- draft
- v0.14.927: a collection with folders inside shows the folders first, with their total size. **A** opens a folder, **B** goes back. Inside, a row shows the file name without the folder.
- [[Filter by words]] searches the current folder and every folder below it, and shows one flat list.
- [[Download all]] in a folder takes the files of that folder and below only.
-->

Кожне завантаження проходить через те саме вікно, що й BIOS: номер і назва файлу, друга шкала для всього списку (за байтами), перевірка md5; файл, який уже є на місці з правильним розміром, пропускається; наприкінці виводяться підсумкові кількості.

## Один ROM із цілого набору
<!-- shot: emulators-rom-set | Inside a big zip set: the files of the archive with sizes, without downloading the set -->
Багато позицій на archive.org — це один великий архів із сотень ігор. Ви можете завантажити одну гру без решти набору.

У списку файлів колекції великий zip, 7z або rar має позначку [[a set: A picks files inside]]. Натисніть **A** на ньому, щоб переглянути файли всередині. Позиція лише з одним таким набором відкривається одразу до його файлів. Малий архів — це одна гра, і вона завантажується як є.

- **A** завантажує файл під курсором.
- **X** позначає файл, **Y** інвертує позначки. Коли файли позначено, **A** також позначає та знімає позначки. Для гри на CD позначте обидва файли: `.cue` і `.bin`.
- [[Filter by words]], перший рядок, знаходить файли за словами зі шляху. Сторінка показує перші 1000 збігів.
- **+** містить [[Download the marked files]], [[Download the listed files one by one]], [[Download the archive as one packed file]], [[Keep the collection]] та [[Remove the collection]].
- [[on the card]] позначає файл, який у вас уже є.

### Куди потрапляють ігри

Коли ви відкриваєте колекцію, Kefir Hub запитує [[Where should the games go?]]: Tico (`/tico/roms/<system>/`), RetroArch (`/roms/<system>/`) або вашу власну папку. [[Folder for games]] у параметрах (**+**) сторінки «Емулятори» показує поточний вибір і змінює його.

Після завантаження Kefir Hub розпаковує архіви rar, 7z і tar, зокрема архіви з кількох частин. Він залишає всі файли, крім текстових файлів, картинок та інших додаткових матеріалів. Потім видаляє архів. Архів zip залишається запакованим, оскільки емулятори вміють його читати. Якщо бракує місця або архів пошкоджено, архів залишається, і Kefir Hub повідомляє вас про це.

Якщо консоль вимикається під час завантаження, під час наступного запуску Kefir Hub показує [[The download was not finished]]. Виберіть [[Continue the download]], [[Delete unfinished files]] або [[Ask next time]].

### Ігри на карті пам'яті

<!-- draft
- Open the folder of a system on the tab [[On the card]]. The page shows the games with their covers: [[List]], [[Icon]] or [[Grid]] ([[Layout]] in **+**; this page keeps its own choice).
- **A** starts the game, or asks which emulator to use. **A** on a folder opens it in the file browser; a folder of an unpacked Wii U game starts.
- A disc of several files (`.cue` + `.bin`, `.gdi`, `.m3u` with its discs) is one game here.
- **X** marks a game and moves to the next one, **Y** inverts the marks. **B** clears the marks first, then closes the page.
- **+**: [[About the game]] (cover, size, [[Year]], [[Publisher]], [[Developer]], [[Players]], [[Genre]]), [[Delete]] (the marked games, or the one under the cursor, with all of its files; saves stay. A subfolder goes with everything in it, saves too; the question shows its path), [[Add to RetroArch]], [[Add to Tico]], [[Layout]], [[Search]].
- The covers come from the libretro server by themselves when the console is online. Until then the tile shows the icon of the system. They are kept on the card: up to 1 GB, the oldest are removed first.
- v0.14.927: a Nintendo 3DS game shows its own icon, read from the game file (.3ds, .cci, .cxi, .3dsx, .cia). This icon comes before a cover from the server. An encrypted file without an open icon shows the cover or the system icon.
- v0.14.927: in the Onyx theme, a long name of the tile under the cursor takes two lines.
-->
<!-- shot: emulators-games | Games of one system with their covers -->
<!-- shot: emulators-game-about | About the game: cover and facts -->

[[Add to RetroArch]] додає гру до плейліста RetroArch її системи разом з обкладинкою. [[Add to Tico]] копіює лише обкладинку: спочатку додайте `/roms` як папку ігор у Tico. Файловий браузер також має обидва варіанти в папці `/roms/<console>`.

### Обкладинки та факти

У колекції права сторона показує обкладинку гри під курсором та її розмір, [[Year]], [[Publisher]], [[Developer]], [[Players]] і [[Genre]]. Kefir Hub завантажує обкладинки та факти самостійно, коли консоль підключена до мережі. Натисніть **R**, щоб перейти до обкладинки, і **A**, щоб відкрити її на весь екран. Обкладинки займають до 1 ГБ на карті пам'яті; найстаріші видаляються першими.

### Сортування списків

**+** у колекції сортує файли: [[Keep archive.org's order]], [[Sort by name]], [[Sort by size: biggest first]], [[Sort by size: smallest first]], [[Sort by date added: newest first]] або [[Sort by date added: oldest first]]. Список [[Popular on archive.org]] також має [[Most downloaded first]].

### Якщо щось піде не так

- **[[No emulator found for this file]]**: встановіть емулятор для цієї системи. [[Get RetroArch]] і [[Get Tico]] на сторінці Emulators відкривають Homebrew App Store.
- **[[Could not read the archive on archive.org]]**: спробуйте пізніше. Деякі позиції мають обмежений доступ, і archive.org не видає їх без облікового запису.

## Ігри 3DS, GameCube, Wii та Wii U {#card-3ds-gc-wii}
<!-- draft
- A on a game file opens it in its program: Toronja for Nintendo 3DS, Cachalote for GameCube, Wii and Wii U.
- If the program is not on the card, the Hub asks, downloads it from its GitHub release and starts the game. Updater → Apps updates it.
- Put the games in a folder named after the system: `3ds`, `gc`, `wii` or `wiiu` (for example `/roms/3ds`). Wii U files: .wua .wux .wud.
- An unpacked Wii U game (a folder with code, content and meta): put the cursor on the folder, press + ([[Options]]) and choose [[Launch game]].
- Files: 3DS = .3ds .cci .cxi .3dsx .zcci .zcxi .z3dsx .cia. GameCube and Wii = .rvz .wia .iso .gcm .ciso .wbfs .wad .dol .elf.
- v0.14.930: **A** on a .cia of a game takes the game out of it ([[Unpacking]]) into a .cxi beside the file and starts it in Toronja. No installation in Toronja is necessary. The list then shows one entry, and [[Delete]] removes both files. The copy needs as much free space as the game.
- v0.14.930: a .cia that is an update or an add-on is installed inside Toronja: **A** shows its folder and offers [[Open Toronja]]; the tab Install Titles installs it.
- Toronja runs only decrypted games. An encrypted .cia does not open, with or without `aes_keys.txt`.
- Wii .iso and .wbfs with encrypted contents need the user's own key file `/cachalote/common.key`; .rvz and .wia do not.
- Open the Hub with full memory, not from the Album.
-->

## Див. також
- [Ігри](games.md)
- [Homebrew](homebrew.md): встановлення RetroArch, Tico та інших емуляторів
