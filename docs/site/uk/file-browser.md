# Файловий браузер

Перегляд і керування файлами на карті пам'яті, USB-накопичувачах і в мережевих папках: копіювання, переміщення,
перейменування, видалення, пакування й розпакування ZIP-архівів, перегляд зображень, читання й редагування
текстових файлів, відкриття файлів в інших застосунках.

**Де:** [[Tools]] → [[File Browser]]

<!-- shot: file-browser-list | File Browser in List layout inside /switch, header shows the path and 2 / 15 -->

<!-- draft
- The panel focus outline moves between docked sources and files, and between the two file panels.
- The focus outline moves between files and folders in the list and grid layouts.
-->

## Навігація
Файловий браузер відкривається в останній папці, з якою ви працювали на карті пам'яті.

| Кнопка | Що робить |
|---|---|
| **A** | Відкрити папку або файл |
| **B** | Піднятися на одну папку вгору |
| **−** | Закрити Файловий браузер |
| утримувати **ZR** + **B** | Закрити Файловий браузер з будь-якої папки |
| **X** | Вибрати елемент і перейти до наступного |
| **Y** | Інвертувати вибір |
| утримувати **R2** + **Y** | Вибрати всі елементи папки або зняти вибір, якщо вибрано всі |
| **+** | [[File Options]] |
| утримувати **ZR** + **+** | [[Advanced Options]] |
| **L3** | Розділити екран на дві панелі |

Перший рядок кожної папки — `..`. Натисніть на ньому **A**, щоб піднятися вгору, як і кнопкою **B**.
У кореневій папці карти пам'яті **B** відкриває [список джерел](#switch-sources) або закриває Файловий браузер,
якщо карта — єдине джерело.

Заголовок показує поточний шлях і позицію в списку. Коли є вибрані елементи, там також видно [[Selected]]
з кількістю та їхнім загальним розміром. Біля папок указано, скільки в них файлів і папок (у форматі «Файлів: N» / «Папок: N»).

Деякі папки мають опис поруч із назвою:

