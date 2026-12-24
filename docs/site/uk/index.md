# Kefir Hub

Kefir Hub — це homebrew-застосунок, що постачається з Kefir. Він запускає ваші homebrew, встановлює ігри, керує
сейвами, чітами, темами й профілями користувачів, а також оновлює Kefir і прошивку — усе в одному місці на консолі.

Якщо у вас Nintendo Switch 2, почніть зі сторінки [Kefir Hub на Nintendo Switch 2](switch-2.md): ігри там не встановлюються, а файл для завантаження інший.

<!-- shot: index-main-screen | Homebrew tab right after launch, header and footer visible -->

## Запуск Kefir Hub
Kefir Hub — це homebrew-застосунок (`.nro`), тому він запускається з Homebrew Menu, як і будь-який інший homebrew.
На карті пам'яті він шукає себе за шляхами `/switch/kefir-hub/kefir-hub.nro` та `/switch/kefir-hub.nro`.

1. Відкрийте Homebrew Menu: затисніть **R**, коли відкриваєте Альбом або запускаєте будь-яку встановлену гру,
   і тримайте, доки не відкриється Homebrew Menu. (Так налаштовано в Kefir. На чистій Atmosphère Альбом відкриває його без **R**.)
2. Виберіть Kefir Hub і натисніть **A**.


Спосіб запуску має значення:

- **З Альбому (режим аплета).** Kefir Hub отримує мало пам'яті. Великі стиснені ігри (NSZ), найімовірніше,
  не встановляться, а вебсервер працює повільніше.
- **З гри із затиснутою R (режим тайтла) або з іконки в HOME Menu.** Kefir Hub отримує всю пам'ять.
  Для встановлення ігор користуйтеся цим режимом.

!!! tip
    Щоб мати в HOME Menu іконку, яка завжди запускає Kefir Hub у режимі тайтла, перейдіть на вкладку [[Tools]],
    натисніть **+** і виберіть [[Install Title Mode forwarder]]. Коли встановлення завершиться, поверніться в HOME
    і запустіть нову іконку.

### Відкривати Kefir Hub замість Homebrew Menu
[[Settings]] → [[Homebrew]] → [[Replace hbmenu on exit]]. Коли цей перемикач увімкнено, Kefir Hub копіює себе в
`/hbmenu.nro` під час кожного виходу, тож Альбом і гра із затиснутою R відкривають одразу Kefir Hub.
Вимкніть його, щоб повернути старе Homebrew Menu: Kefir Hub спитає [[Restore hbmenu?]] і відновить його з
`/switch/hbmenu.nro`. Типово: вимкнено.

<!-- draft
- when Kefir Hub runs as `/hbmenu.nro` and `/switch/kefir-hub.nro` (or `/switch/kefir-hub/kefir-hub.nro`) is also Kefir Hub, a question at start offers [[Cancel]], [[Delete]] and [[Don't remind]]
- [[Delete]] removes the second copy; the Kefir Hub HOME Menu icon is first pointed at `/hbmenu.nro`, so it keeps working
- [[Don't remind]] stops the question (`[hub_copy] no_remind=1` in `/config/kefir/config.ini`)
-->

## Перший запуск

<!-- shot: index-first-start | First start page in the chosen language: Kefir Hub title, HOME Menu icon advice, A = OK -->

<!-- draft
- the first-start page has **B** [[Language]] next to **A** [[OK]]: it opens the [[Language]] list again, so a wrong choice can be fixed
- in that list the current language is focused; **B** closes the list and keeps the language
-->

1. Виберіть мову у списку [[Language]], який з'являється одразу поверх сторінки з назвою Kefir Hub.
2. Після вибору мови з'явиться сторінка з порадою щодо іконки в HOME Menu та кнопкою [[OK]]. Доки первинне настроювання не буде завершено і не буде натиснуто [[OK]], Kefir Hub не відкриває встановлення з ПК через USB і не запитує про MTP, навіть якщо підключено ПК із програмою для встановлення.
3. Після натискання [[OK]] з'явиться головний екран вибраною мовою без перезапуску.

Ніщо не перериває список мов. Повідомлення про значок у меню HOME (форвардер) чекає, поки ви оберете мову; сторінка першого запуску вже вашою мовою каже, що Kefir Hub встановлює власний значок у меню HOME. Будь-яке інше повідомлення про форвардер з'являється після натискання OK на цій сторінці.

## Дві вкладки
У Kefir Hub є дві вкладки. Натисніть **R**, щоб перейти на [[Tools]], натисніть **L** або **B**, щоб повернутися на
[[Homebrew]].

<!-- draft
- on the [[Homebrew]] tab **L** can open any [[Tools]] menu or start an Install & Share action; set it in [[Settings]] → [[General]] → [[L button on the main screen]] (link: settings.md#l-button)
-->

- **[[Homebrew]]** — список homebrew-застосунків на карті пам'яті. Див. [Homebrew](homebrew.md).
- **[[Tools]]** — сітка з усім іншим:

| Плитка | Що відкриває |
|---|---|
| [[File Browser]] | Файли на карті пам'яті, USB-накопичувачах і в мережевих папках. [Файловий браузер](file-browser.md) |
| [[Game Tools]] | [[Games]], [[Saves]] і [[Cheats]]. [Ігри](games.md), [Сейви](saves.md), [Чіти](cheats.md) |
| [[Themes]] | Пакети тем для HOME Menu. [Теми](themes.md) |
| [[Updater]] | Оновлення Kefir і прошивки. [Оновлювач](updater.md) |
| [[Software]] | App Store, DBI та інші програми. [Програми](software.md) |
| [[Tools]] | [[Module Manager]], [[Fan curve]], [[Wi-Fi]], [[Users]]. [Системні інструменти](system-tools.md), [Користувачі](users.md) |
| [[Kefir Settings]] | Налаштування консолі, що належать до Kefir. [Налаштування Kefir](kefir-settings.md) |
| [[Settings]] | Налаштування самого Kefir Hub. [Налаштування](settings.md) |
| [[Console Transfer]] | Обмін файлами й резервними копіями з іншим пристроєм. [Передача між консолями](console-transfer.md) |

<!-- shot: index-tools-tab | Tools tab grid, File Browser tile selected -->

## Що можна робити
- Запускати, сортувати й видаляти homebrew: [Homebrew](homebrew.md)
- Копіювати, переміщувати, розпаковувати й редагувати файли: [Файловий браузер](file-browser.md)
- Встановлювати ігри з карти пам'яті, ПК, USB-накопичувача, мережі чи картриджа: [Встановлення ігор](install/index.md)
- Створювати й відновлювати резервні копії сейвів: [Сейви](saves.md)
- Завантажувати чіти: [Чіти](cheats.md)
- Оновлювати Kefir і прошивку: [Оновлювач](updater.md)
- Відкривати карту пам'яті на ПК через MTP, FTP чи браузер: [Спільний доступ](sharing.md)
- Розв'язувати проблеми: [Усунення проблем](troubleshooting.md)
