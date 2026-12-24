# Встановлення через MTP

Під'єднайте консоль до ПК USB-кабелем, і вона з'явиться у файловому менеджері ПК, як телефон. Скопіюйте файл гри на диск для встановлення, і консоль встановить його просто під час копіювання. Сам файл на консолі не зберігається.

**Де:** на ПК — диск `Install (NSP, XCI, NSZ, XCZ)`; з увімкненим [[Install folders in Games]] — диск `Games` → [[Install to SD]] або [[Install to NAND]]

<!-- draft (v0.14.345, uk)
- (v0.14.378) The drive `Install (NSP, XCI, NSZ, XCZ)` is back and is the default: copy a game file into it, [[Install location]] decides where it goes. Its options [[Show Install folder]] and [[Install folder name]] are back.
- [[Install folders in Games]] (off by default) moves the install folders into the `Games` drive: the `Install` drive is then hidden and the points below apply. The change restarts MTP.
- With [[Install folders in Games]] on, the `Games` drive has two folders at its root, in every [[Dump format]]: [[Install to SD]] and [[Install to NAND]]. With it off, they are not there and Readme.txt does not name them.
- Copy an NSP, NSZ, XCI or XCZ file into [[Install to SD]]: it installs to the microSD card. Into [[Install to NAND]]: to the system memory. The folder decides, [[Install location]] is not used.
- The file is not stored: the folder stays empty after the copy. Other file types are refused.
- (v0.14.556) A microSD bundle `<game> - <option>.kefir-sd.tar` (or `.kefir-sd.zip`) copied into an install folder is unpacked while it arrives: its files go to the microSD card. The Hub never writes `Nintendo/`, `emuMMC/` or `bootloader/`, and saves already on the console stay. A zip is first copied to `/_install/`, then unpacked.
- (v0.14.557) Any `.zip`, `.7z`, `.rar` or `.tar(.gz/.xz/.bz2)` is accepted the same way: with a `.kefir/` manifest by its rules, else to the root of the card. A tar unpacks while it arrives; the others are copied to `/_install/`, unpacked, then the Hub asks [[Delete the installed file?]]. A plain archive writes only into `switch/`, `atmosphere/contents`, `atmosphere/exefs_patches` and, since v0.14.768, `config/kefir/folder_sync.d` (a translation registers its own updates for Updater → Apps). Archives found in `/_install/` (after an MTP copy or at start) unpack without a question. Switch 2 has no `Install` drive: copy to `/_install/` on the card drive.
- The `Games` drive must be on ([[Show Games]], on by default).
- A game file copied to the root of the `microSD card` drive is still installed, and there [[Install location]] decides.
- Readme.txt on the `Games` drive names both folders: [[Copy an NSP, NSZ, XCI or XCZ file here to install it to the microSD card.]], [[Copy an NSP, NSZ, XCI or XCZ file here to install it to the system memory.]], [[Delete a game here to remove it from the console. Its saves stay.]]
-->

Встановлення через MTP не показує попередження про бан, також на sysMMC. Див. [Попередження про бан на sysMMC](index.md#ban-warning).

## Запустіть MTP {#start}

MTP запускається сам, коли ви під'єднуєте консоль до ПК у портативному режимі (не в доці) і не підключено жодного USB-накопичувача. Приблизно за дві секунди з'явиться [[Computer connected — MTP started]].

Щоб запустити вручну:

- [[Tools]] → натисніть **+** ([[Install & Share]]) → [[Mount MTP]]. Пункт зміниться на [[MTP: Active]]; виберіть його ще раз, щоб зупинити MTP.
- Або увімкніть [[Tools]] → [[Settings]] → [[Network]] → [[MTP]], щоб MTP працював постійно.

MTP і USB-накопичувачі використовують той самий USB-порт. Коли вмикається MTP, USB-накопичувачі вимикаються ([[USB storage turned off to free the USB port]]).

Коли ПК відкриває з'єднання, з'являється [[MTP connected]].

<!-- shot: install-mtp-explorer | Windows Explorer showing the console with the microSD card and Games drives -->

## Встановіть гру {#install}

1. На ПК відкрийте консоль у файловому менеджері.
2. Відкрийте диск `Install (NSP, XCI, NSZ, XCZ)`. З увімкненим [[Install folders in Games]] відкрийте диск `Games`, а в ньому папку [[Install to SD]] або [[Install to NAND]].
3. Скопіюйте в неї один або кілька файлів NSP, NSZ, XCI чи XCZ.
4. Консоль відкриє екран [[MTP Install]] і встановлюватиме файл у міру надходження.
5. Кілька файлів встановлюються один за одним в одному сеансі.
6. Коли файл готовий, з'являється [[MTP install success!]]. Приблизно за три секунди після останнього файлу, коли більше нічого не надходить, відкривається [[Session summary]]. Натисніть **B** ([[Back]]), щоб закрити його.

Якщо скопіювати файл гри на диск карти пам'яті, він просто збережеться на карті. Встановити його можна пізніше з файлового менеджера (див. [Встановлення з карти пам'яті](sd-card.md)).

<!-- shot: install-mtp-progress | MTP Install screen during a copy: Mode MTP, Written, Average speed, log -->