- у `/atmosphere/contents/` кожна папка з ID тайтла показує назву гри або системного модуля;
У `/atmosphere/contents/` виберіть папки ігор (або станьте на одній, або відкрийте її) і натисніть **+** → [[Pack into romfs.bin]]. Hub пакує папку `romfs` кожної гри в `romfs.bin`, по черзі. Діалог і перевірка вільного місця такі самі, як у розділі [Ігри](games.md#mods-folder).
- файли й папки пакета Kefir (корінь карти, `atmosphere/`, `bootloader/`, `config/`, `switch/` та інші) показують,
  для чого вони. Повний список: [Що лежить на карті памʼяті](card-contents.md).

<!-- draft
- with more than the memory card, the list of [[Sources]] stands on the left: **Left** goes to it, **Right** goes back to the files; **L** and **R** turn the pages of the file list
- in the split screen: **L** opens or closes [[Sources]] over the active pane, **R** ([[Same folder]]) opens in the other pane the source and folder of the active pane
- at the top folder of any source, **B** moves the cursor to [[Sources]]; **B** in that list closes the File Browser. With only the memory card, **B** closes the File Browser at once, as before
- the side without the cursor fades back (no sheet over it): the files while the cursor is in [[Sources]], the list of [[Sources]] while it is in the files; no frame around a side
- the list of [[Sources]] gets a little narrower while the cursor is in the files (the files get the room) and widens again on return, with an animation
- in the narrow list a long name gets smaller text, and a drive that has no room for "free / total" shows the free size only
-->

## Відкриття файлу

У режимі списку рядок `.nro` показує власну іконку застосунку, як і режим сітки. Файли без іконки мають стандартну.

**A** на `.nro` пропонує запустити його. **+** → [[Install Forwarder]] створює для нього іконку в HOME Menu (див. [Створення форвардера](#make-a-forwarder)).
**A** на файлі робить те, що пасує до типу файлу:

| Файл | Що відбувається |
|---|---|
| `.nro` (homebrew) | Kefir Hub пропонує його запустити |
| `.nsp`, `.nsz`, `.xci`, `.xcz` (ігри) | Починається встановлення. Див. [Встановлення з карти пам'яті](install/sd-card.md) |
| `.png`, `.jpg`, `.jpeg`, `.bmp`, `.gif` | Відкривається [переглядач зображень](#view-images) |
| `.zip` | Відкривається архів. Див. [Перегляд ZIP-архіву](#browse-a-zip-archive) |
| текстові файли (`.txt`, `.ini`, `.json`, `.log`, `.md` та інші) | Kefir Hub питає: [[View as text]], [[Edit]] чи [[Edit on PC / phone]]. Див. [Редагування текстового файлу](#edit-a-text-file) |
| будь-який інший файл | Відкривається список застосунків, які можуть його відкрити, якщо такі є. Див. [Відкриття файлу в іншому застосунку](#open-a-file-in-another-app) |

Папка з оновленням прошивки (від 150 до 300 файлів `.nca`) питає [[Install firmware from this folder?]].
Відповідь «Так» відкриває [Оновлювач](updater.md), і він перевіряє та встановлює прошивку з цієї папки.

<!-- draft v0.14.914
- відеофайли показують картинку замість звичайної іконки: обкладинку з файлу або кадр приблизно з 10 % тривалості. Музичні файли показують свою обкладинку. Малий знак у кутку каже, що це за файл: трикутник для відео, нота для музики. Файли без картинки мають звичайну іконку.
- працює в [[List]] та [[Icon]], а також у вікні [[Choose a file]]. У вигляді [[Icon]] прев'ю папки теж показує ці картинки.
- у мережевих папках таких картинок немає: Hub мусив би читати частину кожного файлу.
- плеєр музики показує обкладинку пісні.
-->
<!-- draft v0.14.919
- game files (`.nsp`, `.nsz`, `.xci`, `.xcz`, `.nup`, also the `.001` first part of a split one) show the icon of the game, on the microSD card and on USB drives, on both consoles
- it needs `/switch/prod.keys`; without the keys the usual icon stays. A DLC file has no icon of its own
-->
<!-- shot: file-browser-media | Папка з фільмами: кожен файл показує картинку й знак відтворення -->
<!-- shot: file-browser-music-player | Плеєр музики з обкладинкою пісні -->

## Вибір кількох елементів
1. Натисніть **X** на кожному елементі. Курсор перейде до наступного.
2. Натисніть **Y**, щоб інвертувати вибір.
3. Утримуйте **ZR** і натисніть **X**, щоб вибрати всі елементи в папці. Повторіть, щоб зняти вибір.

<!-- draft
- a selected row is filled and has a bright bar at its left edge; there is no checkbox any more
- the same look in every list with X/Y select: games, homebrew, saves, users and their backups, Wi-Fi, the DBI install queue, game components, System Tools lists, ROM file lists
- icon grids keep the checkbox in the tile corner; the archive extract tree keeps its checkboxes
-->

Дії в [[File Options]] застосовуються до вибраних елементів. Якщо нічого не вибрано — до елемента під курсором.

## Копіювання та переміщення файлів
1. Виберіть файли й папки або наведіть курсор на один елемент.
2. Натисніть **+** і виберіть [[Copy]] або [[Cut]].
3. Перейдіть до папки призначення. Вона може бути на іншому джерелі, наприклад на USB-накопичувачі, або в іншій панелі.
4. Натисніть **+** і виберіть [[Paste]].
5. Якщо там уже є файл з такою назвою, Kefir Hub запропонує [[Replace]].

Переміщення одного елемента в межах того самого сховища відбувається миттєво. Усе інше копіюється з вікном прогресу.

<!-- shot: file-browser-options | File Options panel, titled with the file name, with Paste, Cut, Copy, Rename visible -->

<!-- draft v0.14.954
- [[Cut]] then [[Paste]] of a folder into a place that already has a folder with that name now merges the two (before: an error). Files move one by one with a progress window; nothing is copied. Only on the microSD card and the console memory: USB and network drives keep the error. **B** cancels; what did not move stays where it was
- on a WebDAV server a move or rename onto an existing name now fails instead of overwriting what is there
- when a file of the same name is already there, the Hub asks [[Replace]] first, as for a copy
- a folder that stays because a file could not be moved keeps that file; the first error is shown
-->

<!-- draft
- in the split screen [[File Options]] has [[Copy to the other panel]] and [[Move to the other panel]] in place of [[Copy]] and [[Cut]]: one press, the items go straight into the folder that the other pane shows, no [[Paste]] step
- it takes the selected items, or the item under the cursor; an existing name asks [[Replace]] as before; [[Move to the other panel]] is grey for read-only files
- [[Copy]], [[Cut]] and [[Paste]] stay as they are with one pane
- a folder cannot be pasted into itself or into the folder it is already in: [[This is the source folder, or a folder inside it. Choose another folder.]]
- two copied items that would get the same Latin name on the microSD card (for example má and mạ): the paste stops at the second one with an error and does not overwrite the first
-->

## Видалення файлів
1. Виберіть елементи або наведіть курсор на один.
2. Натисніть **+** і виберіть [[Delete]].
3. Kefir Hub спитає [[Delete Selected files?]] Виберіть [[Yes]].

<!-- draft
- a folder on the memory card is deleted file by file: the box first counts the items ([[Scanning ]]), then the bar shows the share deleted and the time left
- **B** stops a delete after the current file; files already deleted stay deleted
- a big folder (tens of thousands of files, e.g. a game mod pack) takes minutes; the console stays usable meanwhile
- since 0.14.758 **+** has no [[Delete]] while the cursor is on `..` and nothing is ticked: there is nothing to delete
- since 0.14.791 a folder that looks empty but holds a name the console cannot read says so in a normal box and asks to delete it on a PC; without taking the card out: hekate, Tools, USB Tools, SD Card
-->

!!! warning
    Видалені файли не потрапляють до кошика. Їх не повернути.

## Перейменування файлу чи папки
1. Наведіть курсор на елемент. Нічого не вибирайте.
2. Натисніть **+** і виберіть [[Rename]].
3. Введіть нову назву й підтвердьте.

## Зміна іконки папки {#folder-icon}
<!-- draft v0.14.914
- курсор на папці, **+** → [[Change icon]]. [[Remove icon]] повертає звичайну картинку (пункт є лише тоді, коли папка має власну іконку).
- запитання [[Choose Icon Source]]: [[Local File]] або [[SteamGridDB]]. **B** повертає назад без змін.
- [[Local File]] відкриває [[Choose a file]]. Файлом може бути: картинка (PNG, JPEG, BMP, GIF), `.nro` (його іконка), відео (кадр з нього), пісня (її обкладинка). **+** там: [[Layout]] і [[Mount]], щоб узяти файл з USB-диска чи мережевої папки.
- відео відкривається на паузі приблизно на 10 % тривалості, угорі напис [[Choose a frame for the icon]]. **A** [[Take the frame]], **Y** [[Play]], **Ліворуч** / **Праворуч** 5 секунд, **L** / **R** 1 хвилина, **ZL** / **ZR** [[One frame]], лівий стік [[Scrub]].
- далі екран обрізання: перемістіть і масштабуйте картинку, **A** [[Apply]]. Картинки SteamGridDB теж проходять через нього.
- у файлах іконка має малий знак папки в кутку, щоб папка не була схожа на фото.
- іконки лежать у `/config/kefir/folder_icons/`. У вашу папку Hub нічого не пише, тому іконку може мати й папка на USB-диску чи в мережі.
- перейменували або перенесли папку в Kefir Hub: іконка йде за нею. Зробили це на ПК: виберіть іконку ще раз. Видалили папку: зникає і її іконка.
- такий самий пункт є в [Емуляторах](emulators.md) для платформи й для підпапки з іграми, а також у [Homebrew](homebrew.md#folders) для його папок.
-->
<!-- shot: file-browser-folder-icon | Панель папки з пунктами «Змінити іконку» та «Прибрати іконку»; папка має власну іконку -->
<!-- shot: file-browser-icon-source | Запитання: локальний файл чи SteamGridDB -->
<!-- shot: file-browser-icon-frame | Фільм на паузі з написом про вибір кадру та кнопками -->

## Створення папки чи файлу
1. Перейдіть до папки, де він має з'явитися.
2. Натисніть **+** і виберіть [[Create Folder]]. Для файлу виберіть [[Advanced]], потім [[Create File]].
3. Введіть назву й підтвердьте. Можна ввести шлях на кшталт `games/new`, щоб створити кілька вкладених папок одразу.

[[Create File]] створює порожній файл.

<!-- draft
- назви на SD-картці: консоль відхиляє або ховає файл чи папку, у назві яких є не лише латинські літери; це робить її файлова система, а не Kefir Hub
- від 0.14.788 Kefir Hub записує таку назву латинкою: `Українізація` стає `Ukrainizatsiia`, `Pokémon` стає `Pokemon`; японський чи китайський знак стає своїм кодом (`u65e5`)
- це діє для всього, що пише на картку: нові папки, перейменування, копіювання, розпакування архівів, завантаження, MTP, FTP, вебсторінка
- назви, які вже є на картці, не змінюються; перед копіюванням на картку з ПК дайте файлу латинську назву
-->

<!-- draft
- Новий розділ «Створення папки з Title ID» (для модів і перекладів, наприклад у /atmosphere/contents чи /kaihen/contents).
- Перейти до батьківської папки, + > [[Advanced]] > [[Create folder with Title ID]] (є і в режимі вибору).
- Switch 1 питає [[Installed Games]] чи [[All games]]. «Усі ігри» додають ігри, для яких є тікет, але які не встановлені; спочатку встановлені, інші позначені [[not installed]] і можуть мати лише Title ID замість назви.
- Switch 2 не питає: показує встановлені ігри.
- Вибрати гру; папка (16 hex-цифр) з'являється в поточній папці.
- У вигляді списку підписані /kaihen, /kaihen/contents, /kaihen/layeredfs; під папками Title ID у /kaihen/contents є назви ігор (як в /atmosphere/contents).
- з v0.14.783 папка Title ID без відомої назви показує лише свій Title ID, одним рядком; раніше Title ID стояв там двічі.
-->

## Вигляд списку
Натисніть **+** і виберіть [[View]].

| Опція | Що робить | Типово |
|---|---|---|
| [[Layout]] | [[List]]: по рядку на елемент. [[Icon]]: мініатюри зображень і прев'ю папок | [[List]] |
| [[Sort]] | [[Alphabetical]] або [[Size]] | [[Alphabetical]] |
| [[Order]] | Для [[Alphabetical]] значення [[Descending]] — від А до Я, [[Ascending]] — від Я до А. Для [[Size]] [[Descending]] ставить найбільші першими | [[Descending]] |
| [[Show Hidden]] | Показувати файли й папки, назва яких починається з крапки | Вимкнено |
| [[Folders First]] | Показувати папки перед файлами | Увімкнено |
| [[Hidden Last]] | Ставити приховані елементи в кінець списку | Вимкнено |

## Дві панелі
1. Натисніть **L3**. Екран розділиться; нова панель покаже ту саму папку.
2. Натискайте **Ліворуч** чи **Праворуч** на **D-pad**, щоб перемикатися між панелями.
3. Кожна панель може показувати своє джерело. Скопіюйте в одній панелі, а вставте в іншій.
4. Натисніть **L3** ще раз, щоб повернутися до однієї панелі.

<!-- shot: file-browser-split | Split screen: microSD card on the left, USB drive on the right -->

<!-- draft
- step 1: the new pane opens the same source and the same folder as the first one, and gets the cursor
- the list of [[Sources]] is hidden in the split screen; **L** opens it over the active pane, **A** opens the chosen source in that pane, **L** or **B** closes the list
- step 3 changes: no "copy in one pane, paste in the other"; press **+** and choose [[Copy to the other panel]] or [[Move to the other panel]]
- **R** ([[Same folder]]) sends the other pane to the source and folder of the active pane
- a tap on a pane makes it active
-->

## Перемикання джерел
Файловий браузер може показувати:

- [[microSD card]];
- USB-накопичувачі (FAT32, exFAT або NTFS), під'єднані до консолі;
- пам'ять телефона чи фотоапарата, під'єднаного через USB (показується як `MTP: <назва>`);
- мережеві папки, які ви додали: SMB, NFS (лише читання), WebDAV, FTP або HTTP.

Якщо джерел більше, ніж сама карта пам'яті, натисніть **B** у кореневій папці карти, щоб побачити всі джерела,
і натисніть **A** на потрібному. Або натисніть **+**, виберіть [[Sources]] і вкажіть джерело в пункті [[Mount]].
Поточне джерело позначено позначкою вибору.

<!-- draft
- when there is more than the memory card (a USB drive, a phone, a network location), the File Browser shows [[Sources]] on the left, about a quarter of the screen; the right side shows the files of the open source. With only the memory card the screen is as before
- each row: name, "free / total" space and a bar of the used space; a network source shows its protocol until it is opened, then its space when the server tells it (SMB, NFS); a long name scrolls
- the dot on a network source: green = connected, red = the last connection failed, grey = not tried yet
- the open source is marked; **Left** goes to the list, **A** opens a source, **Right** goes back to the files, **B** closes the File Browser
- the console album ([[Image System memory]], [[Image microSD card]]) is only in the list that you open with **L** in the split screen or with **+** → [[Sources]], not in the list that is always on the left
- **+** on the list: [[Mount USB drive]], [[Add network location]]; on a network source also [[Edit]], [[Rename]], [[Test Connection]], [[Properties]], [[Delete]]
- replaces "press **B** at the top folder to see all sources" and "pick one under [[Mount]]": **+** → [[Sources]] now moves the cursor to the list
-->
<!-- shot: file-browser-sources | List of sources on the left (microSD card, USB drive, a network source) with the cursor on the USB drive, files of the memory card on the right -->
<!-- shot: file-browser-split-sources | Split screen with the Sources list open over the active pane -->

### Відкриття USB-накопичувача
1. Під'єднайте накопичувач.
2. Натисніть **+**, виберіть [[Sources]], потім [[Mount USB drive]].

Накопичувач відкриється одразу. Якщо працює MTP, Kefir Hub його зупинить: обидва використовують той самий USB-порт.
Накопичувач з позначкою `[read-only]` захищений від змін. Зняти захист можна в [[Settings]] → [[Sources]] →
[[USB storage read-only]].

<!-- draft v0.14.861, Switch 1:
- a drive with a GPT partition table shows every partition that is FAT32, exFAT or NTFS (before: only the first one)
- a drive that is pulled out during a copy gives an error; Kefir Hub does not hang
- a file that cannot be written to a read-only NTFS drive gives an error (before: it looked like a success)
- the free space of a drive larger than 2 TB is right
-->

<!-- draft
- Новий розділ «Встановлення ігор з телефона» (як у DBI): під'єднайте телефон до консолі кабелем USB-C; на телефоні виберіть режим USB «Передача файлів»
- Kefir Hub показує [[Phone connected]] з назвою сховища; [[Open in file browser]] відкриває пам'ять телефона (лише читання); виберіть NSP/NSZ/XCI і встановіть, як з карти
- флешка чи телефон відкривається в папці, куди ви заходили на ньому востаннє (запам'ятовується за назвою пристрою); якщо такої папки вже немає — у корені
- телефон не з'являється, поки працює MTP консолі для ПК (той самий USB-порт)
-->
<!-- shot: file-browser-phone-connected | "Phone connected" box after plugging in an Android phone -->

### Встановлення ігор з телефона
1. Під'єднайте телефон до консолі кабелем USB-C.
2. На телефоні виберіть режим USB **Передача файлів**.
3. У вікні [[Phone connected]] виберіть [[Open in file browser]].
4. Знайдіть файл гри і встановіть його.

<!-- draft
- a phone on a USB-C to USB-C cable can give power to the console; before, the Hub took it for a PC and started its MTP server ("waiting for a PC"); now the Hub checks its own USB host bus and, when the device that gives power is on that bus, does not start the MTP server
- if that device shows no files (a phone in "charge only" mode), about 2 seconds after the cable goes in the Hub shows the notification [[A USB device gives power to the console but shows no files. If it is a phone, unlock it and choose "File transfer" in its USB notification.]]; the user chooses "File transfer" in the phone's USB notification, then the Hub shows [[Phone connected]]
- a phone that stays plugged in is opened again after the Hub restarts (before, the cable had to be pulled out and plugged in again)
- a phone plugged into a console that is awake: the console gives power to the phone, and the phone shows no data and no USB notification (measured: 4 plug-ins of 4); after about 5 seconds the Hub shows the notification [[The console gives power to a USB device, and the device shows no data. If it is a phone: put the console to sleep and wake it, with the cable left in.]]
- what works (3 of 3): press the power button to put the console to sleep, wake it with the cable left in; or plug the cable into a sleeping console and wake it. Then the phone gives the power, shows its USB notification, and the Hub shows [[Phone connected]] once "File transfer" is chosen
- a phone that locks, or leaves "File transfer" mode, takes its files away with the cable in (measured: about 2.5 minutes after the last touch); after about 2 seconds, when no transfer runs, the Hub closes the phone and shows the notification [[The phone no longer shows its files. Unlock the phone and choose "File transfer" in its USB notification.]]; when the phone shows files again the Hub shows [[Phone connected]] again
-->
<!-- shot: file-browser-phone-no-files | notification "A USB device gives power to the console but shows no files..." after plugging in a phone in charge-only mode (console only: needs a real phone) -->

### Додавання мережевої папки
1. Натисніть **+**, виберіть [[Sources]], потім [[Add network location]] (або [[Settings]] → [[Sources]] → [[+ Add network location]]).
2. Виберіть протокол.
3. Джерело створюється одразу з назвою протоколу як його ім'ям (наприклад, «WebDAV», «WebDAV (2)») і відкривається сторінка його налаштувань: [[Name]], [[Protocol]], поля адреси ([[Server URL]] для WebDAV/HTTP/NFS, [[Server IP / Hostname]] + [[Share Name]] для SMB, [[Server IP / Hostname]] + [[Port]] для FTP), [[Username]], [[Password]], [[Test Connection]].
4. Для кожного поля вводу Kefir Hub запитує спосіб введення: [[Manual (Keyboard)]] або [[From Phone / PC]] (QR-код та адреса для введення у браузері на тій самій мережі Wi-Fi, що зручно для довгих адрес і паролів). У вікні очікування показується IP-адреса консолі (наприклад, `192.168.50.69/input`) та QR-код, який відкриває цю адресу; `kefir.local` більше не використовується, оскільки багато телефонів не можуть знайти імена `.local`. Вибір способу введення тепер має три кнопки: [[Back]], [[Manual (Keyboard)]], [[From Phone / PC]] (кнопка **B** означає назад); вікно очікування можна закрити в будь-який момент кнопкою **B**, а сторінка у браузері працює мовою Hub, приховує пароль під час введення та повідомляє, коли текст надійшов.
5. [[Server URL]] за замовчуванням порожнє і показує приклад адреси для протоколу (WebDAV `[https://example.com/dav](https://example.com/dav)`, HTTP `[http://192.168.1.10:8080/](http://192.168.1.10:8080/)`, NFS `nfs://192.168.1.10/export`).
6. [[Test Connection]] повідомляє причину невдачі: [[The server refused the login. Check the username and password.]] або [[Could not reach the server. Check the address and that the server is on.]].
7. Натисніть **B**, щоб повернутися до списку джерел, де з'явиться нове джерело (після налаштування воно також одразу доступне в [[Mount]] та у Файловому браузері).

Мережеві джерела у Файловому браузері показують своє назву в заголовку (наприклад, `FTP:/`), а не внутрішню назву монтування. На FTP файли показують свій реальний розмір, працюють [[Delete]], [[Rename]] та [[Create Folder]]; дата показується лише тоді, коли сервер її надає. На FTP папка видаляється разом із усім вмістом, копіювання/вставлення всередині спільної папки переміщує елементи, а вставлення поверх наявної назви запитує [[Replace]]. `.zip` відкривається як папка на будь-якому джерелі, включно з мережевими папками (натиснувши **A** на файлі), і для нього пропонується [[Restore save data]]. [[Extract selection]] в архіві пропонується лише тоді, коли `.zip` лежить на карті пам'яті; архів на мережевій папці можна переглядати та переглядати його файли, але не можна розпаковувати на карту (попередньо скопіюйте `.zip` на карту). ZIP-архів відкривається як папка на карті пам'яті та на мережевих папках (але не на USB-накопичувачах). Коли ви підіймаєтеся вище з папки, заголовок зберігає назву джерела (`FTP:/`, `WebDAV:/photos`).

Існують певні обмеження: FTP [[Create File]] не створює файл (порожній файл неможливо завантажити; [[Create Folder]] працює); NFS доступне лише для читання; SMB підключається лише до порту 445 (поле порту відсутнє); архів на HTTP-сервері відкривається лише тоді, коли сервер підтримує диапазони байтів (nginx та Apache підтримують, швидкий `python -m http.server` — ні).

У [[Settings]] → [[Sources]]: кнопка **+** ([[Options]]) → [[Connect]] відкриває Файловий браузер на цьому джерелі для кожного протоколу (SMB, NFS, WebDAV, FTP, HTTP); раніше повідомлялося, що перегляд не підтримується для FTP, HTTP та WebDAV.

Ті самі налаштування є в [[Settings]] → [[Sources]], див. [Налаштування](settings.md). У списку джерел **+** має [[Edit]], [[Rename]], [[Test Connection]], [[Properties]] і [[Delete]] для джерела під курсором.

<!-- shot: file-browser-add-source | Source settings page of a network source: Name, Protocol, Server IP / Hostname, Share Name, Username, Password, Test Connection -->
<!-- shot: file-browser-remote-input | Wait screen for typing from a phone: QR code, the console IP address, "Press B to cancel" -->
<!-- shot: file-browser-network-list | File Browser on an FTP source: title FTP:/ and a list of folders and files with real sizes -->

## Перегляд ZIP-архіву
1. Натисніть **A** на файлі `.zip`. Якщо його може відкрити й застосунок (наприклад, емулятор), виберіть [[Browse archive]].
2. Пересувайтеся архівом, як звичайною папкою. Змінювати файли всередині не можна.
3. Щоб скопіювати щось назовні, виберіть це, натисніть **+** і виберіть [[Extract selection]]. Файли потраплять
   у папку, де лежить файл `.zip`.
4. Натисніть **B** у кореневій папці архіву, щоб вийти з нього.

<!-- draft
- з v0.14.784 файл, більший за пам'ять консолі, відкривається всередині ZIP: його можна скопіювати назовні, встановити з нього гру, забрати через MTP; раніше Kefir Hub міг закритися
- пошкоджений файл у ZIP дає помилку; раніше він копіювався без повідомлення і без частини даних
- копіювання, яке не вдалося або яке зупинили, не лишає на microSD недописаного файлу
-->

## Розпакування архіву {#unpack-a-zip-archive}
ZIP, RAR, 7z, TAR і стиснені `.tar.gz`/`.tar.xz`/`.tar.bz2` розпаковуються однаково. Окремий файл `.gz`, `.xz` чи
`.bz2` розпаковується в один файл з тією самою назвою без розширення.

1. Виберіть один чи кілька архівів або наведіть курсор на один.
2. Натисніть **+** і виберіть [[Extract]].
3. Виберіть, куди:
    - [[Extract here]]: у поточну папку;
    - [[Extract to root]]: у кореневу папку цього сховища. Kefir Hub попросить підтвердження;
    - [[Extract to...]]: введіть шлях до папки.

<!-- draft
- the box shows the name of each file as it is written; the bar moves by the part of the archive read
- **B**, then [[Yes]] to [[Are you sure you wish to cancel?]]: the box shows [[Cancellation requested.]] and closes when the current file is done; then [[Extraction cancelled. Delete the files already extracted?]]: [[Delete]] removes what this archive added (new files and folders in the destination; files added inside a folder that was already there stay), [[Keep]] leaves them
- a big ZIP (several GB, tens of thousands of files, e.g. a game mod pack) unpacks fine; copy the one .zip to the card (MTP or FTP) and unpack it here: much faster than copying the unpacked files
- new choice in step 3, second in the list: [[Extract to ]]<archive name>/ (one archive selected) or [[Extract to folders named after the archives]] (several): each archive goes into a new folder with its name, in the current folder
- the menu entry is [[Extract]]; in Ukrainian it now reads "Розпакувати" (was "Витягти")
- files that are already in the destination: at the first one a list opens, [[Some files are already there]] with [[Replace all]], [[Replace older files only]] (only when the file on the card is older than the one in the archive) and [[Keep the files that are there]]; **B** = keep. The unpack does not stop: new files go on being written while the list is open, the files that are there wait. After the answer they are written as chosen (a second, shorter pass over the archive). When the archive is done before the answer, the box shows [[Waiting for your answer]]
- a microSD bundle (`.kefir-sd.tar`, from DBI Backend Qt) unpacked here keeps its install rules: nothing goes into `Nintendo/`, `emuMMC/` or `bootloader/`, and a game save that is already on the card is never replaced
- (v0.14.954) an archive that writes into a protected system folder (for example `/bootloader/res`) stops with [[The archive writes into a protected folder. To extract it anyway, turn on "Ignore read only" in Options → Advanced.]]; the files written before the stop stay
-->

## Пакування файлів у ZIP-архів
1. Виберіть файли й папки.
2. Натисніть **+** і виберіть [[Compress to zip]].
3. Виберіть [[Compress]], щоб створити архів у поточній папці, або [[Compress to...]], щоб ввести інший шлях.

## Перегляд зображень
Натисніть **A** на зображенні. Усі зображення з цієї папки відкриються в переглядачі.

| Кнопка | Що робить |
|---|---|
| **Ліворуч** / **Праворуч** | Попереднє / наступне зображення |
| утримувати **ZL** + **Вгору** / **Вниз** | Збільшити / зменшити |
| **L** / **R** | Повернути |
| **A** | [[Fit Image]]: скинути масштаб |
| **ZR** | [[Full Screen]] |
| **X** / **Y** | Вибрати зображення / інвертувати вибір |
| **+** | [[Create Switch Theme]] (Switch 1), [[Compress to zip]], [[Delete]] |
| **B** | Закрити переглядач |

[[Create Switch Theme]] робить із зображення тему для HOME Menu, див. [Теми](themes.md).

<!-- shot: file-browser-image-viewer | Image viewer showing a screenshot, footer with Fit Image, Rotate, Prev / Next Image -->

## Редагування текстового файлу
Редагувати можна текстові файли до 4 МБ на сховищі, доступному для запису. Більші файли чи файли лише для
читання відкриваються тільки для перегляду.

**Перегляд:**

| Кнопка | Що робить |
|---|---|
| **L** / **R** | Сторінка вгору / вниз |
| **ZL** / **ZR** | Десять сторінок угору / вниз |
| лівий / правий стік | Прокрутка |
| утримувати **L** + правий стік | Масштаб |
| **A** | [[Edit]] |
| **B** | Закрити |

**Редагування:**

1. Натисніть **A**, щоб почати редагування. Перейдіть до потрібного рядка.
2. Натисніть **A** ([[Edit line]]), щоб змінити рядок на клавіатурі.
3. Натисніть **Y** ([[Toggle]]) на рядку на кшталт `enabled = true`, щоб перемкнути значення між true і false.
4. Натисніть **X** ([[Actions]]) для дій із рядками: [[Select range]], [[Copy]], [[Cut]], [[Paste below]],
   [[Paste from PC / phone]], [[Delete]], [[Insert line below]], [[Join with next line]], [[Undo]], [[Redo]].
   У файлах `.ini` є ще [[Comment]] і [[Uncomment]].
5. Натисніть **+** і виберіть [[Save]].
6. Натисніть **B**, щоб завершити редагування. Якщо є незбережені зміни, Kefir Hub покаже [[Unsaved changes]]:
   [[Save]], [[Discard]] або [[Cancel]].

**+** під час редагування має також [[Undo]], [[Redo]] (до 32 кроків) і [[Go to line]].

### Редагування на ПК чи телефоні
1. Виберіть [[Edit on PC / phone]], коли відкриваєте файл, або в меню **+** під час редагування.
2. Відскануйте QR-код телефоном або відкрийте адресу на ПК в тій самій мережі Wi-Fi.
3. Відредагуйте текст у браузері й збережіть його там. Зміни запишуться у файл на консолі.

<!-- shot: file-browser-text-edit | Text editor in edit mode on an .ini file, one line highlighted, footer with Edit line, Toggle, Actions -->

<!-- draft v0.14.679: search in a text file (not in a file over 4 MB, which opens read-only in pages): Y [[Search]] asks for the words
on the keyboard (case does not matter for ASCII) and goes to the first line that holds them, framed; X [[Next match]]; the options (+) hold
[[Search]], [[Next match]] and [[Previous match]], also while editing (Y and X are Toggle and Actions there); the sub heading shows the words and "3 / 12"
(lines that hold them). Search wraps round the file. [[Not found]] when no line holds the words.
A line over 500 characters is not edited on the keyboard (it would cut the end): [[The keyboard can't edit this line]]; use [[Edit on PC / phone]].
A file with both CR LF and LF line breaks keeps each break as it was when saved (before, all became one kind).
New text extensions: .jsonc, .diz, .cht, .pchtxt, .ssa. -->

## Відкриття файлу в іншому застосунку
Kefir Hub знає, які встановлені застосунки можуть відкривати які файли: ядра емуляторів, медіаплеєри тощо.

- **ROM ігор:** зберігайте їх у папці з назвою системи, наприклад `/roms/snes/` або `/roms/segacd/`.
  Kefir Hub пропонує лише ядра, що підтримують цю систему й тип файлу.
- **Інші файли:** застосунки, які відкривають тип файлу будь-де (наприклад, медіаплеєри), пропонуються в кожній папці.

Натисніть **A** на файлі й виберіть застосунок у списку. Застосунок запуститься з цим файлом.

<!-- draft v0.14.641: a video or audio file with no player installed on Switch 1: Kefir Hub asks to open the App Store
and searches it for SwitchWave. Switch 2: no other app is needed. A on a file on the microSD card plays it in Kefir Hub.
Music (MP3, FLAC, WAV, OGG, OGA, DSF, DFF, M4A, M4B, AAC, ALAC, Opus): A pause, left/right jump 10 s, L/R previous/next
song of the folder, B back. Video (MP4, MKV, AVI, MOV, M4V, WEBM, TS, MPG, VOB, FLV, WMV): full screen, A pause,
left/right jump 10 s, B back. Video is decoded on the CPU; no subtitles, sound track choice, library or playlists. -->

<!-- draft v0.14.698: Switch 2 video player, the look and the controls of KaiVideo (MIT).
Supported files: MP4, MKV, AVI, MOV, M4V, WEBM, TS, M2TS, MPG, VOB, FLV, WMV, 3GP, OGV.
Bottom bar (any button, or a tap on the picture; hides after 4 s, always shown while paused; [[Hide]] hides it): pause/play
icon, file name, buttons [[Playback]] / [[Audio]] / [[CC]], time "position / length", progress bar with chapter ticks,
a row of button hints. Round x at the top left (or B) goes back; B first closes an open list. Tap the bar to jump.
Lists (panel over the picture): [[Audio]] = sound tracks (X); [[CC]] = subtitle tracks and [[Off]] (Y); text subtitles
only (SubRip, ASS, mov_text, WebVTT) and an .srt with the file name next to the video; no picture subtitles (PGS, DVD).
[[Playback]] (+) = chapters, [[Speed]] 0.5-2.0x (the pitch moves with it), [[Volume]] 0-200 %, [[Picture]]
([[Fit]] / [[Fill]] / [[Original]]), [[Audio delay]], [[Subtitle delay]]. In a list: up/down choose, left/right change, A picks, B closes.
Controls: A pause/play; D-pad left/right jump 5 s, repeating while held; left stick X: smooth scrub (faster with more tilt,
the target time shows on the bar, the jump happens on release); L/R minus/plus 1 minute; ZL back to the start;
D-pad up/down volume (a slider shows); right stick up/down screen brightness (a slider shows; the player gives the
setting back when it closes; if the console does not take it, the screen is darkened with a black layer); X audio list,
Y [[CC]] list, + [[Playback]] list, - hide the bar. [[Buffering...]] shows when the data runs dry.
v0.14.699: the player remembers the place of each video (/config/kefir/video_resume.txt, the last 500, keyed by the full path with its mount) and continues 3 s before it; a video watched to more than 95 % starts from the beginning. Switch 2: in the file list a thin progress strip under the name of a video that was started.
v0.14.700: A on a video in a network folder (SMB, WebDAV, FTP, NFS) or on a USB drive also plays it; the player reads ahead up to 20 s and shows [[Buffering...]] when the link is too slow. -->

<!-- draft v0.14.703-707: the video player is also on Switch 1 (same look and controls as on Switch 2, resume position, progress strip in the file list).
A on a video file on the microSD card, a network folder or a USB drive opens it in Kefir Hub; [[Play with NXMP]] stays in the + list (shown only when NXMP is installed).
Switch 1 decodes with the hardware (H.264, H.265, VP8, VP9, MPEG-1/2/4, VC-1, WMV3), the GPU draws the picture; every other codec (older WMV, MS-MPEG4, H.263, FLV, AV1) is decoded on the CPU, and a file that the hardware cannot play (a profile it lacks, repeated errors) continues in software from the same place. Music files (MP3, FLAC, ...) play in Kefir Hub on Switch 1 as well.
Launched from the Album (applet mode) the player keeps smaller buffers because an applet has little memory: a very large file may stutter there; start Kefir Hub from a game or the HOME icon for those. -->

<!-- draft v0.14.862:
- a jump in a .ts, .m2ts, .mpg or .vob video starts at a whole picture (before: the picture stood still for up to several seconds)
- Switch 2: a video filmed with an upright phone is shown upright; the colours of HD videos are right (before: slightly wrong)
-->

<!-- draft v0.14.874, Switch 2:
- the console's own video decoder now plays H.264, VP8, VP9 (up to 1920x1080, 60 fps) and AV1 (up to 3840x2160), 8-bit; the picture has its full size (before: the CPU decoded everything and the picture was cut down to 1280x720)
- HEVC (H.265), 10-bit, interlaced and larger H.264/VP9 videos are still decoded on the CPU, 1280x720 at most
- when the decoder cannot play a file, the CPU goes on from the same place by itself
-->

Для відео- та аудіофайлів **+** має також [[Play with NXMP]]. Якщо NXMP не встановлено, Kefir Hub запропонує
відкрити App Store.

<!-- draft
- [[Play with NXMP]] прихований на Switch 2, а на Switch 1 — коли NXMP немає на картці (пропозиції App Store більше немає)
- у списку **+** пункт відтворення для відео й аудіо тепер перший, перед встановленням, редагуванням і файловими діями
- лише Switch 2: [[Properties]] відео- чи аудіофайлу на SD-картці показує ще [[Container]], [[Duration]], [[Bitrate]], по рядку [[Video]] на кожну відеодоріжку (кодек і профіль, розмір, частота кадрів), по рядку [[Audio]] на кожну аудіодоріжку (кодек, частота дискретизації, канали, мова) і кількість доріжок [[Subtitles]]; читаються лише перші 5 МБ файлу
-->

!!! tip
    Можна додати власні правила. Покладіть файл `.ini` у `/config/kefir/assoc/` з назвою `.nro` застосунку
    (наприклад, `mgba.ini` для `mgba.nro`) і рядками `supported_extensions=` (наприклад, `smc|sfc`) та, для емуляторів,
    `database=` (назва системи). `path=` потрібен, лише якщо `.nro` має іншу назву чи лежить деінде. Застосунок має бути
    на карті пам'яті.

## Створення форвардера
Форвардер — це іконка в HOME Menu, яка запускає застосунок або емулятор з однією грою.

1. Наведіть курсор на файл `.nro` або на ROM, який може відкрити емулятор. Нічого не вибирайте.
2. Натисніть **+** і виберіть [[Install Forwarder]].
3. Для ROM виберіть емулятор. Відкриється редактор форвардера з назвою гри та, якщо у вас є мініатюри RetroArch,
   обкладинкою. [[Include platform in title]] додає назву системи до назви.
4. Виберіть [[Create Forwarder]].

Встановлення має бути ввімкнене, а форвардер встановлюється як гра. Попередження та опції див. у розділі
[Додати застосунок до HOME Menu](homebrew.md#add-an-app-to-the-home-menu-forwarder).

Якщо жодного емулятора не запропоновано, Kefir Hub пояснить чому: папка не названа за системою або жодне
встановлене ядро не підтримує цей тип файлу.

## Інші дії
Ці пункти з'являються в **+** або в **+** → [[Advanced]], коли пасують до елемента під курсором. Заголовок меню — назва цього елемента.

| Дія | Що робить | Див. |
|---|---|---|
| [[Install]], [[Install all from folder]] | Встановити вибрані ігри або всі ігри у вибраних папках | [Встановлення з карти пам'яті](install/sd-card.md) |
| [[Restore save data]] | Відновити на консоль файл чи папку з резервною копією сейву | [Сейви](saves.md) |
| [[Launch payload]] | Перезавантажити консоль у payload `.bin` через Hekate | |
| [[Mount]], [[Unmount]] | Відкрити поточну папку для ПК через MTP, FTP чи браузер | [Спільний доступ](sharing.md) |
| [[StartWebServer]] | Відкрити поточну папку через вбудований вебсервер | [Спільний доступ](sharing.md) |
| [[Upload to network location]] | Скопіювати вибрані файли в одну з ваших мережевих папок | |
| [[Hash]] | Показати контрольну суму файлу: [[CRC32]], [[MD5]], [[SHA1]] або [[SHA256]] | |
| [[View as hex]] | Показати байти будь-якого файлу, по 16 у рядку зі зсувом; лише перегляд | |
| [[View Image]] | Відкрити зображення в переглядачі | |
| [[Create Switch Theme]] | Зробити тему HOME Menu із зображення | [Теми](themes.md) |
| [[Add to Homebrew Search Paths]] | Показувати застосунки з цієї папки на вкладці [[Homebrew]] | [Homebrew](homebrew.md#add-a-search-folder) |
| [[Ignore read only]] | Дозволити змінювати файли з позначкою «лише читання». Типово: вимкнено | |

<!-- draft
- v0.14.991: the Hub only reads SMB and NFS network locations. An SMB folder in the File Browser now shows as read-only, like NFS. [[Upload to network location]] and a dump to a network location answer [[Kefir Hub cannot write to SMB or NFS locations. Choose an FTP or WebDAV location.]]
-->

!!! warning
    [[Launch payload]] одразу перезавантажує консоль після того, як ви підтвердите [[Reboot]]. Спершу збережіть гру.

Перед запуском TegraExplorer Kefir Hub порівнює версію на карті пам’яті з вбудованою копією. Якщо файл відсутній, Hub встановлює свою копію. Якщо версія на карті старіша, Hub оновлює її. Однакову або новішу версію залишає. Якщо встановлення не вдалося, Hub не запускає payload. Якщо ви вибрали `.bin` TegraExplorer, Hub застосує цю перевірку версії до вибраного файла. Інші payload запускаються без змін.

## Вибір папки для іншої функції
Деякі функції просять вибрати папку, наприклад ручне встановлення прошивки в [Оновлювачі](updater.md) або
[[Choose Folder...]] у [Передачі між консолями](console-transfer.md). Тоді Файловий браузер відкривається в режимі
вибору з власним заголовком.

1. Перейдіть до папки.
2. Натисніть **A** на верхньому рядку [[Select current folder]]. Натискання **A** на будь-якому файлі в папці робить те саме.
   **A** на файлі `.zip` вибирає сам архів, наприклад архів прошивки.
3. Підтвердьте кнопкою [[Select]].

У режимі вибору **+** має [[Create Folder]] і [[Close picker]]. Вибір кнопками **X** і **Y** вимкнено.

<!-- shot: file-browser-picker | Folder picker with "Select current folder" as the first row -->

<!-- draft v0.14.938:
- Уся папка /Nintendo на карті пам'яті тепер захищена, як і /switch: [[Delete]] і [[Rename]] для неї сірі, переміщати її теж не можна. Безпосередньо всередині /Nintendo сірі також [[Paste]] і [[Create Folder]]. /Nintendo/Album не захищено. [[Ignore read only]] в [[Advanced Options]] знімає захист. MTP, FTP і вебсторінка цього захисту не використовують.
-->

## Проблеми
<!-- draft v0.14.994: [[Delete]] чи [[Rename]] у /atmosphere/contents (або самої /atmosphere) можуть не вдатися:
консоль тримає ці файли відкритими, поки працює системний модуль чи мод. Повідомлення так і каже. Вимкни модуль і
перезапусти консоль або зміни папку на ПК (кардридер чи USB-режим hekate). Сам перезапуск не допомагає. -->
**Пункти [[Paste]], [[Delete]] чи [[Rename]] сірі.** Папка чи файл доступні лише для читання. Перевірте джерело:
мережеві папки NFS, ZIP-архіви й захищені USB-накопичувачі змінювати не можна. Для файлів на карті пам'яті з
позначкою «лише читання» увімкніть [[Ignore read only]] в [[Advanced Options]].

**[[Failed to connect to network storage!]]** Сервер недоступний. Перевірте, що він увімкнений і в тій самій мережі,
потім виконайте [[Test Connection]].

**[[Failed to list network storage!]]** Сервер відповідає, але папку не вдається прочитати. Перевірте ім'я
користувача, пароль і назву спільної папки в **+** → [[Edit]].

**Повідомлення, що USB-накопичувач не знайдено.** Перевірте, що накопичувач має живлення й відформатований у FAT32, exFAT або NTFS.
Якщо повідомлення каже, що USB-накопичувачі вимкнено, увімкніть [[Settings]] → [[Sources]] → [[USB storage]].

**[[Failed to open archive!]]** Файл `.zip` пошкоджений або не є ZIP-архівом.
