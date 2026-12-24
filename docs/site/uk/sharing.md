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
2. Відкрийте [[Tools]], натисніть **+** і виберіть [[Web Server]]. У режимі Applet Mode в панелі, що відкриється
   спершу, виберіть [[Start anyway]] (див. [Встановлення з браузера](install/network.md#browser)).
3. Вікно [[Web Sharing Server]] покаже IP-адресу консолі (наприклад `http://192.168.50.69`, а також порт, якщо 80 зайнятий) та адресу, яку відкриває QR-код.
4. Відскануйте QR-код телефоном або введіть адресу в браузері на ПК у тій самій мережі.

<!-- shot: sharing-web-server | Web Sharing Server window: QR code, the console IP address, "Press B to Stop Server" -->

Якщо адреса не відкривається, використайте IP-адресу, яку видно вгорі екрана консолі, наприклад
`http://192.168.1.5` (додайте `:8080` або той порт, що був в адресі).

### Що вміє сторінка {#web-page}

Сторінка **Kefir Hub Files** відкривається на карті пам'яті. Якщо змонтовано одну папку (див.
[Поділитися однією папкою](#mount)), вона відкривається на цій папці. Якщо підключено USB-накопичувачі або
змонтовано кілька папок, сторінка спершу показує список цих джерел і **sd** (карту пам'яті).

<!-- shot: sharing-web-files | Browser: Kefir Hub Files page in list view, folder crumbs, toolbar with Add to Upload, Select All, Download Selected, Delete Selected, Queue -->

- Клацніть папку, щоб відкрити її. Шлях угорі веде назад.
- Клацніть файл, щоб завантажити його. Зображення відкриваються в браузері.
- Позначте файли й папки або натисніть **Select All**. Потім:
    - **Download Selected** додає їх у чергу й завантажує по одному. Папка завантажується файл за файлом;
      браузер може спитати, чи дозволити кілька завантажень.
    - **Delete Selected** видаляє їх після підтвердження.
- **×** біля елемента видаляє його після підтвердження.
- **Grid View** / **List View** перемикає вигляд.
- **Add to Upload** вибирає файли на ПК; **Queue** → **Start transfers** завантажує їх у відкриту папку.
  Файли ігор натомість встановлюються, якщо не зняти позначку **Install directly** (див.
  [Встановлення з браузера](install/network.md#browser)).
- **Screenshots** відкриває сторінку альбому.

!!! tip
    Дуже великий файл завантажуйте, клацнувши його назву, а не через **Download Selected**. **Download Selected**
    тримає весь файл у пам'яті браузера, доки він не завантажиться повністю.

Сторінка лише англійською.

<!-- draft (v0.14.485): Saves section on the web page (Switch 1)
- new option [[Saves in web server]] in [[Settings]] → [[Network]], default Off
- On: the start page lists a source `Saves` (Game saves) next to `sd`; inside it game → save type → files, as on the MTP `Saves` drive
- inside a save: download, upload, replace and delete files and folders; each change is saved on the console at once; the game and save-type folders cannot be changed
- the option takes effect on the next page load, no restart
- with the option on (and no shared folder), the page opens on the source list instead of the microSD card
- back up the save first (see [Saves](saves.md))
-->

### Знімки екрана й відео {#album}

Натисніть **Screenshots** на сторінці. Сторінка **Kefir Hub Album** показує альбом консолі: `/Nintendo/Album` на
карті пам'яті або альбом emuMMC, з якого ви завантажилися.

- **All Screenshots** показує всі знімки й відео з назвою гри, ID гри, датою й розміром.
- **Browse by Date** показує папки альбому за роком, місяцем і днем.
- Клацніть знімок, щоб відкрити його в повному розмірі й зберегти з браузера. Відео відтворюються на сторінці.
- **Delete** під елементом або **Select All** і **Delete Selected** видаляють їх із консолі.
- **File Browser** повертає до сторінки файлів.

<!-- shot: sharing-web-album | Browser: Kefir Hub Album, All Screenshots tab, grid of screenshots with game names -->

### Зупинити вебсервер {#web-stop}

Натисніть **B** у вікні [[Web Sharing Server]]. **R3** згортає вікно до значка, і ви можете далі користуватися
Kefir Hub, поки сервер працює; ще раз **R3** повертає вікно.

Сервер також зупиняється сам, коли консоль втрачає мережу або отримує нову IP-адресу
([[Web server stopped: the console went offline]], [[Web server stopped: the console's IP address changed]]).

## Підключення через FTP {#ftp}

FTP-сервер працює у фоні, поки відкрито Kefir Hub.

**Де:** [[Tools]] → [[Settings]] → [[Network]] → [[FTP]]

1. Увімкніть [[FTP]]. Він лишається ввімкненим і запускається разом із Kefir Hub, доки ви його не вимкнете.
2. Запам'ятайте IP-адресу консолі вгорі екрана.
3. У FTP-програмі підключіться до цієї адреси на порт `5000`. З типовими налаштуваннями підходить будь-яке ім'я
   користувача й пароль, навіть порожні.

<!-- shot: sharing-ftp-settings | Settings, Network: FTP on, FTP settings, MTP, MTP storages, Nxlink -->

На верхньому рівні сервера видно:

- карту пам'яті;
- `install`: файли ігор, скопійовані сюди, встановлюються (див. [Встановлення через FTP](install/network.md#ftp));
- змонтовану папку, якщо ви її змонтували (див. [Поділитися однією папкою](#mount)).

<!-- TODO(verify): exact names the FTP program shows at the top level (sdmc / sdmc: / install). -->

Системна пам'ять (NAND) через FTP не видна.

!!! warning
    Файл гри (`.nsp`, `.nsz`, `.xci`, `.xcz`) або `.nro`, скопійований на верхній рівень сервера, встановлюється, а
    не зберігається. Щоб зберегти такий файл на карті пам'яті, скопіюйте його в папку.

### Налаштування FTP {#ftp-settings}

**Де:** [[Tools]] → [[Settings]] → [[Network]] → [[FTP settings]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Anonymous (no login)]] | Пускає будь-кого з будь-яким іменем і паролем. | Увімкнено |
| [[Username]] | Ім'я користувача для FTP-програми, коли [[Anonymous (no login)]] вимкнено. | Не задано |
| [[Password]] | Пароль до цього імені. | Не задано |
| [[Port]] | Порт сервера, 1–65535. | `5000` |

Щоб вимагати вхід, задайте [[Username]] і [[Password]], а потім вимкніть [[Anonymous (no login)]]. Якщо обидва поля
порожні, сервер усе одно пускає будь-кого, тож ви не заблокуєте собі доступ. Кожна зміна перезапускає сервер, що
працює; підключіть FTP-програму знову.

<!-- draft (Fire 1.1.2 port): NAND and contents over FTP (Switch 1 and Switch 2)
- new option [[Show NAND and contents]] on the [[FTP settings]] page, default Off
- On: the FTP root also lists `bis_user` and `bis_system` (the NAND partitions USER and SYSTEM) and `content_user`, `content_system`, `content_sdcard` (the installed contents folders)
- read and write; changing files there can break the console
- changing the option restarts a running FTP server; connect the FTP program again
- the other NAND partitions (calibration, safe mode) are not shown
-->

<!-- draft (v0.14.485): saves folder over FTP (Switch 1)
- new option [[Show Saves]] on the [[FTP settings]] page, default Off
- On: the FTP root lists a folder `saves` next to `sdmc`; inside it one folder per game, then one folder per save type (same names as the MTP `Saves` drive), then the save files
- inside a save: read, upload, replace, rename and delete files and folders; each change is saved on the console at once; the game and save-type folders cannot be changed
- a rename or move works only inside one save
- changing the option restarts a running FTP server; connect the FTP program again
- the game list is read again each time the `saves` folder itself is opened
- a save file larger than the save's journal fails while it is written (same limit as MTP)
- when a save file cannot be written, the console shows [[A save file was not written]]
- back up the save first (see [Saves](saves.md))
-->

## Підключення через MTP {#mtp}

З USB-кабелем консоль з'являється на ПК як телефон чи фотоапарат. Файли копіюються у файловому менеджері ПК.

### Запустити MTP {#mtp-start}

<!-- draft
- since v0.14.545 the PC names a Switch 2 "Nintendo Switch 2" over MTP (a Switch 1 stays "Nintendo Switch")
- (v0.14.726) телефон на кабелі USB-C, який лише дає живлення, Hub більше не вважає комп'ютером: MTP для нього не запускається, а Hub каже [[A USB device gives power to the console but shows no files. If it is a phone, unlock it and choose "File transfer" in its USB notification.]]
- відома проблема: через кабель C-to-C консоль іноді зовсім не бачить телефон; причина поки невідома
-->

- **Портативний режим:** підключіть консоль до ПК USB-кабелем. Приблизно за дві секунди MTP запуститься, і консоль
  покаже [[Computer connected — MTP started]]. Від'єднайте кабель, щоб зупинити його.
- **Вручну:** відкрийте [[Tools]], натисніть **+** і виберіть [[Mount MTP]]. З'явиться [[MTP started]], а пункт
  зміниться на [[MTP: Active]]. Виберіть його ще раз, щоб зупинити ([[MTP stopped]]). Спершу підключіть кабель;
  без нього ви побачите [[Failed to start MTP]].
- **Завжди ввімкнено:** увімкніть [[Tools]] → [[Settings]] → [[Network]] → [[MTP]].

MTP і [[USB storage]] (USB-накопичувачі, підключені до консолі) використовують один USB-порт. Увімкнення MTP вимикає
USB-накопичувачі, і консоль показує [[USB storage turned off to free the USB port]].

<!-- shot: sharing-mtp-pc | Windows File Explorer showing the console with the drives microSD card and Games -->

### Диски, які бачить ПК {#mtp-drives}

| Диск | Що містить | Видно типово |
|---|---|---|
| `microSD card` | Уся карта пам'яті, читання й запис. | Так |
| `Install (NSP, XCI, NSZ, XCZ)` | Скопійовані сюди файли ігор встановлюються. Див. [Встановлення через MTP](install/mtp.md). Прихований, коли [[Install folders in Games]] увімкнено. | Так |
| `Saves` | Збереження ігор у розпакованому вигляді, читання й запис. | Ні |
| `NAND Saves (USER:/save)` | Сирі файли збережень ігор у системній пам'яті, читання й запис. | Ні |
| `NAND System Saves (SYSTEM:/save)` | Сирі файли збережень системи, читання й запис. | Ні |
| `Games` | Встановлені ігри, оновлення й DLC як файли NSP. Копіювання на ПК створює дамп. Видалення гри прибирає її з консолі. З увімкненим [[Install folders in Games]] файл гри, скопійований у [[Install to SD]] чи [[Install to NAND]], встановлюється туди, див. [Встановлення через MTP](install/mtp.md). | Так |
| Додана вами папка | Ця папка карти пам'яті як окремий диск. | — |
| Змонтована папка | Папка, змонтована з Файлового менеджера (див. [Поділитися однією папкою](#mount)). | — |

<!-- draft (v0.14.393): диск Saves доступний для запису
- Диск `Saves` (був лише для читання); перемикач [[Show saves]] (був "Show Saves (read-only)").
- Усередині папки сейву (гра → користувач чи Device/BCAT/Cache → файли) ПК може копіювати файли, перезаписувати, перейменовувати, видаляти й створювати папки. Кожна зміна одразу зберігається на консолі.
- Папки гри й типу сейву змінити не можна. Файл не можна перенести в інший сейв.
- Сейв, який Hub не може відкрити для запису (імовірно: гра працює), відкривається лише для читання, і зміни в ньому на ПК не вдаються. Спершу закрийте гру. (switch: pending)
- Якщо зберегти скопійований файл на консолі не вдалося, ПК однаково покаже копіювання завершеним; консоль покаже [[MTP: a save file was not written]].
- Спершу зробіть бекап сейву (див. Збереження).
-->

!!! warning
    Два диски NAND дають прямий запис у збереження в системній пам'яті. Неправильний файл, скопійований туди, може
    зіпсувати збереження гри або систему. Спершу зробіть резервну копію збережень (див. [Збереження](saves.md)) і не
    вмикайте ці диски без потреби.

### Сховища MTP {#mtp-storages}

**Де:** [[Tools]] → [[Settings]] → [[Network]] → [[MTP storages]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Show microSD card]] | Показує диск карти пам'яті. | Увімкнено |
| [[Show Install folder]] | Показує диск для встановлення. | Увімкнено |
| [[Install folders in Games]] | Переносить [[Install to SD]] і [[Install to NAND]] на диск `Games` і ховає диск для встановлення. | Вимкнено |
| [[Show saves]] | Показує диск із розпакованими збереженнями. | Увімкнено |
| [[Show NAND Saves (USER:/save)]] | Показує диск із сирими збереженнями ігор. | Вимкнено |
| [[Show NAND System Saves (SYSTEM:/save)]] | Показує диск із сирими збереженнями системи. | Вимкнено |
| [[Show Games]] | Показує диск зі встановленими іграми. | Увімкнено |
| [[Dump format]] | Як диск ігор показує ігри, див. нижче. | [[Both]] |
| [[microSD card name]] | Ваша назва для диска карти пам'яті. | `microSD card` |
| [[Install folder name]] | Ваша назва для диска для встановлення. | `Install (NSP, XCI, NSZ, XCZ)` |
| [[Add folder]] | Виберіть папку на карті пам'яті; вона стане окремим диском. | |
| *кожна додана папка* | Виберіть її й натисніть [[Remove]] у діалозі [[Remove this folder from MTP?]], щоб прибрати. | |

<!-- draft (Fire 1.1.2 port): contents drives over MTP; NAND saves drives on Switch 2
- new option [[Show contents folders]] on the MTP storages page, default Off
- On: three more drives: `Contents (microSD card)`, `Contents (NAND user)`, `Contents (NAND system)`, with the raw .nca folders of installed content
- read and write; changing files there can break the console
- [[Show NAND Saves (USER:/save)]] and [[Show NAND System Saves (SYSTEM:/save)]] are now on Switch 2 too
- changing an option restarts MTP; the PC sees the drives again
-->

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

<!-- draft (v0.14.401): mods folder in Merged, uk
- With [[Compatible dump]] or [[Both]], `Merged` (with [[Compatible dump]]: the drive root) also has a folder [[Mods]].
- It has one folder per installed game that has a `/atmosphere/contents/<Title ID>/` folder on the microSD card, named like the game: `<name> [Title ID]`. Inside are that folder's files: `romfs`, `exefs`, `cheats` and so on. Copy, rename or delete them like in the `Mods` folder of a `Separate` game.
- Copy the whole `Merged` folder to the PC: you get the merged dumps and their mods. Copy it back into the drive `Install (NSP, XCI, NSZ, XCZ)`: the games install and the mods and cheats go back to `/atmosphere/contents/<Title ID>/`. See [Install over MTP](install/mtp.md#install).
-->

<!-- draft (v0.14.493): game cards and Switch 2 on the Games drive
- a game on the game card in the slot is listed like an installed game: Switch 1 in `Merged` and `Separate` (NSP), Switch 2 as `.nup`
- a card put in or taken out while MTP runs: open or refresh the drive on the PC to see the change
- Switch 2: the drive root has one `<game>.nup` per game (base, update and DLC) and the [[Mods]] folder; no `Separate`, no `Forwarders`, no [[Dump format]] option
- Switch 2: a game appears when it is prepared. The corner badge [[Preparing games for MTP (NUP)]] prepares a game on a game card (also a card put in while MTP runs) and the game Kefir Hub was started from
- Switch 2 (v0.14.780): the badge does not prepare another digital game: the system gives its files only with the game's license, and Kefir Hub asks for a license only when you copy a game. Dump that game once as [[NUP]] in [[Games]]; it is on the drive after that. After the game gets an update, dump it again. The system can refuse the license also for a dump; then start Kefir Hub from that game, and the badge prepares it
- Switch 2 (v0.14.780): a game the system refused is not tried again on every start
- (switch: pending)
-->

<!-- draft (v0.14.344): видалення гри по MTP
- Диск `Games` (був `Games (read-only)`); перемикач [[Show Games]] (був "Show Games (read-only)").
- Видаліть NSP гри в корені диска чи в `Merged`, форвардер у `Forwarders` або папку гри в `Separate`: Hub видаляє гру з консолі, як «Видалити» в меню «Ігри». Збереження лишаються.
- Видаліть окремий NSP у папці гри в `Separate`: Hub видаляє лише цей компонент (базу, оновлення чи DLC), решта гри лишається. Збереження лишаються.
-->

<!-- draft (v0.14.534): archives and microSD bundles copied over MTP
- When a copy to the `microSD card` drive ends (the [[Copying via MTP]] box closes), the Hub looks at what arrived. Other drives (Install, Saves, Games) are not checked.
- One archive (zip, rar, 7z, tar, gz, xz, bz2): the Hub asks [[Extract the archive copied over MTP?]]. **A** on [[Extract]] opens the choices of the file browser: [[Show contents]] (lists the files in the archive), [[Replace existing files]] (off: files that are already there are kept), [[Extract here]] (the folder of the archive), Extract to a folder named after the archive, [[Extract to root]] and [[Extract to...]] (the file browser opens; pick the folder and confirm [[Extract to this folder?]]).
- Several archives: the list [[Archives copied over MTP]]; **A** on an archive opens the same choices for it. A split archive (name.part1.rar, name.7z.001) is one entry.
- A microSD bundle (a file `*.kefir-sd.tar` or `*.kefir-sd.zip`, optionally with `.kefir/rules`) is installed at once, with a progress box and the same rules as the DBI USB path; Nintendo, emuMMC and bootloader are never written, existing save data is kept. After the install the Hub asks [[Delete the installed file?]] ([[Keep]] / [[Delete]], B keeps). A kept bundle is listed in `/config/kefir/inbox_kept.txt` (name and size) and is not installed again at start; a new file with the same name and another size is. One that fails stays and the error is shown.
- At start the Hub asks [[Install the microSD bundles from /_install/?]] when that folder holds bundles (name order).
-->

<!-- shot: sharing-mtp-storages | Settings, MTP storages page with the Show toggles, Dump format = Both, names and Add folder -->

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

**Де:** [[Tools]] → [[Settings]] → [[Network]] → [[Nxlink]] (типово ввімкнено)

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
порт із [[FTP settings]] (типово `5000`), а обидва пристрої в одній мережі.

<!-- draft
- If an earlier homebrew app leaves the console's socket buffers in use, the FTP port stays closed while the Hub retries. The network log records the first failure in each outage.
- If the web server is reachable by IP but kefir.local is missing, use the IP shown by the Hub. The name can recover when socket buffers become available.
-->

**FTP відхиляє вхід.** [[Anonymous (no login)]] вимкнено. Використайте [[Username]] і [[Password]] з
[[FTP settings]] або увімкніть [[Anonymous (no login)]].

**ПК не бачить консоль через MTP.** MTP запускається сам лише в портативному режимі. Запустіть його через
[[Mount MTP]] після підключення кабелю. Використовуйте кабель, що передає дані, а не лише живлення.

**[[No MTP storages enabled]]** Увімкніть хоча б один диск у [[MTP storages]].

**Після запуску MTP зник USB-накопичувач.** MTP і USB-накопичувачі ділять порт. Вимкніть MTP, щоб знову
користуватися накопичувачем.

**FTP-програму від'єднало.** Зміна [[FTP settings]] або монтування папки через FTP перезапускає сервер. Підключіться
знову.

Кожне веб-вікно Hub (Web Sharing Server, Console Transfer, введення з телефона чи ПК, ключ API SteamGridDB) показує IP-адресу, яку відкриває QR-код. Під нею малий рядок [[Or open:]] показує імʼя `kefir.local`, наприклад `kefir.local/input`. IP-адреса працює завжди. Імʼя працює на ПК або iPhone, а на багатьох телефонах Android не розпізнається.
