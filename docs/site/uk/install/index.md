# Встановлення ігор

Kefir Hub встановлює ігри, оновлення та DLC з файлів-пакетів. Ця сторінка допоможе вибрати спосіб і пояснює налаштування, спільні для всіх способів.

!!! warning
    За встановлення ігор, які ви не купували, консоль можуть заблокувати в онлайн-сервісах Nintendo.

## Попередження про бан на sysMMC {#ban-warning}

Встановлення завжди дозволене. Перемикача, що його вмикає, немає.

На emuMMC Kefir Hub не показує попередження перед встановленням. На sysMMC він показує попередження про бан перед початком встановлення: що бачить Nintendo, які онлайн-сервіси можуть заблокувати, і що emuMMC безпечніший. У ньому три кнопки:

- [[Back]] скасовує встановлення.
- [[Install]] починає встановлення; наступного разу попередження зʼявиться знову.
- [[Don't show again]] вимикає попередження і починає встановлення.

Попередження зʼявляється перед кожним встановленням з таких джерел: файловий менеджер (Install, Install all from folder, **A** на файлі NSP або XCI), Install Forwarder у файловому менеджері та в Homebrew, Ownfoil, Console Transfer (отримання ігор) і PC Install (USB). Встановлення через MTP і мережеві потоки (FTP, веб-сервер) попередження не показують.

Щоб увімкнути попередження знову: [[Tools]] → [[Settings]] → [[Install]] → [[Ban warning on sysMMC]]. Цей самий параметр є в бічному меню: Menu (**Y**) → Advanced → Install options. Ключ в ini: `install_ban_warning`. Типово: увімкнено.

<!-- shot: install-index-ban-warning | Ban warning dialog on sysMMC with Back, Install and Don't show again buttons -->

Після встановлення гри Kefir Hub лишає власну іконку HOME Menu першою, якщо його запущено з цієї іконки. Раніше кожне встановлення переносило її в кінець списку.

## Виберіть спосіб {#methods}

| Спосіб | Що потрібно | Перегляд перед встановленням | Сторінка |
|---|---|---|---|
| З карти пам'яті або USB-накопичувача | Файли на карті чи накопичувачі | Так | [Встановлення з карти пам'яті](sd-card.md) |
| З ПК через USB | USB-кабель і програма на ПК (DBI Backend, ns-usbloader, Fluffy) | Так | [Встановлення з ПК через USB](usb.md) |
| З ПК через MTP | USB-кабель і файловий менеджер ПК | Ні, гра встановлюється під час копіювання | [Встановлення через MTP](mtp.md) |
| Через мережу | Wi-Fi; FTP-клієнт, браузер або сервер Ownfoil | Залежить від способу | [Встановлення через мережу](network.md) |
| З картриджа | Картридж у слоті | — | [Картриджі](gamecard.md) |

Способи з карти пам'яті та через USB відкривають ту саму чергу встановлення: спершу кожен пакет перевіряється, ви бачите, скільки місця він потребує і куди піде, а тоді вибираєте, що встановити. MTP встановлює кожен файл, щойно ПК починає його копіювати, тож файл на консолі не зберігається.

## Підтримувані файли {#formats}

- **NSP** і **NSZ** (NSZ — стиснений NSP).
- **XCI** і **XCZ** (XCZ — стиснений XCI).

Стиснені файли розпаковуються під час встановлення, тому потребують більше пам'яті. У режимі аплету пам'яті мало, і пакети NSZ навряд чи встановляться. Запускайте Kefir Hub у режимі тайтлу: утримуйте **R**, запускаючи встановлену гру, доки не відкриється hbmenu, або скористайтеся іконкою Kefir Hub у HOME-меню (див. [Початок роботи](../getting-started.md)).

## Куди встановлюються ігри {#location}

Кожен пакет потрапляє або на карту пам'яті, або в пам'ять системи (NAND). Куди саме — визначає [[Install location]]:

| Значення | Що робить |
|---|---|
| [[microSD card only]] | Завжди на карту пам'яті. |
| [[System memory only]] | Завжди в пам'ять системи. |
| [[System first, then SD]] | У пам'ять системи, доки вона не заповниться, далі на карту пам'яті. |
| [[SD first, then system]] | На карту пам'яті, доки вона не заповниться, далі в пам'ять системи. |
| [[Automatic]] | Туди, де після встановлення вільне місце на обох сховищах буде найрівнішим. Якщо пакет вміщається лише на одне — туди. Типове значення. |

Плануючи, куди піде пакет, Kefir Hub залишає вільними 500 МБ на кожному сховищі. Змінити це можна в [[Options]] черги: [[Reserve free space (system)]] і [[Reserve free space (microSD)]] (див. [Параметри черги](sd-card.md#queue-options)). Якщо вибрані пакети з урахуванням резерву не вміщаються, черга запитає [[Selected packages may not fit after the configured reserve. Continue?]].

У черзі встановлення можна задати сховище й для окремого пакета: виділіть його й натисніть **L3** ([[Package target]]), щоб перемикати [[Auto]], [[microSD]] і [[System memory]].

## Параметри встановлення {#install-options}

**Де:** [[Tools]] → [[Settings]] → [[Install]]

<!-- shot: install-index-settings-install | Settings, Install page with the three groups visible -->

[[Where and when]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Ban warning on sysMMC]] | Попереджає перед кожним встановленням, коли консоль працює на sysMMC, див. [Попередження про бан на sysMMC](#ban-warning). | Увімк. |
| [[Install location]] | Куди йдуть пакети, див. [Куди встановлюються ігри](#location). | [[Automatic]] |
| [[Allow downgrade]] | Дозволяє встановити оновлення, старіше за встановлене. Коли вимкнено, старіше оновлення пропускається. | Вимк. |
| [[Skip if already installed]] | Що робити з уже встановленим вмістом: [[Reinstall]], [[Skip]] або [[Prompt]] (щоразу питати [[Already installed. Reinstall?]]). | [[Skip]] |
| [[Save options globally]] | Увімкнено: зміни в [[Options]] черги зберігаються в налаштуваннях. Вимкнено: діють лише для поточної черги. | Увімк. |
| [[Boost CPU during transfer]] | Під час передавання процесор працює швидше. | Вимк. |
| [[Screen off (Minus)]] | Що робить **−**, поки працює черга, див. [Вимкніть екран](sd-card.md#screen-off). | — |

<!-- draft
- new option [[Several updates of one game]] in this table, after [[Allow downgrade]]: values [[Newest]] and [[Ask]], default [[Newest]]
- [[Newest]]: when the queue holds two or more updates of one game (version from the file name, e.g. [v196608]), only the highest one installs; the others are skipped with "a newer update is in the queue"
- [[Ask]]: each of those updates asks "The queue has N updates for this game. Install vX?"; the first **Yes** picks that update, the other updates of the game are skipped
- an update older than the one on the console, and the only update of that game in the queue, is always asked about (a translation or mod may need it), in both modes; with several updates and [[Newest]] the console's newer update stays
- the queue does not wait for any answer: a file with a question ([[Ask]] with several updates, an update older than the console, "Already installed. Reinstall?") goes to the end of the queue at once, no box, and the next file starts; the log says [[Asked after the queue: ]]
- after the queue the page [[Skipped during the queue]] opens: one row per game (a Reinstall row per file), with [[On the console: ]] and [[In the queue: ]] versions; A = [[Change]] (choices [[Keep ]]vN / [[Skip]], [[Install ]]vN, [[Reinstall]]), X = [[Resolve]] installs the choices, B = [[Skip all]]; default of every row: keep the console as it is
- shot: the Resolve page with two games (an older update and two updates in the queue)
- MTP, FTP and the web upload send each file once, so they cannot defer: the question box waits 10 seconds, then the file is skipped and the console keeps what it has (also for "Reinstall?")
- [[Allow downgrade]] on still installs an older update without a question
- the Install recursively order no longer decides which update stays (before: the last file in alphabetical order won)
-->

[[What to install]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Install tickets only]] | Встановлює лише тікети (ліцензії). Вміст, якого бракує, все одно записується. Знадобиться, коли гра встановлена, а її тікет зник або пошкоджений, див. [Відновити тікети](#repair-tickets). | Вимк. |
| [[Skip base game]] | Не встановлює основну гру. | Вимк. |
| [[Skip game updates]] | Не встановлює оновлення. | Вимк. |
| [[Skip DLC]] | Не встановлює DLC. | Вимк. |
| [[Skip DLC updates]] | Не встановлює оновлення DLC. | Вимк. |
| [[Skip tickets]] | Не встановлює тікети. Не рекомендується: гра може не запуститися. | Вимк. |

[[Verification and conversion]]

| Параметр | Що робить | Типово |
|---|---|---|
| [[Skip NCA hash verify]] | Пропускає перевірку, що дані гри не пошкоджені. | Увімк. |
| [[Skip RSA header verify]] | Пропускає перевірку підпису Nintendo на заголовках даних. Потрібно для конвертованих NSP/XCI. | Увімк. |
| [[Skip RSA NPDM verify]] | Не реалізовано, ні на що не впливає. | Увімк. |
| [[Ignore origin flag]] | Ігнорує позначку, звідки вміст: з картриджа чи з eShop. Встановлений вміст із позначкою картриджа зазвичай не запускається. | Вимк. |
| [[Convert ticket on install]] | Перетворює персональні тікети на загальні. Потрібні ключі консолі. | Вимк. |
| [[Convert to standard crypto]] | Встановлює гру так, щоб їй не був потрібен тікет. Потрібні ключі консолі. | Вимк. |
| [[Re-encrypt to master key 0]] | Перешифровує ключі гри, щоб їх могла прочитати будь-яка прошивка. Гра все одно може не працювати; краще оновити прошивку. Потрібні ключі консолі. | Вимк. |
| [[Lower required firmware]] | Знижує версію прошивки, яку вимагає гра. Не допоможе, якщо грі потрібні ключі, яких ваша прошивка не має. | Вимк. |

У меню [[Options]] черги (натисніть **+** у черзі) є [[Skip if already installed]], [[Install location]] і налаштування резерву, тож їх можна змінити для одного сеансу. Див. [Параметри черги](sd-card.md#queue-options).

Встановлення через MTP, FTP і браузер не використовують [[Skip if already installed]], [[Convert to standard crypto]] і [[Re-encrypt to master key 0]]: вміст завжди встановлюється заново, а гра не конвертується.

### Відновити тікети {#repair-tickets}
Під час встановлення з карти пам'яті, USB-накопичувача або з ПК через USB параметр [[Skip if already installed]]
у значенні [[Skip]] пропускає весь пакет уже встановленої гри разом із тікетом. Тому сам лише
[[Install tickets only]] для встановленої гри нічого не робить.

1. Увімкніть [[Install tickets only]].
2. Для [[Skip if already installed]] виберіть [[Reinstall]].
3. Встановіть пакет гри ще раз.

Встановлення через MTP, FTP і браузер завжди імпортують тікети.

## Проблеми {#problems}

Коли всі записи вмісту пакета успішно зареєстровано, Kefir Hub на HOS 6.0.0 і новіших сам скидає в нуль локальну потрібну версію запуску базової гри для кожного встановленого оновлення. Параметр чи ручні дії не потрібні.

- Це працює для звичайних і потокових встановлень. Пропущені оновлення в чергу не потрапляють. Якщо пізніший запис вмісту завершився помилкою або його скасовано, уже зареєстровані оновлення отримують скидання за можливості, а початкова помилка встановлення лишається видимою.
- Версії пакетів не змінюються. Це не блокує пізніші онлайн-перевірки версії Nintendo і не знімає вимог від DLC, збережень чи прошивки.
- Збій скидання показується як помилка встановлення. Уже зареєстрований вміст лишається встановленим. Прочитані значення й помилки читання записуються в журнал для перевірки на консолі.

Після встановлення будь-яким способом (через файловий менеджер, ПК, MTP, FTP або браузер), якщо залишається оновлення або DLC без основної гри, Kefir Hub приблизно через п'ять секунд після останнього файлу показує одне вікно зі списком таких назв із написом «Installed without the base game». Параметр [[Keep]] (типово) залишає їх, а [[Delete]] видаляє їх (збереження залишаються). Залишайте їх, якщо основна гра на картриджі, або встановіть основну гру згодом. Це вікно також з'являється для черги DBI/PC.

<!-- draft
- (v0.14.561) замінює останнє речення вище для черги (файли з накопичувача, PC Install, DBI Backend): черга спершу встановлює базові ігри; оновлення або DLC, базової гри якого немає, чекає кінця черги, а тоді одне запитання показує їх усі: [[They do not work without the base game. Install them anyway?]]; якщо погодитися, Hub потім не питає, чи видалити їх; MTP, FTP і вебсторінка перевіряють, як і раніше, після останнього файлу
- (v0.14.572) DLC, зроблене для новішої версії гри, ніж встановлена, встановлюється, але Hub попереджає, з обома номерами версій, що воно може не працювати, доки не встановите оновлення гри
-->

**Гру встановлено, але консоль каже, що запустити її поки не можна.** Грі потрібна новіша системна прошивка, ніж на консолі. Оновіть прошивку й Kefir (див. [Оновлення](../updater.md)). Перевстановлювати гру не потрібно.

**Пакет пропущено, бо його вже встановлено.** [[Skip if already installed]] має значення [[Skip]]. Виберіть [[Reinstall]] або [[Prompt]].

**Оновлення пропущено.** Воно старіше за встановлене. Увімкніть [[Allow downgrade]], якщо хочете повернутися до нього.
<!-- draft
- with [[Several updates of one game]] = [[Newest]] an older update is also skipped when the queue has a newer update of that game ("a newer update is in the queue") or when the console has a newer one and the queue had several updates
- the only update of a game that is older than the console's is asked about instead of skipped
-->

**Файли NSZ не встановлюються в режимі аплету.** Запустіть Kefir Hub у режимі тайтлу.

<!-- draft
- an install fails with the error "Your keys are missing or outdated" when the console keys in /switch/prod.keys are missing, wrong or older than the game needs; nothing is installed
- at every start Kefir Hub checks /switch/prod.keys: the file exists, it has the keys the installed firmware needs (the key generation of its SystemVersion title), the eTicket key fits this console, and the console's own key engine confirms the key area key; no Atmosphère (emulator) or a service error = no check, no message
- keys missing, outdated or wrong: at start Kefir Hub shows what does not work without them (game dumps, the MTP Games folder, installs of some games) and asks "Dump the keys now?"; buttons [[Not now]] and [[Yes, dump the keys]]
- the same question comes after the error box of a failed install closes and the transfer has stopped (MTP and FTP: about five seconds after the last file); the Hub asks once per start
- [[Not now]]: nothing else happens; the MTP Games readme then starts with a note that games may be missing because of the keys
- [[Yes, dump the keys]]: the console restarts; Kefir's hekate starts Lockpick_RCM before the boot logo, Lockpick saves new /switch/prod.keys, and the console starts as usual; nothing to press; Kefir Hub does not open by itself
- next start of Kefir Hub after the dump: keys fine = "The keys are dumped. Game dumps and installs work now."; still bad = a message to update Kefir or Lockpick_RCM, and no second question in that start (no reboot loop); the Hub knows a dump was asked by /config/kefir/keys_dump_requested
- how: Kefir Hub deletes /config/autokeys.bin (hekate's record of the last key dump); hekate then dumps the keys on the next autoboot
- /bootloader/payloads/Lockpick_RCM.bin missing: Kefir Hub says so and does not restart
- /config/autokeys.disable on the microSD: automatic key dump is off; Kefir Hub says so and does not restart
- the dump runs only when hekate autoboots (Kefir default); a hekate without Kefir's patches restarts without a dump
- a game that needs newer system firmware than the console has gives the same error after a fresh dump: update the firmware (see [Updater](../updater.md))
-->
<!-- TODO(verify): which result code a too-new game gives on old firmware (MasterKey missing vs. the other key codes) -->
<!-- shot: install-keys-dump | the start-up question "Dump the keys now?" with Not now / Yes, dump the keys -->

**Потрібні подробиці помилок.** Помилки встановлення записуються в `/config/kefir/errors.txt` на карті пам'яті, навіть коли журнал вимкнено.
