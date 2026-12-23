# Встановлення з карти пам'яті

Встановіть файли NSP, NSZ, XCI і XCZ, які вже лежать на карті пам'яті. Так само можна встановлювати файли з USB-накопичувача чи мережевої папки, відкритих у файловому менеджері.

**Де:** [[Tools]] → [[File Browser]]

На sysMMC Kefir Hub показує попередження про бан перед відкриттям черги встановлення. Див. [Попередження про бан на sysMMC](index.md#ban-warning).

## Встановіть один файл {#one-file}

1. Відкрийте [[Tools]] → [[File Browser]] і перейдіть до папки з файлом.
2. Виділіть файл і натисніть **A**.
3. Відкриється [[Install queue]] і перевірить файл. Поки що нічого не встановлюється.
4. Перевірте сховище та розмір і натисніть **A** ([[Install selected]]).

## Встановіть кілька файлів {#several-files}

1. У файловому менеджері виділяйте файли й натискайте **X** ([[Select]]). **Y** ([[Invert]]) інвертує вибір.
2. Натисніть **+** і виберіть [[Install]].

Пункт [[Install]] з'являється, лише коли всі вибрані елементи — файли NSP, NSZ, XCI або XCZ.

<!-- shot: install-sd-card-browser-options | File Browser options menu with Install and Install all from folder, three NSP files selected -->

## Встановіть цілу папку {#folder}

Kefir Hub може знайти пакети в папці та всіх її підпапках.

1. У файловому менеджері виділіть папку. Щоб узяти кілька папок, позначте їх кнопкою **X**.
2. Натисніть **+** і виберіть [[Install all from folder]].
3. Поки триває пошук, видно [[Scanning...]]. Щоб зупинити, натисніть **B**.
4. Відкриється [[Install queue]] з усіма знайденими пакетами.

Якщо пакетів у папках немає, з'явиться [[No packages found.]]. У списку дисків і всередині архіву пункту [[Install all from folder]] немає.

<!-- draft
- the item "Install recursively" is renamed [[Install all from folder]]; the same item now also installs what is in the folder besides packages
- a folder with only packages (NSP, NSZ, XCI, XCZ) works as before: the [[Install queue]] opens with every package
- a folder that also holds a port, a mod, game data or a save is read like a release in DBI Backend Qt: a side panel opens with one tick per option, grouped by game; the usual options are ticked already
- option kinds in the panel: [[Port]] (an NRO with its files, goes to /switch/<name>/), [[Game data]], [[Mod]] (LayeredFS files, go to /atmosphere/contents/<title ID>/), [[Game cache]] and [[Save data]] (written into the game's cache or the user's save)
- a mod that comes with its own game update: that update is queued, not the newest one in the folder (a newer update breaks the mod)
- language packs: the one in the Hub language is ticked, else English
- archives (7z, zip, rar) in the folder are opened to see what they hold; they are extracted straight to the right place; on a network location archives are not opened
- [[Install]] in the panel opens the [[Install queue]]: packages first, then each ticked option as its own row
- a save that is already on the console is kept (ports and user saves); a file already in its place on the microSD is left as it is
- two ticked mods that need different updates: a message asks to change the choice
- nothing ticked and no packages: [[Nothing to install.]]
- on a network location a data archive of a port is not installed (archives are not opened there): copy the folder to the microSD first
-->

<!-- shot: install-sd-card-folder-choice | Install all from folder side panel: a game header, ticked Port and Mod options, Install at the top -->

## Перегляньте чергу {#queue}

Перш ніж щось встановити, черга перевіряє кожен пакет і показує:

- Угорі: скільки пакетів [[Selected]], скільки місця [[Required]], вільне місце на карті пам'яті та в пам'яті системи з урахуванням резерву, а також сам [[Reserve]]. Смужки сховищ у рядку стану показують, скільки займуть вибрані пакети.
- Для кожного пакета: [[Package size]], [[Install size]] і сховище [[Target]]. Коли сховище вибирається автоматично, видно [[Auto]] → [[microSD]] або [[Auto]] → [[System memory]].
- Пакет, який не вдалося прочитати, позначено червоним з написом [[Analysis failed]]; вибрати його не можна.

Для файлів у мережевій папці розмір після встановлення наперед не перевіряється; черга показує [[Calculated during install]].

<!-- shot: install-sd-card-queue-review | Install queue with four packages, one Analysis failed row, header with free space -->

| Кнопка | Дія |
|---|---|
| **A** | [[Install selected]]. Якщо нічого не вибрано, встановлюється виділений пакет. |
| **X** | [[Select]]: вибрати виділений пакет або зняти вибір. |
| **Y** | [[Invert]]: інвертувати вибір. |
| **L3** | [[Package target]]: перемикати сховище виділеного пакета між [[Auto]], [[microSD]] і [[System memory]]. |
| **+** | [[Options]], див. [Параметри черги](#queue-options). |
| **R3** | [[Minimize]], див. [Користуйтеся консоллю під час встановлення](#minimize). |
| **−** | [[Screen off]], див. [Вимкніть екран](#screen-off). |
| **B** | [[Cancel session]]: закрити чергу, нічого не встановлюючи. |

## Стежте за ходом встановлення {#progress}

Поки черга працює, хід показують три рядки тексту. Рядок 1: номер пакета ([[Package]]), загальний хід ([[Overall]]), скільки пакетів [[Installed]] і [[Failed]]. Рядок 2: [[Average speed]] і час, що лишився ([[Remaining]]: для цієї гри / для всієї черги). Рядок 3: назва гри зліва, а справа — скільки з неї [[Written]] із розміру гри, наприклад `500 MB / 15 GB`. Нижче — дві смуги (ця гра, вся черга), графік швидкості та журнал кожного кроку. У шапці біля EmuNAND і microSD видно вільне / усього місця. Диск, на який іде гра, жовтий: вільне місце на ньому зменшується, поки гра записується, а жовта частина смуги показує, скільки місця гра ще займе.

<!-- shot: install-sd-card-queue-progress | Queue installing package 2 of 4, progress bar, speed graph and log -->

| Кнопка | Дія |
|---|---|
| **B** | [[Skip package]]: зупинити поточний пакет і перейти до наступного. Спершу запитає [[Skip this package?]]. |
| **X** | [[Cancel queue]]: зупинити все. Спершу запитає [[Cancel installation queue?]]. |
| **+** | [[Options]]. |
| **R3** | [[Minimize]]. |
| **−** | [[Screen off]]. |

Якщо [[Skip if already installed]] має значення [[Prompt]], черга зупиняється на кожній встановленій грі й питає [[Already installed. Reinstall?]].

## Користуйтеся консоллю під час встановлення {#minimize}

1. Натисніть **R3** ([[Minimize]]). Черга працює далі, а у правому верхньому куті екрана лишається невеликий значок із ходом встановлення.
2. Щоб повернути чергу ([[Expand]]), знову натисніть **R3** у будь-якому меню або торкніться значка.

Коли все встановлено, значок показує [[Finished]] і повну смугу.

<!-- shot: install-sd-card-minimized-badge | Main menu with the minimized install badge at the top right -->

## Вимкніть екран {#screen-off}

Під час довгої черги натисніть **−** ([[Screen off]]). Що станеться, залежить від [[Minus button]]:

- [[Lower brightness]]: екран тьмянішає.
- [[Turn off backlight]]: екран гасне.
- [[Screensaver]] (типово): темний екран із годинником, ходом встановлення та іншими даними.

Щоб розбудити екран, натисніть будь-яку кнопку або торкніться екрана. Встановлення триває в будь-якому разі.

Коли вся черга завершилась, Kefir Hub сам вимикає екран через 60 секунд без натискань, у тому самому режимі
[[Minus button]]. Будь-яка кнопка будить екран, і результат встановлення лишається на місці. Нове
встановлення зупиняє цей відлік.

Ці налаштування є в [[Options]] черги → [[Screen off (Minus)]] і в [[Tools]] → [[Settings]] → [[Install]] → [[Screen off (Minus)]]:

| Параметр | Що робить | Типово |
|---|---|---|
| [[Minus button]] | Що робить **−**, поки працює черга. | [[Screensaver]] |
| [[Inactivity timeout]] | Вимикати екран самостійно, якщо стільки часу нічого не натискали: вимк., 30 с, 1, 2, 5 або 10 хв. | Вимк. |
| [[Brightness]] | Яскравість для [[Lower brightness]]. | 10% |
| [[OLED mode]] | Не підсвічує незадіяні ділянки заставки. | Увімк. |
| [[Show on screensaver]] | Що показує заставка: годинник, стан, лічильник пакетів, поточний файл, смугу ходу, швидкість, залишок часу, витрачений час, батарею, помилки, графік швидкості. | Усе ввімк. |

<!-- shot: install-sd-card-screensaver | Screensaver during an install with clock, progress bar and battery -->

## Коли черга завершиться {#summary}

[[Session summary]] показує, скільки пакетів [[Installed]], [[Skipped]] і [[Failed]], скільки часу це забрало, середню й найвищу швидкість, а також скільки записано на карту пам'яті та в пам'ять системи.

- Якщо щось не вдалося, у підсумку буде напис [[There were errors during the session]]. Натисніть **Y** ([[Show errors]]), щоб побачити лише помилки. Ще раз **Y** — повернутися до [[Session log]]. Якщо надіслати той самий файл ще раз і він встановиться, його помилка зникне з підсумку. Помилки також зберігаються у `/config/kefir/errors.txt`.
- Натисніть **B** ([[Back]]), щоб повернутися до черги. Там **B** ([[Cancel session]]) закриває її.

<!-- shot: install-sd-card-summary | Session summary with 3 installed, 1 failed -->

## Скасуйте встановлення {#cancel}

Натисніть **X** ([[Cancel queue]]) і підтвердьте. Завершені пакети лишаються встановленими. Пакет, що встановлювався в цей момент, видаляється, тож напіввстановленого нічого не залишиться.

## Параметри черги {#queue-options}

Натисніть **+** у черзі. Зміни зберігаються в налаштуваннях, коли ввімкнено [[Save options globally]]; інакше вони діють лише для цієї черги.

| Параметр | Що робить | Типово |
|---|---|---|
| [[Skip if already installed]] | [[Reinstall]], [[Skip]] або [[Prompt]] для вже встановленого вмісту. | [[Skip]] |
| [[Install location]] | Куди йдуть пакети (див. [Куди встановлюються ігри](index.md#location)). | [[Automatic]] |
| [[Reserve free space (system)]] | Скільки МБ залишати вільними в пам'яті системи. | 500 |
| [[Reserve free space (microSD)]] | Скільки МБ залишати вільними на карті пам'яті. | 500 |
| [[Screen off (Minus)]] | Див. [Вимкніть екран](#screen-off). | — |
| [[Sort]] | До початку встановлення: [[Queue order]], [[Name]], [[Package size]] або [[Install size]]. | [[Queue order]] |
| [[Order]] | [[Ascending]] або [[Descending]]. | [[Ascending]] |

Решта параметрів встановлення — у налаштуваннях, див. [Параметри встановлення](index.md#install-options).

## Проблеми {#problems}

**У меню параметрів немає пункту встановлення.** Не всі вибрані елементи — файли для встановлення. Зніміть вибір із папок та інших файлів або скористайтеся [[Install all from folder]] для папок.

**Черга каже, що нічого не вибрано.** З'являється [[Select at least one package]]: усі пакети або не вибрані, або не пройшли перевірку. Виберіть пакет кнопкою **X**.

**Пакет позначено червоним.** Видно [[Analysis failed]]: файл пошкоджений, недокачаний або це не пакет гри. Перевірте файл на ПК.

**Черга попереджає про вільне місце.** З'являється [[Selected packages may not fit after the configured reserve. Continue?]]. Зніміть вибір із частини пакетів, перенесіть деякі на інше сховище кнопкою **L3** або зменште резерв в [[Options]].

**Під час довгого встановлення екран ніби зависає.** Встановлення триває. Якщо це заважає, вимкніть [[Boost CPU during transfer]] у [[Tools]] → [[Settings]] → [[Install]].

<!-- TODO(verify): does turning off Boost CPU during transfer actually keep the UI responsive during installs? -->
