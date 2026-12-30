# Homebrew

Вкладка [[Homebrew]] показує homebrew-застосунки (файли `.nro`) на карті пам'яті. Тут їх можна запускати,
сортувати, позначати як обрані, видаляти або додавати до HOME Menu окремою іконкою.

**Де:** перша вкладка головного екрана. З [[Tools]] натисніть **L** або **−**.

<!-- shot: homebrew-grid | Homebrew tab in the default Grid layout, one app selected, path shown in the header -->

## Які застосунки показано
- кожен `.nro` у `/switch/` та в його підпапках на один рівень нижче (наприклад, `/switch/ftpd/ftpd.nro`);
- кожен `.nro` у ваших власних папках пошуку, до двох рівнів углиб (див. [Додати папку пошуку](#add-a-search-folder)).

Файли й папки, назва яких починається з крапки, пропускаються. Список оновлюється сам, коли ви додаєте чи
видаляєте застосунок у [Файловому браузері](file-browser.md).

- Підпапка `/switch/` з кількома файлами `.nro` показує їх усі, навіть якщо один із них названо як папка.
- Картка показує в другому рядку імʼя файлу застосунку (наприклад `vktest.nro`) замість автора. Так можна відрізнити збірки одного застосунку з однаковою назвою.

## Плитки для завантаження
<!-- draft
- NXLoad, TorrentShopNX and pipensx are no longer part of the Kefir package; when the card does not have one of them, [[Homebrew]] shows its grey icon as a download tile (Switch 1 only)
- the tile says what the app is: [[Game catalog and download manager.]], [[Games, ROMs and ports from torrents.]], [[Games from RuTracker torrents.]], then [[Press to download.]]; in the [[Icon]] layout this text is in the header, in place of the path
- **A** ([[Download]]), or a second tap, downloads the app from its GitHub release in the background; the icon fills with colour from the bottom to the top, with the percent and the megabytes
- when the download is complete the app starts by itself; if you left the [[Homebrew]] tab or a window is open over it, it does not start: a message shows [[ready to start]]
- **A** during the download ([[Cancel]]) asks [[Cancel the download?]] first; only one app downloads at a time
- without internet **A** opens the Wi-Fi list
- **+** on a tile: [[THIS HOMEBREW]] with [[Download]] and [[Remove]]; [[Remove]] hides the tile for good
- an app that you delete after the download gets its grey tile again
- a copy of the app in another folder under /switch counts as installed: no tile
- TorrentShopNX and pipensx are also in [[Tools]] → [[Software]]
-->
<!-- shot: homebrew-download-tiles | Homebrew tab, Grid layout: grey download tiles with their captions, pipensx at 45 % of its download -->

## Запуск застосунку
1. Виберіть застосунок. У заголовку видно його шлях і позицію в списку.
2. Натисніть **A** ([[Launch]]). Kefir Hub закриється, і застосунок запуститься.

Те, що відкривається після виходу із застосунку, залежить від того, як ви запустили Kefir Hub:

- **З його іконки в HOME Menu** або коли Kefir Hub є вашим Homebrew Menu (`/hbmenu.nro`): Kefir Hub відкривається знову в тій самій папці, а курсор залишається на цьому застосунку.
- **Будь-якого іншого разу:** відкривається Homebrew Menu.

Деякі застосунки, як-от DBI, виходять одразу в HOME Menu. Якщо ви закриєте запущені програми з HOME Menu, Kefir Hub також закриється. Якщо ви запустите гру з Kefir Hub, гра замінить його.

Якщо серед застосунків є друга копія Kefir Hub, поки Kefir Hub є вашим Homebrew Menu, натискання **A** на ній запитує [[Keep]], [[Launch]] або [[Delete]].

**32-бітні застосунки.** На Switch 1 Kefir Hub може запускати 32-бітний homebrew. У списку є позначка `[[32-bit]]`. Відкрийте Kefir Hub з його іконки в HOME Menu або утримуйте **R** під час запуску гри. З Альбому Kefir Hub відмовляється запускати 32-бітний застосунок і пояснює чому.

- Після 32-бітного застосунку, який ви запустили з іконки Kefir Hub у HOME Menu, відкривається Homebrew Menu.
- Після 32-бітного застосунку, який ви запустили поверх гри за допомогою **R**, консоль переходить у HOME Menu.
- 32-бітний застосунок не запускається поверх гри, яка має мод ExeFS. Kefir Hub показує [[This title has an ExeFS mod. Hold R while starting a different game, or open Kefir Hub from its HOME Menu icon.]].

На Switch 2 Kefir Hub показує [[Switch 2 cannot run 32-bit homebrew.]].

## Сортування й вигляд
1. Натисніть **+** ([[Options]]).
2. Змініть [[Sort]], [[Order]], [[Layout]] або [[Show Hidden]]. Список оновиться одразу.

<!-- shot: homebrew-options | Homebrew options panel: THIS HOMEBREW section first, then FOLDERS, FORWARDER and VIEW -->

| Опція | Що робить | Типово |
|---|---|---|
| [[Sort]] | [[Updated]]: спершу ті, що запускали чи змінювали останніми. [[Alphabetical]]: за назвою. [[Size]]: за розміром файлу. Варіанти `(Star)` ставлять обрані застосунки першими | [[Alphabetical (Star)]] |
| [[Order]] | [[Descending]] або [[Ascending]]. Діє для [[Updated]] і [[Size]]; [[Alphabetical]] завжди від А до Я | [[Descending]] |
| [[Layout]] | [[List]]: по рядку на застосунок, з версією та розміром файлу. [[Icon]]: шість іконок у рядку, назву видно лише для вибраної. [[Grid]]: три плитки в рядку з іконкою, назвою, автором і версією | [[Grid]] |
| [[Show Hidden]] | Показувати також приховані застосунки | Вимкнено |

## Обрані застосунки
Перед назвою обраного застосунку стоїть ★, і він тримається вгорі списку.
Обране працює лише тоді, коли [[Sort]] — один із варіантів `(Star)`.

- Натисніть **L3** на застосунку, щоб виконати [[Star]] або [[Unstar]].
- Або натисніть **+** і виберіть [[Star]] чи [[Unstar]]. Так можна позначити й кілька вибраних застосунків.

## Вибір кількох застосунків
1. Натисніть **X** ([[Select]]) на кожному застосунку. На ньому з'явиться позначка, а курсор перейде до наступного.
2. Натисніть **Y** ([[Invert]]), щоб вибрати все невибране і зняти вибір з вибраного.
3. Натисніть **+**. Панель покаже [[SELECTED HOMEBREW]] з кількістю, і дії застосуються до всіх них.

Щоб зняти вибір із застосунку, натисніть на ньому **X** ще раз. Натискання **B**, коли вибрано застосунки, знімає вибір з усіх них, а малюнки позначок зникають; водночас Kefir Hub залишається відкритим (на відміну від натискання **B** без вибраних застосунків, яке одразу закриває застосунок).

**+** відкриває параметри, у яких дії із застосунком завжди перші: [[THIS HOMEBREW]] або, коли вибрано кілька застосунків, [[SELECTED HOMEBREW]]. Параметри сортування й вигляду йдуть після них.

## Видалення застосунку

- [[Delete]] для одного застосунку дивиться й на його папку. Якщо застосунок лежить у `/switch/<папка>/` і більше `.nro` там немає, питання показує папку та її розмір з варіантами [[Only the app]] і [[App and folder]]. Папка запущеного Kefir Hub не пропонується ніколи.
- Іконка HOME (форвардер), створена Kefir Hub для цього застосунку, видаляється разом із ним. Питання про це говорить: [[The HOME icon that starts it is deleted too.]]
- Коли вибрано кілька застосунків, питання лишається старим: видаляються лише файли `.nro`.
1. Виберіть застосунок або кілька.
2. Натисніть **+** і виберіть [[Delete]].
3. Підтвердьте кнопкою [[Delete]].

Kefir Hub видаляє файл `.nro`. Папка застосунку та інші його файли (налаштування, збереження самого застосунку)
лишаються на карті; за бажання видаліть їх у [Файловому браузері](file-browser.md).

!!! warning
    Видалення не можна скасувати.

## Зміна назви та іконки застосунку
Ця дія переписує назву та іконку, що зберігаються всередині файлу `.nro`, тож нові побачать усі лаунчери.

1. Виберіть один застосунок (інші не мають бути вибрані).
2. Натисніть **+** і виберіть [[Edit name and icon]].
3. Змініть [[App Title]]. Натисніть **A** на іконці або торкніться її, щоб вибрати нову:
   [[Local File]] (зображення з карти пам'яті) або [[SteamGridDB]] (пошук в інтернеті).
4. Виберіть [[Save Changes]].

<!-- draft v0.14.914: [[Local File]] приймає не лише картинку, а й іконку іншого `.nro`, кадр з відео та обкладинку пісні. Те саме для іконки папки. Як вибрати кадр: [Зміна іконки папки](file-browser.md#folder-icon). -->
- [[SteamGridDB]] пропонує кожну статичну картинку PNG/JPEG для гри: спершу іконки, потім обкладинки будь-якого розміру, hero-зображення й логотипи. Неквадратна картинка обрізається до центрального квадрата, без розтягування.
- У списку знайдених ігор **Y** ([[Search]]) відкриває клавіатуру з поточним текстом ([[Search SteamGridDB]]) і шукає знову.
- Якщо гра не знайдена, Kefir Hub каже [[No game by this name on SteamGridDB]] і одразу відкриває клавіатуру. Гра без картинок дає [[No pictures for this game on SteamGridDB]].
- Вибрана картинка відкривається в редакторі обрізання (масштаб, переміщення; **A** [[Apply]]), тож іконкою може стати лише її частина.
- Одночасно завантажується до 10 картинок. Якщо їх більше, спершу завантажується 5, а [[Load more]] додає ще по 5 (якщо лишилося б 1–3, вони завантажуються разом з попередньою партією).
- Знайдені ігри й завантажені картинки зберігаються до перезапуску Kefir Hub: повторний вхід не завантажує їх знову.

<!-- shot: homebrew-edit-name-icon | Edit name and icon screen with title field and icon preview -->

## Папки

Папки у розділі [[Homebrew]] віртуальні: вони лише групують програми в цьому списку й не переміщують жодних файлів на карті пам'яті, оскільки багато програм шукають свої файли за фіксованим шляхом у `/switch`. На верхньому рівні папки показуються першими разом із кількістю програм у кожній; вкладених папок усередині папок немає. Одна програма може належати кільком папкам одночасно, а верхній рівень `[[Homebrew]]` теж вважається папкою, тому програма може залишатися на верхньому рівні й водночас бути в папці.

<!-- shot: homebrew-folders | Homebrew tab, top level: folder rows "Demo Tools" (icons of its two apps) and "Emulators" (its own icon) before the apps -->

<!-- draft
- An open folder takes the whole screen, on a sheet of frosted glass over the top level: icons of the same size and in the same places as on the top level, in the layout of the Homebrew menu ([[List]], [[Icon]], [[Grid]]).
- The title is the name of the folder, and the line above it shows `Homebrew ›`: that is where **B** goes.
- Only **B** leaves a folder: [[Tools]] is not beside it, so the **R** hint and the page strip are off there, and a sideways drag does nothing. **R** turns the pages of a long list.
-->

Натисніть **A** для пункту [[Open]], щоб увійти в папку, або **B**, щоб повернутися на верхній рівень. Щоб створити папку на верхньому рівні, натисніть **+** і виберіть [[New folder]], а потім введіть назву.

Дії з папками розміщені в окремому розділі [[FOLDERS]] меню параметрів — перед пунктом [[Delete app]]. Кожна дія має власну іконку: папка з двома аркушами для [[Copy to folder]], зі стрілкою для [[Move to folder]], з мінусом для [[Remove from this folder]] та з плюсом для [[New folder]]. Пункт [[New folder]] також доступний у розділі `THIS FOLDER` на рядку папки.

На програмі або на кількох програмах, вибраних кнопками **X** чи **Y**, натисніть **+**:

* [[Copy to folder]] — програма залишається на своєму місці й додатково з'являється у вибраній папці.
* [[Move to folder]] — програма переміщується до вибраної папки та зникає з поточного списку на екрані.

У списку папок також є верхній рівень [[Homebrew]] і пункт [[New folder]]. Усередині папки натискання **+** на програмі додатково відкриває [[Remove from this folder]]; якщо програма залишається без жодної папки, вона повертається на верхній рівень.

Натисніть **+** на рядку папки, щоб відкрити розділ `THIS FOLDER` із пунктами [[Open]], [[Edit name and icon]], [[Remove icon]] (з'являється лише тоді, коли папка має власну іконку), [[New folder]] та [[Delete]].

<!-- shot: homebrew-folder-options | Homebrew options panel on a folder row: THIS FOLDER section with Open, Edit name and icon, Remove icon, New folder, Delete -->
<!-- shot: homebrew-copy-to-folder | Copy to folder list for an app: Demo Tools, Emulators, New folder -->

Пункт [[Edit name and icon]] відкриває той самий редактор, що й для програми, але без параметрів `FORWARDER`. Якщо папка не має власної іконки, її рядок показує зменшені іконки програм у папці: одна програма майже заповнює область іконки, від 2 до 4 програм виводяться сіткою 2x2, а від 5 програм — сіткою 3x3 (перші 9 програм). Порожня папка показує силует папки.

Пункт [[Delete]] на папці спочатку запитує підтвердження й видаляє лише саму папку — її програми залишаються в [[Homebrew]]. Список папок зберігається у файлі `/config/kefir/homebrew_folders.txt`, а іконки папок — у каталозі `/config/kefir/homebrew_folders/`.

<!-- draft
- the icons in a folder are ready at once when it opens
- the same folders, order and stars show in Kefir Shell when its option «Синхронізувати папки й порядок з Kefir Hub» is on (Kefir Shell settings; on by default when Kefir Hub is on the card); a change made there shows here within 5 seconds
- in a folder **+** opens the normal options without moving or reopening the folder
- [[Remove from this folder]] removes only membership, leaving the NRO and other memberships; [[Delete app]] deletes the actual NRO after confirmation
-->
<!-- shot: homebrew-folder-open | An open folder on frosted glass over the top level: apps in the grid, the title is the folder, only B leads back -->

## Сортування за категоріями
<!-- draft
- NXLoad, TorrentShopNX, pipensx, Tinfoil, Goldleaf and CyberFoil belong in [[Installers]]; DBI belongs in [[Tools]]. [[Sort by category]] reclassifies previously auto-sorted apps.
- Kefir Hub knows the category of many apps (by file name, EmuRadar package directory, then app name): ports, recompilations, decompilations, emulators, games, tools, [[Installers]]; an app it does not know stays where it is; folders are virtual, no file moves
- first start of the [[Homebrew]] tab with this version: a small panel [[One moment, putting things in order]] while apps and download tiles go into folders; a folder is made for two or more apps of a category (one is enough when the folder exists); starred apps, hidden apps, the Kefir Updater tile and apps that you placed yourself stay
- then a question: [[Keep the folders]] (also **B**) or [[Put everything back]]; after the next restart of the console it asks once more (after "put back": [[Sort your apps into folders by category?]] [[Leave it as it is]] / [[Sort into folders]]), then never again
- [[Put everything back]] removes only what the automatic sort did: your own folders and moves stay; it also turns off the switch below ([[Keep the folders]] leaves the switch as it is, [[Sort into folders]] turns it on)
- every move by the sort is shown: the icons fly in an arc into the folder row, one after the other, and the other rows slide to their new places; the folder bumps, and its picture and app count change when an icon lands; when the folder row is off screen, the icon flies to that edge of the list; [[Put everything back]] plays it backwards; the first sort is slower and higher, the others are quick; any button or touch ends the flight at once (not under the panel of the first sort)
- [[Sort new apps automatically]] (**+**, VIEW; on by default): a new app is visible for a moment on the top level, then goes into the folder of its category, together with apps of that category that wait; an update of an app is not a new app
- [[Sort by category]] (**+**, VIEW; top level): also reclassifies apps previously placed automatically if their category changed; sorts every app on the top level, also the ones you took out of a folder, not starred ones; with apps marked by **X** it sorts exactly these apps, also starred or in the folder on screen; a message shows how many moved and how many have no known category; no undo
- an app that you take out of a folder ([[Remove from this folder]], [[Move to folder]] → [[Homebrew]], folder [[Delete]]) is not sorted back automatically
- a renamed category folder still gets the apps of its category; a folder with the category's name is used when it exists
-->
<!-- shot: homebrew-sort-panel | Homebrew tab after the first tidy: small panel with a progress bar over the folder rows -->
<!-- shot: homebrew-sort-question | Question after the first tidy: Keep the folders / Put everything back -->
<!-- shot: homebrew-sort-again | The same question after the restart of the console, without the last sentence -->
<!-- shot: homebrew-sort-back | Question after the restart when the apps were put back: Leave it as it is / Sort into folders -->

## Передати програму на іншу консоль
Натисніть **+** і виберіть [[Send to another console]]. Hub запакує всю папку програми (наприклад, `/switch/<програма>`) в один `.zip` і запропонує її по Wi-Fi. `.nro`, що лежить просто в `/switch`, надсилається окремо. На іншій консолі відкрийте [[Console Transfer]] → [[Receive files]]. Див. [Перенести файли й папки](console-transfer.md#move-files-and-folders). Консоль-відправник показує смугу для кожного файлу під час передачі.

## Додати застосунок до HOME Menu (форвардер)
Форвардер — це іконка в HOME Menu, яка запускає homebrew напряму, без Homebrew Menu.
Він запускає застосунок у режимі тайтла, з усією пам'яттю. Форвардери працюють лише на Switch 1.

!!! warning
    Форвардер встановлюється як гра. Встановлення будь-чого, крім офіційного контенту, може призвести до бану
    консолі, коли вона вийде в мережу.

1. Виберіть один застосунок (інші не мають бути вибрані).
2. Натисніть **+** і виберіть [[Install Forwarder]] у розділі [[FORWARDER]].
3. На sysMMC Kefir Hub спершу показує попередження про бан. Виберіть [[Install]], щоб продовжити. Див. [Попередження про бан на sysMMC](install/index.md#ban-warning).
4. Якщо [[Ask every time]] вимкнено, форвардер створюється одразу з типовими опціями.
   Якщо ввімкнено, відкривається редактор форвардера: змініть назву, автора, версію чи іконку й виберіть [[Create Forwarder]].
5. Поверніться в HOME Menu. Нова іконка вже там.

| Опція | Що робить | Типово |
|---|---|---|
| [[Ask every time]] | Відкривати редактор форвардера для кожного форвардера замість використання типових значень | Вимкнено |
| [[Forwarder options]] | Типові значення для нових форвардерів. Також у [[Settings]] → [[Homebrew]] → [[Forwarders]] | див. нижче |
| [[Profile Selection]] | Питати, який профіль користувача використати під час запуску форвардера | Вимкнено |
| [[Address Space]] | Розкладка пам'яті, яку отримує застосунок, див. нижче | [[Automatic]], що означає 39-bit |
| [[CPU Cores]] | 3 або 4 ядра процесора для застосунку. Четверте ядро спільне із системою і може спричиняти підгальмовування | 3 ядра |
| [[Screenshots]] | Дозволяти знімки екрана, поки працює застосунок | Увімкнено |
| [[Video Capture]] | Дозволяти запис відео, поки працює застосунок. Потребує [[Screenshots]] | Увімкнено |
| [[svcDebug]] | Дозвіл налагодження для застосунку | [[Automatic]] |

**Розкладка пам'яті.** Змінюйте її лише тоді, коли цього потребує застосунок:

- 39-bit підходить майже для кожного застосунку.
- 36-bit — для деяких старих застосунків.
- 32-bit і 32-bit (no alias) — для застосунків, яким потрібна фіксована низька адреса, наприклад Wine-NX або Box64. 32-бітний застосунок пропонує лише ці два варіанти.
- [[42-bit]] — найширший варіант. Він потребує прошивки 23.0.0 або новішої. Якщо іконка в HOME Menu не відкривається, видаліть її та створіть знову з 39-bit.

**Емулятори 3DS і PS Vita.** Починаючи з v0.14.778, 32-бітний застосунок, який запитує розкладку пам'яті Nintendo 3DS, PS Vita або одну велику купу, отримує її сам. Новий форвардер для такого емулятора має [[CPU Cores]] у значенні 4. Це працює з Atmosphère від Kefir; інша Atmosphère ігнорує цей запит. Якщо ви створили форвардер у старішому Kefir Hub, створіть його знову.

Після встановлення Kefir Hub зчитує нову іконку назад із системи. Якщо не може цього зробити, показує помилку з кодом.

Також можна створити форвардер для будь-якого `.nro` або для ROM гри у [Файловому браузері](file-browser.md#make-a-forwarder).

## Додати папку пошуку
Kefir Hub може показувати застосунки з інших папок, крім `/switch/`.

1. Перейдіть до [[Tools]] → [[Settings]] → [[Homebrew]] → [[Program folders]].
2. Виберіть [[Add folder]] і вкажіть папку на карті пам'яті.

Або у [Файловому браузері](file-browser.md) наведіть курсор на папку (нічого не вибираючи), натисніть **+**,
виберіть [[Advanced]], а потім [[Add to Homebrew Search Paths]].

Щоб прибрати папку пошуку, виберіть її в [[Program folders]] або скористайтеся пунктом
[[Delete Homebrew Search Paths]] у Файловому браузері.

## Інше в панелі опцій
Панель опцій вкладки [[Homebrew]] має також пункти розділу [[Install & Share]] ([[Web Server]], [[Mount MTP]],
[[PC Install (USB)]], [[Ownfoil]]) і розділу налаштувань ([[Install Title Mode forwarder]], [[Settings]]).
Див. [Встановлення ігор](install/index.md) і [Спільний доступ](sharing.md).

## Проблеми
**Застосунку немає в списку.** Перевірте, що файл має розширення `.nro` і лежить у `/switch/` або на одну папку
нижче. Для глибших папок потрібна [папка пошуку](#add-a-search-folder). Назви, що починаються з крапки, пропускаються.

**У застосунку немає іконки.** Kefir Hub показує лише іконки розміром 256 × 256 пікселів. Замість інших видно
типове зображення.

**У списку є «Kefir Updater».** Kefir Updater замінено на [[Updater]] у [[Tools]]. Плитка з рядком [[Run to update Kefir]] залишається для користувачів старого Kefir Updater. Натисніть **A** на ній, щоб побачити шлях до [[Tools]] → [[Updater]] та відкрити його — після цього плитка назавжди зникне зі списку. Або відкрийте [[Options]] (натисніть **+**) на плитці та виберіть [[Remove]], щоб прибрати її одразу; назад вона не повернеться.

**Застосунок прихований, і я не можу його показати.** Увімкніть [[Show Hidden]]. У Kefir Hub немає команди, щоб
приховати чи показати застосунок. Приховані застосунки позначено у `/config/kefir/playlog.ini`: рядок `hidden`
під шляхом застосунку. Видаліть цей рядок, щоб застосунок знову з'явився.
