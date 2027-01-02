# [[Games]]

Список ігор, встановлених на консолі. Тут можна запустити гру, подивитися, що саме встановлено (основна гра, оновлення, DLC), перенести її між внутрішньою пам'яттю консолі (NAND) і картою пам'яті, вивантажити як файли NSP і видалити.

**Де:** [[Tools]] → [[Game Tools]] → [[Games and Saves]], вкладка [[Installed Games]]. На Nintendo Switch 2: [[Tools]] → [[Games]].

<!-- shot: games-list | Games list in the default Icon layout, one game focused, footer with A Details / L3 Launch / START Options -->

<!-- draft v0.14.899
- Nintendo Switch 1: this list is the [[Installed Games]] tab of [[Games and Saves]]. The other tabs are [[Deleted Games]] and [[Backups]], see [Saves](saves.md). **L** / **R** or a tap change the tab
- Nintendo Switch 1: **+** has a new entry [[Saves]] under [[Launch]]. It gives the save actions for the focused or ticked games: [[Create backup]], [[Restore]], [[Delete]], WebDAV sync
- Nintendo Switch 1: **+** → [[Saves]] on a forwarder shortcut that has no save data opens its [[Game Details]] on the [[Saves]] tab, which says [[No save data found for this title]]. With several forwarder shortcuts ticked and no save data in any of them, the console says [[No matching saves found.]]
-->

## Як читати список

Біля кожної гри є маленькі позначки:

| Позначка | Що означає |
|---|---|
| SD / NAND | Де зберігається вміст гри: на карті пам'яті чи у внутрішній пам'яті. Якщо гра розділена між ними, показуються обидві. |
| GC | Частина гри — на вставленому картриджі. |
| Base, Update, DLC | Які частини встановлено. |
| LayeredFS | Гра має мод. Позначка сіра, коли всі моди вимкнено. |
| - | Основну гру не встановлено (лишилися тільки оновлення чи DLC). |

<!-- draft
- Each game also shows its size. In the [[Icon]] and [[Grid]] layouts it is at the foot of the cover, with the SD, NAND and GC badges of the storages it uses. In the [[List]] layout it is in the right column.
- The size includes the game's mods folder on the microSD card. A game on a card with a mod shows SD and GC.
- The mods folder is measured in the background, so its size is added a moment after the list opens.
- The [[Title ID]] is under the badges in the [[List]] layout, at the foot of the cover in the [[Icon]] layout, and in the text of the [[Grid]] layout. The header no longer shows it.
- The header shows free / total space of NAND and microSD. The storage bar shows how much the focused game takes; with several games ticked it shows their combined size.
- Switch 2, the [[All games]] tab: only its [[List]] layout shows the size and the [[Title ID]] this way. Its other layouts look as before, with the [[Title ID]] in the header.
-->

Ігри без встановленого вмісту або з даними, які не вдалося прочитати, теж з'являються, якщо ви не вимкнете [[Show unavailable games]] (див. [Параметри](#options)).

Список оновлюється сам, коли ви встановлюєте, оновлюєте, переміщуєте або видаляєте гру, а також коли ви вставляєте чи виймаєте картридж. Якщо чогось усе одно бракує, натисніть [[Refresh]] у **+** → [[Advanced]].

## Запустити гру
<!-- draft v0.14.899
- On the [[Game Details]] screen, the menu of the base game row (**A** on the row, [[Component Actions]]) also has [[Launch game]]
- A launch closes Kefir Hub and starts the game
- If installs or transfers still run, Kefir Hub first asks [[Installs are still running. Exit anyway?]]
-->

1. Наведіть на гру.
2. Натисніть **L3** (натисніть лівий стік).

Запустити можна й з екрана подробиць: натисніть **L3** або **+** → [[Game actions]] → [[Launch]].

Щоб консоль вибрала гру за вас, натисніть **+**, виберіть [[Launch random game]], а потім [[Launch]] у вікні.

Гра, яка запитує «update the game?», хоча оновлення вже встановлено (система підняла потрібну версію після виходу в мережу або оновлення прошивки), перестає запитувати після наступного запуску Kefir Hub: програма повертає це значення під час запуску, натискати нічого не потрібно.

