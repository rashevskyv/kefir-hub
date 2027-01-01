# Доступ до файлів з ПК

Отримайте доступ до файлів на карті пам'яті консолі з ПК чи телефона: у браузері, через FTP-програму або USB-кабелем
через MTP. Так зручно копіювати знімки екрана, резервні копії, журнали чи homebrew, не виймаючи карту пам'яті.

| Спосіб | Підключення | На ПК чи телефоні | Розділ |
|---|---|---|---|
| Браузер | Wi-Fi або LAN | Будь-який браузер | [Відкрити файли в браузері](#web) |
| FTP | Wi-Fi або LAN | FTP-програма (наприклад, FileZilla чи WinSCP) | [Підключення через FTP](#ftp) |
| MTP | USB-кабель | Файловий менеджер (у Windows — Провідник) | [Підключення через MTP](#mtp) |

Щоб так встановлювати ігри, див. [Встановлення через мережу](install/network.md) і
[Встановлення через MTP](install/mtp.md). Щоб перенести дані на другу консоль, див.
[Перенесення між консолями](console-transfer.md).

!!! warning
    Вебсторінка не має пароля, а FTP з типовими налаштуваннями пускає будь-кого. Поки сервер працює, будь-хто в
    тій самій мережі може читати, завантажувати й видаляти файли на всій карті пам'яті. Користуйтеся цими
    серверами лише в домашній мережі, зупиняйте вебсервер після роботи й задайте вхід для FTP
    (див. [Налаштування FTP](#ftp-settings)).

## Відкрити файли в браузері {#web}

**Де:** [[Tools]] → **+** → [[Install & Share]] → [[Web Server]]

1. Підключіть консоль до Wi-Fi або LAN.
2. Відкрийте [[Tools]], натисніть **+** і виберіть [[Web Server]]. В Applet Mode виберіть [[Start anyway]] у панелі, що
   відкриється першою (див. [Встановлення з браузера](install/network.md#browser)).
3. Вікно [[Web Sharing Server]] показує QR-код і адресу консолі, наприклад `http://192.168.50.69`. Якщо порт 80 зайнятий, адреса також містить порт, наприклад `http://192.168.50.69:8080`.
4. Відскануйте QR-код телефоном або введіть адресу в браузері на ПК у тій самій мережі.

<!-- shot: sharing-web-server | Web Sharing Server window: QR code, the console IP address, "Press B to Stop Server" -->

### Що вміє сторінка {#web-page}

Те, що сторінка **Kefir Hub Files** показує спочатку, залежить від того, чим ви ділитеся:

- Лише карта пам'яті microSD: сторінка відкривається на карті.
- Одна змонтована папка (див. [Поділитися однією папкою](#mount)): сторінка відкривається на цій папці.
- Кілька джерел: сторінка подає їх списком, і ви вибираєте одне. Джерела — це змонтовані папки, USB-накопичувачі, телефон, збереження (див. нижче) та **sd**, карта пам'яті microSD.

Мережеві розташування на сторінці не показані.

<!-- shot: sharing-web-files | Browser: Kefir Hub Files page in list view, folder crumbs, toolbar with Add to Upload, Select All, Download Selected, Delete Selected, Queue -->

- Клацніть папку, щоб відкрити її. Шлях угорі веде назад.
- Клацніть файл, щоб завантажити його. Зображення відкриваються в браузері.
- Позначте файли й папки або натисніть **Select All**. Потім:
    - **Download Selected** додає їх у чергу й завантажує по одному. Папка завантажується файл за
      файлом; браузер може спитати, чи дозволити кілька завантажень.
    - **Delete Selected** видаляє їх після підтвердження.
- **×** біля елемента видаляє його після підтвердження.
- **Grid View** / **List View** перемикає вигляд.
- **Add to Upload** вибирає файли з ПК; **Queue** → **Start transfers** завантажує їх у відкриту папку.
  Файли ігор натомість встановлюються, якщо не зняти позначку **Install directly** (див.
  [Встановлення з браузера](install/network.md#browser)).
- **Screenshots** відкриває сторінку альбому.

!!! tip
    Для дуже великого файлу клацніть його назву замість **Download Selected**. **Download Selected** тримає
    весь файл у пам'яті браузера, доки він не завантажиться повністю.

Сторінка лише англійською.

### Збереження ігор на сторінці

Увімкніть [[Saves in web server]] у [[Settings]] → [[PC access]] → [[Web server]]. Типово це вимкнено й доступно лише на Switch 1. Перезапускати сервер не потрібно: оновіть сторінку.

Тоді у списку джерел є `Saves`. Усередині нього папка для кожної гри, потім папка для кожного типу збереження, потім файли. Ви можете завантажувати, вивантажувати, замінювати та видаляти файли всередині збереження. Кожна зміна одразу зберігається на консолі. Ви не можете змінювати папки ігор і типів.

Спочатку зробіть резервну копію збереження (див. [Збереження](saves.md)).

### Знімки екрана й відео {#album}

Натисніть **Screenshots** на сторінці. Сторінка **Kefir Hub Album** показує альбом консолі: `/Nintendo/Album` на
карті пам'яті microSD або альбом emuMMC, з якого ви завантажилися.

- **All Screenshots** подає кожне зображення й відео з назвою гри, ID гри, датою та розміром.
- **Browse by Date** показує папки альбому за роком, місяцем і днем.
- Клацніть зображення, щоб відкрити його в повному розмірі та зберегти з браузера. Відео відтворюються на сторінці.
- **Delete** під елементом або **Select All** і **Delete Selected** видаляють їх із консолі.
- **File Browser** повертає до сторінки файлів.

<!-- shot: sharing-web-album | Browser: Kefir Hub Album, All Screenshots tab, grid of screenshots with game names -->

### Зупинити вебсервер {#web-stop}

Натисніть **B** у вікні [[Web Sharing Server]]. Натисніть **R3**, щоб згорнути вікно до значка й далі користуватися
Kefir Hub, поки сервер працює; натисніть **R3** ще раз, щоб повернути його.

Сервер також зупиняється сам, коли консоль втрачає мережу або отримує нову IP-адресу
([[Web server stopped: the console went offline]], [[Web server stopped: the console's IP address changed]]).

## Підключення через FTP {#ftp}

FTP-сервер працює у фоні, поки відкрито Kefir Hub.

**Де:** [[Tools]] → [[Settings]] → [[PC access]] → [[FTP]]

1. Увімкніть [[FTP]]. Він лишається ввімкненим і запускається разом із Kefir Hub, доки ви його не вимкнете.
2. Запам'ятайте IP-адресу консолі вгорі екрана.
3. У FTP-програмі підключіться до цієї адреси на порт `5000`. З типовими налаштуваннями підходить будь-яке ім'я
   користувача і пароль, навіть порожні.

<!-- shot: sharing-ftp-settings | Settings, PC access, FTP folder: FTP, Anonymous, Username, Password, Port, Show Saves, Show NAND and contents -->

На верхньому рівні сервера видно:

- `sdmc`: карта пам'яті;
- `install`: файли ігор, скопійовані сюди, встановлюються (див. [Встановлення через FTP](install/network.md#ftp));
- змонтовану папку, якщо ви її змонтували (див. [Поділитися однією папкою](#mount));
- системне сховище та збереження, лише якщо ви ввімкнете їх у налаштуваннях нижче.

!!! warning
    Файл гри (`.nsp`, `.nsz`, `.xci`, `.xcz`) або `.nro`, скопійований на верхній рівень сервера, встановлюється, а не
    зберігається. Щоб зберігати такий файл на карті пам'яті, скопіюйте його в папку.

<!-- draft v0.14.972
- FTP upload over an existing file: the new file is first written next to the old one as `<name>.hubtmp`; when the whole file is on the card, it takes the place of the old one. If the upload is cut (Wi-Fi lost, upload cancelled, Kefir Hub closed), the old file stays as it was. An empty `<name>.hubtmp` stays next to it: it tells Kefir Hub that the last upload of this file was cut. It goes away with the next complete upload; you can also delete it
- the microSD card needs free space for the old and the new file at the same time; if there is not enough, the upload fails and the old file stays
- after a cut upload over an existing file, send the whole file again: choose Overwrite in the FTP program, not Resume or Continue. Kefir Hub refuses to continue such an upload (error 550, "the last upload was cut and the old file is still here, send the whole file again"), because the card has the old file, not the start of the new one. This also works after a restart
- a cut upload of a new file can be continued, as before. Kefir Hub refuses to continue from a position that is not the end of the file
- without this protection: the `install` folder and the folder of [[Show Saves]]
- if the console loses power during an upload, `<name>.hubtmp` can have a part of the new file; the next complete upload replaces it. `<name>.hubbak` is the old file: if the file itself is missing after a power loss, give `<name>.hubbak` its name back
-->

### Налаштування FTP {#ftp-settings}

**Де:** [[Tools]] → [[Settings]] → [[PC access]] → [[FTP]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Anonymous (no login)]] | Дозволяє будь-кому підключатися з будь-яким іменем користувача та паролем. | Увімкнено |
| [[Username]] | Ім'я користувача, яке має використати FTP-програма, коли [[Anonymous (no login)]] вимкнено. | Не задано |
| [[Password]] | Пароль для цього імені користувача. | Не задано |
| [[Port]] | Порт, який прослуховує сервер, 1–65535. | `5000` |
| [[Show Saves]] | Додає папку `saves` зі збереженнями ігор. Лише для Switch 1. | Вимкнено |
| [[Show NAND and contents]] | Додає системне сховище: `bis_user`, `bis_system`, `content_user`, `content_system` і `content_sdcard`. | Вимкнено |

Щоб вимагати вхід, задайте [[Username]] і [[Password]], а потім вимкніть [[Anonymous (no login)]]. Якщо обидва поля порожні,
сервер усе одно пускає будь-кого, тож ви не заблокуєте собі доступ. Кожна зміна перезапускає сервер, що працює; підключіть
FTP-програму знову.

!!! warning
    Ви можете записувати дані в папки параметра [[Show NAND and contents]]. Помилкова зміна там може пошкодити консоль. Вмикайте цей параметр лише тоді, коли розумієте, що робите.

<!-- draft v0.14.873: new switch [[NAND backup (read-only)]], off by default, in two places:
- [[Settings]] → [[PC access]] → [[FTP]]: adds the folder `bis` with one file for each partition of the internal memory
- [[Settings]] → [[PC access]] → [[MTP]]: adds the drive `NAND backup` with the same files
- a full backup is three files: BootPartition1Root.bin, BootPartition2Root.bin, UserDataRoot.bin (as large as the whole memory, 32 or 64 GB; 256 GB on Switch 2); the other files are parts of it
- the files can only be read: the console refuses a write, a delete and a rename, although Windows shows the drive as writable
- a partition that the system has locked is not in the list
- with emuMMC these are the partitions of the system that runs now, not of the sysMMC
- warning for the page: the files hold the identity of the console (PRODINFO) and the accounts; do not give them to anybody; with FTP and [[Anonymous (no login)]] on, everyone in the network can read them, so turn the switch off after the backup
-->

У папці `saves` є папка для кожної гри, далі папка для кожного типу збереження, а тоді файли. Ви можете читати, завантажувати, замінювати, перейменовувати та видаляти файли всередині збереження, і кожна зміна зберігається одразу. Ви не можете змінювати папки ігор і типів. Файл, який завеликий для збереження, не записується, і консоль показує [[A save file was not written]]. Спочатку зробіть резервну копію збереження (див. [Збереження](saves.md)).

## Підключення через MTP {#mtp}

З USB-кабелем консоль з'являється на ПК як телефон чи фотоапарат. Файли копіюються у файловому менеджері ПК.

### Запустити MTP {#mtp-start}

На Nintendo Switch 2 ПК називає консоль по MTP «Nintendo Switch 2» (на Nintendo Switch залишається «Nintendo Switch»). Телефон на кабелі USB-C, який лише дає живлення, Hub не вважає комп'ютером: MTP для нього не запускається, і консоль показує [[A USB device gives power to the console but shows no files. If it is a phone, unlock it and choose "File transfer" in its USB notification.]]. Відома проблема: через кабель C-to-C консоль іноді зовсім не бачить телефон; причина поки невідома.

- **Портативний режим:** підключіть консоль до ПК USB-кабелем. Приблизно за дві секунди MTP запуститься, і консоль
  покаже [[Computer connected — MTP started]]. Від'єднайте кабель, щоб зупинити його.
- **Вручну:** відкрийте [[Tools]], натисніть **+** і виберіть [[Mount MTP]]. З'явиться [[MTP started]], а пункт
  зміниться на [[MTP: Active]]. Виберіть його ще раз, щоб зупинити ([[MTP stopped]]). Спершу підключіть кабель;
  без нього ви побачите [[Failed to start MTP]].
- **Завжди ввімкнено:** увімкніть [[Tools]] → [[Settings]] → [[PC access]] → [[MTP]] → [[MTP]].

MTP і [[USB storage]] (USB-накопичувачі, підключені до консолі) використовують один USB-порт. Увімкнення MTP вимикає
USB-накопичувачі, і консоль показує [[USB storage turned off to free the USB port]].

<!-- shot: sharing-mtp-pc | Windows File Explorer showing the console with the drives microSD card and Games -->

### Диски, які бачить ПК {#mtp-drives}

| Диск | Що містить | Видно типово |
|---|---|---|
| `microSD card` | Уся карта пам'яті, читання й запис. | Так |
| `Install (NSP, XCI, NSZ, XCZ)` | Скопійовані сюди файли ігор встановлюються. Див. [Встановлення через MTP](install/mtp.md). Прихований, коли [[Install folders in Games]] увімкнено. | Так |
| `Saves` | Збереження ігор у розпакованому вигляді, читання й запис. | Так |
| `NAND Saves (USER:/save)` | Сирі файли збережень ігор у системній пам'яті, читання й запис. | Ні |
| `NAND System Saves (SYSTEM:/save)` | Сирі файли збережень системи, читання й запис. | Ні |
| `Games` | Встановлені ігри, оновлення й DLC як файли NSP (на Switch 2 — `.nup`). Копіювання на ПК створює дамп. Видалення гри прибирає її з консолі. З увімкненим [[Install folders in Games]] файл гри, скопійований у [[Install to SD]] чи [[Install to NAND]], встановлюється туди, див. [Встановлення через MTP](install/mtp.md). | Так |
| `Contents (microSD card)` | Сирі папки `.nca` встановленого вмісту на карті пам'яті, читання й запис. Видно, коли [[Show contents folders]] увімкнено. | Ні |
| `Contents (NAND user)` | Сирі папки `.nca` встановленого вмісту в NAND користувача, читання й запис. Видно, коли [[Show contents folders]] увімкнено. | Ні |
| `Contents (NAND system)` | Сирі папки `.nca` встановленого вмісту в системній NAND, читання й запис. Видно, коли [[Show contents folders]] увімкнено. | Ні |
| Додана вами папка | Ця папка карти пам'яті як окремий диск. | — |
| Змонтована папка | Папка, змонтована з Файлового менеджера (див. [Поділитися однією папкою](#mount)). | — |

Диск `Saves` доступний для запису. Усередині папки збереження (гра → користувач чи Device/BCAT/Cache → файли) ПК може копіювати файли, перезаписувати, перейменовувати, видаляти й створювати папки; кожна зміна одразу зберігається на консолі. Папки гри й типу збереження змінити не можна, а файл не можна перенести в інше збереження. Збереження, яке Hub не може відкрити для запису (імовірно: гра працює), відкривається лише для читання, і зміни в ньому на ПК не вдаються; спершу закрийте гру. Якщо зберегти скопійований файл на консолі не вдалося, ПК однаково покаже копіювання завершеним, а консоль покаже [[MTP: a save file was not written]]. Спершу зробіть резервну копію збереження (див. [Збереження](saves.md)).

!!! warning
    Два диски NAND дають прямий запис у збереження в системній пам'яті, а диски `Contents` — у сирі папки `.nca`. Неправильний файл, скопійований туди, може
    зіпсувати збереження гри, систему або консоль. Спершу зробіть резервну копію збережень (див. [Збереження](saves.md)) і не
    вмикайте ці диски без потреби.

### Сховища MTP {#mtp-storages}

**Де:** [[Tools]] → [[Settings]] → [[PC access]] → [[MTP]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Show microSD card]] | Показує диск карти пам'яті. | Увімкнено |
| [[Show Install folder]] | Показує диск для встановлення. | Увімкнено |
| [[Install folders in Games]] | Переносить [[Install to SD]] і [[Install to NAND]] на диск `Games` і ховає диск для встановлення. | Вимкнено |
| [[Show Games]] | Показує диск зі встановленими іграми. | Увімкнено |
| [[Dump format]] | Як диск ігор показує ігри, див. нижче. | [[Both]] |
| [[Show Saves]] | Показує диск із розпакованими збереженнями. | Увімкнено |
| [[Show NAND Saves (USER:/save)]] | Показує диск із сирими збереженнями ігор. Є й на Switch 2. | Вимкнено |
| [[Show NAND System Saves (SYSTEM:/save)]] | Показує диск із сирими збереженнями системи. Є й на Switch 2. | Вимкнено |
| [[Show contents folders]] | Показує диски `Contents (microSD card)`, `Contents (NAND user)` і `Contents (NAND system)`. | Вимкнено |
| [[microSD card name]] | Ваша назва для диска карти пам'яті. | `microSD card` |
| [[Install folder name]] | Ваша назва для диска для встановлення. | `Install (NSP, XCI, NSZ, XCZ)` |
| *кожна додана папка* | Виберіть її й натисніть [[Remove]] у діалозі [[Remove this folder from MTP?]], щоб прибрати. | |
| [[Add folder]] | Виберіть папку на карті пам'яті; вона стане окремим диском. | |

Зміна перезапускає MTP-з'єднання, що працює. Якщо всі диски вимкнено, MTP не запускається, і ви бачите
[[No MTP storages enabled]].

Значення [[Dump format]]:

| Значення | Що показує диск ігор |
|---|---|
| [[Compatible dump]] | Один NSP на гру: базова гра, оновлення й DLC разом. |
| [[Separate files]] | Папку на кожну гру, де базова гра, оновлення й кожне DLC — окремі файли NSP. |
| [[Both]] | Три папки: `Merged` (як [[Compatible dump]]), `Separate` (як [[Separate files]]) і `Forwarders` (форвардери HOME Menu). |

У режимах [[Separate files]] і [[Both]] у папці кожної гри є ще папка `Моди` (англійською `Mods`).
Це папка гри `/atmosphere/contents/<Title ID>/` на карті пам'яті (моди й чіти): копіюйте в неї моди й з неї, перейменовуйте
чи видаляйте, як на диску карти пам'яті. Файли NSP поруч лишаються лише для читання.

За вибору [[Compatible dump]] або [[Both]] папка `Merged` (а за [[Compatible dump]] — корінь диска) також містить папку [[Mods]]. У ній є по одній папці для кожної встановленої гри, яка має папку `/atmosphere/contents/<Title ID>/` на карті пам'яті, з назвою `<name> [Title ID]`. Усередині лежать файли цієї папки: `romfs`, `exefs`, `cheats` тощо. Копіюйте, перейменовуйте або видаляйте їх так само, як у папці `Mods` гри в режимі `Separate`. Скопіюйте всю папку `Merged` на ПК, щоб отримати об'єднані дампи та їхні моди. Скопіюйте її назад на диск `Install (NSP, XCI, NSZ, XCZ)`: ігри встановляться, а моди й чіти повернуться до `/atmosphere/contents/<Title ID>/`. Див. [Встановлення через MTP](install/mtp.md#install).

Гра на ігровій картці в слоті відображається на диску ігор так само, як установлена гра: на Nintendo Switch — у `Merged` і `Separate` (NSP), а на Nintendo Switch 2 — як `.nup`. Якщо картку вставити або вийняти під час роботи MTP, відкрийте або оновіть диск на ПК, щоб побачити зміну. На Nintendo Switch 2 у корені диска міститься по одному файлу `<game>.nup` на гру (базова гра, оновлення та DLC) і папка [[Mods]]; папок `Separate` і `Forwarders` та параметра [[Dump format]] немає. На Nintendo Switch 2 гра з'являється після підготовки. Індикатор у кутку [[Preparing games for MTP (NUP)]] готує гру на ігровій картці (зокрема картку, вставлену під час роботи MTP) і гру, з якої запущено Kefir Hub. Починаючи з v0.14.780, цей індикатор не готує інші цифрові ігри: система надає їхні файли лише з ліцензією гри, і Kefir Hub запитує ліцензію лише під час копіювання гри. Зробіть дамп такої гри один раз як [[NUP]] у [[Games]]; після цього вона буде на диску. Після оновлення гри зробіть дамп знову. Система може відмовити в ліцензії й для дампа; тоді запустіть Kefir Hub із цієї гри, і індикатор підготує її. Починаючи з v0.14.780, гра, у якій система відмовила, не перевіряється повторно під час кожного запуску.

<!-- draft v0.14.899
- On Nintendo Switch 1 the [[Games]] tile is now [[Games and Saves]]: dump the game as [[NUP]] from its [[Installed Games]] tab
-->

Диск `Games` доступний для запису. Видаліть NSP гри в корені диска чи в `Merged`, форвардер у `Forwarders` або папку гри в `Separate`: Hub видаляє гру з консолі, як «Видалити» в меню «Ігри», а збереження залишаються. Видаліть окремий NSP у папці гри в `Separate`: Hub видаляє лише цей компонент (базу, оновлення чи DLC), решта гри та збереження залишаються.

Коли завершується копіювання на диск `microSD card` (вікно [[Copying via MTP]] закривається), Hub перевіряє те, що надійшло; інші диски (`Install`, `Saves`, `Games`) не перевіряються. Якщо скопійовано один архів (zip, rar, 7z, tar, gz, xz, bz2), Hub запитує [[Extract the archive copied over MTP?]]. Натискання **A** на [[Extract]] відкриває варіанти файлового браузера: [[Show contents]] (перелічує файли в архіві), [[Replace existing files]] (вимкнено: наявні файли зберігаються), [[Extract here]] (у папку архіву), витягнення в папку з назвою архіву, [[Extract to root]] і [[Extract to...]] (відкривається файловий браузер; виберіть папку й підтвердьте [[Extract to this folder?]]). Якщо скопійовано кілька архівів, відкривається список [[Archives copied over MTP]], де натискання **A** на архіві відкриває ті самі варіанти для нього; багатотомний архів (`name.part1.rar`, `name.7z.001`) вважається одним елементом. Пакунок microSD (файл `*.kefir-sd.tar` або `*.kefir-sd.zip`, за бажанням із `.kefir/rules`) встановлюється одразу з вікном прогресу та за тими самими правилами, що й шлях DBI USB: `Nintendo`, `emuMMC` і завантажувач ніколи не перезаписуються, а наявні збереження зберігаються. Після встановлення Hub запитує [[Delete the installed file?]] ([[Keep]] / [[Delete]], **B** залишає файл). Збережений пакунок записується у `/config/kefir/inbox_kept.txt` (ім'я та розмір) і повторно під час запуску не встановлюється, тоді як новий файл із тим самим іменем та іншим розміром встановлюється. Пакунок, під час встановлення якого сталася помилка, залишається на місці й показується помилка. Під час запуску Hub запитує [[Install the microSD bundles from /_install/?]], якщо в цій папці є пакунки (у порядку назв).

<!-- shot: sharing-mtp-storages | Settings, PC access, MTP folder: MTP, the Show toggles, Dump format = Both -->

## Поділитися однією папкою {#mount}

Можна поділитися окремою папкою карти пам'яті. Тоді вона з'являється як додатковий диск через MTP, як додаткова
папка на верхньому рівні FTP-сервера і як початкова сторінка вебсервера.

**Де:** [[Tools]] → [[File Browser]] → **+** → [[Mount]]

1. У Файловому менеджері виділіть папку (або виберіть кілька кнопкою **X**). Якщо нічого не виділено,
   використовується відкрита папка.
2. Натисніть **+** і виберіть [[Mount]].
3. Список [[Mount over...]] називає папку й пропонує:
    - **MTP**: папка з'являється на ПК як окремий диск.
    - **FTP**: вмикає FTP-сервер, якщо він вимкнений. Папка з'являється на верхньому рівні сервера. Консоль
      показує FTP-адресу, наприклад `ftp://192.168.1.5:5000 (games)`.
    - **HTTP**: запускає вебсервер. Його сторінка відкривається на цій папці.

   Спосіб, який уже ділиться папкою, показує її назву, наприклад **MTP: games**.

<!-- shot: sharing-mount-popup | File Browser, Mount over... list with MTP, FTP, HTTP for the folder "games" -->

Змонтована папка одна для всіх трьох способів: змонтована через один, вона з'являється й в інших. Щоб припинити,
натисніть **+** у Файловому менеджері й виберіть [[Unmount]]. Монтування також скидається, коли Kefir Hub
закривається.

Через MTP можна змонтувати також вміст гри або ZIP-архів, відкритий у Файловому менеджері. FTP і вебсервер можуть
ділитися лише папками карти пам'яті ([[Only microSD folders can be shared over FTP]]).

!!! warning
    Монтування не ховає решту карти. Вебсторінка й FTP-сервер і далі мають доступ до всіх папок на карті пам'яті.

У Файловому менеджері також є [[Advanced]] → [[StartWebServer]]: запускає вебсервер на відкритій папці.

## Надсилання homebrew через nxlink {#nxlink}

Для розробників homebrew: програма `nxlink` з devkitPro надсилає `.nro` з ПК на консоль і запускає його.

**Де:** [[Tools]] → [[Settings]] → [[PC access]] → [[Nxlink]] (типово ввімкнено)

1. Тримайте Kefir Hub відкритим на консолі.
2. На ПК запустіть `nxlink` із файлом `.nro`. Якщо програма не знаходить консоль, додайте `-a` і IP-адресу консолі.
3. Консоль покаже [[Nxlink Connected]], [[Nxlink Upload]] і [[Nxlink Finished]]. Файл зберігається в `/switch/` і
   запускається.

Так будь-хто у вашій мережі може надіслати й запустити програму. Вимкніть [[Nxlink]], якщо ним не користуєтеся.

## Проблеми {#problems}

**Пункт [[Web Server]] сірий.** Консоль не підключено до мережі. Натисніть його все одно: Kefir Hub повідомить
[[The console has no internet connection.]] і запропонує підключитися.

**Браузер не відкриває адресу.** Деякі телефони й ПК не знаходять адрес `.local`. Введіть замість неї
IP-адресу з верхньої частини екрана консолі, з портом, якщо він був в адресі.

**Сторінка не відкривається взагалі.** ПК чи телефон в іншій мережі або в гостьовій Wi-Fi, яка ізолює пристрої.
Підключіть обидва до однієї домашньої мережі. Якщо Kefir Hub показав
[[Web listener started, but its local self-test failed; check the log or use Title Mode]], запустіть Kefir Hub у
режимі Title Mode і спробуйте ще раз.

**Сторінка перестала працювати.** Сервер зупинився, бо консоль заснула, втратила Wi-Fi або отримала нову IP-адресу.
Запустіть [[Web Server]] знову й використайте нову адресу.

**FTP-програма не підключається.** Перевірте, що [[FTP]] увімкнено, ви використовуєте поточну IP-адресу консолі й
порт із [[Settings]] → [[PC access]] → [[FTP]] (типово `5000`), а обидва пристрої в одній мережі. Якщо попередня homebrew-програма залишила буфери сокетів консолі зайнятими, порт FTP залишається закритим, поки Hub повторює спроби. Журнал мережі записує перший збій у кожному перериванні.

**FTP відхиляє вхід.** [[Anonymous (no login)]] вимкнено. Використайте [[Username]] і [[Password]] з
[[Settings]] → [[PC access]] → [[FTP]] або увімкніть [[Anonymous (no login)]].

**ПК не бачить консоль через MTP.** MTP запускається сам лише в портативному режимі. Запустіть його через
[[Mount MTP]] після підключення кабелю. Використовуйте кабель, що передає дані, а не лише живлення.

**[[No MTP storages enabled]]** Увімкніть хоча б один диск у [[Settings]] → [[PC access]] → [[MTP]].

**Після запуску MTP зник USB-накопичувач.** MTP і USB-накопичувачі ділять порт. Вимкніть MTP, щоб знову
користуватися накопичувачем.

**FTP-програму від'єднало.** Зміна налаштувань [[FTP]] або монтування папки через FTP перезапускає сервер. Підключіться
знову.

Кожне веб-вікно Hub (Web Sharing Server, Console Transfer, введення з телефона чи ПК, ключ API SteamGridDB) показує IP-адресу, яку відкриває QR-код. Під нею малий рядок [[Or open:]] показує імʼя `kefir.local`, наприклад `kefir.local/input`. IP-адреса працює завжди. Якщо веб-сервер доступний за IP-адресою, але `kefir.local` відсутній, використайте IP-адресу, яку показує Hub; імʼя може відновитися, коли буфери сокетів стануть доступними. Імʼя працює на ПК або iPhone, а на багатьох телефонах Android не розпізнається.
