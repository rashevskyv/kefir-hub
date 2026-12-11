# Моди гри: вкладка Mods, встановлення, вмикання і вимикання

Статус: дизайн, код ще не написано. Виконавець: Sonnet. Рев'ю: Opus.
Цей файл є повним завданням. Розмова, з якої він виник, виконавцю не потрібна.
Ідентифікатори, шляхи та ключі i18n подано англійською.
Версія 2: власник відхилив перенесення файлів у окреме сховище. Перемикання тепер лише перейменовує.

## 1. Мета

1. Вкладки екрана гри (Tools > Games > гра): `Content`, `Saves`, `Mods`. Вкладка `Tickets` зникає.
2. Вкладка `Mods` показує моди гри: LayeredFS, IPS-патчі, чити.
3. Кожен мод має назву. Користувач вмикає і вимикає мод.
4. На звичайній Atmosphère для гри активний один LayeredFS-мод. Тому зіткнень файлів немає. На Kefir з патчем core 0040 моди, що мають лише `romfs`, працюють разом (розділ 5.10).
5. Мод встановлюють з файлового менеджера: «+» на архіві або теці, пункт `Install as mod`.
6. Усередині архіву або теки, схожої на мод, зверху є рядок `Install as mod`.
7. Під час встановлення Hub питає назву. Типова назва вже вписана.

## 2. Факти Atmosphère

Перевірено за джерелами Atmosphère, гілка `master`, грудень 2026.

