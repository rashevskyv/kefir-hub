# [[Kefir Settings]]

Перемикачі Kefir та Atmosphère, що змінюють файли на карті пам'яті. Більшість із них перезавантажує консоль.

**Де:** [[Tools]] → [[Kefir Settings]]

<!-- shot: kefir-settings-list | Kefir Settings list: Overclock status, 40MB Memory, USB 3.0, 8GB DRAM status, Translate Interface, each with On/Off -->

Перед запуском TegraExplorer Kefir Hub порівнює версію на карті пам’яті з вбудованою копією. Якщо файл відсутній, Hub встановлює свою копію. Якщо версія на карті старіша, Hub оновлює її. Однакову або новішу версію залишає. Якщо встановлення не вдалося, Hub не запускає payload.

## Змініть параметр

1. Виберіть параметр і натисніть **A**.
2. Вікно підтвердження пояснить, що станеться. Утримуйте **A**, доки смуга не заповниться (пів секунди; для [[8GB DRAM status]] — три секунди). Щоб скасувати, натисніть **B**.
3. Kefir Hub змінить файли й одразу перезавантажить консоль (крім [[USB 3.0]] — тут він запитає).

<!-- shot: kefir-settings-hold-confirm | Hold-to-confirm box for a Kefir setting, "Hold A to continue" with progress bar -->

Значення праворуч у кожному рядку зчитується з карти пам'яті щоразу, коли ви відкриваєте меню,
тож воно показує справжній стан, а не те, що ви вибрали востаннє.

## Параметри

| Параметр | Що робить | Показано «увімкнено», коли | Типово |
|---|---|---|---|
| [[Overclock status]] | Вмикає чи вимикає файли розгону Kefir. Вимкнення видаляє модуль sys-clk, його оверлей і kip-файли розгону, а конфіг sys-clk зберігає в `/config/oc_bkp`. Увімкнення копіює їх назад із `/config/oc`. Перезавантажує консоль. | існує `/atmosphere/kips/kefir.kip` | Вимк. |
| [[40MB Memory]] | Новіші версії Atmosphère лишають менше пам'яті для аплетів (homebrew, запущені з Альбому) і для модів LayeredFS. Цей патч повертає цю пам'ять (`force_40mb_applet` у файлі Atmosphère `system_settings.ini`). Цей параметр показується лише на прошивках від 20.0.0 до 22.x, а на 23.0.0 і новіших — лише з Atmosphère нижче 1.12.1 (чи якщо версію Atmosphère неможливо прочитати). Прошивки до 19.0.1 мають 40 МБ самі, а Atmosphère 1.12.1 дає 40 МБ на 23.0.0 і новіших. Деякі ігри з ним працюють неправильно: якщо гра поводиться дивно, вимкніть його. Перезавантажує консоль. | патч установлено | Вимк. |
| [[USB 3.0]] | Примусово вмикає USB 3.0 в Atmosphère. Під час увімкнення з'являється попередження, що це може спричинити збої, нестабільність або проблеми з деякими USB-пристроями (утримуйте **A**, щоб підтвердити). Зміна діє лише після перезавантаження; Kefir Hub запитає [[Later]] чи [[Reboot]]. | параметр явно ввімкнено | Вимк. |
| [[Redirect Emunand saves to SD]] | Експериментальне. Зберігає збереження emuMMC на карті пам'яті. Видно, лише коли emuMMC увімкнено. Під час вимкнення також видаляє `/config/redirect.bin`. Перезавантажує консоль. | параметр увімкнено | Вимк. |
| [[8GB DRAM status]] | Лише для консолей із фізично впаяними 8 ГБ оперативної пам'яті. Перезавантажує консоль у TegraExplorer, щоб застосувати або прибрати конфігурацію 8 ГБ. Якщо консоль завантажилася з увімкненим параметром, 8 ГБ на місці й працюють. | існує `/tegraexplorer/scripts/Remove_8GB-RAM_config.te`. Консоль без 8 ГБ з увімкненим параметром не завантажується, тож «увімкнено» буває лише на справжній консолі з 8 ГБ. | Вимк. |
| [[Translate Interface]] | Відкриває інструменти перекладу системи. Див. нижче. | — | — |

<!-- draft (v0.14.586): new switch, a table row after [[40MB Memory]]
- [[Low-memory mod loading]]: experimental; Kefir builds the LayeredFS mods of a game with far less memory (it follows the number of mod files, not the size of the game); for big games with mods on firmware 20.0.0 and later that fail to start with mods
- it writes `enable_incremental_romfs_build` to `[atmosphere]` in `/atmosphere/config/system_settings.ini`; reboots; On when = the key is `u8!0x1`; default Off
- shown only when this Kefir build has the new mod loading (or when the key is already in the file)
- the mods stay where they are, nothing is converted; games only; a mod packed into `romfs.bin` is always built the old way
- if a game with mods does not start or its mods do not work with it on: switch it off
- what happened at the game's last start shows in Game Details, tab [[Mods]] (see games.md, Mods)
- (v0.14.587) with it on, and on a Kefir build that has it (patch core 0040), several LayeredFS mods of one game can be on together (see games.md, Mods); switching it off makes those mods show `[FIX]` on the tab [[Mods]] until one is chosen
-->

