# [[Settings]]

Налаштування визначають, як працює сам Kefir Hub: мова, оновлення, мережеві сервери, типові параметри встановлення і дампу.
Перемикачі Kefir для всієї консолі — окремий екран, див. [Налаштування Kefir](kefir-settings.md).

**Де:** [[Tools]] → [[Settings]]. Також: у розділі [[Tools]] натисніть **+** ([[Install & Share]]) → [[Settings]].

<!-- shot: settings-overview | Settings screen, General category selected on the left, its options on the right -->

## Як пересуватися екраном налаштувань {#move-around-the-settings-screen}

У лівій колонці — категорії, у правій — параметри вибраної категорії.
Кожен параметр має назву, короткий опис під нею і поточне значення праворуч.

1. Натискайте **D-pad** вгору і вниз, щоб вибрати категорію.
2. Натисніть **D-pad** вправо (або **A**), щоб перейти до параметрів.
3. Натисніть **A** на параметрі. Перемикач «увімк./вимк.» змінюється одразу; інші параметри відкривають список або клавіатуру.
4. Параметри-папки відкривають підсторінку в правій колонці. **B** повертає на рівень вище.
5. **D-pad** вліво або **B** повертає до категорій, ще одне **B** закриває [[Settings]].

**L** і **R** гортають сторінку, **ZL** і **ZR** переходять до першого й останнього пункту. Сенсорний екран теж працює.

Зміни записуються на карту пам'яті одразу. Кнопки «Зберегти» немає.

## [[General]] {#general}

