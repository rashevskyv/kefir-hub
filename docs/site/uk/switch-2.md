# Kefir Hub на Nintendo Switch 2

Що Kefir Hub робить на Switch 2, чим він відрізняється від версії для Switch 1 і чого там немає.

<!-- shot: switch-2-tools | Switch 2, Tools tab: File Browser, Games, Saves, Updater, App Store, Settings, Console Transfer -->

## Чим відрізняється

Цей розділ описує роботу на Nintendo Switch 2 під керуванням кастомної прошивки kaiHEN. На цій консолі немає Atmosphère, hekate, пейлоадів і emuMMC.

Головна відмінність полягає в тому, що встановлювати ігри не можна: файли NSP, NSZ, XCI та XCZ не встановлюються з жодного джерела. Натомість можна встановлювати оновлення ігор (див. розділ «Встановити оновлення гри»), а також працювати трьома іншими способами: запускати ігри з файлів через завантажувач ігор, робити дамп встановлених ігор та встановлювати оновлення ігор.

На вкладці [[Tools]] доступні плитки [[File Browser]], [[Games]], [[Saves]], [[Updater]], [[App Store]], [[Settings]] та [[Console Transfer]]. У шапці замість версії Atmosphère показано kaiHEN і дату його збірки.

| Призначення | Шлях на карті пам'яті |
|---|---|
| Моди (на Switch 1: `/atmosphere/contents/<Title ID>`) | `/kaihen/contents/<Title ID>` |
| Ігри з файлів | `/Games` |
| Дампи | `/dumps` |
| Збережені оновлення | `/config/kefir/update_backup` |
| Налаштування й журнал Kefir Hub (як на Switch 1) | `/config/kefir` |

Решта сторінок цієї документації написана переважно для Switch 1. Однаково працюють файли, збереження, теми самого Kefir Hub ([[Settings]] → [[Appearance]] → [[Theme]]), програвач відео й музики, MTP, FTP і вебсервер для файлів.

## Чого немає

У програмі немає встановлення ігор: з карти пам'яті, з USB-диска, з ПК, з мережі, з вебсторінки, через FTP, з магазину та з картриджа. Через це в [[Settings]] немає розділу [[Games]].

Також немає мережевого магазину Ownfoil, меню DBI і меню [[Software]], [[Cheats]], [[Emulators]], тем головного меню Themezer та системних інструментів разом із меню [[Users]] і [[Kefir Settings]].

<!-- draft
- USB-диск працює з v0.14.797, коли ввімкнено [[USB storage]] у [[Settings]] → [[Sources]]: він є в [[File Browser]] → [[Sources]]. Кардрідер із кількома слотами показує лише перший
- з v0.14.875 одночасно працюють до чотирьох дисків, зокрема через хаб, а копіювання швидше
- після помилки читання чи запису Hub перезапускає диск, і за кілька секунд він з'являється сам. Якщо диск не з'явився (за хвилину дозволено три перезапуски), від'єднайте його та під'єднайте знову. Після копіювання зачекайте дві секунди, перш ніж від'єднати диск
- телефон, підключений до консолі кабелем, недоступний. [[MTP]] (консоль, підключена до ПК) працює
-->

У [[Updater]] немає вкладок Kefir і прошивки: оновлення Kefir і прошивки є лише для Switch 1.

Форвардерів немає: пункту [[Install Forwarder]] немає, бо форвардер — це встановлений тайтл.

Також немає запуску пейлоадів, TegraExplorer, NXMP та OpenPak.

Недоступні дії з грою, яким потрібні ключі Switch 1: редагування даних гри, [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]] та надсилання гри на іншу консоль.

Тікетів немає: екран [[Game Details]] замість них показує обсяг пам'яті, потрібний грі.

Чити й патчі з пакета мода пропускаються, а моди працюють.

32-бітний homebrew не запускається: [[Switch 2 cannot run 32-bit homebrew.]].

## Встановити Kefir Hub {#install-kefir-hub}

Потрібна консоль Switch 2, на якій уже працює kaiHEN. Kefir Hub не зламує консоль і не запускає kaiHEN уперше.

