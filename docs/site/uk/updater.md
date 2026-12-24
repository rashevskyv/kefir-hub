# [[Updater]]

Оновлення Kefir, встановлення системної прошивки (оновлення або даунгрейд) і оновлення самого Kefir Hub.

**Де:** [[Tools]] → [[Updater]]

<!-- draft
- since v0.14.743, at the start (and when the network returns) the Hub looks for a new official firmware that the installed Kefir does not support: a box [[New official firmware]] says "do not update the system firmware yet"; when a newer Kefir supports it, the box says to update Kefir first and has an [[Updater]] button
- shown once per firmware; no box on a console without Kefir (no Kefir version file)
-->

<!-- draft
- since v0.14.742, firmware newer than this Kefir supports (since v0.14.744 the list of Kefir releases and their newest firmware comes from the server, nx-links.json; line 2 of the Kefir version file is the fallback) cannot be installed from any path (list, manual folder, manual zip, file browser): the Hub checks the real version of the package, not its name
- a newer Kefir exists: box with [[Update Kefir]]; Kefir installs, console reboots, the Ultrahand notice says to open Kefir Hub, and the Hub then says the firmware can be updated in the Firmware tab (or that this Kefir still does not support it)
- no newer Kefir: error box, "do not update the firmware yet: the console may not start"
- not Kefir (no version file): the Hub does not judge the firmware
-->

<!-- draft
- since v0.14.740, [[Apps]] tab without internet: it shows [[No internet. Waiting for a connection...]] and a button [[Internet settings]] (**A** or a tap) that opens the Wi-Fi list; no "Checking for updates" and no requests are sent
- when the console gets a connection the button goes and the check starts by itself
-->