<!-- draft (v0.14.401): install a whole folder, uk
- Copy a whole folder into the drive `Install (NSP, XCI, NSZ, XCZ)`: every NSP, NSZ, XCI and XCZ file in it and in its subfolders is installed, one after another.
- Other files in the folder (for example Readme.txt) are skipped without an error. A single non-game file at the drive root is still refused.
- A folder `Mods` (or [[Mods]]) with game folders named `<name> [Title ID]` inside it, as `Games` → `Merged` → [[Mods]] gives it: its files are written to `/atmosphere/contents/<Title ID>/` on the microSD card (mods and cheats); a file that is already there is replaced. The game does not need to be installed yet. The same works for a `Separate` game folder with its [[Mods]] folder.
- So a `Merged` folder copied from the `Games` drive to the PC and back into the install drive installs the games and puts their mods and cheats back.
- A game folder in [[Mods]] without `[Title ID]` in its name is skipped.
- (v0.14.402) The same works in the [[Install to SD]] / [[Install to NAND]] folders of the `Games` drive ([[Install folders in Games]] on); there the folder decides where the games install.
-->

## Що показує хід встановлення {#progress}

ПК не повідомляє консолі розмір файлу, тож консоль не може показати відсоток для всього копіювання. Рядок 1: [[Mode]] MTP, скільки файлів [[Installed]] і [[Failed]]. Рядок 2: [[Average speed]]. Рядок 3: назва гри і скільки з неї [[Written]]; розмір після скісної риски показує `--`. Наскільки просунулося копіювання, дивіться у вікні копіювання на ПК.

Натисніть **R3** ([[Minimize]]), щоб сховати екран під час встановлення, і **−** ([[Screen off]]), щоб вимкнути екран, як у [черзі встановлення](sd-card.md#minimize).

У Windows вікно копіювання закривається приблизно тоді, коли завершується встановлення.

## Скасуйте {#cancel}

**На консолі:** натисніть **X** ([[Cancel installation]]) і підтвердьте [[Cancel installation?]]. Консоль перестане приймати файл.

**На ПК:** скасуйте копіювання у файловому менеджері. Консоль покаже [[Install cancelled: the source stopped sending data]] і перезапустить MTP ([[Restarting MTP service...]]). Консоль ненадовго зникне з ПК і з'явиться знову.

В обох випадках завершені файли лишаються встановленими, а файл, що встановлювався, видаляється.

Якщо скасувати на консолі, Windows не покаже помилки: вікно копіювання просто закриється.

## Що працює інакше через MTP {#differences}

- [[Skip if already installed]] не використовується: уже встановлена гра встановлюється знову.
- [[Convert to standard crypto]] і [[Re-encrypt to master key 0]] не застосовуються.
- Куди встановити гру, вирішує [[Install location]] (див. [Куди встановлюються ігри](index.md#location)). У папках [[Install to SD]] і [[Install to NAND]] диска `Games` натомість вирішує папка.
- Файл домашньої програми `.nro`, скопійований на диск для встановлення, не встановлюється як гра. Він зберігається у `/switch/<назва>/<назва>.nro` і з'являється на вкладці домашніх програм.

## Сховища MTP {#storages}

**Де:** [[Tools]] → [[Settings]] → [[Network]] → [[MTP storages]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Show microSD card]] | Показує диск карти пам'яті. | Увімк. |
| [[Show Install folder]] | Показує диск для встановлення. | Увімк. |
| [[Install folders in Games]] | Переносить [[Install to SD]] і [[Install to NAND]] на диск `Games` і ховає диск для встановлення. | Вимк. |
| [[microSD card name]] | Власна назва диска карти пам'яті. | `microSD card` |
| [[Install folder name]] | Власна назва диска для встановлення. | `Install (NSP, XCI, NSZ, XCZ)` |

Інші диски з цієї сторінки (збереження, ігри) описано в розділі [Спільний доступ](../sharing.md). Якщо вимкнути всі диски, MTP не запуститься, і з'явиться [[No MTP storages enabled]].

<!-- draft (v0.14.504)
- a file that fails during an MTP, FTP or browser install no longer opens an error box that waits for **A**: a notification shows [[Install failed!]] and the file name, the error code goes to the install log, and the next file continues
-->

## Проблеми {#problems}

**Консоль не з'являється на ПК.** MTP запускається сам лише в портативному режимі й лише тоді, коли не підключено USB-накопичувач. Запустіть його через [[Mount MTP]]. Також MTP вимкнений, поки відкрито [встановлення з ПК через USB](usb.md).

**Копіювання одразу переривається.** Консоль показує [[Install failed: another installation is in progress.]]: триває інше встановлення або передавання файлів. Дочекайтеся, поки воно завершиться.

**Файли NSZ не встановлюються.** У режимі аплету пам'яті мало; коли ПК під'єднується, консоль про це попереджає. Запустіть Kefir Hub у режимі тайтлу (див. [Підтримувані файли](index.md#formats)).

Під час копіювання багатьох файлів через MTP показується [[Copying via MTP]] з однією смугою для поточного файла, а під нею рядок [[Copied so far:]] з кількістю завершених [[files]], їхнім розміром і середньою швидкістю всього копіювання. Лічильник починається знову після завершення копіювання. ПК не повідомляє загальний обсяг, тому смуги для всієї партії немає.