!!! warning
    [[Redirect Emunand saves to SD]] змінює місце, звідки читаються збереження emuMMC. Доки ви не вимкнете параметр, збереження можуть здаватися зниклими.

!!! warning
    [[8GB DRAM status]] — лише для консолей із 8 ГБ пам'яті, впаяними на платі. Будь-яка інша консоль не завантажиться правильно.
    Щоб скасувати це, якщо консоль не завантажується: у hekate відкрийте **Payloads** → **TegraExplorer** і запустіть скрипт `Remove_8GB-RAM_config.te`.

## Перекладіть системний інтерфейс

[[Translate Interface]] замінює одну з власних мов консолі (головне меню, системні налаштування та інші
системні екрани) перекладом від спільноти. Якщо в Kefir Hub є така сама мова, він запитує [[Switch Kefir Hub to this language too?]] (назва мови розміщена під цим питанням, а нижче — [[The console restarts after this.]]) із варіантами [[Keep]] або [[Switch language]]; після будь-якого вибору консоль перезавантажується. Якщо Kefir Hub уже використовує цю мову або не має відповідної, консоль перезавантажується одразу.

1. Відкрийте [[Kefir Settings]] → [[Translate Interface]].
2. Виберіть [[Load translations]] і утримуйте **A**, щоб завантажити список для вашої прошивки. Згодом цей пункт називатиметься [[Refresh translations]].
3. Виберіть переклад і натисніть **A**.
4. Виберіть системну мову, яку буде замінено ([[Replace language]], або [[Select language to replace]], якщо жоден варіант не відповідає мові й регіону вашої консолі).
5. Якщо переклад зроблено для іншої прошивки, з'явиться попередження, що частина тексту може бути відсутня чи показуватися неправильно. Виберіть [[Continue]] або [[Cancel]].
6. Утримуйте **A**, щоб підтвердити. Переклад установиться, і консоль перезавантажиться.
7. Після перезавантаження, якщо потрібно, увімкніть замінену мову в системних налаштуваннях консолі.
   <!-- TODO(verify): does the user need to switch the system language by hand after install? (Kefir Hub's own language switches automatically.) -->

<!-- shot: kefir-settings-translate | Translate Interface list: Refresh translations, Remove installed translation, one translation entry -->

Щоб повернути оригінальний текст, виберіть [[Remove installed translation]] і утримуйте **A**. Консоль перезавантажиться.

Якщо для вашої прошивки перекладу немає, у першому рядку буде ваша прошивка й «Unsupported»; доступний лише пункт
[[Remove installed translation]].

!!! tip
    Кожне встановлення прошивки через [Оновлення](updater.md) видаляє встановлені переклади. Після нього встановіть переклад знову.

## OpenPak {#openpak}

<!-- draft (v0.14.626): OpenPak
- [OpenPak](https://openpak.org/) = replacement online service for supported games; their online services go to OpenPak instead of Nintendo. Off until switched on. Switch 1 only.
- where: [[Tools]] → [[Kefir Settings]] → [[OpenPak]]
- needs: internet on the emuMMC, a free account (https://openpak.org/register)
- switch on: [[OpenPak on emuMMC]], hold A; the Hub gets the server list from openpak.org, writes the files, restarts the console if a file changed; no server list = a box says so, nothing changes
- account: [[OpenPak account]] → QR to sign up → [[Link a profile]] opens [[Users]]; [[Create user]] there if needed. While OpenPak is on, [[Users]] has a [[Create OpenPak account]] tile after the profiles (opens a box with a QR code of https://openpak.org/register and [[Open browser]] for the console browser, which needs title mode). Select an unlinked profile → A → [[Create OpenPak account]] or [[Link to OpenPak]] → the box asks [[Create account]] / [[I have an account]] → the console's own "You can now link a Nintendo Account" screen, which OpenPak answers (OWNER: check on a console)
- (v0.14.660) [[Accounts]] row (replaces [[OpenPak account]] and [[Account details]]): the OpenPak accounts saved on this console. [[Sign in]] with the e-mail and password typed on the console keyboard (the password goes only to openpak.org; Hub keeps a token, not the password; two-factor accounts cannot sign in yet), or [[Create account]] (QR code or browser). An account opens its own page: name, e-mail, friend codes, linked platforms, cloud saves, friends and the profiles of this console linked to it; [[Open on openpak.org]], [[Refresh]], [[Sign out]]. Several accounts can be saved. [[Link to OpenPak]] on a profile needs an account first and asks which account the profile is for. The row [[Restart needed]] opens the hold-A restart dialog; the release row shows no grey lamp.
- (v0.14.661) replaces the layout above: the two buttons [[Sign in]] | [[Create account]] are a bar under the account list (down from the last account, left / right between them). [[Sign in]] asks the input method: [[From Phone / PC]] (QR code; one page with e-mail and password, sent over the local Wi-Fi without encryption) or [[Manual (Keyboard)]]. An account page has sections on the left ([[Overview]], [[Friends]], [[Linked platforms]], [[Cloud saves]], [[Profiles on this console]]; L / R or the d-pad) and their rows on the right (A or right to enter); X [[Refresh]], Y [[Open on openpak.org]], + [[Sign out]]. [[Users]] options, group OPENPAK: [[Accounts]] (also for a linked profile).
- a profile the Hub signed in shows [[Linked to OpenPak]] in [[Users]]
- at Hub start, only while OpenPak is on and no profile is linked to it: one box with [[Later]] / [[Don't remind again]] / the missing step.
- v0.14.663: the accounts are on the [[Users]] page (also opened from Kefir Settings → OpenPak → [[Accounts]]): [[Console profiles]] left, [[OpenPak accounts]] right, a linked pair on one row, [[Sign in]] | [[Create account]] below. A on a row: [[Link to %s]], [[Link profile %s]], [[Account details]], [[Unlink from OpenPak]] or [[Sign out]]. No pop-up list to choose a profile.
- v0.14.664: before an unlink or a delete, a box says what happens and what the backup holds: [[Without backup]] / [[Back up all profiles]]. The backup is always of all profiles and changes nothing. Unlinking an OpenPak profile also revokes the Switch link on openpak.org, unless another profile of the console uses that account.
- games list: installed games that OpenPak serves carry a badge OpenPak Live / OpenPak Beta / OpenPak Alpha (status from openpak.org, read once a day, only while OpenPak is on)
- then start a supported game and open its online mode
- switch off: the same row, hold A; the Hub removes its hosts block and patch files, the user's own lines and patches stay
- rows: [[OpenPak on emuMMC]] (off by default); [[OpenPak on sysNAND (Semi-stock)]] (only in Semi-stock, off by default); [[OpenPak account]]; [[System firmware]] (description: ssl ID the patch must match); [[Server]]; [[Release in this Hub]] (OpenPak Switch Patcher release of the patches; says when a newer one exists); [[Status]] (only when OpenPak cannot work: [[Firmware too old]] → system firmware below 22.5.0: update the firmware (OpenPak cannot be switched on; the box says the firmware is outdated, names both versions, and [[Update firmware]] opens the Updater on its Firmware tab); [[No patch for this firmware]] → update Kefir Hub; [[Not in use]] → neither emuMMC nor Semi-stock)
- files: marked block in `atmosphere/hosts/emummc.txt`, `openpak_*` folders in `atmosphere/exefs_patches` and `atmosphere/nro_patches`, browser certificates in `atmosphere/contents/0100000000000803`
- warning for the sysNAND option: eShop and other official online features may stop working; no PRODINFO protection; leaving Semi-stock switches it off
- (v0.14.746) [[Check OpenPak]] row, also the first thing to try when a game does not connect: repairs the files, then shows a list with green / red lamps: openpak.org, [[Files on the microSD card]], Kefir version, [[OpenPak certificate]], [[Server addresses]], [[UDP connection]], NAT, [[Accounts]]. A red row says what to do. [[Restart needed]] on top: restart, run the check again.
- (v0.14.746) [[Error codes]] at the end of that list: known codes and what to do (2321-4992, 2618-0006, 2618-0201, 2123-0011, 2801-9996, 2124-3001, 2219-1028, server-side codes)
- (v0.14.746) Splatoon 3, other new games and matches between players need Kefir 946 or newer (not released yet, not checked on a console); the Hub then also writes `atmosphere/contents/0100000000000800`. After a Kefir or firmware update open the Hub once: it updates the OpenPak files and asks for a restart.
- limits (do not promise more than this): the Hub does not install the OpenPak sysmodule; no online player count
-->

<!-- shot: kefir-settings-openpak | OpenPak page on the emuMMC: OpenPak on emuMMC switched on, OpenPak account, System firmware, Server and Release rows -->

## Проблеми

**«Failed to apply Kefir setting».** Не вдалося записати файл. Перевірте, чи карта пам'яті не заповнена й не захищена від запису, і спробуйте знову.

**Консоль не завантажується після ввімкнення [[8GB DRAM status]].** Запустіть `Remove_8GB-RAM_config.te` з hekate → **Payloads** → **TegraExplorer**.

**Зникли збереження на emuMMC.** Якщо ви вмикали [[Redirect Emunand saves to SD]], вимкніть цей параметр.