## Подробиці про гру
<!-- draft
- In [[Game Details]], the language and mods cells each include a short hint inside their focus frame.
- The [[Saves]] tab shows user, type, full save ID and allocated size in four columns; rank, index, data and journal sizes stay with their related values.
-->
<!-- shot: games-saves-table | Game Details saves tab with four aligned columns -->
1. Наведіть на гру й натисніть **A**.
2. Відкриється екран [[Game Details]]. Угорі видно [[Title ID]], [[Version]], [[Languages]], [[Mods folder]], [[Play time]], [[Last played]], а також скільки в гри [[Components]], [[Tickets]] і [[Saves]].
3. Унизу три вкладки: [[Content]] (основна гра, оновлення, DLC), [[Saves]] і [[Mods]] (див. [Моди](#mods)). Перемикайте їх кнопками **L** і **R**.
4. Кнопками **ZL** / **ZR** можна перейти до попередньої чи наступної гри, не виходячи з екрана.
5. Щоб скористатися пунктами вгорі (наприклад, списком мов чи папкою модів), натисніть **Вгору** на першому рядку вкладки, а потім **A**.

<!-- shot: games-details | Game Details screen: header stats, Content tab with base game and one update -->

На вкладці [[Content]] у кожному рядку основної гри й оновлення вказано номер файлу та версію гри, наприклад `v720896 (1.4.3)`. У рядку додаткового контенту вказано лише номер. Запитання перед [[Delete selected components]] показує те саме.

Що робить **A** на рядку вкладки:

- рядок [[Content]]: відкриває [[Component Actions]] — [[Dump]] (вивантажити тільки цей компонент), [[Move to SD]] або [[Move to NAND]], [[Open in file browser]] (перегляд файлів компонента, лише читання), [[Content information]], [[Delete selected components]]. Останній пункт, [[Game actions]], містить дії для всієї гри;
- вкладка [[Content]], щоб видалити один компонент: наведіть на нього курсор і натисніть **+** → [[Delete selected components]]. Щоб видалити кілька одразу: натисніть **X**, щоб позначити рядок, або **Y**, щоб позначити всі (ще раз **Y** знімає позначки). Потім натисніть **+** і виберіть той самий пункт. Запитання покаже, що буде видалено. Збереження залишаються;
- рядок на вкладці [[Mods]]: відкриває [[Mod Actions]] — див. [Моди](#mods);
- рядок [[Saves]]: відкриває [[Save Actions]] — див. [Слоти збережень](#manage-save-slots).

Починаючи з версії 0.14.760, кнопка **+** на кожній вкладці відкриває меню рядка під курсором або позначених рядків — те саме меню, що й **A**; його останній пункт [[Game actions]] відкриває меню всієї гри. Якщо курсор у заголовку (назва, версія, папка модів), **+** одразу відкриває [[Game actions]].

У меню рядка [[Content]] є окремий пункт [[Delete selected components]], який видаляє лише позначені рядки або рядок під курсором, якщо нічого не позначено. Натомість [[Delete the whole game]] (останній пункт [[Game actions]]) видаляє основну гру, усі оновлення й DLC, а в запитанні перелічує їх: основну гру та оновлення з версіями і кількість DLC. Пункт [[Delete the whole game]] зберігає дані збережень, як і у списку ігор; за наявності модів також пропонує [[Delete with mods]].

Порядок пунктів у [[Game actions]] такий самий, як у **+** у списку ігор: [[Launch]], [[Dump]], [[Move to SD]] / [[Move to NAND]], [[Send to another console]] (на Switch 1), редагування назви та іконки, [[Create save]], [[Open mods folder]] або [[Create mods folder]], [[Tools]], [[Delete mods]] (лише за наявності модів), [[Archive]], [[Delete the whole game]] (у списку — [[Delete]]).

У [[Tools]] усередині [[Game actions]] зібрано одноразові дії: [[Reset required version]], [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]], [[List meta records]]; на Switch 2 доступні лише [[Reset required version]], [[List meta records]] і [[Restore update]] (окремий пункт для кожного збереженого оновлення).

Пункти [[Archive]] та [[Delete the whole game]] на екрані подробиць закривають його після завершення, після чого список ігор знову зчитує бібліотеку.

На вкладці [[Content]] у меню одного DLC є пункт [[Restore required version]]: він повертає версію гри, яку вимагав DLC до того, як Hub знизив її під час встановлення (старі значення Hub зберігає у `/config/kefir/dlc_required.txt`). Для DLC, яке Hub не змінював, з'являється повідомлення [[The Hub did not lower this DLC. Nothing to restore.]].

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
2. Виберіть [[Move to SD]] або [[Move to NAND]]. Пункт [[Move to NAND]] з'являється, якщо хоча б одна вибрана гра має частину на карті пам'яті, а [[Move to SD]] — якщо хоча б одна має частину в NAND; для змішаного вибору показуються обидва. Перенесення почнеться одразу, без зведення. Для кожної гри переносяться лише ті частини, що розташовані в іншому сховищі; частини, які вже в цільовому сховищі, залишаються на місці. Перевірка вільного місця виконується для кожної гри окремо: за довгого вибору перші ігри можуть перенестися, а на одній із наступних процес зупиниться з помилкою нестачі місця.

**Лише одна частина (наприклад, тільки DLC):** на вкладці [[Content]] натисніть **A** на потрібній частині й виберіть [[Move to SD]] або [[Move to NAND]].

!!! warning
    Перенесення цілої гри не почнеться, якщо в цільовому сховищі замало вільного місця. Поки дані копіюються, перенесення можна скасувати; наприкінці, коли гра перемикається на нову копію, скасувати вже не можна. Не вимикайте консоль під час перенесення.

## Надіслати гру на іншу консоль
Ця функція доступна у меню списку (виберіть ігри та натисніть **+**) і в [[Game actions]] для однієї гри (відкрийте її кнопкою **A**, натисніть **+** → [[Game actions]]). Виберіть пункт [[Send to another console]]. Консоль запитає [[How is the other console connected?]]: вкажіть [[USB cable]] або [[Wi-Fi (same network)]]. Оскільки ігри вже вибрано, крок [[Choose games]] пропускається. Далі діє той самий процес, що й у [[Console Transfer]] → [[Send installed games]]: дивіться [Перенести встановлені ігри](console-transfer.md#move-installed-games). Для кожної вибраної гри передаються базова гра, оновлення, DLC, моди та збереження.

## Вивантажити гру як NSP (дамп)
1. Позначте ігри (або наведіть на одну), натисніть **+** і виберіть [[Dump]].
2. Виберіть, що вивантажити: [[Dump All]], [[Dump Application]] (основна гра), [[Dump Patch]] (оновлення), [[Dump AddOnContent]] (DLC) або [[Dump DataPatch]]. Пропонуються лише ті частини, що є в усіх позначених іграх. На Switch 2 дамп містить основну гру, оновлення та DLC, і Kefir Hub питає про формат далі.
3. У [[Select dump location]] виберіть, куди писати:
    - [[microSD card (/dumps/)]] — файли потрапляють у `/dumps/NSP/` на карті пам'яті.
    - [[USB transfer (Switch 2 Switch)]] — передати на іншу консоль через USB.
    - [[USB export to PC (usb_export.py)]] — надсилає файли на ПК через кабель USB (див. нижче).
    - [[/dev/null (Speed Test)]] — дані читаються й відкидаються, щоб перевірити швидкість.
    - тут також з'являються налаштовані мережеві розташування й USB-накопичувачі.

Щоб вивантажити одну частину гри, відкрийте її відомості, натисніть **A** на частині на вкладці [[Content]] і виберіть [[Dump]].

Параметри дампів — у **+** → [[Advanced]] → [[Dump options]] (див. [Параметри дампу](#dump-options)).

### Вивантажити на ПК через USB

1. На ПК установіть Python 3, а потім виконайте `pip install pyusb crc32c`. На Windows також установіть драйвер libusbK за допомогою Zadig.
2. Візьміть скрипт `usb_export.py` з папки `tools/usb/` репозиторію Kefir Hub.
3. На консолі виберіть [[USB export to PC (usb_export.py)]]. Консоль показує [[Waiting for USB connection...]]
4. На ПК запустіть `python usb_export.py <folder>`.

Файл має розширення `.temp`, доки не буде завершено. З параметром `--library <folder>` скрипт пропускає версію гри, яка вже є в цій папці. Під час експорту MTP вимкнений, а після завершення вмикається знову.

## Скинути потрібну версію

Після видалення оновлення консоль може відмовитися запускати гру та знову вимагати оновлення. [[Reset required version]] прибирає цю вимогу. Ця дія доступна в **+** → [[Tools]] для однієї гри та безпосередньо в меню **+**, коли позначено кілька ігор.

- Вона не видаляє оновлення і не створює резервну копію.
- Перевірка в мережі може повернути запит.
- Збереження, створене новішою версією, може не працювати в старішій.

Після оновлення системної прошивки Kefir Hub під час свого наступного запуску сам робить це для кожної встановленої гри. Вікно показує прогрес, а [[Stop]] скасовує його. Kefir Hub пропускає ігри, які неможливо скинути.

### Повернутися до версії без оновлення (Nintendo Switch 2)

1. Зробіть резервну копію збережень гри.
2. Відкрийте [[Game Details]], виберіть оновлення на вкладці [[Content]] і виберіть [[Back up and delete update]].

Kefir Hub копіює оновлення у `/config/kefir/update_backup/`, видаляє його та скидає потрібну версію. Щоб повернути оновлення, виберіть [[Restore update]] в параметрах гри. Обидві дії заборонені для гри, з якої було запущено Kefir Hub.

## Ігри з файлів (Nintendo Switch 2) {#games-from-files}

На Switch 2 перша вкладка списку ігор — [[Games from files]]. На ній показано файли `.nup`, `.nsp`, `.nsz` і `.xci` на карті пам'яті. Kefir Hub їх не встановлює: їх запускає завантажувач ігор. Про папки, завантажувачі та гру-донор див. у розділі [Запуск ігор з файлів](switch-2.md#games-from-files).

<!-- draft
- Nintendo Switch 2: the [[Games]] screen has three tabs, in this order: [[Games from files]], [[Installed Games]], [[All games]]. **L** and **R** switch them, or tap a tab
- [[All games]] shows installed games and games from files in one list; its sort order can put files first ([[Games from files first]]) or installed games first ([[Installed games first]])
- in [[All games]], **A** does what it does in the tab the game comes from
-->

Кожна гра показує:

- число в кутку іконки: **2** для гри Switch 2, **1** для гри Switch 1;
- мітки [[Base]], [[DLC]], [[Update]] та LayeredFS;
- пам'ять, яка потрібна грі (RM і SR), з міткою [[Fits]] або [[Too big]];
- шлях і розмір.

Файл Switch 1 показує власну іконку лише тоді, коли на карті є `/switch/prod.keys`.

| Кнопка | Дія |
|---|---|
| **A** | [[Actions]]: вибрати завантажувач або відкрити [[Details]] |
| **X** | [[Select]] гру |
| **Y** | [[Invert]] позначки |
| **+** | [[Options]]: [[Open in file browser]] (для однієї гри), [[Delete]], порядок сортування та макет |
| **L** / **R** | Перемкнути вкладку |

Список можна сортувати за назвою, розміром, міткою [[Enough memory]] (спочатку ігри, що поміщаються) або [[Switch 2 / Switch 1]].

[[Details]] відкриває картку гри з пунктами [[Last played]], [[Donor]], [[Size]], [[Saves]] та [[Update]]. **L** і **R** перемикають її вкладки:

- [[Content]]: пакети у файлі.
- [[Mods]]: моди кожного завантажувача. Див. [Моди](#mods).
- [[Saves]]: збереження в папках завантажувачів.

### Чого немає на Nintendo Switch 2

Ці дії потребують функцій, яких Switch 2 ще не має, тому вони приховані: [[Send to another console]], [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]] та [[Dump options]].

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
<!-- draft
- In Ukrainian, [[British English]] starts with a capital letter, matching [[American English]].
-->
Запускайте гру іншою мовою, ніж мова консолі, наприклад англійською для перекладу, що замінює англійський текст.

1. Відкрийте екран подробиць гри, натисніть **+** → [[Game actions]] → [[Tools]] → [[Force language]].
2. Виберіть мову (у списку лише мови самої гри) або [[Off]].
3. Мова діятиме з наступного запуску. [[Languages]] на екрані подробиць покаже «[[Forced: ]]…».

Пакети перекладу з файлом `kefir_lang.json` вмикають це самі під час встановлення.
Авторам перекладів: [що покласти в переклад](translation-format.md).
Це налаштування Atmosphère `override_language` у `/atmosphere/contents/<Title ID>/config.ini`.

## Змінити назву та іконку гри

<!-- shot: games-edit-name-icon | Edit name and icon screen of an installed game: Name, publisher, version, icon, Language and Restrictions rows -->

Натисніть **+** → [[Edit name and icon]] у списку ігор. На екрані деталей натисніть **+** → [[Game actions]] → [[Edit name and icon]] або торкніться іконки гри.

На одному екрані зібрані поля [[Name]], видавця, версії, іконки, а також пункти [[Language]] і [[Restrictions]]. Пункт [[Language]] з'являється лише тоді, коли гра вказує список своїх мов, і відкриває той самий список, що й [[Force language]]. Пункт [[Restrictions]] містить ті самі перемикачі, що й обмеження гри.

Щоб змінити іконку, виберіть зображення зі SteamGridDB або з файлового браузера. Пункт [[Current icon]] залишає власну іконку гри. Після першої зміни іконки в діалозі [[Choose Icon Source]] з'являється третя кнопка [[Default icon]]: вона підставляє в попередній перегляд власну іконку гри, а записує її [[Save]].

Натисніть [[Save]], щоб записати зміни в контрольні дані гри (з'явиться «[[Saved]]»). Після цього Hub повторно передає запис гри системі, тому меню HOME підхоплює нову назву та іконку без перезапуску. Список ігор і екран деталей показують нову іконку одразу.

На прошивці 19.0.0+ меню HOME зберігає назву та іконку в другому системному кеші, який переживає перезавантаження; [[Save]] і Restore очищають і його. Гра, відредагована у старішій версії Hub, зберігає стару іконку в меню HOME, доки її не збережуть ще раз.

Для роботи потрібні sigpatches (Kefir містить sys-patch), як і для обмежень гри.

Завелике зображення зберігається з нижчою якістю JPEG, доки не влізе у слот іконки гри. Якщо воно все одно не поміщається, з'являється повідомлення «[[This picture does not fit in the game's icon slot, even at low quality. Try a simpler picture.]]».

Деякі ігри зберігають назву в новішому форматі (наприклад, Zelda: Breath of the Wild): змінюються лише іконка та версія, а Hub повідомляє «[[This game keeps its name in a newer format: only the icon and version change]]».

<!-- draft v0.14.954: a game that has no icon file of its own (some games made on a PC) cannot get one: the Hub shows [[This game has no icon of its own, so its icon cannot be changed]] and still saves the name and the version -->

Перша зміна зберігає копію вихідних контрольних даних у `/config/kefir/control_original/`. Після цього в меню **+** з'являється [[Restore original name and icon]]: воно повертає назву, видавця, версію та іконку, а обмеження залишає як є.

Повторне встановлення оновлення повертає власні назву та іконку гри, оскільки оновлення має власні контрольні дані.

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

На вкладці [[Mods]] у [[Game Details]] показано моди гри з позначкою ON або OFF. Останній рядок, [[Cheats]], відкриває файли читів.

### Як вмикати й вимикати моди

- **Right** вмикає мод під курсором, **Left** вимикає його. Зміна спрацює під час наступного запуску гри.
- **X** позначає мод, **Y** інвертує позначки. Після цього **Right** і **Left** діють на всі позначені моди.
- **A** або **+** відкриває [[Mod Actions]]: [[Enable]] або [[Disable]], [[Rename]], [[Open mods folder]], [[Delete]]. Коли моди позначено, **A** позначає та знімає позначку, а дії відкриває лише **+**.

Kefir Hub лише перейменовує папки: вимкнений мод лежить у `disabled_<name>` усередині `atmosphere/contents/<Title ID>`. Файли, які вже були в папці модів, показуються як [[Unnamed mod]].

Якщо рядок показує `FIX`, зміну було перервано. Натисніть **A** і виберіть [[Finish enabling]] або [[Finish disabling]].

### Як встановити мод

1. У розділі [File Browser](file-browser.md) виберіть архів або папку, натисніть **+** і виберіть [[Install as mod]]. Або відкрийте архів і натисніть **A** на рядку [[Install as mod]] угорі.
2. Виберіть гру, якщо Kefir Hub запитає. У списку є встановлені ігри; [[Not installed games]] відкриває решту.
3. Введіть назву або залиште запропоновану.

Новий мод вмикається сам. Під час роботи можна згорнути вікно кнопкою **R3**. Чити з пакета додаються, але не замінюють ваші чити.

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
<!-- draft v0.14.996: Kefir Hub питає каталоги перекладів один раз і тримає відповідь, доки працює. Вдруге питає лише після зміни: встановили гру, додаток, порт чи програму або комп’ютер щось записав на картку (MTP, FTP, веб-сторінка). Тож повторно відкрита сторінка перекладів з’являється одразу.
- [[Game translations]] → **+** ([[Options]]) → [[Refresh the list]] шукає новинки вручну. Нічого не встановлює.
- **+** ([[Options]]) → [[Update all translations]] знову питає сайти, далі показує [[Updates are available:]] з усіма встановленими перекладами, що мають новішу версію, або [[Everything is up to date.]].
- **X** [[Refresh]] на вкладці [[Apps]] в оновлювачі, [[Check for a new version]] і невдале завантаження перекладу теж питають сайти знову.
- Списки ігор ([[Installed Games]], [[Games from files]] і спільний) перечитують картку прямо на екрані — через секунду після того, як копіювання закінчилося і його вікно прогресу закрилося. Мод чи файл гри, скопійований через MTP, з’являється без виходу з екрана. Поки ігри позначені, список не змінюється. -->
<!-- draft v0.15.003
- Translation page: the update number "(vN)" of "[[Required game version]]" and "[[Your game version]]" is on its own line.
- If the game is older than the translation needs, the page and the install question also say "[[Update the game to the required version.]]".
-->

<!-- draft v0.15.002: усі переклади одразу й черга встановлення.
- [[Game translations]] → **+** ([[Options]]) → [[Download all translations]] бере кожну встановлену гру без перекладу й для кожної той переклад, що підходить до версії гри. Питає [[Translations to download:]] з кількістю, розміром і назвами. [[Skipped, made for another game version:]] рахує ігри, які пропущено.
- [[Download all translations]], [[Update all translations]] і **A** на сторінці перекладу більше не відмовляють, поки йде інше встановлення: переклади чекають у [[Install queue]]. **R3** згортає вікно прогресу в кут. [[Game translations]] → **+** → [[Install queue]] показує, що йде й що чекає.
- Наприкінці одне вікно перелічує, що встановлено чи оновлено і що не вдалося.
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

Якщо мод із такою назвою вже існує, виберіть один із варіантів:

- [[Update: new files over the old ones, nothing is deleted]]
- [[Replace: delete the old mod, then install]]
- [[Rename: install under another name]]

Видалений мод не потрапляє до кошика. **B** зупиняє видалення.

### Скільки модів можуть працювати одночасно

На Switch 1 зазвичай увімкнено один мод на гру. Коли ви вмикаєте інший, перший вимикається, і ви бачите [[Turned off: ]] та його назву. Мод лише з патчами не враховується.

Кілька модів працюють разом, якщо виконуються всі умови:

- у [[Kefir Settings]] увімкнено [[Low-memory mod loading]], і після цього консоль перезавантажили;
- ваш Kefir підтримує це;
- кожен мод має лише папку `romfs`.

Одночасно можуть бути ввімкнені до 30 таких модів. Мод з іншими частинами (`exefs`, `exefs.nsp`, `romfs.bin`, `manual_html`, `romfslite`, `romfsliteex`) залишається одним на гру. Якщо ви позначите кілька модів, які не можуть працювати разом, і виберете [[Enable]], Kefir Hub покаже [[Only one of these mods can be on at a time.]] і нічого не змінить.

Коли [[Low-memory mod loading]] увімкнено, права колонка також показує, як мод завантажився під час останнього запуску гри: `low memory` і час, лише час (завантажено старим способом) або `not loaded`.

### Моди, які змінюють ті самі файли

<!-- shot: games-mods-merge-question | The question after two mods that change the same archive are switched on: Not now, Yes -->

Коли кілька ввімкнених модів містять той самий файл, гра бачить файл лише першого мода. Порядок — за назвою, A перед B. Kefir Hub сам знаходить такі моди та один раз запитує, чи об'єднати файли. Виберіть [[Yes]] або [[Not now]].

<!-- shot: games-mods-merged-row | Mods tab: two mods ON and the row "Merged files of mods" with [ON] and the count of merged files -->

Після [[Yes]] у списку з'являється рядок [[Merged files of mods]]. Відтоді Kefir Hub знову об'єднує файли сам після кожної зміни модів або оновлення гри. Ваші моди не змінюються: об'єднані копії лежать у папці `enabled_!merged`.

- **A** на рядку → [[Shared files]]: кожен файл, моди, які його мають, і результат — [[merged]] або [[first mod wins]].
- **A** на рядку → [[Disable]] видаляє об'єднані файли та зупиняє запитання. [[Enable]] об'єднує знову.
- `FIX` на рядку означає, що об'єднання зупинилося або завершилося з помилкою. Натисніть **A** і виберіть [[Enable]].

Kefir Hub об'єднує архіви (`.pack`, `.sarc`, `.szs`, `.sbactorpack`, також усередині `.zs`) і таблиці розмірів *Breath of the Wild* та *Tears of the Kingdom*. Коли два моди змінюють той самий файл усередині архіву, залишається версія першого мода. Для будь-якого іншого файлу виграє перший мод.

Для об'єднання потрібен `/switch/prod.keys`. У режимі Applet Mode об'єднуються лише невеликі архіви, приблизно 7 MB; для більших запустіть Kefir Hub з його значка в меню HOME. Якщо ви бачите [[Merge failed!]], закрийте гру та спробуйте знову.

### Моди на Nintendo Switch 2

- Вкладка показує моди kaiHEN (`kaihen/contents/<title id>`) та завантажувачів ігор (NX2 Flow, N Launcher, BreRun). Права колонка називає того, хто читає мод.
- Одночасно може бути ввімкнено один мод на гру.
- Рядка [[Cheats]] немає. Патчі та чити в пакеті пропускаються.
- Коли завантажувач поклав файли гри в папку kaiHEN, вкладка нічого не показує. Відкрийте завантажувач, щоб керувати цими модами.
- [[Install as mod]] запитує [[Where to install the mod?]], коли на карті є завантажувач: [[kaiHEN: installed game]] або завантажувач.
<!-- draft
- Switch 2: the places are a tick list, one or more (NX2 Flow, N Launcher, NX2 Relink, kaiHEN). See the Switch 2 page, Mods.
-->

## Слоти збережень
Ці дії працюють зі збереженнями гри на консолі. Щоб створити резервні копії чи відновити багато ігор, скористайтеся розділом [Збереження](saves.md).

Відкрийте подробиці гри та перейдіть на вкладку [[Saves]]. Кожен рядок — це користувач або тип збереження. Сірий рядок, [[No save yet. A restore creates it.]], означає користувача, який не має збереження цієї гри.

- **X** позначає рядок, **Y** інвертує позначки.
- **A** або **+** відкриває [[Save Actions]]. Поки рядки позначено, **A** ставить і знімає позначки, а дії відкриває лише **+**.

| Дія | Що вона робить |
|---|---|
| [[Create backup]] | Створює резервні копії позначених збережень. |
| [[Restore]] | Виберіть одну резервну копію цієї гри. Її отримує кожен позначений користувач; відсутнє збереження створюється. |
| [[Backup and restore]] | Відкриває [[Saves]] лише з цією грою. |
| [[Create save slot]] | На сірому рядку: створює порожнє збереження для цього користувача. Виберіть розмір: стандартний, +16 МіБ або +64 МіБ. |
| [[Increase save size]] | Збільшує розмір збереження на 16 МіБ або 64 МіБ. Зменшити збереження неможливо. |
| [[Save information]] | Показує користувача, тип, розмір та ідентифікатор збереження. |
| [[Delete]] | Видаляє позначені збереження. Kefir Hub спочатку створює резервну копію. |

Щоб створити збереження для кількох ігор, виберіть їх у списку та виберіть **+** → [[Create save]]. Ігри, які вже мають збереження для цього користувача, пропускаються.

На Switch 2 вкладка [[Saves]] гри з файлу показує папки збережень її завантажувачів. Натисніть **+** на папці, щоб відкрити її у файловому браузері.

## Сортування, пошук і фільтри
Натисніть **+**:

- [[View]] → [[Layout]]: [[List]], [[Icon]] або [[Grid]].
- [[View]] → [[Sort]]: [[Updated]], [[Alphabetical]], [[Publisher]], [[Storage]], [[Last played]], [[Play time]], [[Size]]; [[Order]]: [[Descending]] або [[Ascending]].
- [[View]] → [[Update play time]] — зчитує загальний час гри для кожної гри з журналу консолі й сортує за ним. Запустіть це перед сортуванням за [[Play time]].
- [[Size]] сортує за встановленим розміром: основна гра, оновлення та DLC. [[Descending]] ставить найбільшу гру першою. Список може на мить зупинитися, поки Hub зчитує розміри (також для [[Storage]]).
- [[Search]] — введіть частину назви, щоб лишилися тільки відповідні ігри. [[Clear search]] знову показує всі ігри.

## Параметри

Натисніть **+** у списку ігор. Для однієї гри ви бачите ті самі пункти, що й у [[Game actions]] на її екрані відомостей. У [[Tools]] цього меню є [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]] та [[List meta records]].

Для кількох ігор ви бачите [[Dump]], [[Move to SD]], [[Move to NAND]], [[Send to another console]], [[Create save]], [[Create mods folders]], [[Reset required version]], [[Archive]] та [[Delete]].

Нижче [[LIBRARY]] містить параметри самого списку: [[Launch random game]], [[Search]], [[Clear search]], [[View]] та [[Advanced]].

| Параметр | Де шукати | Що робить | Типово |
|---|---|---|---|
| [[Layout]] | [[View]] | Як відображаються ігри. | [[Icon]] |
| [[Sort]] / [[Order]] | [[View]] | Поле й напрямок сортування. | [[Updated]], [[Descending]] |
| [[Show unavailable games]] | [[View]] | Показує ігри без встановленого вмісту або з даними, які не вдалося прочитати. | Увімк. |
| [[Hide forwarders]] | [[View]] | Ховає ярлики-форвардери. | Вимк. |
| [[Refresh]] | [[Advanced]] | Повторно сканує бібліотеку. | — |
| [[Title cache]] | [[Advanced]] | Зберігає назви й іконки ігор, щоб список відкривався швидше. | Увімк. |
| [[Delete title cache]] | [[Advanced]] | Очищає кеш; назви й іконки зчитуються заново. | — |
| [[List meta records]] | [[Tools]] | Одна гра: виводить перелік усіх встановлених записів (тип, сховище, версія). | — |

### Стиснення гри

[[Compress game]] зменшує встановлену гру. Kefir Hub спершу перевіряє кілька речей:

- Прошивка має версію 12.0.0 або новішу. Старіша не запускає стиснені ігри.
- Файл `/switch/prod.keys` є на карті та підходить до цієї консолі. Якщо ні, виберіть [[Yes, dump the keys]]: консоль перезапускається, зберігає ключі й запускається знову.
- На сховищі вистачає вільного місця під нову копію. Якщо ні, Kefir Hub показує, скільки треба звільнити, і нічого не записує.

Якщо стається інша помилка, ви бачите [[Compress failed!]] із її причиною.

## Параметри дампу
**+** → [[Advanced]] → [[Dump options]]. Параметри XCI стосуються дампів картриджів (див. [Картридж](install/gamecard.md)).

| Параметр | Що робить | Типово |
|---|---|---|
| [[Create nested folder]] | Кладе кожен дамп в окрему папку з назвою гри. | Увімк. |
| [[Name XCI folder like the file]] | Додає до назви цієї папки розширення `.xci`. | Увімк. |
| [[Trim XCI]] | Обрізає невикористане місце в кінці XCI. | Вимк. |
| [[Label trimmed XCI]] | Додає «(trimmed)» до назви обрізаного XCI. | Вимк. |
| [[Convert ticket on dump]] | Перетворює персональний квиток у дампі на загальний. | Увімк. |

## Проблеми
**Немає [[Move]] чи [[Move to SD]].** Гра вже повністю в цьому сховищі. Пропонуються лише напрямки, у яких є що переносити.

**[[Move failed!]] одразу після початку.** Найчастіше — бракує місця в цільовому сховищі. Звільніть місце або перенесіть лише одну частину: на вкладці [[Content]] натисніть на ній **A** і виберіть [[Move to SD]] або [[Move to NAND]].

**У меню немає [[Dump]].** В однієї з позначених ігор немає встановленого вмісту, який можна прочитати. Позначте лише встановлені ігри.

**[[No matching installed content to dump]].** У позначених іграх немає вибраної частини (наприклад, немає DLC).

<!-- draft v0.14.931: факт для розділу про дамп і пункт у «Проблеми». Ігри, куплені в eShop, тепер можна дампити, надсилати й репакувати: Hub читає їхній персональний тікет із консолі та перетворює на загальний (налаштування [[Convert ticket on dump]], типово увімкнене). Для цього потрібен /switch/prod.keys, знятий на цій самій консолі. Якщо Hub не може прочитати тікет, він показує [[This game cannot be copied: the console has no ticket for it that apps can read.]]. Якщо не виходить із тікетом основної гри, Hub нічого з цієї гри не копіює (оновлення чи DLC можна вивантажити окремо). Якщо не виходить лише з оновленням чи DLC, Hub пропускає цю частину й копіює решту. -->

**[[Play statistics are unavailable]].** Не вдалося прочитати журнал ігор консолі; [[Play time]] і [[Last played]] лишаються порожніми.

**У видаленої гри досі є збереження.** Так і задумано: [[Delete]] не чіпає збереження. Керуйте ними в розділі [Збереження](saves.md).
