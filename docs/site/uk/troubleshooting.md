# Усунення проблем

Що робити, коли щось пішло не так, і як зібрати все потрібне для звіту про помилку.

## Як отримати журнал {#get-the-log}

Журнал записує, що робив Kefir Hub. Типово він вимкнений, бо запис сповільнює програму.

1. Відкрийте [[Tools]] → [[Settings]] → [[About Hub]] → [[For developers]] і увімкніть [[Logging]].
2. Повторіть дію, яка не вдається.
3. Скопіюйте `/config/kefir/log.txt` на комп'ютер **до наступного запуску Kefir Hub**.
4. Вимкніть [[Logging]].

!!! warning
    `log.txt` очищується під час кожного запуску Kefir Hub, а також коли ви вимикаєте й знову вмикаєте [[Logging]].
    Спершу скопіюйте файл, потім перезапускайте.

Як скопіювати файл, поки Kefir Hub відкритий: через [[MTP]] USB-кабелем або через [[FTP]]
(див. [Обмін файлами з ПК](sharing.md)). Або закрийте Kefir Hub і прочитайте карту пам'яті на комп'ютері: вихід файл не стирає, його очищує лише наступний запуск.

Поки [[Logging]] увімкнено, під час кожного запуску з'являється [[Warning! Logs are enabled, Kefir Hub will run slowly!]]. Так і має бути.

<!-- shot: troubleshooting-logging | Settings, About Hub, For developers: Logging set to On -->

## Список помилок (errors.txt) {#the-error-list-errorstxt}

`/config/kefir/errors.txt` записується навіть тоді, коли [[Logging]] вимкнено. Він зберігає записи з попередніх запусків,
кожен із датою і часом, і починається заново, коли виростає понад приблизно 256 КБ.

Сюди потрапляють пакунки з черги встановлення, які не вдалося встановити. Коли черга завершується з помилками,
підсумок показує, скільки помилок записано; натисніть **Y**, щоб переглянути їх на консолі. Див. [Встановлення](install/index.md).

## Звіти про збої {#crash-reports}

**Уся консоль зупиняється на екрані помилки Atmosphère.** Екран називає файл, який він зберіг:
`/atmosphere/fatal_errors/report_<номер>.bin`. Сфотографуйте екран і надішліть цей файл.

**Kefir Hub закривається, консоль показує помилку, але далі працює.** Atmosphère записує звіт у
`/atmosphere/crash_reports/` (файл `.log`, у назві — позначка часу). Надішліть найновіший.

<!-- TODO(verify): does Atmosphère write a crash_reports entry for every Kefir Hub crash in both Applet Mode (Album) and as a HOME Menu title? -->

## Kefir Hub ніби завис під час встановлення {#kefir-hub-looks-frozen-during-a-transfer}

**Під час встановлення чи стиснення гри смуга прогресу стоїть, а екран майже не оновлюється.**
[[Speed up install and compression]] підвищує частоту процесора і знижує частоту графіки, тому
екран може оновлюватися лише кілька разів на секунду. Робота триває і завершується; кнопка HOME працює.

- Дочекайтеся кінця встановлення чи стиснення.
- Якщо потрібен плавний екран, вимкніть [[Tools]] → [[Settings]] → [[Games]] → [[Space, speed and queue]] → [[Speed up install and compression]].
  Встановлення стиснених пакунків (NSZ, XCZ) може стати повільнішим.

## Поширені проблеми {#common-problems}