1. Відкрийте останній реліз за посиланням [https://github.com/rashevskyv/kefir-hub/releases/latest](https://github.com/rashevskyv/kefir-hub/releases/latest)
2. Завантажте `hub-switch2.nro`. Не беріть `kefir-hub.nro` — цей файл призначений для Switch 1.
3. Скопіюйте завантажений файл на карту пам'яті за шляхом `/switch/kefir-hub/kefir-hub.nro`.
4. Запустіть Kefir Hub з Homebrew Menu.

Після встановлення Kefir Hub оновлюється сам у фоні, як на Switch 1 ([[Settings]] → [[About Hub]] → [[Auto-update]]). Для Switch 2 він завантажує лише `hub-switch2.nro`, тому реліз без цього файлу на Switch 2 не пропонується.

## Оновити kaiHEN і програми {#update-kaihen}
**Де:** [[Tools]] → [[Updater]]

<!-- shot: switch-2-updater | Switch 2 Updater, kaiHEN tab with the four builds, one marked On the card -->

Екран оновлення має дві вкладки: kaiHEN і [[Apps]]. Натисніть **L** або **R** чи торкніться вкладки, щоб перемкнутися між ними.

### kaiHEN

На вкладці kaiHEN є чотири збірки:

- **ouncebrew/kaihen**: офіційна збірка.
- **SeanHeuc/kaihen**: виправляє запуск ігор Switch 1 та Switch 2 Edition кнопкою **R** і за потреби записує журнал на карту пам'яті.
- **Olmectron/nx2-flow**: kaiHEN від SeanHeuc зі змінами для NX2 Flow: плавне відео, швидкий запуск і великі ігри. Встановлює лише kaiHEN; сама програма NX2 Flow іде окремо.
- **Ben216k/kaihen**: моди для системних програм і аплетів, примусовий вихід кнопками **L** + **R** + **ZL** + **ZR** + **+**, перезавантаження без перезапуску консолі.

Збірка на карті пам'яті показує [[On the card:]] та свою версію.
<!-- draft v0.14.884: the kaiHEN build that is on the card is always the first row of the list, and the cursor starts on it -->

Щоб встановити або змінити збірку:

1. Наведіть курсор на збірку та натисніть **A**.
2. Виберіть [[Install]]. Hub завантажить найновіший реліз цієї збірки та запише його на карту пам'яті microSD.
<!-- draft v0.14.965: when the card has a newer kaiHEN than the chosen build, the question says so ([[The kaiHEN on the card is newer than this one. Replace it with the older one?]]) and [[Back]] is the default button -->
3. Запустіть новий kaiHEN. Дії залежать від збірки:
    - Якщо Hub запитає, чи перезавантажити kaiHEN зараз, виберіть [[Reload]]. Hub закриється, і ви побачите HOME Menu. Відкрийте Hub знову.
    - Якщо Hub попросить перезавантажити консоль, перезавантажте її. Збірка Olmectron/nx2-flow завжди потребує перезапуску.

<!-- draft v0.14.943: the Hub installs kaiHEN 1.0.0 and later (new zip name) and can reload it; an install that fails half way puts the earlier files back; bootstrap.bin on the card is replaced only where the card already has one (/kaihen/ or /kaihen/bin/) -->

Натисніть **+**, щоб відкрити параметри:

- [[Reload kaiHEN]]: запускає kaiHEN, який лежить на карті пам'яті, наприклад після копіювання з ПК. Цей пункт з'являється лише тоді, коли kaiHEN уміє перезавантажуватися.
- [[Add fork link]]: додає репозиторій GitHub, у релізах якого є архів zip із kaiHEN.
- [[Remove fork link]]: видаляє такий репозиторій.

<!-- draft v0.14.946: with kaiHEN 1.0.0 or later, the + menu also has [[kaiHEN settings]] and [[kaiHEN plugins]]. Settings: [[Game mods (LayeredFS)]], [[Plugin access to games]] and [[kaiHEN crash reports]] (both need game mods on), [[kaiHEN log file]] (/kaihen/hen-log.txt), [[Homebrew menu button]]; they go to /kaihen/config/kaihen.ini and apply after a kaiHEN reload or a console restart. Plugins: every plugin in /kaihen/plugins with its state; A opens [[Start]] / [[Stop]] / [[Restart]] and [[Start with kaiHEN]] / [[Do not start with kaiHEN]] (the file flags/manual.flag); if a plugin does not close, the Hub asks to stop it at once. -->

<!-- draft v0.14.862: during a kaiHEN reload the HOME button does nothing; if the reload does not end in 2 minutes, Kefir Hub shows an error and asks to restart the console; if the screen does not change at all, hold POWER and restart the console -->

Під час запуску Hub пропонує нову версію збірки, яка стоїть на карті пам'яті. Виберіть [[Skip this update]], щоб пропустити цю версію.

!!! warning
    Деякі інструменти експлойту самі копіюють свій kaiHEN на карту пам'яті. У такому разі оновлюйте інструмент, а не kaiHEN у Hub. Інакше інструмент знову запише свій старіший kaiHEN.

### Apps

Вкладка [[Apps]] оновлює програми лише з каталогів для Switch 2. Натисніть **A**, щоб оновити одну програму, натисніть **Y** для [[Update all]] або натисніть **X** для [[Refresh]]. Використовуйте [[Add folder sync]], щоб синхронізувати папку на карті пам'яті з GitHub. Докладніше дивіться в розділі [Updater](updater.md).

Щоб отримати нові програми, відкрийте [[Tools]] → [[App Store]]. Там зібрано homebrew для Switch 2 із brewstore, IZ2S Cheese та Emu Radar Store.

## Встановити оновлення гри {#install-a-game-update}

Встановлює лише оновлення ігор у форматі `.nsp`, але не основні ігри чи DLC. Для інших пакетів Hub показує повідомлення [[Games cannot be installed on Switch 2.]].

Сама консоль перевіряє та встановлює оновлення, тому ключі не потрібні, але змінені або перепаковані оновлення консоль відхиляє. Файл `.nsz` спершу розпакуйте.

Функція експериментальна. Швидкість може бути низькою, адже на деяких консолях вона обмежується до 40 KiB/s.

Потрібна встановлена базова гра на консолі та підключення до мережі, бо консоль завантажує файл зі своєї мережевої адреси.

1. Оберіть один із чотирьох способів встановлення:
    - **З карти пам'яті:** відкрийте [[File Browser]], наведіть курсор на файл `.nsp`, натисніть **A** і виберіть [[Install as a game update]]. Не встановлюйте з мережевої папки — спершу скопіюйте файл на карту пам'яті.
    - **З ПК через MTP:** скопіюйте файл `.nsp` на диск microSD. Hub запитає [[Install the game update copied over MTP?]].
    - **З ПК через USB:** скористайтеся [[PC Install (USB)]] із DBI Backend (див. [install/usb.md](install/usb.md)).
    - **З іншої консолі:** також зі Switch 1 відкрийте [[Tools]] → [[Console Transfer]] → [[Receive game update]] на цій консолі та [[Send game update]] на іншій (див. [console-transfer.md#send-a-game-update](console-transfer.md#send-a-game-update)).

Якщо встановлення з ПК відбувається повільно або з помилкою, встановіть оновлення на Switch 1 і надішліть його звідти. Гра з окремою версією для Switch 2 може не запуститися з оновленням від консолі іншого типу, що викликає помилку 2211-0520.

## Повернути старішу версію гри {#remove-a-game-update}
1. Відкрийте [[Tools]] → [[Games]], виберіть гру та натисніть **A**, перейдіть на вкладку [[Content]] і наведіть курсор на оновлення.
2. Натисніть **A** і виберіть [[Back up and delete update]]. Програма скопіює оновлення в `/config/kefir/update_backup/` на карті пам'яті, видалить його та скине потрібну версію. Після цього гра запускатиметься у старішій версії.

!!! warning
    Видалити оновлення не можна для гри, усередині якої запущено Kefir Hub. Збереження з новішої версії може не завантажитися у старішій, тому спершу зробіть резервну копію збереження.

Щоб повернути оновлення, відкрийте опції гри → [[Tools]] → [[Restore update]] (відображається по одному рядку на кожну збережену версію). Гра має бути встановлена, і оновлення в ній на цей момент має бути відсутнє. Резервна копія після відновлення залишається на карті пам'яті.

Якщо гра вимагає оновлення, якого немає, відкрийте опції гри → [[Tools]] → [[Reset required version]]. Ця дія скидає потрібну версію і не видаляє оновлення.

## Зробити дамп гри {#dump-a-game}

Зробіть копію гри з консолі на карту пам'яті. Дамп зберігається лише на карту пам'яті, тому спершу перевірте вільне місце. Потрібен kaiHEN — без нього з'являється повідомлення [[Dump needs kaiHEN (fsp-ldr is not available).]].

1. Відкрийте [[Tools]] → [[Games]].
2. Наведіть курсор на потрібну гру та натисніть **+**.
3. Виберіть [[Dump]].
4. У вікні [[Dump format]] виберіть формат дампа:
    - [[Extracted]] — зберігає файли ExeFS і RomFS у папках `/dumps/<гра>/<частина>/exefs` і `/romfs` для створення модів і перекладів. Файли з назвами, які карта пам'яті не підтримує, пропускаються, і Hub повідомляє про це.
    - [[NUP]] — зберігає всю гру (основу, оновлення та DLC) в один файл `/dumps/<гра>.nup`, який можна запустити у завантажувачі ігор (див. «Запускати ігри з файлів»).

Система надає файли цифрової гри лише за наявності її ліцензії. Якщо доступ відхилено, запустіть Kefir Hub із цієї гри — утримуйте **R** під час запуску гри — і повторіть створення дампа.

Отримати файли NUP можна і через MTP. На диску ігор на ПК відображається один файл `.nup` для кожної підготовленої гри: гри на картриджі, гри, з якої запущено Kefir Hub, або гри, вже збереженої як [[NUP]]. Під час підготовки відображається значок [[Preparing games for MTP (NUP)]]. Докладніше дивіться у [sharing.md](sharing.md).

<!-- draft v0.14.946: on the game card, [[Content]] tab, A on a base game, update or DLC has [[Open in file browser]]: a read-only view of its ExeFS and RomFS, decrypted by the system (no keys). A digital game needs an active license, as for a dump. An update's RomFS can be read (in the browser, in a dump and on the MTP Games drive) only for the game Kefir Hub was started from by holding R; a game whose prepared .nup holds an update RomFS is listed on the Games drive only then. -->

## Запускати ігри з файлів {#games-from-files}
**Де:** [[Tools]] → [[Games]] → [[Games from files]]

<!-- shot: switch-2-games-from-files | Switch 2, Games from files: list with NUP games and a Switch 1 dump, memory pills Fits and Too big -->

<!-- draft
- Keep numbered `.nup`, `.xci`, `.nsp` and `.nsz` parts together. [[Games from files]] reads the total size and available icon across the parts; NUP memory details are read too.
-->

Kefir Hub показує файли ігор на карті пам'яті та запускає їх через завантажувач ігор. Гру виконує завантажувач. Kefir Hub нічого не встановлює.

Підтримуються файли `.nup` (гра для Switch 2, цілий файл або частинами) і `.nsp`, `.nsz` та `.xci` (гра для Switch 1, цілий файл або частинами `.001`). Кладіть файли ігор у `/Games`. Kefir Hub також перевіряє `/dumps`, `/nx2`, `/nx2-relink`, `/nx2-flow/games`, `/nx2-brerun/games`, `/switch/nx2-brerun`, `/switch/nx2-relink` і `/iz2s/modules/nx2-brerun`.

<!-- draft v0.14.920, v0.14.921: your own folders of games (the Game folders page works on the console)
- [[Games from files]] → **+** → [[Game folders]] opens a page with every folder that is searched for games
- [[Add folder]] opens the folder picker: open the folder with the games and press **Y**. Games of that folder and of its subfolders (four levels down) are listed. microSD card only
- select your folder: [[Open in file browser]], [[Change folder]] or [[Remove from the list]]. The files stay on the card. A folder that is gone from the card shows [[Not found]]
- under [[ALWAYS SEARCHED]] are the standard folders that exist on the card; they cannot be removed, selecting one opens it
- also from [[Tools]] → [[File Browser]]: highlight a folder (or open it), press **+**, choose [[Search for games here]]; [[Stop searching for games here]] removes it
- NSP, NSZ, XCI and NUP files can be together in one folder
-->

Гра, з якої ви запустили Kefir Hub, — це донор: гра з файлу використовує пам'ять донора. [[Fits]] означає, що пам'яті вистачає. [[Too big]] означає, що її бракує: запустіть Kefir Hub із більшої встановленої гри.

1. Виберіть гру та натисніть **A**.
2. Виберіть завантажувач. У списку є завантажувачі, які знаходяться на карті пам'яті.

| Завантажувач | Файл на карті | Що ви обираєте | Які ігри |
|---|---|---|---|
| NX2 Flow | `/switch/nx2-flow/nx2-flow.nro` | [[NX2 Flow: start this game]] або [[Open NX2 Flow]] | `.nup`, `.nsp`, `.xci`. Не `.nsz`. |
| N Launcher | `/switch/n-launcher.nro` або `/switch/n-launcher/n-launcher.nro` | [[N Launcher: start this game]] або [[Open N Launcher]] | `.nup`. Для файлів Switch 1 є лише [[Open N Launcher]]. |
| NX2 BreRun | `/switch/nx2-brerun/nx2-brerun.nro` | [[NX2 BreRun]] для файлу `.nup`. Для файлу Switch 1 виберіть [[NX2 BreRun: game library]] і оберіть гру всередині BreRun. | `.nup` та файли Switch 1 |

Якщо NX2 BreRun немає на карті, у списку замість нього є [[NX2 BreRun (download)]].

Для файлу Switch 1 NX2 Flow також потрібні `/switch/prod.keys` і модулі Switch 1 у `/nx2-flow/compat/`.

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

[[Details]] у тому самому меню відкриває картку гри зі вмістом, модами та збереженнями. Натисніть **+**, щоб відсортувати список, змінити вигляд, відкрити папку файлу або вибрати [[Delete]]. [[Delete]] видаляє файл і всі частини розділеного файлу. Докладніше про список читайте у розділі [Ігри](games.md#games-from-files).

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

### Скопіювати гру Switch 1 у лаунчер {#copy-to-launcher}

<!-- draft v0.14.917: File Browser on Switch 2 and a Switch 1 game file
- press **A** on a `.nsp`, `.nsz`, `.xci` or split `.xci.001` file in [[File Browser]]: the Hub does not try to install it. A base game that NX2 Flow reads starts. From the microSD card it starts where it is; from a USB drive or a network share the Hub copies it to the NX2 Flow folder first. A `.nup` file on the microSD card starts the same way
- [[Copy to a launcher]] in the options, or **A** on any other game file: the Hub asks for a launcher and copies the file there, with its split parts and its `.update.nsp`
- destinations: NX2 Flow = `games=` in `/nx2-flow/menu.cfg`, else `/nx2-flow/games`; NX2 BreRun = `/Games/Switch1`; N Launcher = `games=` in its `menu.cfg`, else `/Games`. Only launchers on the card are in the list
- NX2 Flow does not read `.nsz`; NX2 BreRun and N Launcher read it. No launcher takes `.xcz`
- a file already in the launcher's folder is not copied. A file with the same name and another size is never overwritten
- after the copy the Hub offers to start the game (NX2 Flow) or to open the launcher
- an update `.nsp` can still be installed: the same list has [[Install as a game update]]
-->

Файл лишається на місці. Лаунчер отримує копію у своїй папці ігор.

## Моди {#mods}

kaiHEN читає моди встановленої гри, зокрема переклади, з `/kaihen/contents/<Title ID>`. Усередині папки з ID розташовані `romfs` і `exefs`. Моди, скопійовані з ПК у папку модів гри через MTP або диск Games, потрапляють у `/kaihen/contents/<Title ID>`.

Керувати модами можна на карті гри у вкладці [[Mods]]. Кнопки керування ті самі, що на Switch 1, див. `games.md`.

У вкладці [[Mods]] також показуються моди завантажувачів: NX2 Flow, N Launcher та BreRun. У правій колонці зазначено, хто читає мод. NX2 Flow і N Launcher приймають один набір модів за раз: увімкнення одного вимикає інші.

1. Виберіть [[Install as mod]] на пакеті або папці мода.
2. Якщо на карті пам'яті є завантажувач, Hub запитає [[Where to install the mod?]] і запропонує вибрати [[kaiHEN: installed game]] або завантажувач.
3. Завантажувач отримує лише файли RomFS; чити й патчі з пакета пропускаються.
<!-- draft
- Switch 2: [[Where to install the mod?]] is a tick list: [[kaiHEN: installed game]], NX2 Flow, N Launcher, NX2 Relink, and BreRun when it is on the card. Tick one or more places, then select [[Install to selected]].
- A place that is not on the card is grey.
- A release packed for the loaders (`nx2-flow/<Title ID>/mods/`, `switch/n-launcher/<Title ID>/mods/`) goes into the game's `mods/` folder in NX2 Flow and N Launcher, and into `/nx2-relink/<folder>/mods/`. No name is asked. Files with the same name are replaced.
- Other mods get a named set in NX2 Flow and N Launcher, as before. NX2 Relink always gets the files in its `mods/` folder.
- NX2 Relink folder: the one whose `port.json` names the game. Otherwise the Hub asks which folder.
- When the release brings update entries (`config/kefir/folder_sync.d`), the Hub adds them for the chosen places to Updater, Apps tab.
-->

Архів мода, надісланий на консоль, може записувати дані лише в `/switch`, `/kaihen/contents` і `/kaihen/exefs_patches`. Архів для Switch 1 із `atmosphere/...` усередині не записується, а Hub повідомляє, скільки пропущено файлів.

Якщо з'являється повідомлення [[A game loader is using this game's mods folder. Open the loader so it puts the files back.]], завантажувач поклав у цю папку файли іншої гри. Hub нічого не змінює в цій папці, доки завантажувач їх не забере.

## Збереження

Резервне копіювання та відновлення працюють так само, як на Switch 1 (див. [Збереження](saves.md)). Створення збереження та збільшення його розміру також працюють.

На Switch 2 параметр [[Auto backup of changed saves]] типово вимкнено.

Якщо гру запущено з файлу, її збереження зберігає завантажувач у власній папці. Переглянути їх можна у картці гри на вкладці [[Saves]]. Гра також має власну плитку в [[Saves]] → [[Installed Games]].

<!-- draft
- the tile of a game from a file in [[Saves]] → [[Installed Games]] has [[Create backup]], [[Restore]] and [[Delete]]; the backups have the usual format, so a save moves between the file game, the installed game and a Nintendo Switch 1 (see saves.md)
-->

## Підключити до ПК {#connect-to-a-pc}

Для передачі файлів працюють MTP, FTP і вебсервер, докладніше див. [sharing.md](sharing.md). На ПК консоль відображається як «Nintendo Switch 2».

Ігри, скопійовані через MTP, FTP або вебсторінку, не встановлюються. Через MTP Hub пропонує встановити лише оновлення гри у форматі `.nsp`.

Якщо MTP не працює з деякими кабелями або портами, перейдіть у [[Settings]] → [[PC access]] → [[USB 3.0]], вимкніть цей параметр і перезапустіть консоль. Після цього порт працюватиме як USB 2.0. Це налаштування самої консолі, і типово воно ввімкнене.

## Проблеми {#problems}
**[[Games cannot be installed on Switch 2.]].** Це основна гра або DLC. Скористайтеся розділом «Запускати ігри з файлів» або купіть гру.

**Оновлення гри не встановлюється.** Перевірте, що гра є на консолі, консоль підключена до мережі, а файл — незмінений `.nsp`. Перезапустіть консоль і спробуйте ще раз.

**Kefir Hub не оновлюється або скопійовано не той файл.** Файл для Switch 2 — `hub-switch2.nro`.

**Мод не працює.** Перевірте папку `/kaihen/contents/<Title ID>` (не `/atmosphere/contents`) і те, що kaiHEN запущено.

**Після кожного запуску повертається стара версія kaiHEN.** Інструмент з експлойтом копіює на карту свій kaiHEN. Оновіть цей інструмент.

**[[kaiHEN did not reload. Restart the console to use the new version.]].** Перезапустіть консоль і знову запустіть kaiHEN.

**Повідомлення про помилку.** Щоб повідомити про помилку, надішліть `/config/kefir/log.txt` і `/config/kefir/errors.txt`, див. `troubleshooting.md`.
