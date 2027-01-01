# [[Updater]]

Оновлюйте Kefir, встановлюйте системну прошивку (оновлення або даунгрейд) і підтримуйте актуальність Kefir Hub та програм.

**Де:** [[Tools]] → [[Updater]]

На Nintendo Switch 2 Updater має інші вкладки: kaiHEN та [[Apps]]. Дивіться [Оновлення kaiHEN та програм](switch-2.md#update-kaihen). Решта сторінки стосується Switch 1.

<!-- shot: updater-main | Updater opened on the Kefir tab: tabs Kefir / Firmware / Apps, the state line, Available and Installed lines, the changelog -->

Якщо ви користувалися старою програмою Kefir Updater, ви побачите її плитку на вкладці [[Homebrew]] із рядком [[Run to update Kefir]]. Натисніть **A** на ній один раз: Kefir Hub показує шлях до цього засобу оновлення, відкриває його і видаляє стару плитку.

## Що показує екран

У Updater є три вкладки. Натисніть **L** і **R** або торкніться вкладки, щоб перемкнутися.

- [[Kefir]]: стан Kefir ([[A Kefir update is available]], [[You have the latest Kefir installed]] або [[Kefir is not installed]]), рядки [[Available:]] і [[Installed:]] та список змін. Кнопка встановлення міститься в кінці списку змін.
- [[Firmware]]: прошивка, на якій зараз працює консоль ([[Current Firmware:]]), ревізія консолі ([[Console:]], Erista — це v1, а Mariko — v2) і список версій прошивки. Версія, нижча за вашу, має позначку **DOWNGRADE**. Версія, яку встановлений Kefir не може запустити, має позначку **Unsupported**. Пункт [[Install manually]] встановлює прошивку, яка вже є на карті пам'яті.
- [[Apps]]: Kefir Hub, DBI та інші ваші програми. Дивіться [Оновіть програми](#update-apps).

Списки завантажуються з інтернету. Якщо з'єднання немає, вкладка повідомляє про це і завантажує дані сама, коли консоль під'єднається до інтернету. На вкладці [[Apps]] натисніть **A** на пункті [[Internet settings]], щоб відкрити список мереж Wi-Fi.

| Кнопка | Дія |
|---|---|
| **A** | [[Open]] вибраний запис |
| **L** / **R** | [[Previous tab]] / [[Next tab]] |
| **X** | [[Refresh]] список |
| **Y** | [[Update all]] (лише на вкладці [[Apps]]) |
| **+** | [[Options]] |
| **B** | [[Back]] |

### Захист від надто нової прошивки

Після оновлення прошивки, яку Kefir ще не підтримує, консоль може не запуститися. Kefir Hub захищає вас від цього:

- Він не встановлює таку прошивку з жодного місця: зі списку, папки, архіву чи файлового браузера. Він перевіряє справжню версію файлів, а не їхню назву.
- Якщо новіший Kefir підтримує цю прошивку, Kefir Hub спершу пропонує [[Update Kefir]].
- Коли Nintendo випускає прошивку, яку ваш Kefir не підтримує, вікно [[New official firmware]] попереджає на початку не оновлюватися ще. Воно з'являється один раз для кожної версії прошивки.

На консолі без Kefir програма Kefir Hub таких перевірок не робить.

## Перш ніж почати

!!! warning
    Встановлення прошивки записує дані в системну пам'ять консолі. Спершу прочитайте цей список.

- Поставте консоль на зарядку або переконайтеся, що батарея добре заряджена. Не вимикайте консоль під час встановлення.
- Перевірте, куди йде встановлення. Запит на встановлення називає ціль: sysMMC (внутрішня пам'ять) або emuMMC (емунанд). Прошивка встановлюється в ту систему, з якої ви зараз працюєте.
- Спершу зробіть резервні копії збережень ([Збереження](saves.md)).
- Власні системні теми й переклади системного інтерфейсу **видаляються** під час кожного встановлення прошивки — і оновлення, і даунгрейду. Потім установіть їх знову ([Теми](themes.md), [Налаштування Kefir](kefir-settings.md#translate-the-system-interface)).
- Не тримайте власних файлів у папці `/firmware` на карті пам'яті. Завантажена прошивка замінює цю папку, а після встановлення папка видаляється.
- Якщо прошивка позначена **Unsupported**, спершу оновіть Kefir ([[Updater]] сам це запропонує).
- Залиште на карті пам'яті достатньо вільного місця для архіву прошивки та його розпакованої копії: щонайменше
  300 МБ понад розмір архіву.

## Оновіть Kefir

1. Відкрийте вкладку [[Kefir]]. Вона відкривається першою і показує список змін.
2. Прокрутіть текст до кінця за допомогою **D-pad**, стіків, **L** і **R** або пальцем. Кнопка внизу стає зеленою. Якщо ви натиснете **A** раніше, Kefir Hub попросить дочитати список змін до кінця.
3. Натисніть **A** або торкніться кнопки: [[Install]], [[Update]] або [[Reinstall]].
4. Kefir Hub попереджає, що після завантаження консоль перезавантажиться сама. Виберіть [[Continue]], щоб почати, або натисніть **B**, щоб скасувати.
5. Kefir Hub завантажує пакет, розпаковує його в `/kefir` на карті пам'яті та оновлює `payload.bin` і файли завантажувача. Потім консоль перезавантажується.

Після перезавантаження оновлення завершується саме. Вам не потрібно нічого робити.

Якщо для оновлення прошивки спершу потрібен новіший Kefir, виберіть [[Update Kefir]] у її запиті. Kefir встановлюється і консоль перезавантажується. Потім знову відкрийте Kefir Hub: він запропонує оновлення прошивки.

Як прокручувати список змін:

- **Up** і **Down** прокручують на один рядок. Утримуйте кнопку, щоб повторювати.
- **Left**, **Right**, **L** і **R** прокручують на одну сторінку.
- Стіки прокручують плавно: що сильніше ви відхиляєте стік, то швидше рухається текст.

<!-- shot: updater-changelog | Kefir tab scrolled to the end of the changelog, the green Install / Update / Reinstall button -->

Новий Kefir розпаковується поруч зі старим. Старий `/kefir` замінюється лише тоді, коли архів розпаковано повністю. Після пошкодженого завантаження або якщо ви натиснете **B** під час розпакування, залишається попередній Kefir.

## Оновіть прошивку

1. На вкладці [[Firmware]] виберіть версію та натисніть **A**.
2. Якщо встановлений Kefir не підтримує цю прошивку, Kefir Hub пропонує [[Update Kefir]]. Виберіть цей пункт. Kefir установиться, і консоль перезавантажиться. Потім знову відкрийте Kefir Hub і продовжуйте оновлення прошивки.
3. Якщо версія нижча за вашу, відкриється попередження про даунгрейд. Див. [Даунгрейд прошивки](#downgrade-the-firmware).
4. Kefir Hub ставить одне запитання. Перевірте версію та виберіть [[Update]].
5. Зачекайте. Kefir Hub завантажує прошивку, перевіряє файли й установлює їх. Не вимикайте консоль.
6. Консоль перезавантажиться сама.

<!-- shot: updater-firmware-confirm | The question before a firmware update: the new version, Cancel / Update buttons -->

Якщо перевірка файлів не пройшла, нічого не встановлюється.

Під час встановлення Kefir Hub видаляє власні теми та системні переклади. Якщо видалити їх не вдалося, перед перезапуском з'являється повідомлення. Тоді видаліть їх вручну, див. [Проблеми](#problems).

Завантажені файли (`/firmware` та `/config/kefir-updater/firmware.zip`) видаляються після успішного встановлення.

Ви можете зупинити процес кнопкою **B**, поки на екрані показано "Preparing system update...". На консолі тоді нічого не змінюється. Коли починається "Applying system update...", Kefir Hub завершує встановлення, бо консоль із половиною прошивки не запускається.

## Установіть прошивку з карти пам'яті

Використовуйте цей спосіб, коли ви вже скопіювали прошивку на карту пам'яті як папку або архів `.zip`.

1. На вкладці [[Firmware]] виберіть [[Install manually]] і натисніть **A**.
2. Відкриється файловий менеджер із заголовком [[Select firmware folder]].
3. Виберіть прошивку:
    - **Папка:** відкрийте папку з файлами прошивки та виберіть верхній рядок [[Select current folder]]. Якщо відкрити будь-який файл у папці, ця папка теж вибереться.
    - **Архів `.zip`:** виберіть архів і натисніть **A**.
4. Підтвердьте кнопкою [[Select]] («[[Install firmware from this folder?]]» або «[[Install firmware from this archive?]]»).
5. Kefir Hub розпаковує архів у `/config/kefir-updater/firmware_manual`, перевіряє файли та встановлює їх. Програма запитує ще раз лише у разі пониження версії: [[Continue]] або [[Cancel]].
6. Після встановлення Kefir Hub запитує, чи видалити вашу папку з прошивкою або архів: [[Keep]] або [[Delete]]. Вибрано [[Keep]].
7. Консоль перезавантажиться.

Видаляється лише вибрана папка. Батьківські папки та сусідні файли залишаються на карті пам'яті. Якщо встановлення не вдалося або ви скасували його, папка залишається.

<!-- shot: updater-firmware-folder-delete | Successful manual folder install: Keep selected, Delete available; USER console capture -->

<!-- shot: updater-manual-picker | File browser in firmware picker mode, "Select current folder" row at the top -->

## Даунгрейд прошивки

<!-- draft
- after downgrade fix, a Mariko console restarts fully after Hekate is restored to payload.bin
-->

Даунгрейд встановлює прошивку, нижчу за поточну. Перед завантаженням або встановленням Kefir Hub показує [[Firmware downgrade warning]].

<!-- shot: updater-downgrade-warning | Firmware downgrade warning box: Current/Target versions, downgrade fix note, Maintenance Mode steps, QR code, Cancel / confirm buttons -->

Вікно показує поточну й цільову версії та пояснює, що робити, якщо консоль після цього не запуститься. QR-код відкриває інструкцію для ручного даунгрейду.

!!! warning
    Кнопка підтвердження вже вибрана, коли відкривається попередження. Якщо натиснути **A** одразу, даунгрейд продовжиться. Натисніть **B**, щоб скасувати.

Що відбувається далі, залежить від параметра [[Downgrade fix]] (натисніть **+** у програмі оновлення):

| Значення | Що робить |
|---|---|
| [[Automatic]] | Готує виправлення даунгрейду без запитань. |
| [[Optional (ask)]] | Щоразу запитує «Apply downgrade fix?». |
| [[Off]] | Ніколи не застосовує виправлення. |

Виправлення даунгрейду видаляє системне збереження `8000000000000073`. Після встановлення консоль перезавантажується в TegraExplorer. TegraExplorer виконує роботу сам і запускає консоль. Виправлення допомагає не в кожному випадку.

Виправлення можна запустити й окремо: **+** → [[Apply downgrade fix]] → [[Apply]]. Консоль перезавантажується в TegraExplorer.

### Якщо консоль не завантажується після даунгрейду

Якщо прошивка все одно не запускається, єдиний спосіб — Maintenance Mode:

1. Увімкніть консоль. Після логотипа Kefir з'являється тризуб.
2. Від тризуба натисніть і утримуйте обидві кнопки гучності (**+** і **−**) та не відпускайте їх. З'являється логотип
   Atmosphère (синьо-жовтий), потім логотип із лінивцем, а тоді Maintenance Mode.
3. Виберіть «Initialize Console Without Deleting Save Data». Формулювання залежить від мови системи консолі.

Усі ігри видаляються, і їх потрібно встановити знову. Профілі, більшість налаштувань і всі збереження залишаються. Потім консоль
повідомляє, що папка `Nintendo` на карті пам'яті недійсна, і пропонує її видалити. Погодьтеся; це не
впливає на ваші збереження.

## Оновіть програми

Вкладка [[Apps]] показує Kefir Hub, DBI та кожну програму з вкладки [[Homebrew]] разом із версіями [[Installed:]] і [[Newest:]]. Під час завантаження відображається [[Checking for updates...]], а за порожнього списку — [[No apps found.]]. Кожен рядок програми має її іконку з `.nro` на карті, а рядок синхронізації папки має іконку папки. Біля кожної програми стоїть мітка [[UPDATE]], [[Up to date]] або [[No update info]].

<!-- shot: updater-apps | Updater Apps tab: Kefir Hub, DBI and homebrew apps with Installed/Newest versions and UPDATE tags -->

Натисніть **A** на програмі з міткою [[UPDATE]], щоб завантажити нову версію: Kefir Hub завантажується з релізу на GitHub, DBI — з DBIPatcher, UAModDownloader, UAPlay, ModCD та SimpleModDownloader (програми зі сторінки [Software](software.md)) — зі своїх релізів на GitHub, RetroArch — з нічної збірки libretro buildbot, а інші програми — з джерел [[Homebrew App Store]]. Після завершення з'являється повідомлення з назвою програми та [[updated]]. Для RetroArch як [[Installed:]] і [[Newest:]] вказуються дати збірок, оскільки нічна збірка не має номера версії; якщо RetroArch установлено до цієї версії або не через Hub, один раз показується [[UPDATE]]. Для Kefir Hub у рядку відображається відсоток завантаження, потім [[Press A to restart]], а у разі помилки — [[Failed, press A to try again]]. Для DBI, якщо мова DBI невідома, Hub запитує [[Which language does your DBI use?]], а якщо вибору немає — повідомляє [[Choose the DBI language in Additional programs → DBI.]]. Для Wind Waker HD (SwitchWakerHD, `/switch/wwhd/wwhd.nro`) мітка має вигляд [[New version]] замість [[UPDATE]], оскільки кожен користувач збирає гру на комп'ютері зі своєї копії, тому Hub лише порівнює версію з релізом на GitHub; натискання **A** показує інструкцію з оновлення та адресу релізу, а **Y** і перевірка під час запуску її пропускають.

Натискання **A** на програмі без оновлення виводить [[Already the newest version.]] або [[No source knows this app.]]. Натисніть **X** ([[Refresh]]), щоб перевірити ще раз.

<!-- draft v0.14.987: game translations in the Updater. Only with the Ukrainian interface.
- The [[Apps]] tab also has a row for each installed game translation that has a newer version: the name of the game, the name of the translation, [[Installed:]] and [[Newest:]] (the versions of the translation), and [[UPDATE]]. The icon of the row is the icon of the translations.
- **A** downloads the new version and installs it in place of the old one. **Y** ([[Update all]]) updates it together with the apps.
- The check at the start ([[Apps and folders]]) leaves translations out: the translation news (page Games) tells about them.
-->

<!-- draft v0.14.872: Kefir Shell (our version of the home screen Onyx Shell; before: also named Onyx Shell):
- it has its own row "Kefir Shell" in the [[Apps]] tab; the newest version comes from the releases of Kefir Shell, not from the original Onyx Shell
- it installs its updates itself: on the HOME screen open the Kefir Shell settings, Shell → Check for updates. **A** on the row says this; **Y** leaves it out
- the original Onyx Shell of the App Store no longer shows [[UPDATE]] over Kefir Shell; installing it there asks first, because it replaces Kefir Shell
-->

На вкладці [[Apps]] верхній рядок [[Add folder sync]] додає папку натисканням **A**. Під час запиту посилання (синхронізація папки, форк) спочатку з'являється вибір між [[Manual (Keyboard)]] і [[From Phone / PC]] (QR-код або вебсторінка). Для синхронізації папки Hub запитує [[GitHub folder link]] (наприклад [https://github.com/user/repo/tree/main/folder](https://github.com/user/repo/tree/main/folder), підійде і сам репозиторій), а потім — [[Folder on the card]] (типово `/switch/<folder name>`). Вибір папки на карті відбувається через [[Browse]] (вибір папки, де є [[Create folder with Title ID]]) або [[Type the path]]. Останнє запитання синхронізації — [[Name shown in the Updater]] (пропонується назва репозиторію).

Синхронізована папка відображається як рядок вкладки: [[Installed:]] і [[Newest:]] — це короткі ідентифікатори її останнього коміту, а мітка [[UPDATE]] з'являється, коли папка змінилася. Натискання **A** (або **Y**) копіює лише нові та змінені файли й видаляє ті, що прибрали з папки і які записала попередня синхронізація; інші файли в папці на карті залишаються. Натисніть **+**, щоб відкрити меню лише для вибраного рядка: там є [[Update]], а для синхронізації папки також [[Rename]], [[Edit]] (посилання GitHub або папка на карті; нова папка отримує всі файли, старі лишаються) і [[Delete]] (запитує підтвердження; файли лишаються на карті).

<!-- draft v0.14.949
- Before a download the Hub compares the file on the card with the repository (size, then SHA-1; the progress box says [[Checking...]]). An equal file is not downloaded. So the first sync after the translation's ZIP was unpacked by hand downloads only what differs
- A sync that was cancelled or failed keeps the files it finished. The row still shows [[UPDATE]], [[Installed:]] shows "-", and the next **A** fetches only the rest
- A file found equal counts as written by the sync: it is removed when the folder drops it
-->

Список зберігається у файлі `/config/kefir/folder_sync.json` у вигляді масиву JSON з полями `name`, `repo`, `branch`, `remote_dir`, `local_dir`; його можна редагувати на комп'ютері. Мод може додати себе сам: файл `.json` у `/config/kefir/folder_sync.d/` (один запис або масив) переноситься у список, коли завантажується вкладка [[Apps]]; наявні записи лишаються, а видалений не повертається.

## Оновіть Kefir Hub

Kefir Hub шукає власну нову версію під час запуску. Якщо консоль не мала мережі, він шукає знову, коли мережа з'являється. Задайте поведінку в [[Settings]] → [[About Hub]] → [[Auto-update]] (див. [Налаштування](settings.md)).

| Параметр | Що робить | За замовчуванням |
|---|---|---|
| [[When to install]] | [[Off]]: ніколи не перевіряти. [[Silent]]: завантажувати у фоні, а потім питати про перезапуск. [[Ask]]: показувати вікно, коли знайдено нову версію. | [[Silent]] |
| [[Apps and folders]] | Такий самий вибір для інших ваших програм і синхронізованих папок, див. нижче. | [[Off]] |
| [[Skipped version]] | З'являється лише після того, як ви пропустили версію. Натисніть **A**, щоб Kefir Hub знову питав про неї. | — |

Щоб оновити Kefir Hub вручну, відкрийте [[Updater]] → [[Apps]], натисніть **A** на Kefir Hub і зачекайте. Потім знову натисніть **A** на [[Press A to restart]].

**За вибору [[Silent]]** Kefir Hub питає, коли оновлення готове: [[The new version runs after a restart. Restart now?]] Виберіть [[Restart Kefir Hub]] або [[Later]]. Після [[Later]] наступний запуск використовує нову версію.

**За вибору [[Ask]]** вікно [[A new version is available. Update now?]] показує встановлену й нову версію:

- [[Update]]: завантажити, установити й перезапустити.
- [[Later]]: спитати знову під час наступного запуску.
- [[Skip this update]]: більше не питати про цю версію.
- [[What's new]] (**Y**): показати нотатки до випуску всіх версій після вашої, від новіших до старіших. Нотатки подано англійською мовою. Натисніть **B**, щоб повернутися до запитання.

<!-- shot: updater-hub-update-prompt | "A new version is available. Update now?" prompt with Skip this update / What's new on the upper row and Later / Update on the lower row -->

**[[Apps and folders]]** не включає Kefir Hub або DBI, для якого ще не вибрано мову:

- [[Off]]: без перевірки під час запуску.
- [[Silent]]: оновлювати кожну програму й папку під час запуску без запитання.
- [[Ask]]: вікно [[Updates are available:]] перелічує їх. [[Later]] питає знову під час наступного запуску, [[Skip this update]] ховає ці версії, [[Update]] установлює їх.

Оновлення замінює файл Kefir Hub, який ви запустили. Якщо ввімкнено [[Replace hbmenu on exit]], замінюється також `/hbmenu.nro`. Kefir Hub спочатку перевіряє завантажений файл. Перерване завантаження або повна карта пам'яті залишають поточну версію на місці.

## Параметри

Натисніть **+** в [[Updater]].

| Параметр | Що робить | За замовчуванням |
|---|---|---|
| [[Layout]] | Вигляд пунктів: [[List]] або [[Grid]]. | [[List]] |
| [[Downgrade fix]] | Що робити із системним збереженням під час встановлення нижчої прошивки. Див. [Даунгрейд прошивки](#downgrade-the-firmware). | [[Automatic]] |
| [[Apply downgrade fix]] | Запускає виправлення даунгрейду зараз (перезавантаження в TegraExplorer). | — |

## Проблеми

**«Failed to load updater lists.»** Не вдалося завантажити список. Перевірте з'єднання з інтернетом і натисніть **X**.

**Прошивка позначена Unsupported.** Встановлений Kefir для неї застарий. Коли Kefir Hub запропонує, виберіть [[Update Kefir]] або спершу оновіть Kefir.

**«Firmware validation failed».** Файли в папці чи архіві — неповна прошивка або не підходять цій консолі. Завантажте прошивку ще раз.

**Даунгрейд зупиняється з «Firmware update failed» ще до встановлення.** Коли виправлення даунгрейду ввімкнено, встановлення зупиняється, якщо в корені карти пам'яті вже є файл `/startup.te` (чекає інше завдання TegraExplorer, наприклад від [[8GB DRAM status]]). Дайте цьому завданню завершитися або видаліть файл і спробуйте знову. Або встановіть [[Downgrade fix]] у [[Off]].

**Повідомлення попереджає, що теми й переклади не вдалося видалити.** Зазвичай такого не буває. Несумісні теми чи
переклади можуть спричинити помилку Atmosphère 2162-0002 під час наступного запуску, тож приберіть їх, перш ніж запускати нову прошивку:

1. Запустіть TegraExplorer (hekate → **Payloads** → `TegraExplorer.bin`) і виберіть **Kefir Helper**. Він прибере їх на
   нижчому рівні.
2. Після Kefir Helper перевстановіть Kefir. Kefir Helper вимикає багато складових Kefir, щоб запобігти помилкам.
3. Якщо і Kefir Helper не допоміг, перевірте карту пам'яті на помилки.

<!-- TODO(verify): exact place of Kefir Helper in the TegraExplorer menu; link a page on checking the memory card for errors -->

**Консоль не завантажується після даунгрейду.** Виконайте кроки з розділу [Якщо консоль не завантажується після даунгрейду](#if-the-console-does-not-boot-after-a-downgrade).