<!-- draft
- Themezer distinguishes a storage failure while downloading from a network failure; the error tells the user to check the microSD card or available space.
- A path over about 255 characters (folders and file name together): extracting there fails and the error says to use a folder closer to the root or shorter names. Deleting such files in the File Browser works.
- Restoring a backup larger than the save on the console: the error says to use [[Increase save size]] on the [[Saves]] tab of the game, then restore again.
- A failed NRO launch shows its path. A missing file can be restored or the app reinstalled; an invalid or incomplete NRO should be downloaded or copied again.
- If the app store cannot resolve a download server, the error suggests checking the console's DNS settings or trying later.
- If the system cannot find a game during removal, the error suggests refreshing the game list or restarting the console.
- App Store removes a stale package record when its NRO is already absent; other errors removing the NRO or package record are reported.
- Canceling a theme, Themezer screenshot or cheats-pack download stops it without a network error dialog.
- A timed-out app download reports the timeout and suggests checking the connection or trying later; interrupted HTTP GETs downloaded into memory are retried.
- If deleting homebrew fails, the error shows the file or folder path that failed, including a non-empty app folder.
- v0.14.963: a locked file (for example a file that cannot be deleted): the error also says [[If a restart does not help, clear the file's Read-only attribute on a PC.]] A file copied from a PC can carry this attribute, and the console cannot remove it.
- Deleting: when the console cannot open a folder inside the selection, the error now names that folder. The items before it are already deleted.
- If the file system reports too many open files, the error suggests closing other apps or restarting the console.
- If a file and folder need the same path during a download queue, the queue skips the conflict, continues the remaining downloads and shows the conflicting path.
- A USB drive pulled out while its folder is open: the File Browser says [[USB drive removed]], it does not blame the microSD card.
- A zip file that exists but cannot be opened is reported as a damaged archive, not as a missing path.
- Firmware validation on damaged files says [[This folder does not contain a valid Nintendo Switch firmware package. Select the folder with the .nca files inside, or download the firmware again.]]
- Sharing a folder that does not exist yet (no backup, no screenshot) shows a notification, not an error box.
- On sysMMC, turning on [[Replace hbmenu on exit]] shows no error about the Kefir Hub icon: the Hub writes the icon only on emuMMC.
-->

**Kefir Hub загалом працює повільно.** Перевірте, що [[Logging]] вимкнено.

*[[Applet Mode has limited memory. NSZ packages are unlikely to install. Use Title Mode for reliable installation.]]*
Kefir Hub запущено з Альбому, і йому бракує пам'яті. Запускайте його з іконки на HOME Menu замість цього. Щоб створити
іконку, відкрийте [[Tools]], натисніть **+** ([[Install & Share]]) і виберіть [[Install Title Mode forwarder]]. Див. [Початок роботи](getting-started.md).

**Гра не встановлюється через MTP або FTP.** У режимі апплета Kefir Hub відхиляє файл. Якщо іконки на HOME Menu ще немає, він пропонує її додати. На sysMMC він спочатку запитує, чи це ваша основна система. Потім натисніть HOME, відкрийте іконку і надішліть файл знову. Якщо ви не хочете іконку, запустіть будь-яку гру, утримуючи **R**, і відкрийте Kefir Hub звідти.

*[[Install failed: another installation is in progress.]]* Одночасно виконується лише одне встановлення. Дочекайтеся завершення поточного.

*[[There is not enough free space on the selected storage.]]* Звільніть місце або виберіть інше
місце встановлення [[Install location]] у меню [[Settings]] → [[Games]].

**Консоль не бачить USB-диск, або MTP зникає, коли ви під'єднуєте диск.** MTP та USB-диски використовують USB-порт консолі, тому одночасно працює лише один із них. Kefir Hub повідомляє [[MTP turned off to free the USB port]] або
[[USB storage turned off to free the USB port]]. Виберіть [[MTP]] у меню [[Settings]] → [[PC access]] → [[MTP]] або [[USB storage]]
у меню [[Settings]] → [[Sources]].

**Копіювання папки на карту пам'яті через MTP нічого не робить.** Відома проблема. Відкрийте папку на комп'ютері і натомість скопіюйте файли всередині неї. Див. [Встановлення через MTP](install/mtp.md).

*Мережеве розташування не відкривається: [[Connection test failed!]], [[Failed to connect to network storage!]] або
[[The server is reachable but the listing failed. Check the credentials and the shared folder path.]]*
Перевірте адресу сервера, назву спільної папки, ім'я користувача та пароль у меню [[Settings]] → [[Sources]] → розташування →
**+** ([[Options]]) → [[Edit]]. Консоль і сервер мають бути в одній мережі. Див. [Файловий менеджер](file-browser.md).

*Примітки до випуску в розділі [[About]] не завантажуються.* Вони надходять з GitHub і потребують підключення до інтернету. Натисніть **X** ([[Refresh notes]]), щоб спробувати знову.

**Альбом відкриває Kefir Hub замість Homebrew Menu.** Увімкнено параметр [[Replace hbmenu on exit]]. Вимкніть його в
меню [[Settings]] → [[Homebrew]] і виберіть [[Restore]] для запиту [[Restore hbmenu?]]. Якщо Kefir Hub повідомляє, що не може знайти файл `/switch/hbmenu.nro`, спочатку знову встановіть Homebrew Menu.

*[[Web listener started, but its local self-test failed; check the log or use Title Mode]]* Запустіть Kefir Hub
з іконки на HOME Menu або отримайте журнал. Див. [Обмін файлами з ПК](sharing.md).

**Після оновлення прошивки консоль показує помилку 2162-0002.** Власні теми та системні переклади, створені для старої прошивки, можуть спричинити це. Оновлення прошивки видаляє їх; якщо воно попередило, що не може цього зробити, видаліть їх вручну. Див. [Оновлення](updater.md).

*[[An earlier firmware install attempt is still held by the system. Only a restart clears it. Restart the console, then install the firmware again.]]* Попередню спробу встановлення прошивки було перервано або зупинено, і після цього консоль не перезапускали. Код помилки: 0x24410 (2016-0290). Перезапустіть консоль, а потім знову встановіть прошивку.

**Чіти: Kefir Hub повідомляє, що файл `prod.keys` не знайдено.** Зніміть ключі консолі за допомогою Lockpick_RCM. Див. [Чіти](cheats.md).

## Розділи «Проблеми» на інших сторінках {#problems-sections-on-other-pages}

- [Встановлення](install/index.md#problems)
- [Встановлення через USB](install/usb.md#problems), [через MTP](install/mtp.md#problems), [через мережу](install/network.md#problems)
- [Збереження](saves.md#problems)
- [Обмін файлами з ПК](sharing.md#problems)
- [Оновлення](updater.md#problems)
- [Налаштування](settings.md#problems)

## Надіслати звіт про помилку {#send-an-error-report}

<!-- draft
- a download that fails because of DNS or a timeout counts as a connection problem: Kefir Hub does not offer an error report for it (app store, Kefir apps, themes)
- when a file is locked, errors.txt (and so the report) also gets the last starts and exits of games, HOME Menu icons and the Album, and the sleeps of the console, with date and time
-->

Коли стається щось несподіване, з'являється вікно з кодом помилки. Тоді Kefir Hub сам надсилає звіт розробнику. Натискати нічого не потрібно. Закрийте вікно кнопкою **A**, **B** або торкніться [[OK]].

- Після надсилання звіту вікно показує код, наприклад `KH-7Q2M4`. Ви можете передати цей код розробнику в чаті підтримки `t.me/xhrxhrxhr`.
- Якщо новіша версія вже виправляє помилку, вікно радить оновити Kefir Hub. Дивіться [Оновити Kefir Hub](settings.md#update-kefir-hub).
- Якщо вікно нічого не пише про звіт, звіт не надіслано: не було інтернету або сервер не відповів. У такому разі [повідомте про баг самостійно](#report-a-bug).

Помилки зі зрозумілою причиною, як-от відсутність інтернету, брак місця чи невдале завантаження, звіт не надсилають. Та сама помилка надсилається один раз, доки ви не закриєте Kefir Hub.

У звіті є:

* Код і текст помилки.
* Версії Kefir Hub, системної прошивки, Atmosphère та Kefir.
* Режим (Applet Mode або Title Mode) і система (emuMMC або sysMMC).
* Мова інтерфейсу.
* Кінець `/config/kefir/errors.txt`.
* Кінець `/config/kefir/log.txt` — лише коли ввімкнено [[Logging]].

Перед надсиланням консоль видаляє адреси серверів, логіни й паролі, IP-адреси, адреси електронної пошти, серійний номер та ідентифікатор консолі, ідентифікатори акаунтів і назви профілів.

Щоб вимкнути звіти, вимкніть [[Send error reports]] у [[Settings]] → [[About Hub]].

<!-- shot: troubleshooting-report-sent | Error box with the line "Error report sent (KH-XXXXX). It will be fixed in the next update." (console only; needs the receiving server switched on) -->

## Як повідомити про помилку {#report-a-bug}

Якщо вікно помилки показує код звіту, Kefir Hub уже надіслав звіт (див. [Надіслати звіт про помилку](#send-an-error-report)). Передайте цей код розробнику.

Якщо вікна помилки не було або воно не показує код звіту, повідомте про помилку на GitHub: [github.com/rashevskyv/kefir-hub/issues](https://github.com/rashevskyv/kefir-hub/issues)

Додайте:

1. **Версію Kefir Hub.** Вона у лівому верхньому куті екрана, над назвою екрана, та в
   [[Settings]] → [[About Hub]] → [[About]].
2. **Як ви запустили Kefir Hub:** з Альбому чи з іконки на HOME Menu. Також напишіть, чи запускаєте ви sysMMC або emuMMC.
3. **Кроки:** що ви робили, чого очікували, що сталося натомість. Точний текст помилки або знімок екрана.
4. **Файли:** `log.txt` (див. [Як отримати журнал](#get-the-log)), `errors.txt` і звіт про збій, якщо він був.

<!-- shot: troubleshooting-version | Top-left corner of the main screen with the version number -->
