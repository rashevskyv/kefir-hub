# [[Users]]

Керування профілями користувачів на консолі: створення, перейменування, зміна аватара, видалення, офлайн-прив'язка
профілів до Nintendo Account і резервна копія всіх профілів разом з наіграними годинами.

**Де:** [[Tools]] → [[Tools]] → [[Users]]

<!-- shot: users-list | Users screen in the default Grid layout, three profiles: two Linked (green), one Not linked (red) -->

Перед запуском TegraExplorer Kefir Hub порівнює версію на карті пам’яті з вбудованою копією. Якщо файл відсутній, Hub встановлює свою копію. Якщо версія на карті старіша, Hub оновлює її. Однакову або новішу версію залишає. Якщо встановлення не вдалося, Hub не запускає payload.

## Список профілів {#the-profile-list}
Для кожного профілю видно аватар, ім'я, стан прив'язки та ID користувача. Стан буває такий:

| Стан | Що означає |
|---|---|
| [[Linked]] (зелений) | Профіль прив'язаний до Nintendo Account. Це може бути справжній обліковий запис або прив'язка, зроблена Kefir Hub; у списку їх не розрізнити. |
| [[Not linked]] (червоний) | Профіль не прив'язаний до Nintendo Account. |
| [[Link status unavailable]] (сірий) | Kefir Hub не зміг прочитати стан прив'язки цього профілю. |

Кнопки на цьому екрані:

- **A** або **+** відкриває [[Options]] для вибраного профілю.
- **X** позначає профіль, **Y** інвертує позначки. Позначені профілі використовують [[Delete user]] та [[Unlink Nintendo Account]].
- **B** знімає позначки; якщо нічого не позначено — повертає назад.

## Створити профіль {#create-a-profile}
1. Натисніть **A** і виберіть [[Create user]].
2. Відкриється системне вікно створення користувача. Задайте там ім'я та іконку й завершіть.
3. Новий профіль з'явиться у списку.

На консолі може бути щонайбільше 8 профілів. Якщо їх уже 8, Kefir Hub покаже повідомлення і не відкриє вікно створення.

## Перейменувати профіль {#rename-a-profile}
1. Виберіть профіль, натисніть **A**, виберіть [[Rename]].
2. Введіть нове ім'я на клавіатурі й підтвердьте.

Ім'я вміщує до 31 латинського символу або до 15 кириличних літер. Довше ім'я обрізається без попередження.

## Змінити аватар {#change-the-avatar}
1. Виберіть профіль, натисніть **A**, виберіть [[Change avatar]].
2. У [[Choose an avatar]] виберіть одне з:
    - аватар іншого профілю на цій консолі;
    - зображення з `/config/kefir/avatars/` (`.jpg`, `.jpeg`, `.png`, `.bmp`) — вони показані як плитки;
    - [[From SD]] — будь-яке зображення на карті пам'яті, яке потім можна обрізати;
    - **SteamGridDB** — введіть назву гри й виберіть іконку. Потрібні інтернет і ключ API SteamGridDB;
      якщо ключа немає, Kefir Hub покаже QR-код, щоб вставити ключ із телефона.
3. Kefir Hub запише аватар і запропонує перезавантаження. Новий аватар з'явиться в меню HOME після перезавантаження.
   Натисніть [[Reboot]] зараз або [[Later]].

<!-- shot: users-avatar-picker | Choose an avatar screen: profile avatars, From SD tile and SteamGridDB tile -->

## Видалити профіль {#delete-a-profile}
1. Виберіть профіль (або позначте кілька кнопкою **X**), натисніть **A** і виберіть [[Delete user]].
2. Kefir Hub спершу пропонує зробити резервну копію всіх профілів на консолі (ім'я, аватар, прив'язка Nintendo Account). Виберіть [[Back up all profiles]] або [[Without backup]]. Резервна копія зберігається в `/config/kefir/account_backups/`.
3. Якщо профілі мають ігрові збереження, Kefir Hub також пропонує зробити їх резервну копію. Виберіть [[Choose saves]], позначте ігри кнопкою **X** і натисніть **A**. Або виберіть [[Skip]]. Збереження потрапляють у вашу папку резервних копій, див. [Збереження](saves.md).
4. Утримуйте **A** для підтвердження.
5. Профілі та їхні збереження видаляються.

Видалити всі профілі не можна: принаймні один має залишитися.

