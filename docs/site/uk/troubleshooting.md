# Усунення проблем

Що робити, коли щось пішло не так, і як зібрати все потрібне для звіту про помилку.

## Як отримати журнал {#get-the-log}

Журнал записує, що робив Kefir Hub. Типово він вимкнений, бо запис сповільнює програму.

1. Відкрийте [[Tools]] → [[Settings]] → [[General]] і увімкніть [[Logging]].
2. Повторіть дію, яка не вдається.
3. Скопіюйте `/config/kefir/log.txt` на комп'ютер **до наступного запуску Kefir Hub**.
4. Вимкніть [[Logging]].

!!! warning
    `log.txt` очищується під час кожного запуску Kefir Hub, а також коли ви вимикаєте й знову вмикаєте [[Logging]].
    Спершу скопіюйте файл, потім перезапускайте.

Як скопіювати файл, поки Kefir Hub відкритий: через [[MTP]] USB-кабелем або через [[FTP]]
(див. [Обмін файлами з ПК](sharing.md)). Або закрийте Kefir Hub і прочитайте карту пам'яті на комп'ютері: вихід файл не стирає, його очищує лише наступний запуск.

Поки [[Logging]] увімкнено, під час кожного запуску з'являється [[Warning! Logs are enabled, Kefir Hub will run slowly!]]. Так і має бути.

<!-- shot: troubleshooting-logging | Settings, General category, Logging option set to On -->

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

## Kefir Hub ніби завис під час передачі {#kefir-hub-looks-frozen-during-a-transfer}

**Під час встановлення чи копіювання смуга прогресу стоїть, а екран майже не оновлюється.**
На час передачі [[Boost CPU during transfer]] підвищує частоту процесора і знижує частоту графіки, тому
екран може оновлюватися лише кілька разів на секунду. Передача триває і завершується; кнопка HOME працює.

- Дочекайтеся кінця передачі.
- Якщо потрібен плавний екран, вимкніть [[Tools]] → [[Settings]] → [[Install]] → [[Boost CPU during transfer]].
  Встановлення стиснених пакунків (NSZ, XCZ) може стати повільнішим.

## Поширені проблеми {#common-problems}

**Kefir Hub загалом працює повільно.** Перевірте, що [[Logging]] вимкнено.

*[[Applet Mode has limited memory. NSZ packages are unlikely to install. Use Title Mode for reliable installation.]]*
Kefir Hub запущено з Альбому, і йому бракує пам'яті. Запускайте його з іконки на HOME Menu. Щоб створити
іконку, відкрийте [[Tools]], натисніть **+** ([[Install & Share]]) і виберіть [[Install Title Mode forwarder]]. Див. [Початок роботи](getting-started.md).
По MTP та FTP ігри там не встановлюються взагалі. Kefir Hub відхиляє файл. Якщо іконки на HOME Menu ще немає,
він пропонує її додати (на SysMMC спершу питає, чи це ваша основна система). Потім натисніть HOME, відкрийте іконку
і надішліть файл ще раз. Якщо відповісти «ні», запустіть будь-яку гру, утримуючи **R**, і відкрийте Kefir Hub звідти.

*[[Install failed: another installation is in progress.]]* Одночасно працює лише одне встановлення. Дочекайтеся, поки поточне завершиться.

*[[There is not enough free space on the selected storage.]]* Звільніть місце або виберіть інше
значення [[Install location]] у [[Settings]] → [[Install]].

**Консоль не бачить USB-диск, або MTP зникає, коли ви вставляєте диск.** MTP і USB-диски ділять один
USB-порт консолі, тому одночасно працює лише щось одне. Kefir Hub повідомляє [[MTP turned off to free the USB port]] або
[[USB storage turned off to free the USB port]]. Увімкніть [[MTP]] у [[Settings]] → [[Network]] або [[USB storage]]
у [[Settings]] → [[Sources]].

**Копіювання папки на карту пам'яті через MTP нічого не робить.** Відома проблема. Відкрийте папку на комп'ютері і скопіюйте файли з неї. Див. [Встановлення через MTP](install/mtp.md).

*Мережеве розташування не відкривається: [[Connection test failed!]], [[Failed to connect to network storage!]] або
[[The server is reachable but the listing failed. Check the credentials and the shared folder path.]]*
Перевірте адресу сервера, назву спільної папки, ім'я користувача і пароль: [[Settings]] → [[Sources]] → розташування →
**+** ([[Options]]) → [[Edit]]. Консоль і сервер мають бути в одній мережі. Див. [Файловий менеджер](file-browser.md).

*Примітки до випуску в [[About]] не завантажуються.* Вони беруться з GitHub і потребують інтернету. Натисніть **X** ([[Refresh notes]]), щоб спробувати ще раз.

**Альбом відкриває Kefir Hub замість Homebrew Menu.** Увімкнено [[Replace hbmenu on exit]]. Вимкніть його в
[[Settings]] → [[Homebrew]] і на запитання [[Restore hbmenu?]] виберіть [[Restore]]. Якщо Kefir Hub не знаходить
`/switch/hbmenu.nro`, спершу встановіть Homebrew Menu заново.