<!-- draft
- since v0.14.545, Nintendo Switch 2 build: [[Tools]] screen has the [[Updater]] tile again; it has two tabs, kaiHEN and [[Apps]] (**L**/**R** switch); no Kefir and no firmware tabs
- kaiHEN tab: a list of builds with a description each: ouncebrew/kaihen (official), SeanHeuc/kaihen (fixes for starting Switch 1 and Switch 2 Edition games with R, a log on the card), Ben216k/kaihen (mods for system programs, force quit with L+R+ZL+ZR+Plus, reload without restart); the one on the card shows [[On the card:]] and its version
- (v0.14.751) one more build in that list: Olmectron/nx2-flow = SeanHeuc's kaiHEN with the two files of the nx2-flow fork over it (for games started with NX2 Flow: smooth videos, quick starts, large games from the card, a USB drive or a PC). The Hub downloads both: the SeanHeuc release the fork was made for, then the fork; pre-releases of nx2-flow count too. It can be an older kaiHEN than the newest one: the question shows both versions. Always needs a console restart, no reload. The card row shows the version + nx2
- limit: this installs only kaiHEN with the fork, not the NX2 Flow launcher itself
- **A** on a build: asks, downloads the newest release of that build, puts it on the card; restart the console after it; this is also how you switch between builds
- **+** → [[Add fork link]] (a GitHub repository whose releases have a kaiHEN zip; its GitHub description is shown) and [[Remove fork link]]
- at start the Hub offers a newer version of the build that is on the card; (v0.14.752) for the nx2-flow build it does not offer a fork made for an older kaiHEN than the one on the card (**A** on the build still installs it)
- [[Apps]] tab: the same as on Switch 1: A updates one, **Y** [[Update all]] updates all at once (not Kefir Hub itself: press A on it), top row [[Add folder sync]], **+** is the menu of the selected row
- on Switch 2 the [[Apps]] tab takes updates only from the Switch 2 app catalogs: DBI, RetroArch and the Switch 1 GitHub apps are not updated from their Switch 1 releases
-->

<!-- draft
- since v0.14.579, Switch 2: kaiHEN can be reloaded without a console restart. It needs a kaiHEN release with hot reload both running and on the card (merged into kaiHEN on 2026-12-07, after release 20261201.1); the first installation of such a release still needs one console restart
- after an update the Hub asks to reload now: [[Reload]] or [[Later]]; with an older kaiHEN it asks for a console restart, as before
- kaiHEN tab: **+** → [[Reload kaiHEN]] (only shown when it can work), for example after you copied kaiHEN to the card from a PC; plugins restart too
- after the reload the Hub closes to the HOME Menu; open it again as usual
-->

<!-- draft
- the [[Homebrew]] tab has a Kefir Updater tile with its own icon and the line [[Run to update Kefir]], for users of the old Kefir Updater
- **A** on that tile shows the way here: the **R** button in the footer is framed and pressed, the page slides to [[Tools]], the [[Updater]] tile pulses, then this Updater opens; **A** or **B** skips the animation
- after that the Kefir Updater tile is gone from the list for good; [[Options]] (**+**) on the tile → [[Remove]] removes it without the animation
-->

<!-- shot: updater-main | Updater opened on the Kefir tab: tabs Kefir / Firmware / Apps, the state line, Available and Installed lines, the changelog -->

<!-- draft
- the Updater has three tabs at the top: [[Kefir]], [[Firmware]] and [[Apps]]; **L** ([[Previous tab]]) and **R** ([[Next tab]]) switch them, a tap on a tab opens it
- [[Kefir]] tab: one line with the state ([[A Kefir update is available]], [[Kefir is not installed]] or [[You have the latest Kefir installed]]), then [[Available:]] with the Kefir version on offer and [[Installed:]] with the installed version, each on its own line; at the right: [[Scroll the changelog down to install.]]
- below them the Kefir changelog fills the page; the button at the end of the text is [[Install]] (Kefir not installed), [[Update]] (newer Kefir on offer) or [[Reinstall]] (same version)
- [[Firmware]] tab: the header lines [[Current Firmware:]] and [[Console:]], and the FIRMWARE list as before, with [[Install manually]]
- [[Apps]] tab: see "Update apps" below
- without internet the Kefir tab shows [[No internet connection. The list loads when the console connects.]] and loads by itself once the console connects
- the old KEFIR list section is gone; the header above the tabs shows only [[Current Firmware:]] and [[Console:]]; [[Current Kefir:]] and [[Latest Kefir:]] are no longer shown (fix the "four lines" list and the KEFIR section text below)
-->


## Що показує екран

Угорі екрана — чотири рядки:

- [[Current Kefir:]] — версія Kefir, встановлена на карті пам'яті.
- [[Latest Kefir:]] — найновіша версія Kefir у списку завантажень.
- [[Current Firmware:]] — прошивка, на якій зараз працює консоль.
- [[Console:]] — Erista (v1) або Mariko (v2).

Нижче два розділи:

- **KEFIR** — версії Kefir, які можна завантажити. Версія, новіша за вашу, позначена **UPDATE**.
- **FIRMWARE** — версії прошивки для завантаження, а також пункт [[Install manually]] для прошивки, яка вже є на карті пам'яті.
  Версія, нижча за вашу, позначена **DOWNGRADE**. Версія, яку встановлений Kefir не підтримує, позначена
  **Unsupported** (з найвищою підтримуваною версією, якщо вона відома).

Список завантажується щоразу, коли ви відкриваєте [[Updater]], тож консоль має бути під'єднана до інтернету.
Якщо з'єднання ще немає, список завантажиться сам, щойно консоль під'єднається. Щоб завантажити його знову, натисніть **X** ([[Refresh]]).

| Кнопка | Дія |
|---|---|
| **A** | [[Open]] — відкрити вибраний пункт |
| **X** | [[Refresh]] — оновити список і відомості про версії |
| **+** | [[Options]] |
| **B** | [[Back]] |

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

<!-- draft
- replaces steps 1-4: open the [[Kefir]] tab (it opens first); the changelog is the page itself
- scroll with **D-pad**, the sticks, **L**/**R** page keys, or drag the text with a finger
- the button ([[Install]] / [[Update]] / [[Reinstall]]) sits at the very end of the text and turns green when you reach it; press **A** or tap it
- **A** before the end shows: [[Read the changelog to the end, then press]] «button» [[at the very bottom.]]
- steps 5-6 (warning, download, unpack, automatic reboot) stay the same
- before the download a message with one button appears: [[After Kefir is downloaded and unpacked, the console reboots automatically.]] [[Continue]] starts it, **B** cancels
- there is no reboot question at the end any more: the console reboots by itself right after unpacking
-->

<!-- draft
- when a firmware needs a newer Kefir first ([[Update Kefir]] in the firmware prompt), Kefir installs without the warning and without a reboot; the reboot comes after the firmware
-->

1. У розділі **KEFIR** виберіть потрібну версію й натисніть **A**.
2. Відкриється вікно зі списком змін між вашою та вибраною версією (українською, якщо мова інтерфейсу — українська).
3. Прокрутіть до кінця кнопкою **D-pad** донизу (**L** / **R** гортають сторінками). Кнопка [[Install]] стає доступною, лише коли ви дійдете до кінця.
4. Натисніть **D-pad** донизу ще раз, щоб вибрати [[Install]], і натисніть **A**.
5. З'явиться повідомлення «[[After Kefir is downloaded and unpacked, the console reboots automatically.]]». Натисніть [[Continue]], щоб почати, або **B**, щоб скасувати.
6. Kefir Hub завантажить пакет і розпакує його в `/kefir` на карті пам'яті. Також він оновить `payload.bin` і файли завантажувача. Потім консоль перезавантажиться сама.

Після перезавантаження оновлення завершується саме. Нічого робити не потрібно.

У вікні списку змін:

- **Up** і **Down** прокручують на один рядок. Утримуйте кнопку, щоб повторювати.
- **Left**, **Right**, **L** і **R** прокручують на сторінку, не частіше ніж близько чотирьох разів на секунду. Один рядок старої сторінки лишається в полі зору.
- Стіки прокручують плавно: чим сильніше натискаєте, тим швидше рухається текст. Легкий дотик повільний, повне відхилення дає не більше ніж близько 20 рядків на секунду. Тож примітки не можна проскочити за мить.
- [[Install]] вибирається кнопкою **Down** унизу.

<!-- shot: updater-changelog | Kefir tab scrolled to the end of the changelog, the green Install / Update / Reinstall button -->

Щоб скасувати, натисніть **B** у вікні змін. Нічого не завантажується, доки ви не натиснете [[Install]].

Новий Kefir спершу розпаковується поруч зі старим. Старий `/kefir` замінюється, лише коли архів розпаковано повністю. Пошкоджене завантаження або **B** під час розпаковування лишає попередній Kefir, який встановиться при наступному перезавантаженні.

## Оновіть прошивку

1. У розділі **FIRMWARE** виберіть версію й натисніть **A**.
2. Якщо встановлений Kefir не підтримує цю прошивку, Kefir Hub спершу запропонує [[Update Kefir]]. Погодьтеся, щоб установити Kefir; після цього завантаження прошивки продовжиться.
3. Якщо версія нижча за вашу, спершу відкриється попередження про даунгрейд. Див. [Даунгрейд прошивки](#downgrade-the-firmware).
4. Підтвердьте [[Download]]. Архів зберігається в `/config/kefir-updater/firmware.zip` і розпаковується в `/firmware`.
5. Kefir Hub перевіряє файли прошивки («Validating»). Якщо перевірка не пройшла, нічого не встановлюється.
6. Запит на встановлення показує версію, ціль (sysMMC або emuMMC) і те, чи підтримується exFAT. Виберіть [[Install]].
7. Зачекайте. Не вимикайте консоль.
8. Наприкінці з'явиться повідомлення, що власні теми й переклади видалено. Виберіть [[Reboot]].

<!-- draft
- (v0.14.741) замінює кроки 4, 6 і 8: одне запитання перед завантаженням, [[Cancel]] або [[Update]]; далі Hub сам завантажує, перевіряє і встановлює прошивку та перезапускає консоль без інших запитань
- повідомлення перед перезапуском з'являється лише тоді, коли Hub не зміг видалити власні теми й переклади, бо їх треба видалити вручну
- встановлення з карти пам'яті (папка або архів) теж не має запитання після перевірки
- попередження лишаються: нижча версія, як і раніше, відкриває попередження про даунгрейд, а для непідтримуваної версії Hub спершу пропонує [[Update Kefir]]
- (v0.14.592) оновлення Kefir зберігає ваш `hekate_ipl.ini`: Hub кладе його в `/config/kefir/keep/` перед оновленням, а оновлення повертає його на місце
-->

<!-- shot: updater-firmware-confirm | Install firmware prompt with version, sysMMC/emuMMC target, FAT32 + exFAT line, Cancel / Install buttons -->

Після успішного встановлення завантажені файли прошивки (`/firmware` і архів) видаляються.

**B** (Stop) працює, поки оновлення готується («Preparing system update...»). Консоль тоді не змінюється. Коли починається «Applying system update...», Stop чекає завершення, бо прошивка, обірвана посередині, не завантажиться.

## Установіть прошивку з карти пам'яті

Цей спосіб — для прошивки, яку ви вже скопіювали на карту пам'яті: папку або архів `.zip`.

1. У розділі **FIRMWARE** виберіть [[Install manually]] і натисніть **A**.
2. Відкриється файловий менеджер із заголовком [[Select firmware folder]].
3. Виберіть прошивку:
    - **Папка:** відкрийте папку з файлами прошивки й виберіть верхній рядок — [[Select current folder]]. Якщо відкрити будь-який файл у папці, теж буде вибрано цю папку.
    - **Архів `.zip`:** виберіть архів і натисніть **A**.
4. Підтвердьте кнопкою [[Select]] («[[Install firmware from this folder?]]» або «[[Install firmware from this archive?]]»).
5. Архів спершу розпаковується в `/config/kefir-updater/firmware_manual`.
6. Далі — та сама перевірка, запит і встановлення, що й у розділі [Оновіть прошивку](#update-the-firmware).
7. Після завершення встановлення:
    - Якщо ви встановлювали з папки, Kefir Hub запитає, чи видалити папку з прошивкою («[[Delete firmware folder?]]»): [[Keep]] або [[Delete]]. За замовчуванням вибрано [[Keep]]; якщо вибрати [[Keep]] або натиснути **B**, папка залишається незайманою.
    - Якщо ви встановлювали з архіву, Kefir Hub запитає, чи видалити оригінальний архів: [[Keep]] або [[Delete]].

Видаляється лише вибрана папка. Батьківські папки та сусідні файли залишаються на карті пам’яті. Після помилки або скасування встановлення папка зберігається. Якщо видалення не вдалося, з’явиться помилка. Встановлення прошивки залишається успішним. Закрийте помилку, щоб повернутися до запиту перезавантаження.

<!-- shot: updater-firmware-folder-delete | Successful manual folder install: Keep selected, Delete available; USER console capture -->

<!-- shot: updater-manual-picker | File browser in firmware picker mode, "Select current folder" row at the top -->

## Даунгрейд прошивки

Перш ніж щось завантажувати чи встановлювати під час даунгрейду (встановлення прошивки, нижчої за поточну), відкривається вікно [[Firmware downgrade warning]].

<!-- shot: updater-downgrade-warning | Firmware downgrade warning box: Current/Target versions, downgrade fix note, Maintenance Mode steps, QR code, Cancel / confirm buttons -->

У ньому видно поточну й цільову версії та що робити, якщо консоль потім не завантажиться.

!!! warning
    Коли вікно попередження відкривається, вибрана кнопка підтвердження. Якщо одразу натиснути **A**,
    даунгрейд продовжиться. Щоб скасувати, натисніть **B**.

Що буде далі, залежить від параметра [[Downgrade fix]] (натисніть **+** в [[Updater]]):

| Значення | Що робить |
|---|---|
| [[Automatic]] | Готує виправлення даунгрейду без запитань. |
| [[Optional (ask)]] | Щоразу питає «Apply downgrade fix?». |
| [[Off]] | Ніколи не застосовує виправлення. |

Виправлення даунгрейду видаляє системне збереження `8000000000000073` після встановлення. Воно виконується в TegraExplorer:
після даунгрейду з виправленням запит на перезавантаження запускає TegraExplorer замість звичайного перезавантаження.
Після перезавантаження з'явиться екран TegraExplorer: він сам виконає роботу й повернеться в прошивку.
Що виправлення спрацює, не гарантовано.

Виправлення можна запустити й окремо: **+** → [[Apply downgrade fix]] → [[Apply]]. Консоль перезавантажиться в TegraExplorer.

### Якщо консоль не завантажується після даунгрейду

Якщо прошивка однаково не завантажується, єдиний вихід — Maintenance Mode:

1. Увімкніть консоль. Після логотипа Kefir з'явиться тризуб.
2. Щойно з'явиться тризуб, натисніть обидві кнопки гучності (**+** і **−**) і не відпускайте. З'явиться логотип
   Atmosphère (синьо-жовтий), потім логотип із лінивцем, а тоді Maintenance Mode.
3. Виберіть «Скинути консоль без видалення збережень» (так пункт називається, коли мова системи українська;
   англійською — «Initialize Console Without Deleting Save Data»).

Усі ігри буде видалено, їх доведеться встановити знову. Профілі, більшість налаштувань і всі збереження
залишаться. Потім консоль повідомить, що папка `Nintendo` на карті пам'яті недійсна, і запропонує її видалити.
Погодьтеся — на збереження це не вплине.

У вікні попередження є також QR-код з посиланням на інструкцію з ручного даунгрейду.

## Update apps

<!-- draft
- the [[Apps]] tab lists Kefir Hub, DBI and every app from the [[Homebrew]] tab, with [[Installed:]] and [[Newest:]] versions; while it loads: [[Checking for updates...]]; empty: [[No apps found.]]
- the tag per app: [[UPDATE]], [[Up to date]] or [[No update info]]
- **A** on an app with [[UPDATE]] downloads the new version: Kefir Hub from its GitHub release, DBI from DBIPatcher, UAModDownloader, UAPlay, ModCD and SimpleModDownloader (the apps of [Software](software.md)) from their own GitHub release, RetroArch from the libretro buildbot nightly, other apps from the [[Homebrew App Store]] sources; then "<app>: [[updated]]"
- RetroArch: [[Installed:]] and [[Newest:]] are build dates (the nightly has no version number); a RetroArch installed before this version, or not by the Hub, shows [[UPDATE]] once
- Kefir Hub: the row shows the download percent, then [[Press A to restart]]; on error [[Failed, press A to try again]]
- DBI: if the DBI language is not known, the Hub asks [[Which language does your DBI use?]]; with no choice it says [[Choose the DBI language in Additional programs → DBI.]]
- Wind Waker HD (SwitchWakerHD, `/switch/wwhd/wwhd.nro`): the tag is [[New version]], not [[UPDATE]]; each user builds the game on a computer from their own copy, so the Hub only compares the version with the GitHub release; **A** shows how to update and the address of the release; **Y** and the check at the start leave it out
- **A** on an app without an update: [[Already the newest version.]] or [[No source knows this app.]]
- **X** ([[Refresh]]) checks again
- посилання (синхронізація папки, форк) спершу питають [[Manual (Keyboard)]] чи [[From Phone / PC]] (QR-код / вебсторінка); папка на картці — [[Browse]] (вибір папки, там є [[Create folder with Title ID]]) чи [[Type the path]]
- останнє питання синхронізації — [[Name shown in the Updater]] (пропонується назва репозиторію)
- вкладка [[Apps]]: верхній рядок [[Add folder sync]] додає папку (A). **+** — меню лише вибраного рядка: [[Update]]; у синхронізації папки також [[Rename]], [[Edit]] (посилання GitHub або папка на картці; нова папка отримує всі файли, старі лишаються) і [[Delete]] (питає; файли лишаються на картці)
- folder sync: the Hub asks [[GitHub folder link]] (for example https://github.com/user/repo/tree/main/folder, the repo alone also works) and then [[Folder on the card]] (default /switch/<folder name>)
- the folder is a row of the tab: [[Installed:]] and [[Newest:]] are the short ids of its last commit, [[UPDATE]] when the folder changed; **A** (or **Y**) copies only the new and changed files, and removes files that the folder dropped and an earlier sync wrote; other files in the card folder stay
- the list is /config/kefir/folder_sync.json, a JSON array of name, repo, branch, remote_dir, local_dir; it can be edited on a PC
- мод може додати себе сам: файл .json у /config/kefir/folder_sync.d/ (один запис або масив) переноситься у список, коли завантажується вкладка [[Apps]]; наявні записи лишаються, видалений не повертається
-->

<!-- draft
- [[Apps]] tab: each app row has the icon of the app (from its .nro on the card); a folder sync row has a folder icon
-->

<!-- shot: updater-apps | Updater Apps tab: Kefir Hub, DBI and homebrew apps with Installed/Newest versions and UPDATE tags -->

## Оновіть Kefir Hub

Kefir Hub перевіряє наявність власної нової версії під час запуску. Поведінку задає пункт
[[Settings]] → [[General]] → [[Auto-update]] (див. [Налаштування](settings.md)).

| Параметр | Що робить | За замовчуванням |
|---|---|---|
| [[When to install]] | [[Off]]: не перевіряти. [[Silent]]: завантажувати у фоні; наступний запуск відкриє нову версію. [[Ask]]: показувати запит, коли знайдено нову версію. | [[Silent]] |
| [[Update now]] | Завантажує реліз, що очікує, або повторює невдале завантаження. Коли нова версія готова, виберіть цей пункт, щоб перезапустити Kefir Hub. | — |
| [[Skipped version]] | З'являється, лише якщо ви пропустили версію. Виберіть його, щоб Kefir Hub знову питав про цю версію. | — |

<!-- draft
- [[Apps and folders]] in [[Settings]] → [[General]] → [[Auto-update]] (separate from [[When to install]], which is only for Kefir Hub): [[Off]] (default), [[Silent]] (at the start, after the console is online, every app and folder with an update is updated without a question), [[Ask]] (a box [[Updates are available:]] lists them: [[Later]] asks again at the next start, [[Skip this update]] hides that version until a newer one, [[Update]]); Kefir Hub and a DBI without a chosen language are never part of it
- [[Update now]] is no longer in [[Settings]] → [[General]] → [[Auto-update]]: update Kefir Hub by hand in [[Updater]] → [[Apps]] → Kefir Hub (**A**, the row shows the percent, then [[Press A to restart]]); see "Update apps"
-->

У режимі [[Ask]] за кожного запуску, коли є нова версія, з'являється запит
«[[A new version is available. Update now?]]»

- [[Later]] — спитати знову під час наступного запуску.
- [[Skip this update]] — більше не питати про цю версію.
- [[Update]] — завантажити й установити зараз. Після завершення перезапустіть Kefir Hub.

<!-- draft (v0.14.395): What's new in the update prompt
- The prompt shows "<installed> -> <new>" under the question. Upper row: [[Skip this update]] | [[What's new]]; lower row: [[Later]] | [[Update]].
- **Y** (or [[What's new]] + **A**) opens the [[What's new]] screen: the release notes of every version after the installed one up to the new one, newest first. Subtitle: [[Installed: ]] <version> and [[Update]]: <version>. **X** reloads the notes.
- **B** on that screen returns to the same prompt. The notes are in English (GitHub release notes).
-->

<!-- shot: updater-hub-update-prompt | "A new version is available. Update now?" prompt with Skip this update / What's new on the upper row and Later / Update on the lower row (retake) -->

Оновлення замінює той файл Kefir Hub, з якого ви його запустили. Якщо ввімкнено [[Replace hbmenu on exit]], замінюється також `/hbmenu.nro`.

Завантажений файл Kefir Hub перевіряється, перш ніж замінить запущений: це має бути повний NRO. Перерване завантаження або повна карта памʼяті лишають поточний Kefir Hub робочим.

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