**Скасування.** Перед видаленням профілю Kefir Hub завжди кладе копію профілю та його збережень у [[Trash]]. Якщо копіювання не вдалося, нічого не видаляється. Копія зберігається там 30 днів або доки на карті пам'яті не забракне місця. Щоб повернути профіль:

1. Відкрийте [[Tools]] → [[Tools]] → [[Trash]], натисніть **A** на рядку [[User profile and its saves]] і виберіть [[Restore]].
2. Відновіть профіль у [[Users]] → [[Manage Backups]].
3. Відновіть збереження у [[Saves]].

<!-- draft v0.14.899
- On Nintendo Switch 1, restore the saves in [[Games and Saves]], tab [[Backups]] (the [[Saves]] tile is now part of it)
-->

Якщо ви пропустили резервну копію, вікно підтвердження все одно попереджає, що профіль неможливо відновити. Копія в [[Trash]] створюється і в цьому разі.

### Відв'язати Nintendo Account

[[Unlink Nintendo Account]] спершу пропонує [[Back up all profiles]] або [[Without backup]]. Резервна копія зберігає прив'язку Nintendo Account, тож відновлення скасовує відв'язку. Kefir Hub також зберігає копію в `/config/kefir/account_link_rollback/`.

Якщо профіль показує [[Link status unavailable]], Kefir Hub не може прочитати його прив'язку і не прив'язує його знову. Спочатку відв'яжіть цей профіль, а потім прив'яжіть його.

Якщо ви виберете [[Link to OpenPak]] для профілю, який усе ще має прив'язку Nintendo Account, Kefir Hub пропонує [[Unlink and reboot]]. Після перезапуску він одразу запитує: [[Link to OpenPak]] або [[Later]].

<!-- draft v0.14.885: when the sign-in screen ran to its end and the console then refuses the link, the error box says [[Failed to link Nintendo Account.]] with the error code, not that the sign-in could not be opened -->
<!-- draft v0.14.954: [[Unlink and reboot]] is offered every time the console refuses the link with error 2124-0130, also for a profile that the console reports as not linked to a Nintendo Account but that still has an account link (for example left by an offline link). The message is [[The profile %s already has an account link (to a Nintendo Account, or one left from before), so it cannot be linked to OpenPak yet. Kefir Hub removes it now and restarts the console. After the restart it offers to link the profile to OpenPak.]] -->
<!-- draft v0.14.954: error 2124-0130 without a network account on the profile still shows the error box only -->
<!-- draft v0.14.959: when the sign-in worked and the console's account service then refuses the link (an error of module 2124, for example 2124-3121), the error box also says [[Try this: create a new user profile (Users → Create user) and link the new profile.]] Tell the reader: create a new profile with [[Create user]] and link the new one. It is a suggestion; it does not always help -->
<!-- draft v0.14.959: when a download of a cheats pack, a translation or a Kefir Hub update fails, the error box now names the cause where it knows it (no server address found, the server did not answer) -->

<!-- shot: users-delete-hold | Hold-to-confirm dialog for deleting one user -->

## Прив'язати профілі до Nintendo Account офлайн {#link-profiles-to-a-nintendo-account-offline}
Деякі ігри не запускаються, якщо профіль не прив'язаний до Nintendo Account. Вони перевіряють лише сам факт прив'язки.
Kefir Hub може створити таку прив'язку без інтернету, використовуючи облікові записи, вбудовані в Kefir Hub («донори»).

Що відбувається:

- Кожен профіль зі станом [[Not linked]] отримує прив'язку. Кожен — від окремого донора. Уже прив'язані профілі
  не змінюються.
- Ігрові збереження не видаляються і не змінюються.
- Одразу після прив'язки консоль перезавантажується.
- Перед записом Kefir Hub копіює файли прив'язки, які замінює, у `/config/kefir/account_link_rollback/`.

Кроки:

1. Натисніть **A** і виберіть [[Link Nintendo Account]].

На sysMMC пропозиція привʼязати непривʼязані профілі під час запуску не зʼявляється ніколи. [[Link Nintendo Account]] на sysMMC спершу попереджає: акаунт-донор на оригінальній системі призводить до бану консолі, щойно sysMMC вийде в мережу. Типово вибрано [[Back]], а [[Link anyway]] продовжує.

2. Підтвердьте кнопкою [[Link and reboot]].
3. Після перезавантаження профілі матимуть стан [[Linked]].

<!-- shot: users-link-confirm | Confirmation dialog for Link Nintendo Account with Link and reboot button -->