*[[Web listener started, but its local self-test failed; check the log or use Title Mode]]* Запустіть Kefir Hub
з іконки на HOME Menu або зберіть журнал. Див. [Обмін файлами з ПК](sharing.md).

**Після оновлення прошивки консоль показує помилку 2162-0002.** Її можуть спричинити власні теми і системні переклади,
зроблені для старої прошивки. Оновлення прошивки їх видаляє; якщо воно попередило, що не змогло, видаліть їх вручну. Див. [Оновлення](updater.md).

<!-- draft
- (v0.14.685) встановлення прошивки зупиняється з помилкою 0x24410 (2016-0290): [[An earlier firmware install attempt is still held by the system. Only a restart clears it. Restart the console, then install the firmware again.]] Так буває, коли попереднє встановлення не вдалося або його зупинили, а консоль після цього не перезапускали
-->

**Чіти: Kefir Hub повідомляє, що `prod.keys` не знайдено.** Зніміть ключі консолі за допомогою Lockpick_RCM. Див. [Чіти](cheats.md).

## Розділи «Проблеми» на інших сторінках {#problems-sections-on-other-pages}

- [Встановлення](install/index.md#problems)
- [Встановлення через USB](install/usb.md#problems), [через MTP](install/mtp.md#problems), [через мережу](install/network.md#problems)
- [Збереження](saves.md#problems)
- [Обмін файлами з ПК](sharing.md#problems)
- [Оновлення](updater.md#problems)
- [Налаштування](settings.md#problems)

## Надіслати звіт про помилку {#send-an-error-report}

<!-- draft
- (v0.14.779) **B** or a tap on [[OK]] closes the error box too, not only **A**
- for an unexpected error (an error box with a result code that is not an explained one such as no internet or no space) Kefir Hub sends a report to the developer by itself; there is nothing to press and **X** does nothing; the box shows no link and no question
- boxes for explained errors (no internet, not enough space, a failed download and similar) send nothing
- the old line "If this message appears repeatedly, please open an issue." is gone from the box
- while the report is being sent the box shows nothing about it
- after success the box shows the line "Error report sent (<code>). It will be fixed in the next update." where <code> is the report code like `KH-7Q2M4` (`KH-` and five characters); the finisher must not wrap this line in `[[...]]`
- if the error is already fixed in a newer version, the box names that version and asks to update Kefir Hub; see [Update Kefir Hub](settings.md#update-kefir-hub)
- if sending fails (no network, server down) the box shows nothing about the report and nothing is retried
- the same error is sent once per Kefir Hub session; a second box for it shows the same report code
- the user can name the report code to the developer in the support chat (t.me/xhrxhrxhr); then no log files have to be found and sent by hand
- sent: error code and text, the versions (Kefir Hub, system firmware, Atmosphère, Kefir), the mode (applet or app, emuMMC or sysMMC), the interface language, the end of `/config/kefir/errors.txt`; the end of `/config/kefir/log.txt` only while [[Logging]] is on
- removed on the console before sending: addresses of private servers, logins and passwords, IP addresses, e-mail addresses, the console serial number and device ID, account IDs, profile nicknames in backup file names
- to stop sending: turn on [[Do not send error reports]] in [[Settings]] → [[General]] (default Off, so reports are sent); with it On nothing is sent and the box shows no status line
- STATE (v0.14.734): the receiving server is not switched on yet; until it is, the box shows no status line
-->

<!-- TODO(verify): the owner confirms when the receiving server is switched on; until then the finisher must not present the report round trip (status line, report code) as working -->

<!-- shot: troubleshooting-report-sent | Error box with the line "Error report sent (KH-XXXXX). It will be fixed in the next update." (console only; needs the receiving server switched on) -->

## Як повідомити про помилку {#report-a-bug}

<!-- draft
- first choice: for an error box, Kefir Hub sends the report by itself (see [Send an error report](#send-an-error-report)); tell the developer the report code from the box
- for a problem without an error box, or when the box shows no report code: GitHub issues as before, with the files below
-->

Повідомляйте про помилки на GitHub: <https://github.com/rashevskyv/kefir-hub/issues>

Додайте:

1. **Версію Kefir Hub.** Її видно в лівому верхньому куті екрана, над назвою екрана, а також у
   [[Settings]] → [[General]] → [[About]].
2. **Як ви запустили Kefir Hub:** з Альбому чи з іконки на HOME Menu. І що у вас працює — sysMMC чи emuMMC.
3. **Кроки:** що ви робили, чого очікували, що сталося натомість. Точний текст помилки або знімок екрана.
4. **Файли:** `log.txt` (див. [Як отримати журнал](#get-the-log)), `errors.txt` і звіт про збій, якщо він був.

<!-- shot: troubleshooting-version | Top-left corner of the main screen with the version number -->