| № | Факт | Джерело |
|---|------|---------|
| F1 | IPS: Atmosphère читає `/atmosphere/exefs_patches/<будь-яка тека>/<hex>.ips`. Ім'я: лише hex, парна довжина, `.ips` малими. Назва теки значення не має. Файл `x.ips.off` не читається. | `patcher_api.cpp` (`IsIpsFileForModule`) |
| F2 | Тека гри одна: `/atmosphere/contents/<16 hex>`. | `amsmitm_fs_utils.cpp:171-183`, `boot2_api.board.nintendo_nx.cpp:240` |
| F3 | У теці гри Atmosphère відкриває лише фіксовані імена: `romfs/`, `romfs.bin`, `exefs/`, `exefs.nsp`, `manual_html/`, `cheats/`, `config.ini`. Теки з іншими іменами не діють. | `fsmitm_layered_romfs_storage.cpp:390-402`, `fs_code.cpp:116,133,287`, `fs_mitm_service.cpp:34` |
| F4 | Atmosphère сама створює `contents/<tid>/romfs_metadata.bin`. Це не мод. | `fsmitm_romfs.cpp:833` |
| F5 | Чити: `contents/<tid>/cheats/<8 байтів build id>.txt` і `cheats/toggles.txt`. | `dmnt_cheat_api.cpp:1076,1113` |
| F6 | Kefir (патч Kefirosphere core 0039) має другий збирач LayeredFS, який потребує значно менше пам'яті. Формат мода той самий: `romfs/` у теці гри. Перемикач: `enable_incremental_romfs_build` у `[atmosphere]` файлу `system_settings.ini`, типово вимкнено. З увімкненим перемикачем Atmosphère пише `contents/<tid>/romfs_build_info.txt` за кожного запуску гри з модами. Це не мод. Мод у `romfs.bin` завжди збирає старий збирач. | `fsmitm_layered_romfs_storage.cpp` (`InitializeImpl`, `WriteBuildInfo`), `mod_build_info.hpp` |
| F7 | Kefir (патч Kefirosphere core 0040) з обома ключами `enable_incremental_romfs_build` і `layered_mod_folders` (типово 1) читає для гри `romfs` на верху і `romfs` кожної теки `enabled_<назва>` (ім'я до 64 байтів, до 31 теки). Спільний файл виграє верх, далі теки за назвою. Умова в коді: id у діапазоні ігор (`ncm::IsApplicationId`); id DLC теж у цьому діапазоні, на консолі не перевірено. У `romfs_build_info.txt` додано `mod_roots` і `hidden_files`. | патч core 0040, `mod_plan.hpp` (`Title::stack`), розділ 5.10 |

## 3. Терміни

| Термін | Значення |
|--------|----------|
| тека гри | `/atmosphere/contents/<TID>/`. `<TID>` = title id гри, 16 великих hex-цифр. |
| частина | Один із записів теки гри: `romfs`, `romfs.bin`, `exefs`, `exefs.nsp`, `manual_html`. |
| верх | Сама тека гри. Частина на верху діє в грі. |
| тека мода | `enabled_<назва>` або `disabled_<назва>` у теці гри. |
| активний мод | Мод, чиї частини лежать на верху. |
| безіменний мод | Частини на верху без теки `enabled_*`. Їх поклали руками або іншим інструментом. |
| тека патчів | `/atmosphere/exefs_patches/<TID> <назва>/`. Патчі мода з назвою `<назва>`. |

## 4. Розкладка на диску

```
/atmosphere/contents/<TID>/
  romfs/                  <- частина активного мода "HD textures"
  enabled_HD textures/    <- порожня тека: пам'ятає назву активного мода
  disabled_Ukrainian/     <- вимкнений мод
    romfs/
  cheats/                 <- Hub не чіпає
  config.ini              <- Hub не чіпає (мова гри)
/atmosphere/exefs_patches/<TID> 60 fps/
  AB12....ips.off         <- вимкнений патч; ім'я *.ips = увімкнений
```

Чому не перейменовувати всю теку `contents/<TID>`: це вимкнуло б також чити, мову гри й накладки NSO.

Hub рухає лише частини, теки `enabled_*`, `disabled_*`, `new_tmp` і файли в теках патчів `<TID> *`.
Hub ніколи не чіпає `cheats/`, `config.ini`, `romfs_metadata.bin`, `romfs_build_info.txt`, `icon.jpg` та інші теки патчів.
`romfs_build_info.txt` Hub лише читає: вкладка `Mods` показує на рядку активного мода, який збирач спрацював і за який час.

## 5. Правила

### 5.1 Назва мода

Назва мода є іменем теки. Чиста функція `SafeName(name)`:

- символи `\ / : * ? " < > |` і керівні символи замінити на `_`;
- пробіли й крапки на початку та в кінці зрізати;
- довжина до 48 байтів UTF-8 (різати по межі символу); порожній результат -> `Mod`.

Назви порівнюються без урахування регістру ASCII. Дві назви мода в одній грі не збігаються.
`UniqueName(existing, name)` додає ` 2`, ` 3`. Шлях `contents/<X>/disabled_<назва>/<файл>` має бути коротший за `FS_MAX_PATH`.

### 5.2 Стан теки гри (чиста функція `ReadTitle`)

Вхід: імена на верху і імена всередині кожної теки `enabled_*`.

| Що є | Стан |
|------|------|
| `enabled_X` порожня, частини на верху | мод X `On` |
| `enabled_X` містить хоч одну частину | мод X `Fix` (операцію перервано) |
| `enabled_X` порожня, частин на верху немає | мод X `On` (порожній мод; вимкнення лише перейменовує теку) |
| частини на верху, жодної `enabled_*` | безіменний мод `On` |
| `disabled_X` | мод X `Off` |
| `enabled_X` містить частину, і та сама частина є на верху | мод X `Blocked`: Hub нічого не робить, показує `MSG_BLOCKED` |
| дві теки `enabled_*` | перша за алфавітом діє за правилами вище; інші показуються як `Fix` |

Тека `new_tmp` не є модом. Завантаження її пропускає.

### 5.3 Вимкнути мод X (чиста функція `PlanDisable`, результат: список кроків)

1. Якщо теки `enabled_X` немає (безіменний мод): створити `enabled_X`. `X` = `UniqueName(…, "Mod")`.
2. Кожну частину з верху перейменувати в `enabled_X/<частина>`.
3. Перейменувати `enabled_X` у `disabled_X`.

### 5.4 Увімкнути мод X (`PlanEnable`)

1. Якщо в теці є інший активний мод A (також безіменний або `Fix`): спершу кроки 5.3 для A.
2. Перейменувати `disabled_X` у `enabled_X`.
3. Кожну частину з `enabled_X/` перейменувати на верх.

### 5.5 Збій і завершення

- Виконавець кроків зупиняється на першій помилці. Відкату немає.
- Кожен крок є одним `rename` або `mkdir`. Жоден крок не видаляє і не перезаписує файл.
- Після збою мод має стан `Fix`. Дія `Finish enabling` виконує кроки 5.4.3. Дія `Finish disabling` виконує 5.3.2-5.3.3.
- Обидва завершення працюють з будь-якого проміжного стану.
- `rename` теки триває однаково для 1 файла і для 10 000 файлів.
- Призупинена гра може тримати файл. Тоді `rename` дає помилку: Hub показує `MSG_CLOSE_GAME`, мод лишається `Fix`.

### 5.6 Патчі мода

- Патчі мода X лежать у `/atmosphere/exefs_patches/<TID> X/`.
- Увімкнути: кожен `*.ips.off` перейменувати в `*.ips`. Вимкнути: навпаки. Чиста функція `PlanPatches`.
- Стан теки патчів: лише `.ips` -> `On`; лише `.ips.off` -> `Off`; обидва види -> `Fix`.
- Мод лише з патчів перемикається окремо. Він може бути увімкнений разом з LayeredFS-модом.
- Мод з обома частинами перемикає обидві. Якщо стани тек різні, мод має стан `Fix`.

### 5.7 Теки DLC

Мод може мати файли для DLC: `contents/<TID DLC>/`. Там діють ті самі теки `enabled_X` / `disabled_X`.
Теки DLC гри: імена в `/atmosphere/contents` з 16 hex, де `game_tid(X) == TID` (`release::Package::game_tid`).
Один мод = усі теки з його назвою в теці гри, теках DLC і тека патчів.
Стан мода: `On`, якщо всі його теки `On`; `Off`, якщо всі `Off`; інакше `Fix`.
Увімкнення X вимикає повністю кожен мод, активний у будь-якій теці, яку займає X.

### 5.8 Перейменувати і видалити

- Перейменувати X на Y: лише для станів `On` і `Off`. Відмова, якщо Y уже є.
  Hub перейменовує `enabled_X`/`disabled_X` у кожній теці і теку патчів.
  Безіменний мод: Hub створює порожню `enabled_Y`.
- Видалити X (питання `MSG_DELETE_MOD`): видалити `disabled_X` повністю; видалити теку патчів.
  Якщо в теці є `enabled_X`: видалити її та частини на верху цієї теки.
  Частини на верху без `enabled_X` належать іншому моду: їх не чіпати.
- Видалити безіменний мод: видалити частини на верху.

### 5.9 Відома межа

Частини, додані на верх, поки активний названий мод, зливаються з цим модом.
Джерела таких частин: руки, MTP `Mods`, `Install all from folder`, SD inbox, накладки NSO (`nso_write.cpp`).
Hub не може їх відрізнити. Наступне вимкнення забере їх у теку мода.

### 5.10 Кілька модів разом (v0.14.587, Kefir з патчем core 0040)

Моди накладає завантажувач, а не Hub. Hub, як і раніше, лише перейменовує теки.

**Умова (`mods::CanStack`).** Kefir стартував зі значенням 1 для обох ключів `[atmosphere]`: `enable_incremental_romfs_build` і `layered_mod_folders`. Hub питає значення в set:sys. Другий ключ знає лише Kefir з патчем 0040, і Hub ніколи не пише його в ini. На Switch 2 і на будь-якому іншому завантажувачі умова хибна, і діють правила 5.2–5.4 без змін.

**Що читає Kefir (F7).** `romfs` на верху теки гри і `romfs` кожної теки `enabled_<назва>`. Hub накладає моди лише в теці самої гри. У теках DLC Hub лишає старе правило: один мод, частини на верху. Таку розкладку читає будь-який завантажувач.

**Мод, що накладається (`Mod::stacks`).** Тека мода має одну частину: `romfs`. Ім'я теки `enabled_<назва>` не довше 64 байтів.

- Увімкнути: одне перейменування `disabled_X` → `enabled_X`. `romfs` лишається в теці. Інші моди не вимикаються.
- Вимкнути: одне перейменування назад.
- Не більше 31 теки `enabled_*` з `romfs` на гру (`MAX_STACKED`). 32-й мод Hub не вмикає.

**Мод з іншою частиною** (`exefs`, `exefs.nsp`, `romfs.bin`, `manual_html`). Працює за старими правилами: частини йдуть на верх, тека `enabled_X` порожня. Такий мод один на гру. Він вимикає лише інший такий мод (`Displaced`) і не чіпає моди, що накладаються.

**Мод, увімкнений по-старому** (`romfs` на верху, порожня `enabled_X`). Лишається ввімкненим. Після наступного вимкнення і ввімкнення він стає модом, що накладається.

**Пріоритет файла.** Якщо два ввімкнені моди мають той самий файл, гра бачить один. Перемагає `romfs` на верху, далі теки за назвою (без регістру ASCII, за зростанням). Об'єднання вмісту файлів немає. Kefir пише кількість прихованих файлів у `romfs_build_info.txt` (`hidden_files`). Вкладка `Mods` показує її в рядку ввімкненого мода: `N files overlap`.

**Перерване перемикання.** Крок з `romfs` перший під час вмикання і останній під час вимикання (`detail::Ordered`). Тому тека `enabled_X` з самою лише `romfs` ніколи не є слідом перерваного перемикання мода з `exefs`.

**Власник верху (`detail::Owner`).** Порожня тека `enabled_*` має перевагу над текою з частинами. Тека мода, що накладається, власником не буває.

**Перехід назад** (перемикач вимкнули, Kefir без патча, звичайна Atmosphère). Теки `enabled_X` з `romfs` завантажувач не читає. Hub показує такі моди як `[FIX]`. `Finish enabling` переносить `romfs` цього мода на верх і вимикає решту. `Finish disabling` вимикає мод. Файли не губляться.

**Значок LayeredFS** (`ProbeModsFolder`): з виконаною умовою активною вважається і тека `enabled_*` з `romfs`.

Не зроблено: об'єднання вмісту файлів (як TKMM), ручний порядок пріоритету, накладання в теках DLC (Hub його не використовує).

## 6. Встановлення

### 6.1 Аналіз джерела: `mod_install_plan.hpp` (чиста логіка)

`release_plan.hpp` не змінювати: він дзеркалить DBI Backend. `release::Analyze` дає IPS-архіву вид `Data`
без гри і не розпізнає голу теку `romfs/`. Нова логіка бере лише помічники `release_text.hpp`
(`Split`, `Lower`, `IsHex16`, `Join`) і `Package::game_tid()`.

Шлях ділиться на частини. Шукаємо найменший індекс `i`, де діє правило.
Якщо `parts[i] == "atmosphere"`, правило дивиться на `parts[i+1]`. Порівняння без урахування регістру.

| Правило | Шаблон з позиції | Результат |
|---------|------------------|-----------|
| A | `contents` або `titles`, далі 16 hex | title `X`, решта шляху після `X` |
| B | 16 hex, далі частина або `cheats` | title `X`, решта після `X` |
| C | `exefs_patches`, далі `[тека/]файл.ips` | патч |
| D | частина (`romfs/…`, `exefs/…`, `manual_html/…`, `romfs.bin`, `exefs.nsp`) | title невідомий |

`root` = частини шляху перед збігом (без `atmosphere`). Вид запису:
`Payload` (решта починається з частини), `Patch` (правило C), `Cheat` (`cheats/<ім'я>.txt`), `Skip` (усе інше).

### 6.2 Варіант, гра, назва

1. Варіант = записи з однаковим `root`. Кілька варіантів: `PopupList`, користувач обирає один.
2. Ігри варіанта: `game_tid(X)`. Одна встановлена -> це гра. Кілька встановлених -> вибір серед них.
3. Жодної (інший регіон, title невідомий, лише патчі): вибір з усіх встановлених ігор.
   Якщо варіант мав чужий title id, Hub спершу показує `MSG_OTHER_TID`.
4. Перенесення на обрану гру `G`: `X' = X - game_tid(X) + G`. Для записів без title: `X' = G`.
   Записи інших ігор пропускаються.
5. Типова назва: ім'я архіву без розширення, або ім'я теки чи варіанта.
   Hub прибирає групи `[...]` і `(...)` з 16 hex або з версією (`v` і цифра). Далі `SafeName`.
6. `swkbd::ShowText` з типовою назвою. Скасування клавіатури скасовує встановлення.

Вибір гри: наявний список `ShowGames` у `source/ui/menus/filebrowser/filebrowser_title_folder.cpp:92-126`.
Виконавець робить його доступним для нового коду.

### 6.3 Запис

1. Видалити залишки: `contents/<X'>/new_tmp` і `exefs_patches/<TID> new_tmp`.
2. `Payload` -> `contents/<X'>/new_tmp/<решта>`. Ім'я частини малими літерами.
3. `Patch` -> `exefs_patches/<TID> new_tmp/<файл>.ips.off`. Тека патча з архіву не зберігається.
4. `Cheat` -> `contents/<G>/cheats/<файл>`, лише якщо такого файла ще немає. Hub не перезаписує чити.
5. Архів: `archive::ExtractMapped` (читає zip, 7z, rar, tar: `archive_extract.cpp:287`). Тека: копіювання файлів.
6. Фіксація: `new_tmp` -> `disabled_<назва>`; `<TID> new_tmp` -> `<TID> <назва>`.
7. Увімкнути мод (5.4, 5.6). Підсумок `MSG_INSTALLED`: файлів, читів додано, записів пропущено.
8. Помилка до кроку 6: видалити `new_tmp`, показати помилку. Активний мод не змінився.
9. План без `Payload` і без `Patch`: `MSG_NOT_A_MOD`.

### 6.4 Мод з такою назвою вже є

Питання `MSG_REPLACE_MOD`. Порядок, щоб зіпсований архів не знищив старий мод:
запам'ятати стан старого; кроки 6.3.1-6.3.5; видалити старий (5.8 без питання); крок 6; увімкнути, якщо старий був `On`.

### 6.5 Звідки можна встановити

Лише з microSD або з архіву, відкритого з microSD. `ExtractMapped` пише на файлову систему архіву.
Таку саму умову має `Extract selection` (`filebrowser_options.cpp:454`).

## 7. IPS-патчі, покладені руками (пізня фаза)

Патчі в теках з іншими іменами Hub шукає, коли користувач уперше відкриває вкладку `Mods` гри.

1. Взяти повний module id (0x20 байтів) файла `main` гри. `GetBuildIdFromInstalledNcaDetailed` уже читає
   ці байти (`cheats_lookup.cpp:281-283`), але лишає 8. Додати поле `module_id` в `InstalledNcaLookupResult`.
2. Пройти `/atmosphere/exefs_patches/*/`. Пропустити теки `nextendo_*` і теки `<16 hex> *`.
3. Файл підходить, якщо `nextendo::ParseBuildId(ім'я без .ips чи .ips.off)` дорівнює module id.
4. Один рядок на теку: `Patch: <тека>`. Перемикання перейменовує на місці лише файли, що підійшли.

Межа: патчі для `subsdk*`/`sdk` та інших версій гри Hub не знаходить і не чіпає.

## 8. Екрани

### 8.1 Вкладка Mods

```
[ Content 3 ]  [ Saves 2 ]  [ Mods 4 ]
 [ON]   HD textures            LayeredFS + patch
 [OFF]  Ukrainian              LayeredFS
 [ON]   60 fps                 Patch
 [FIX]  Old translation        Interrupted. Press A.
        Cheats                 2 files
```

- Рядки: моди за назвою, безіменний мод (`Unnamed mod`), патчі з розділу 7, останнім `Cheats`.
- Лічильник вкладки: усі рядки, крім `Cheats`.
- Мітки: `ON` (`ThemeEntryID_HIGHLIGHT_1`), `OFF` (`TEXT_INFO`), `FIX` (`ERROR`).
- Немає модів: під рядком `Cheats` текст `MSG_HOW_TO_INSTALL`.
- Y = `Enable` / `Disable`. На вкладці `Mods` кнопка Y вільна (`game_details_delete.cpp:23-42`).
- A = `Actions`, панель `Mod Actions`: `Enable`/`Disable`; для `Fix`: `Finish enabling`, `Finish disabling`;
  `Rename`; `Delete`; `Open mods folder`.
- Увімкнення мода, коли активний інший: Hub перемикає сам і пише `MSG_SWITCHED` з назвою вимкненого мода.
- Після перемикання: `App::Notify(MSG_APPLIES_NEXT_START)`.
- Рядок `Cheats`: A відкриває `CheatFilesMenu`, як `CheatViewMenu::OnSelect` (`cheats_menu.cpp:338-344`).

### 8.2 Шапка і Tickets

- Клітинка `Mods folder` лишається без змін: стан, розмір, A відкриває теку.
- Вкладка `Tickets` зникає. У ній немає видалення, лише довідкове вікно (`game_details.cpp:465-472`).
- Клітинка `Tickets` лишається. A відкриває `PopupList` лише для читання:
  `<rights id>  <тип> · key generation N · Common|Personalized|Missing`. Без квитків: `App::Notify`.
- Switch 2: вкладки `Content`, `Saves`. Вкладки `Mods` немає (kaiHEN не перевірено).

### 8.3 Файловий менеджер

- «+» (`File Options`): пункт `Install as mod`. Умови: розділ 6.5, один запис, без позначених, не рядок `..`,
  не режим вибору теки. Запис є текою або архівом (`sd_bundle::IsDropArchive(name)`).
- У відкритому архіві пункт діє на теку під курсором. Джерело: архів `m_fs_entry.root`, внутрішня тека
  `m_path` плюс ім'я. Умова: `m_fs_entry.type == FsType::Archive` і `m_archive_return_entry.type == FsType::Sd`.
  Список файлів дає `archive::List`.
- Закріплений рядок `Install as mod` під рядком `..` діє на поточну теку (також теку архіву).
  Рядок є, коли `LooksLikeMod(імена поточної теки)`: тека `atmosphere`, `contents`, `exefs_patches`, `romfs`,
  `exefs`; файл `romfs.bin`, `exefs.nsp`; в архіві також тека з 16 hex.
- Рядка немає на microSD у `/` і під `/atmosphere`. Перевірка дивиться лише на вже прочитані імена.

## 9. Вплив на наявний код

Усе лежить у теці гри, тому більшість споживачів не міняється.

| Споживач | Місце | Зміна |
|----------|-------|-------|
| `Delete mods`, `Delete with mods` | `DeleteGameMods`, `game_internal.cpp:561`; `game_actions.cpp:72-88`; `game_ops.cpp:93-98` | **Так.** Теки `enabled_*`/`disabled_*` функція вже видаляє. Додати видалення тек патчів `<TID> *`. Текст питання: `MSG_DELETE_ALL`. |
| Чищення тек видалених ігор | `system_cleanup.cpp:336-351` | **Так.** Тим самим кроком видаляти теки патчів `<16 hex> *` ігор без запису. Чиста перевірка імені в `system_cleanup_plan.hpp`. |
| Значок LayeredFS | `ProbeModsFolder`, `game_internal.cpp:195` | Ні. Значок означає «тека гри не порожня». Він світиться і тоді, коли всі моди вимкнено. Так само сьогодні він світиться для гри лише з читами. |
| Розмір у шапці | `ModsFolderSize`, `game_internal.cpp:545` | Ні. Розмір включає вимкнені моди. |
| `Pack into romfs.bin` | `game_actions.cpp:320`, `game_details_ops.cpp:346`, `filebrowser_romfs_pack.cpp` | Ні. Пакується `romfs` на верху. Результат `romfs.bin` лишається частиною активного мода. |
| Репак з модом | `repack.cpp:92` | Ні. Репак бере активний мод. |
| MTP `<гра>/Mods` | `mtp_games_path.hpp:27-40`, `haze_game_proxy*.cpp` | Ні. Користувач бачить теки `enabled_*`/`disabled_*`. Межа: розділ 5.9. |
| `Install all from folder`, SD inbox | `filebrowser_recursive_install.cpp`, `sd_bundle.cpp` | Ні. Межа: розділ 5.9. |
| Мова гри, чити, значок гри | `forced_language.cpp:17,37`; `source/ui/menus/cheats/`; `title_info.cpp:369` | Ні. |
| Патчі Nextendo і системні | `nextendo_patches.hpp` | Ні. Hub чіпає лише теки `<TID> *`. |

## 10. Рядки i18n

Джерело: `D:\git\dev\kefir-hub\assets\romfs\i18n\en.json`. Інші мови робить `tools/i18n-translate`.
Уже є: `Mods`, `Mod`, `Enable`, `Rename`, `Delete`, `Cheats`, `Choose a game`, `Tickets`, `Open mods folder`,
`Delete mods`, `No rights IDs or tickets`. Перед додаванням перевірити кожен ключ.

| Код | Текст |
|-----|-------|
| | `Install as mod` |
| | `Add this archive or folder as a named mod of a game. You can turn the mod on and off in Games.` |
| | `Disable`, `Mod Actions`, `Finish enabling`, `Finish disabling`, `Unnamed mod`, `Patch`, `Mod name` |
| | `Interrupted. Press A.` |
| | `This archive holds several mods. Choose one.` |
| `MSG_SWITCHED` | `Turned off:` + назва |
| `MSG_BLOCKED` | `This mod and the game folder hold the same part. Remove one of them in the mods folder.` |
| `MSG_OTHER_TID` | `This mod is made for another title ID. Choose the game to install it for.` |
| `MSG_NOT_A_MOD` | `No mod files found here.` |
| `MSG_REPLACE_MOD` | `A mod with this name is already installed. Replace it?` + кнопка `Replace` |
| `MSG_INSTALLED` | `Mod installed` та `files`, `cheats added`, `skipped` |
| `MSG_APPLIES_NEXT_START` | `Applies at the next start of the game` |
| `MSG_CLOSE_GAME` | `A file is in use. Close the game, then finish the action.` |
| `MSG_DELETE_MOD` | `Delete this mod?` |
| `MSG_DELETE_ALL` | `Delete all mods of ` + назва + `Mods that are off are deleted too. Cheats are kept.` |
| `MSG_HOW_TO_INSTALL` | `To add a mod, open Files, select its archive or folder, press + and choose Install as mod.` |

Вилучити з `en.json` ключі, що втратили всіх користувачів (перевірити пошуком).

## 11. Нові файли і місця змін

Шляхи відносно `D:\git\dev\kefir-hub\sphaira`. Кожен файл до 600 рядків. Простір імен `sphaira::mods`.
Нові `.cpp` додати до `add_executable(sphaira ...)` у `CMakeLists.txt:39`. Нового стану в `App` немає.

| Новий файл | Вміст |
|------------|-------|
| `include/mod_plan.hpp` | Чисте: `SafeName`, `UniqueName`, `DefaultModName`, `ReadTitle`, `PlanDisable`, `PlanEnable`, `PlanPatches`. Крок: `{MakeDir | Rename, from, to}`. |
| `include/mod_install_plan.hpp` | Чисте: `Classify`, `Variants`, `Resolve`, `LooksLikeMod`. |
| `include/mod_store.hpp`, `source/mod_store.cpp` | Ввід-вивід: `Load(app_id)`, `SetEnabled`, `Finish`, `Rename`, `Delete`, `DeletePatchFolders`, виконавець кроків. |
| `source/mod_install.cpp` | Потік встановлення: сканування, питання, запис, фіксація. |
| `source/ui/menus/game/game_details_mods.cpp` | Методи `DbiDetailsMenu`: `LoadMods`, `DrawModRow`, `ShowModActions`, `ToggleMod`, `ShowTickets`. |
| `source/ui/menus/filebrowser/filebrowser_mod_install.cpp` | `FsView::AddModInstallOption(Sidebar*)`, закріплений рядок. |
| `tests/test_mod_plan.cpp`, `tests/test_mod_install_plan.cpp` | Хост-тести в `D:\git\dev\kefir-hub\tests\`. |

| Наявний файл:рядок | Зміна |
|--------------------|-------|
| `include/ui/menus/game/game_details_internal.hpp:17` | `enum class Tab : u8 { Content, Saves, Mods };` нові поля і методи. |
| `source/ui/menus/game/game_details.cpp:88` | Дотик до вкладки: три вкладки; Switch 2 дві. |
| `source/ui/menus/game/game_details.cpp:260-261, 280-285` | Назви й лічильники вкладок; Switch 2 пропускає `Tab::Mods`. |
| `source/ui/menus/game/game_details.cpp:314-318, 360-367, 397-404, 465-472` | Гілка `Mods` замість `Tickets`; виклик `DrawModRow`. |
| `source/ui/menus/game/game_details.cpp:504-526` | `ChangeTab` (Switch 2: 2 вкладки), `SetTab`, `TabHeaderItem`. |
| `source/ui/menus/game/game_details_ops.cpp:36-52` | `HeaderItem_Tickets` -> `ShowTickets()`. |
| `source/ui/menus/game/game_details_ops.cpp:77-100` | `LoadGame` викликає `LoadMods()`. Читання `m_tickets` (`:168-181`) лишається. |
| `source/ui/menus/game/game_details_delete.cpp:23-42` | `SyncSelectActions`: гілка `Tab::Mods`, кнопка Y. |
| `source/ui/menus/filebrowser/filebrowser_options.cpp:206` | Один рядок: `AddModInstallOption(options.get());` Файл має 624 рядки: більше нічого не додавати. |
| Місця з розділу 9 з позначкою «Так» | Як у таблиці. |

`game_details.cpp` має 580 рядків і має лишитись до 600. `filebrowser_scan.cpp` має 604: нову логіку тримати в новому файлі.

Закріплений рядок, усі місця, що знають про `..`:
`filebrowser.hpp:122,159,171,198`; `filebrowser_scan.cpp:313-323,349,449-460`; `filebrowser_metadata.cpp:159`;
`filebrowser_options.cpp:201`; `filebrowser_options_advanced.cpp:209`; `filebrowser_recursive_install.cpp:315`;
`filebrowser_view.cpp:123,316,405,416,417,438`; `filebrowser_view_draw.cpp:134,172`.
Додати `m_has_mod_row`, `IsModRow(index)`, `IsPinnedEntry(index)`. Місця, що пропускають `..`, пропускають обидва рядки.
`Sort()` робить `m_pinned_view.assign(1, ...)`: потрібні два закріплені індекси.

## 12. Фази

Кожна фаза: до 5 комітів, потім `test-build`. Кожен коміт виконує ритуал з `AGENTS.md`.
Хост-тести: `wsl bash -lc 'cd /mnt/d/git/dev/kefir-hub && tests/run.sh --quick'`.

### Фаза 1. Чисте ядро

Файли: `mod_plan.hpp`, `tests/test_mod_plan.cpp`. Тест має фальшиве дерево тек у пам'яті (множина шляхів).

- `SafeName`: заборонені символи, `..`, крапки й пробіли на краях, довга назва, порожня назва; `UniqueName`; `DefaultModName`.
- `ReadTitle`: кожен рядок таблиці 5.2.
- `PlanDisable`, `PlanEnable`: названий мод, безіменний мод, перемикання A -> B, мод з `romfs.bin` і `exefs`.
- Збій після кожного k-го кроку: `ReadTitle` каже `Fix`; обидва завершення дають правильну кінцеву розкладку.
- Два збої поспіль (увімкнення на k, потім вимкнення на j): те саме.
- Жоден крок не має цілі, яка вже існує. Множина файлів після будь-якого префікса кроків та сама.
- `cheats`, `config.ini`, `romfs_metadata.bin` не входять у жоден крок.
- `PlanPatches`: увімкнути, вимкнути, змішаний стан; файли без `.ips`/`.ips.off` не чіпаються.

### Фаза 2. Вкладка Mods

Файли: `mod_store.*`, `game_details_mods.cpp`, зміни екрана гри. Обсяг: лише тека гри.
Приймання: вкладки `Content`, `Saves`, `Mods` (Switch 2: дві, збірка проходить); безіменний мод видно і можна вимкнути;
тека `disabled_X`, покладена руками, є модом; перемикання A -> B; `Rename`, `Delete`; рядок `Cheats`; `Tickets` у шапці;
`cheats/` і `config.ini` на місці після кожної дії.

### Фаза 3. Встановлення через «+»

Файли: `mod_install_plan.hpp`, `mod_install.cpp`, `filebrowser_mod_install.cpp`, тест. Обсяг: також теки патчів і теки DLC.
Тести `test_mod_install_plan.cpp`: `atmosphere/contents/<TID>/romfs`; `contents/<TID>`; `titles/<TID>`; `<TID>/romfs`;
гола `romfs/`; `romfs.bin`; тека-обгортка; два варіанти; title DLC -> гра; інший регіон; `exefs_patches` з `atmosphere`
і без; `.ips` без теки; `cheats/*.txt`; `config.ini`, `switch/...`, `../x` -> `Skip`; порожній план; `LooksLikeMod`.
Приймання: zip, 7z, rar і тека встановлюються; заміна мода з тією самою назвою; збій розпакування не лишає `new_tmp`;
`Delete mods` і чищення видаляють теки патчів (розділ 9).

### Фаза 4. Закріплений рядок у файловому менеджері

Зміни з розділу 11. Приймання: рядок є в архіві мода і в теці мода; рядка немає в `/`, під `/atmosphere`,
у режимі вибору теки; позначення, копіювання, видалення, MTP-монтування не бачать рядка як файл.

### Фаза 5. IPS-патчі, покладені руками

Розділ 7. Тест: чиста функція відбору (імена файлів + module id -> збіги).
Приймання: патчі `nextendo_*` і системні не з'являються в жодній грі.

### Фаза 6. Документація

Скіл `D:\git\dev\kefir-hub\.agents\skills\update-docs\SKILL.md`: чернетки EN і UK, знімки, README.

## 13. Чек-лист рев'ю (Opus)

1. Перемикання виконує лише `rename` і `mkdir`. Видалення є лише в `Delete`, у заміні мода і в чищенні `new_tmp`.
2. Жоден `rename` не має цілі, яка існує. Тест це доводить.
3. Після збою на будь-якому кроці стан є `Fix`, і обидва завершення працюють. Тест це доводить.
4. Код не може зачепити `cheats/`, `config.ini`, `romfs_metadata.bin`, теки патчів без префікса `<TID> `.
5. `Delete` не чіпає частини на верху, якщо в цій теці немає `enabled_X` цього мода.
6. Назва проходить `SafeName` перед кожним створенням теки. Шляхи з архіву проходять `sd_bundle::CleanEntry`.
7. Порівняння назв і префіксів без урахування регістру ASCII.
8. Немає нового стану в `App`; операції з файлами лише в `ProgressBox`.
9. Файли до 600 рядків: `game_details.cpp`, `filebrowser_options.cpp`, `filebrowser_scan.cpp`.
10. Кожне місце з `IsParentEntry` переглянуто (розділ 11).
11. Switch 2: вкладки `Mods` немає, збірка проходить.
12. Тести виконують справжній код заголовків. `release_plan.hpp` і `libs/` не змінено.
13. Усі нові рядки є в `en.json`; зайві ключі вилучено.

## 14. Перевірка на консолі

1. Теки `enabled_X`, `disabled_X` у теці гри не заважають грі й Atmosphère.
2. Вимкнений мод не діє в грі; увімкнений діє. Те саме для патча `.ips.off` / `.ips`.
3. Перемикання мода на тисячі файлів триває менше секунди.
4. Гра призупинена, спроба перемкнути: помилка, стан `FIX`, після закриття гри `Finish` працює.
5. Вимкнення живлення під час перемикання: стан `FIX`, завершення працює.
6. `romfs.bin` понад 4 ГБ на FAT32 (файл-тека з архівним бітом): `rename` у теку мода працює.
7. Назва мода кирилицею: тека створюється і перемикається.
8. Чити й мова гри працюють, коли всі моди вимкнено.
9. Архіви zip, 7z, rar; два варіанти; мод іншого регіону; гола тека `romfs`; мод з DLC.
10. Оновлення Kefir не видаляє теки ігор у `/atmosphere/contents` і теки патчів `<TID> *`.

## 15. Свідомо не зроблено

- Об'єднання вмісту файлів кількох модів, ручний порядок пріоритету, кілька модів разом у теках DLC і на звичайній Atmosphère (розділ 5.10).
- Switch 2: патчі kaiHEN (`/kaihen/exefs_patches`), чити, код модів лодерів (`Code/`, `exefs/`, патчі). `nro_patches`. Онлайн-каталог модів.
- Встановлення з USB-диска, мережі, MTP-диска «Install».
- Назви для модів з `Install all from folder`, SD inbox і MTP (вони зливаються з активним модом або безіменні).
- Пошук ручних патчів для `subsdk*`/`sdk` та інших версій гри.
- Перевірка вільного місця перед встановленням (помилка запису прибирає `new_tmp`).
- Кнопка встановлення просто з вкладки `Mods`. Перемикання окремих читів (це робить екран читів).

## 16. Не перевірено

- Кілька модів разом (5.10) на консолі: патч core 0040, відповідь set:sys на ключ `layered_mod_folders`, пріоритет файлів, рядок `files overlap`.
- `rename` над текою, файл якої тримає призупинена гра.
- kaiHEN (з його коду, на консолі не перевірено): читає з `/kaihen/contents/<id>` лише `romfs/`, `romfs.bin` (файл або тека частин), `romfs.replace`, `exefs/`, `exefs.nsp`; теки `enabled_*`/`disabled_*` не чіпає.
- Switch 2, теки лодерів: Hub не чіпає теку, яку називає журнал (`/nx2-flow/.layered` та інші, `mod_staged.hpp`) або яка має код гри поруч із цілим RomFS.
- Чи читає Atmosphère `nro_patches` за тими самими правилами.
- Оновлення Kefir (перевірено кодом): теки ігор у `/atmosphere/contents` лишаються. У `exefs_patches` `update.te` та `install.bat` у `_kefir` видаляють усе, крім тек `<TID> <назва>` (`update.te` лишає ще й `nextendo_*`). Перевірено в симуляторі TegraExplorer і на тестовій теці, на консолі ні. Тому патчі, покладені руками, оновлення видаляє, як і раніше.
- Чи приймає файлова система Horizon кирилицю в імені теки на FAT32 і exFAT.
- Чи має `ProgressBox` готовий метод копіювання файла для джерела-теки.

## 17. Switch 2: моди лодерів

NX2 Flow, N Launcher і NX2 BreRun тримають по теці на гру. Що увімкнено, записано у файлі в цій теці. Hub читає й пише ті самі файли, тому лодер і Hub показують те саме. Формати взяті з коду лодерів (`mod_loaders.hpp`, тести `tests/test_mod_loaders.cpp`).

| Лодер | Тека гри | Моди | Що увімкнено |
|---|---|---|---|
| NX2 Flow | `/nx2-flow/<id>` | `mods/`, `modsets/<назва>/` | `game.cfg`: `modset=`, `modson=A\|B`, `mods=off` |
| N Launcher, гра Switch 2 | `/switch/n-launcher/<id>` | `mods/`, `modsets/<назва>/` | `game.cfg`: `modset=` |
| N Launcher, гра Switch 1 | те саме | `mods/<назва>/` | `game.cfg`: `mods_enabled=A\|B` або `NONE` |
| BreRun до 0.9.0 | `nup-<ID>`, `nsz-<ID>-layeredfs` | `mods/`, `modsets/<назва>/` | `modsets.enabled`, назва на рядок |
| BreRun з 0.9.5 | `contents/<ID>` | `mods/<назва>/` | `profiles/selection.txt` |

- Інші рядки у файлах лишаються. Файл пишеться через тимчасовий і перейменування.
- `mods/` вимкнути записом не можна, коли лодер бере її «за замовчуванням». Тоді Hub перейменовує її в `mods.off`.
- BreRun: Hub використовує ту схему тек, яка вже є, і ніколи не створює другу.
- Журнал лодера (`/nx2-flow/.layered` та інші), де згадано Title ID гри, замикає її теки.
- Встановлення: Hub питає, куди ставити: kaiHEN (встановлена гра) або лодер. Лодер отримує лише файли RomFS: `modsets/<назва>/` без обгортки `romfs/`, або `mods/<назва>/romfs/`.
- Видно на двох екранах: Game Details встановленої гри та картка гри у вкладці NUP (там Y перемикає, X відкриває дії). Дамп Switch 1 має картку, якщо Title ID є в назві файла.

**Не перевірено на консолі:** жоден лодер. Стан «увімкнено» взято з коду лодерів, а не з їхньої поведінки. Прямий запуск NUP у BreRun з модами-паками може їх не читати.