| Параметр | Що робить | Типово |
|---|---|---|
| [[Auto-update]] | Підсторінка: як встановлюються нові версії Kefir Hub. Див. [Оновлення Kefir Hub](#update-kefir-hub). | |
| [[Language]] | Мова інтерфейсу. Після зміни Kefir Hub питає [[Restart Kefir Hub?]]; виберіть [[Restart]], щоб мова змінилася всюди. | Питає під час першого запуску |
| [[Text scroll speed]] | Як швидко прокручуються довгі написи: [[Slow]], [[Normal]], [[Fast]]. | [[Normal]] |
| [[L button on the main screen]] | Що **L** відкриває або запускає на вкладці [[Homebrew]]. Див. [Кнопка L на головному екрані](#l-button). | [[Off]] |
| [[12 Hour Time]] | Показує годинник у 12-годинному форматі. | Вимк. |
| [[Clock sync]] | У фоні звіряє годинник консолі з сервером точного часу в інтернеті. | Увімк. |
| [[Logging]] | Записує журнал у `/config/kefir/log.txt`. Сповільнює Kefir Hub; вмикайте лише для звіту про проблему. Див. [Як отримати журнал](troubleshooting.md#get-the-log). | Вимк. |
| [[Do not send error reports]] | Забороняє Kefir Hub надсилати розробнику звіт, коли виникає неочікувана помилка. Див. [Надіслати звіт про помилку](troubleshooting.md#send-an-error-report). | Вимк. |
| [[Scripted input]] | Для розробників: Kefir Hub натискає кнопки, перелічені у файлі `/config/kefir/demo/input.txt` на карті пам'яті (одна назва кнопки в рядку: A, B, X, Y, L, R, ZL, ZR, Plus, Minus, L3, R3, Up, Down, Left, Right; `wait N` робить паузу на N секунд; `dump` записує відкриті екрани в `state.txt` у тій самій папці; `shot` зберігає екран як `shot.jpg` у тій самій папці). Файл зчитується і видаляється за мить. У звичайній роботі тримайте вимкненим. | Вимк. |
| [[About]] | Показує встановлену версію і примітки до найновішого випуску. | |
| [[Restart Kefir Hub]] | Закриває і знову відкриває Kefir Hub. | |
| [[Exit]] | Закриває Kefir Hub. | |

<!-- draft
- new toggle [[Do not send error reports]] after [[Logging]] in [[General]], default Off: by default an error box sends a report to the developer by itself; On = nothing is sent and the box shows no status line
- the log is part of a report only while [[Logging]] is on
- STATE (v0.14.734): the receiving server is not switched on yet; until it is, the box shows no status line
-->

<!-- shot: settings-do-not-send-error-reports | Settings, General category, the Do not send error reports toggle (no PNG needed) -->

<!-- draft
- new interface language Hungarian (Magyar) in the [[Language]] list; the translation is partial for now, so strings that are not translated yet show in English
-->

### Кнопка L на головному екрані {#l-button}

**Де:** [[Settings]] → [[General]] → [[L button on the main screen]]

<!-- draft
- the row shows the current choice, or [[Off]]; **A** opens a page with the choices
- [[Off]] (default): **L** on the [[Homebrew]] tab turns the page in the list, as before
- under [[Tools]]: every tile of the [[Tools]] tab; [[Game Tools]], [[Software]], [[Tools]] and [[Console Transfer]] open a page of their rows, with [[The whole menu]] first
- under [[Install & Share]]: [[Install & Share]] (the panel), [[Web Server]], [[MTP]], [[FTP]], [[PC Install (USB)]], [[Ownfoil]]
- the current choice has a green tick; a menu row has the tick when the choice is the menu or one of its rows
- **A** on a row picks it and closes the page (and the menu page above it); **B** goes back without a change
- on the [[Homebrew]] tab the footer shows **L** with the name of the choice; **R** still opens [[Tools]]; on the [[Tools]] tab **L** still goes back
- [[MTP]] and [[FTP]]: **L** turns the server on when it is off and off when it is on, with a notification ([[MTP started]], [[MTP stopped]], [[FTP started]], [[FTP stopped]])
- [[Web Server]] needs the internet: offline, **L** first tries to connect, and says so with a retry when it cannot
- [[Remove parental controls]] is not in the list: it acts at once, without a question
- [[Kefir Settings]] is in the list only on Kefir; a choice that is not on the console works as [[Off]]
-->

<!-- shot: settings-l-button | the L button page: Off ticked, the Tools tiles, Install & Share -->

### Оновлення Kefir Hub {#update-kefir-hub}

Kefir Hub перевіряє наявність нової версії під час запуску і знову щоразу, коли мережа зʼявляється після того, як консоль була офлайн. Перевірка не виконується, поки оновлення знайдено, завантажується або встановлюється.

- Заголовок вікна [[Updating]] показує стару й нову версії («0.14.160 -> 0.14.161»). Рядки під ним кажуть лише [[Downloading]] і [[Installing]].
- Оновлення, яке ви прийняли на екрані ([[Ask]] → [[Update]] або [[Update Kefir Hub]] в [[About]]), після встановлення саме перезапускає Kefir Hub.
- Тихе оновлення ([[Silent]]) питає, коли воно готове: [[Kefir Hub was updated to]] <версія>, [[The new version runs after a restart. Restart now?]] з варіантами [[Later]] / [[Restart Kefir Hub]].

<!-- draft (v0.14.395): What's new in the restart prompt
- The [[Silent]] restart prompt has a third button on the upper row: [[What's new]] (**Y**). Lower row: [[Later]] | [[Restart Kefir Hub]].
- [[What's new]] shows the release notes from the running version up to the one just installed (English). **B** returns to the restart prompt.
- The [[Ask]] prompt has the same button; see Updater → Kefir Hub update.
-->

**Де:** [[Settings]] → [[General]] → [[Auto-update]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[When to install]] | [[Off]]: не перевіряти. [[Silent]]: завантажити у фоні, наступний запуск відкриє нову версію. [[Ask]]: коли знайдено нову версію, показати вікно з кнопками [[Later]], [[Skip this update]] і [[Update]]. | [[Silent]] |
| [[Update now]] | Значення показує стан: [[Up to date]], [[Checking...]], номер версії, якщо вона чекає, [[Updating]], [[Failed]] або [[Ready — restart]]. Натисніть **A**, щоб завантажити версію, що чекає, повторити невдале завантаження або перезапуститися в уже завантажену. | |
| [[Skipped version]] | З'являється лише після пропуску версії. Натисніть **A**, щоб Kefir Hub знову про неї запитав. | |

<!-- draft
- [[Update now]] is no longer in [[Settings]] → [[General]] → [[Auto-update]]: update Kefir Hub by hand in [[Updater]] → [[Apps]] → Kefir Hub (**A**, the row shows the percent, then [[Press A to restart]]); see "Update apps"
-->

Kefir Hub перевіряє наявність нової версії один раз за запуск, на старті. Якщо мережа з'явиться пізніше, повторної
перевірки не буде. У режимі [[Silent]] нова версія, знайдена на старті (за наявності інтернету), одразу
завантажується у фоні. У заголовку з'являється смуга [[Updating]], вікна не відкриваються. Нова версія запуститься
наступного разу, а [[Update now]] тоді показуватиме [[Ready — restart]].

Вікно [[About]] показує версію, примітки до випуску і кнопку [[Update Kefir Hub]] або [[Restart Kefir Hub]], коли є новіша версія або її вже завантажено. Якщо примітки не завантажилися, натисніть **X** ([[Refresh notes]]).

<!-- shot: settings-about | About Kefir Hub window with version and release notes -->

## [[Homebrew]] {#homebrew}

| Параметр | Що робить | Типово |
|---|---|---|
| [[Homebrew Search Paths]] | Підсторінка: додаткові папки на карті пам'яті, де шукати homebrew-програми, окрім `/switch`. [[Add folder]] додає папку; виберіть папку, щоб її прибрати. Див. [Homebrew](homebrew.md). | немає |
| [[Forwarders]] | Підсторінка: типові параметри форвардерів для HOME Menu. Див. [Типові параметри форвардерів](#forwarder-defaults). | |
| [[Replace hbmenu on exit]] | Під час виходу Kefir Hub копіює себе замість `/hbmenu.nro`, тож Альбом відкриває Kefir Hub. Коли ви вимикаєте параметр, Kefir Hub пропонує [[Restore hbmenu?]]; виберіть [[Restore]], щоб повернути оригінальне hbmenu з `/switch/hbmenu.nro`. | Вимк. |

### Типові параметри форвардерів {#forwarder-defaults}

**Де:** [[Settings]] → [[Homebrew]] → [[Forwarders]]

<!-- draft
- [[Address space]] / [[Address Space]] has a new value [[42-bit]] (the widest; DBI calls it "42 Bit"); it needs firmware 23.0.0 or newer: on an older firmware a 42-bit forwarder does not start
- [[Automatic]] means 39-bit (0.14.241; in 0.14.232-240 it was 42-bit on firmware 23.0.0+, and such a HOME tile did not start on 23.0.1 / Atmosphère 1.12.1); the default stays [[Automatic]]; a tile made with 42-bit that does not open: delete it and make it again
- in the forwarder editor the value cycles 42-bit → 39-bit → 36-bit → 32-bit → 32-bit (no alias) → back to 42-bit; 42-bit is a choice on purpose, the hint says it may not start
-->
| Параметр | Що робить | Типово |
|---|---|---|
| [[Ask every time]] | Відкриває редактор форвардера щоразу, замість типових параметрів нижче. | Вимк. |
| [[Address space]] | [[Automatic]] (39 біт), [[36-bit]] для сумісності, [[39-bit]], або [[32-bit]] / [[32-bit (no alias)]] для застосунків на кшталт Wine-NX чи Box64. | [[Automatic]] |
| [[CPU cores]] | [[3 cores]] або [[4 cores]]. Вибір 4 ядер показує попередження: ядро 3 спільне із системними службами, деякі програми можуть гальмувати. | [[3 cores]] |
| [[Profile selection]] | Питає профіль користувача під час запуску форвардера. | Вимк. |
| [[Screenshots]] | Дозволяє кнопці Capture робити знімки екрана у форвардері. | Увімк. |
| [[Video capture]] | Дозволяє записувати відео утриманням Capture. Потрібен увімкнений [[Screenshots]]. | Увімк. |
| [[svcDebug]] | Дозвіл налагодження ядра: [[Automatic]] (вмикається з Atmosphère 1.8.0 і новіших), [[Enabled]], [[Disabled]]. | [[Automatic]] |
| [[SteamGridDB API key]] | Ваш ключ для пошуку іконок форвардерів. Консоль показує QR-код; відкрийте його на телефоні й вставте ключ. Коли ключ уже є, **A** пропонує [[Remove]] або [[Replace]]. | [[Not set]] |

## [[Saves]] {#saves}

Параметри екрана [[Saves]]: що він показує, куди йдуть резервні копії і синхронізація через WebDAV.
Усі вони описані на сторінці [Збереження](saves.md).

| Параметр | Типово |
|---|---|
| [[Installed game saves]] | Увімк. |
| [[Deleted game saves]] | Увімк. |
| [[Backups]] | Вимк. |
| [[Default location]] | перше сховище у списку |
| [[Compress backup]] | Увімк. |
| [[Auto backup on restore]] | Увімк. |
| [[Save Backup Search Paths]] (підсторінка) | немає |
| [[Auto-sync after backup]] | Увімк. |
| [[Include remote backups]] | Вимк. |
| [[Save sync location]] | [[None]] |

## [[Appearance]] {#appearance}

| Параметр | Що робить | Типово |
|---|---|---|
| [[Theme]] | Вибір теми Kefir Hub зі встановлених. Див. [Теми](themes.md). | Default |
| [[Animated waves]] | Анімовані хвилі в нижній панелі. | Увімк. |
| [[Animated background (Onyx)]] | Рухомі топографічні лінії за меню. Лише з темою «Onyx». | Увімк. |
| [[Kefir Hub theme options]] | Підсторінка з [[Select Theme]] і [[12 Hour Time]] — ті самі параметри, що [[Theme]] вище і в [[General]]. | |

## [[Network]] {#network}

Сервери, через які комп'ютер бачить консоль. Докладно: [Обмін файлами з ПК](sharing.md).

<!-- draft (v0.14.485): [[Network]] has a new option [[Saves in web server]] (default Off, Switch 1); [[FTP settings]] has a new option [[Show Saves]] (default Off, Switch 1). Details: sharing.md#ftp-settings and sharing.md#web-page -->

| Параметр | Що робить | Типово |
|---|---|---|
| [[FTP]] | Запускає FTP-сервер у фоні. | Вимк. |
| [[FTP settings]] | Підсторінка: [[Anonymous (no login)]] (типово увімк.), [[Username]], [[Password]], [[Port]] (типово 5000). Див. [Обмін файлами](sharing.md). | |
| [[MTP]] | Запускає MTP-сервер (USB-кабель до ПК) у фоні. Вмикання MTP вимикає [[USB storage]], бо обом потрібен USB-порт. | Увімк. |
| [[MTP storages]] | Підсторінка: які диски бачить ПК через MTP, їхні назви, формат дампу ігор і додаткові папки. Див. [Обмін файлами](sharing.md). | |
| [[PC Install on connect]] | Коли під'єднано комп'ютер, Kefir Hub кілька секунд шукає програму USB-встановлення (DBI Backend, ns-usbloader, Goldleaf) і відкриває [[PC Install (USB)]], якщо вона відповідає. Інакше, як і раніше, запускається MTP. Див. [Встановлення з ПК через USB](install/usb.md#auto-open). | Увімк. |
| [[Nxlink]] | Дозволяє надсилати файли `.nro` з ПК програмою nxlink (для розробників homebrew). | Увімк. |

<!-- draft (v0.14.409): З’єднання для завантаження
- новий рядок [[Upload connections]] у [[Settings]] → [[Network]], після [[Nxlink]]: [[Off]] (типово), 2, 3, 4, 6, [[Auto]]; **A** відкриває список
- [[Auto]]: сторінка сама підбирає кількість з’єднань (від 1 до 6), вимірюючи швидкість завантаження
- лише веб-сервер: браузер надсилає один файл частинами по 1 МБ через кілька з’єднань одразу (по Wi-Fi може бути швидше); [[Off]] = одне з’єднання, як раніше; діє з наступного завантаження; гра, що встановлюється прямо з браузера, йде тими самими з’єднаннями: частини читаються по порядку, поки приходять
-->

<!-- draft (v0.14.472): USB 3.0 на Switch 2
- лише Switch 2: рядок [[USB 3.0]] у [[Settings]] → [[Network]], поруч із [[PC Install on connect]] (з v0.14.754 є і на Switch 2, лише для оновлень ігор); перемикач, типово = власне налаштування консолі (Увімк.)
- він змінює власний системний прапорець консолі для порту USB (не Atmosphère, якого на Switch 2 немає); Вимк. = порт підключається до ПК лише як USB 2.0, якщо MTP не працює з деякими кабелями чи портами
- після зміни діалог каже, що налаштування збережено і воно запрацює лише після перезавантаження, та питає, чи перезавантажити зараз: [[Later]] або [[Reboot]]
-->

## [[Sources]] {#sources}

Мережеві розташування і USB-диски, з яких можна переглядати файли і встановлювати. Докладно: [Файловий менеджер](file-browser.md).

| Параметр | Що робить | Типово |
|---|---|---|
| [[+ Add network location]] | Додає розташування SMB, NFS, WebDAV, FTP або HTTP. Для FTP поле [[Server IP / Hostname]] приймає «хост:порт» (наприклад 192.168.1.5:2121): цифри після двокрапки стають портом і записуються в рядок [[Port]] з повідомленням [[Port taken from the address:]]. Голу адресу IPv6, порт 0 або понад 65535 лишає як введено. Рядок [[Port]] питає лише цифровою панеллю консолі (1–5 цифр). WebDAV і HTTP тримають порт усередині URL. | |
| *кожне збережене розташування* | **A** відкриває його у файловому менеджері (або сторінку редагування, якщо його ще не налаштовано). **+** ([[Options]]) пропонує [[Connect]], [[Edit]], [[Rename]], [[Test Connection]], [[Properties]], [[Delete]]. | |
| [[USB storage]] | Підключає USB-диски, вставлені в консоль, поруч із картою пам'яті. Вмикання вимикає [[MTP]]. | Увімк. |

За замовчуванням увімкнені і [[MTP]], і [[USB storage]]: комп'ютер на кабелі отримує MTP, а USB-диск монтується.
| [[USB storage read-only]] | Захищає підключені USB-диски від змін. Вимкніть, щоб записувати, перейменовувати, видаляти і встановлювати на них. | Вимк. |
| *кожен підключений диск* | Показує, чи диск підключено лише для читання, чи з записом. | |

<!-- TODO(verify): does changing USB storage read-only apply to a drive that is already connected, or only after reconnecting it? -->

<!-- shot: settings-sources | Sources category with one network location and one USB drive listed -->

## [[Install]] {#install}

Поведінка встановлення і запобіжники. Що робить кожен параметр — на сторінці [Встановлення](install/index.md).

!!! warning
    Встановлення ігор може призвести до бану консолі. На sysMMC Kefir Hub попереджає перед кожним встановленням.

| Параметр | Типово |
|---|---|
| [[Ban warning on sysMMC]] | Увімк. |
| [[Install location]] | [[Automatic]] |
| [[Allow downgrade]] | Вимк. |
| [[Several updates of one game]] | [[Newest]] |
| [[Skip if already installed]] | [[Skip]] |
| [[Save options globally]] | Увімк. |
| [[Boost CPU during transfer]] | Увімк. |
| [[Screen off (Minus)]] (підсторінка) | див. [нижче](#screen-off-during-installs) |
| [[Install tickets only]] | Вимк. |
| [[Skip base game]] | Вимк. |
| [[Skip game updates]] | Вимк. |
| [[Skip DLC]] | Вимк. |
| [[Skip DLC updates]] | Вимк. |
| [[Skip tickets]] | Вимк. |
| [[Skip NCA hash verify]] | Увімк. |
| [[Skip RSA header verify]] | Увімк. |
| [[Skip RSA NPDM verify]] | Увімк. |
| [[Ignore origin flag]] | Вимк. |
| [[Convert ticket on install]] | Увімк. |
| [[Convert to standard crypto]] | Вимк. |
| [[Re-encrypt to master key 0]] | Вимк. |
| [[Lower required firmware]] | Увімк. |
| [[Start without linked account]] | Вимк. |
| [[Allow screenshots]] | Вимк. |
| [[Allow video capture]] | Вимк. |

Останні три змінюють обмеження кожної встановленої гри (див. [Обмеження гри](games.md#game-restrictions)); потрібні сигпатчі.

[[Boost CPU during transfer]] пришвидшує встановлення, але знижує частоту графіки, тож під час передачі екран
може здаватися завислим. Див. [Kefir Hub ніби завис](troubleshooting.md#kefir-hub-looks-frozen-during-a-transfer).

### Вимкнення екрана під час встановлення {#screen-off-during-installs}

**Де:** [[Settings]] → [[Install]] → [[Screen off (Minus)]]

Поки працює черга встановлення, натисніть **−**, щоб пригасити екран. Ці параметри визначають, що станеться.

| Параметр | Що робить | Типово |
|---|---|---|
| [[Minus button]] | [[Lower brightness]], [[Turn off backlight]] або [[Screensaver]] (чорний екран з невеликим рухомим табло). | [[Screensaver]] |
| [[Inactivity timeout]] | Сам вмикає режим вимкненого екрана, якщо під час встановлення ви нічого не натискали: [[Off]], 30 с, 1, 2, 5 або 10 хвилин. Після завершення черги екран завжди вимикається через 60 с без натискань. | [[Off]] |
| [[Brightness]] | Яскравість панелі в пригашеному режимі: 1–50 %. Не діє, коли підсвітку вимкнено. | 10 % |
| [[OLED mode]] | Порожня частина смуги прогресу лишається чорною, світяться лише корисні пікселі. | Увімк. |
| [[Preview]] | Показує заставку з реальною яскравістю. Будь-яка кнопка закриває. | |
| [[Show on screensaver]] | Окремий перемикач для кожного пункту: [[Clock]], [[Status]], [[Package counter]], [[Current file]], [[Progress bar]], [[Average speed]], [[Time remaining]], [[Elapsed time]], [[Battery]], [[Errors]], [[Speed graph]]. | усі увімк. |

<!-- draft
- новий пункт [[Screen type]] у цій таблиці, після [[OLED mode]]: [[Auto]], OLED, LCD; типово [[Auto]]
- [[Auto]] розпізнає лише модель Switch OLED (за типом апаратури); рядок показує «[[Auto]] (OLED)» або «[[Auto]] (LCD)»
- OLED обирають для неоригінальної OLED-панелі (Retro Remake SUPER7 OLED, SUPER5 OLED на Lite): Hub не може прочитати панель
- на OLED заставка розряду в калібруванні батареї світить увесь екран майже білим, відтінки повільно змінюються, цифри темні (світлий піксель OLED споживає енергію); на LCD заставка лишається чорною з яскравістю 100 %
- під час розряду заставка не зважає на [[Minus button]] і [[Brightness]]: це сторінка з цифрами на повній яскравості
- нове у v0.14.336: [[Inactivity timeout]] вмикає режим вимкнення екрана і тоді, коли відкрите мале вікно передавання (копіювання через MTP на ПК чи з ПК, встановлення з черги, завантаження оновлення); будь-яка кнопка повертає вікно; згорнуте вікно режим не вмикає
- (v0.14.536) новий рядок [[Idle screensaver]]: коли в Hub нічого не виконується і ви нічого не натискаєте, він показує рухомий годинник із датою та зарядом батареї; [[Off]], 30 с, 1, 2, 3, 5 або 10 хв; типово 3 хв (з v0.14.537); будь-яка кнопка повертає екран; консоль, як і раніше, засинає за власним таймером
- (v0.14.537) [[Inactivity timeout]] теж має крок 3 хв
-->

## [[Dump]] {#dump}

Як називаються і передаються дампи ігор. Сам дамп описано на сторінці [Ігри](games.md).

| Параметр | Що робить | Типово |
|---|---|---|
| [[Create nested folder]] | Кладе дамп кожної гри в окрему папку. | Увімк. |
| [[Name XCI folder like the file]] | Додає `.xci` до назви папки дампу; деякі пристрої читають дамп, лише коли назви папки й файла збігаються. | Увімк. |
| [[Trim XCI]] | Вирізає невикористаний простір з дампів XCI. | Вимк. |
| [[Label trimmed XCI]] | Позначає обрізані XCI у назві файла. | Вимк. |
| [[USB transfer stream]] | Передає дамп потоком через USB. Цей параметр не зберігається: після кожного запуску він знову увімкнений. | Увімк. |
| [[Convert ticket on dump]] | Під час дампу перетворює персоналізований квиток на загальний. | Увімк. |

## Де зберігаються налаштування {#where-settings-are-stored}

Усі параметри з цієї сторінки записано в один файл на карті пам'яті: `/config/kefir/config.ini`.
Інші файли в `/config/kefir/`:

| Файл або папка | Що містить |
|---|---|
| `locations.ini` | Ваші мережеві розташування з [[Sources]]. |
| `themes/`, `i18n/` | Встановлені теми і переклади. |
| `log.txt`, `errors.txt` | Журнали, див. [Усунення проблем](troubleshooting.md#get-the-log). |

Решту карти описано на сторінці [Що лежить на карті памʼяті](card-contents.md).

Якщо раніше ви користувалися Sphaira, під час першого запуску Kefir Hub перенесе стару папку `/config/sphaira/` у `/config/kefir/`,
якщо `/config/kefir/` ще не існує.

## Скидання налаштувань {#reset-settings-to-defaults}

Кнопки скидання немає. Замість неї видаліть файл налаштувань.

1. Відкрийте [[Settings]] → [[General]] → [[Exit]].
2. Вимкніть консоль, вставте карту пам'яті в комп'ютер і видаліть `/config/kefir/config.ini`.
3. Поверніть карту в консоль і запустіть Kefir Hub. Він знову запитає мову; решта параметрів повернеться до типових значень.

Мережеві розташування залишаться, бо вони зберігаються в `locations.ini`.

!!! warning
    Видаляйте лише `config.ini`. Не видаляйте всю папку `/config/kefir/`: у ній також лежать дані,
    потрібні для відновлення облікових записів і профілів.

Видалення файла через файловий менеджер самого Kefir Hub ненадійне: Kefir Hub записує `config.ini` під час закриття.

## Проблеми {#problems}

**Параметр не діє після зміни.** [[Language]] потребує перезапуску; коли Kefir Hub запитає, виберіть [[Restart]].
[[MTP]] і [[USB storage]] вимикають одне одного: Kefir Hub показує [[MTP turned off to free the USB port]] або
[[USB storage turned off to free the USB port]]. Виберіть те, що вам потрібно.

**Кожне встановлення питає підтвердження.** Консоль працює на sysMMC, і [[Ban warning on sysMMC]] увімкнено. Виберіть [[Install]], щоб встановити. Виберіть [[Don't show again]], щоб вимкнути попередження. Див. [Встановлення](install/index.md#ban-warning).

*Під час кожного запуску Kefir Hub показує [[Warning! Logs are enabled, Kefir Hub will run slowly!]]* Вимкніть [[Logging]].

<!-- draft
- з 0.14.414: [[Settings]] → [[Network]] → [[Web server]] (типово вимкнено): веб-сервер працює у фоні, як [[FTP]], без свого вікна; стартує за кілька секунд після появи мережі, переживає сон і зупиняється, коли змінюється адреса консолі (потім запускається сам)
- плашка **WEB** угорі, поруч із [[MTP]] і [[FTP]], горить, поки сервер працює
- відкрийте http://kefir.local (або IP консолі) у браузері; вікно з QR-кодом при запуску з Tools лишається, але закриття (B) не зупиняє сервер, поки опція ввімкнена
- у режимі Applet недоступно (там сервер прив'язаний до свого вікна)
-->