!!! danger
    Користуйтеся цим лише на emuMMC (emuNAND), ізольованому від серверів Nintendo. Прив'язка донора несе ризик
    бана; вона працює лише тому, що консоль не з'єднується із серверами Nintendo.
    Прив'язка донора — це не ваш Nintendo Account. Ті самі донори вбудовані в кожну копію Kefir Hub.

## Зняти прив'язку Nintendo Account {#remove-a-nintendo-account-link}
1. Позначте кнопкою **X** прив'язані профілі, з яких треба зняти прив'язку. Якщо нічого не позначено, прив'язку
   знімуть лише з профілю під курсором.
2. Натисніть **A**, виберіть [[Unlink Nintendo Account]]. Kefir Hub спершу запропонує зберегти всі профілі: виберіть [[Backup all accounts]] або [[Skip]].
   Потім підтвердьте кнопкою [[Unlink and reboot]].
3. Консоль перезавантажиться.

Знімається будь-яка прив'язка, зокрема справжнього Nintendo Account, а не лише прив'язки донорів.

Якщо ви зняли прив'язку справжнього Nintendo Account на emuMMC, прив'яжіть профіль знову через
[[Link Nintendo Account]] у Kefir Hub, а не через системні налаштування.

## Нагадування про прив'язку під час запуску {#the-link-reminder-at-startup}
Коли Kefir Hub запускається на emuMMC і хоча б один профіль має статус [[Not linked]], програма пропонує їх прив'язати:

- [[Link and reboot]] прив'язує всі неприв'язані профілі, як описано вище, і перезапускає консоль.
- [[Link through OpenPak]] сам по собі профілі не прив'язує. Він відкриває [[Users]] зі списком профілів консолі та облікових записів OpenPak. Там ви створюєте обліковий запис або входите в нього та прив'язуєте кожен профіль. Дивіться [Налаштування Kefir](kefir-settings.md#openpak).
- [[Later]] відкриває вікно з двома кнопками. [[Close]] закриває нагадування до наступного запуску Kefir Hub. [[Don't remind again]] вимикає його. Ви й далі можете прив'язувати профілі в [[Users]].

Нагадування не показується, коли Kefir Hub запускається поверх згорнутої гри в режимі аплета або коли чекає незавершене відновлення профілю (натомість Kefir Hub показує повідомлення про відновлення).

Окремого перемикача в меню, щоб знову ввімкнути нагадування, немає. Для цього відкрийте `/config/kefir/config.ini` і задайте
`account_link_prompt_skip=0` у розділі `[config]`.

<!-- shot: users-launch-reminder | Startup dialog "Some user profiles are not linked" with Later, Link through OpenPak, Link and reboot -->

## Резервна копія і відновлення профілів та годин {#back-up-and-restore-profiles-play-hours}
Розділ [[CONSOLE MOVE]] в [[Options]] копіює всі профілі консолі разом з наіграними годинами (час гри, який показують
меню HOME і журнал активності). Головне призначення — переїзд на іншу консоль, див.
[Перенесення між консолями](console-transfer.md#move-profiles-and-play-hours). Також це резервна копія цієї консолі.

### Резервна копія {#back-up}
1. Натисніть **A**, виберіть [[Backup profiles & play hours]], підтвердьте кнопкою [[Backup]].
2. Kefir Hub копіює профілі та години в `/config/kefir/nand_transfer/` у файл `.kefir-nand.zip`.
3. Якщо система саме використовує ці файли, консоль сама перезапуститься в TegraExplorer, скопіює їх там і
   повернеться в hekate. Запустіть Kefir і відкрийте Kefir Hub: він повідомить, що копію зроблено.
   Якщо TegraExplorer не закінчив дамп, Kefir Hub запропонує [[Later]], [[Cancel operation]] та [[Retry]].
   Консоль не перезавантажиться, поки ви не виберете [[Retry]].
   [[Later]] (або **B**) закриває повідомлення без перезавантаження. Незавершений дамп лишається на карті, а
   повідомлення не з'явиться знову до наступного запуску Kefir Hub. [[Cancel operation]] скасовує цю спробу:
   видаляє тимчасову папку, її скрипти й нагадування, а готові резервні копії зберігає. [[Retry]] знову створює
   цільову папку й перезапускає TegraExplorer. Якщо папку підготувати не вдалося, Kefir Hub повідомить про це
   і не перезавантажить консоль.

   Готові резервні копії та страхові копії зберігаються. Якщо очищення не вдалося, Kefir Hub показує помилку.

### Відновлення {#restore}
!!! warning
    Відновлення замінює **всі** профілі на цій консолі профілями з копії. Якщо відновлювати й години, журнал гри
    цієї консолі теж замінюється. Спершу зробіть резервну копію SYSTEM у hekate.

1. Натисніть **A**, виберіть [[Restore profiles & play hours]].
2. Виберіть копію й натисніть **A**.
3. Виберіть [[Profiles only]] або [[Profiles + play hours]]. Для копії без годин буде лише [[Restore profiles]].
4. Kefir Hub підготує відновлення й покаже, що станеться. Натисніть [[Launch TegraExplorer]].
5. Консоль перезапуститься в TegraExplorer, запише копію й повернеться в hekate. Не чіпайте консоль, поки
   TegraExplorer працює.
6. Запустіть Kefir і відкрийте Kefir Hub. Він покаже, чи завершилося відновлення.

Відновлення записується в ту систему, з якої запущено Kefir Hub (emuMMC або sysMMC).
Якщо після цього консоль не завантажується, див. [Скасувати відновлення профілів](console-transfer.md#undo-a-profiles-restore).

<!-- shot: users-restore-mode-dialog | Restore dialog with Cancel, Profiles only, Profiles + play hours -->

### Керування копіями {#manage-backups}
[[Manage Backups]] показує копії з `/config/kefir/nand_transfer/`. У кожному рядку — назва, дата, кількість
профілів і чи є всередині години.

- **A** відкриває копію: профілі в ній з іменами та аватарами. **A** там відновлює її.
- **X** позначає копії, **−** видаляє позначені (або вибрану) після підтвердження.
- **+** відкриває меню з назвою копії: [[Open]], [[Restore]], [[Rename]], [[Send to another console]],
  [[Receive from another console]], [[Delete]], далі [[Select All]] і [[Clear selection]].

<!-- shot: users-nand-library | Manage Backups list with two .kefir-nand.zip packs, one marked -->

## Параметри {#options}
| Параметр | Що робить |
|---|---|
| [[Rename]] | Змінює ім'я профілю. |
| [[Change avatar]] | Задає новий аватар; діє після перезавантаження. |
| [[Create user]] | Відкриває системне вікно створення користувача. До 8 профілів. |
| [[Delete user]] | Видаляє вибрані або позначені профілі та їхні ігрові збереження. |
| [[Link Nintendo Account]] | Прив'язує всі неприв'язані профілі вбудованими донорами; перезавантажує консоль. |
| [[Unlink Nintendo Account]] | Знімає прив'язку з позначених профілів або з профілю під курсором; перезавантажує консоль. |
| [[Backup profiles & play hours]] | Копіює всі профілі та години на карту пам'яті. |
| [[Restore profiles & play hours]] | Записує копію на цю консоль через TegraExplorer. |
| [[Manage Backups]] | Показує, відкриває, перейменовує, видаляє й надсилає копії профілів. |
| [[Receive from another console]] | Завантажує копії з іншої консолі, див. [Перенесення між консолями](console-transfer.md). |
| [[Restore from another console]] | Завантажує одну копію з іншої консолі та відновлює її. |
| [[Layout]] | [[List]], [[Icon]] або [[Grid]]. Типово: [[Grid]]. |

<!-- shot: users-options | Options sidebar of the Users screen: PROFILE, NINTENDO ACCOUNT, CONSOLE MOVE, VIEW -->

## Проблеми {#problems}
**«Linking is unavailable in applet mode while a game is suspended».** Закрийте гру або запустіть Kefir Hub як
встановлений тайтл і спробуйте знову.

**«Failed to link Nintendo Account.»** Прив'язка зупиняється, якщо якийсь профіль має стан [[Link status unavailable]]
або якщо вільних донорів менше, ніж неприв'язаних профілів. Перегляньте `/config/kefir/log.txt` (рядки з `[ACC]`).

**Новий аватар не видно.** Перезавантажте консоль.

**«Cannot delete every user profile. Keep at least one.»** Спершу створіть ще один профіль або видаляйте менше.

**«Could not start TegraExplorer».** Перевірте, чи карта пам’яті доступна для запису та має вільне місце. Hub має завершити встановлення або оновлення payload перед запуском. Можна скопіювати `TegraExplorer.bin` у `/bootloader/payloads/` вручну та спробувати знову.

**Консоль не завантажується після відновлення.** Див. [Скасувати відновлення профілів](console-transfer.md#undo-a-profiles-restore).
