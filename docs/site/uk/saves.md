# [[Saves]]

Резервні копії збережень ігор на карту пам'яті (або USB-накопичувач), відновлення, видалення і копія на сервері WebDAV. Kefir Hub також знаходить і відновлює резервні копії, зроблені в DBI, JKSV і Checkpoint.

**Де:** [[Tools]] → [[Game Tools]] → [[Saves]]

<!-- shot: saves-list | Saves screen, Installed Games tab, several game tiles, subheading with user name and "Account" -->

## Як влаштований екран
На екрані три вкладки. Перемикайте їх кнопками **L** і **R** або торкніться вкладки.

| Вкладка | Що показує |
|---|---|
| [[Installed Games]] | Усі встановлені ігри — зі збереженням чи без. |
| [[Deleted Games]] | Збереження, які лишилися на консолі від видалених ігор. |
| [[Backups]] | Резервні копії, знайдені на карті пам'яті, згруповані за програмою, що їх зробила: [[Kefir Hub]], [[DBI]], [[JKSV]], [[Checkpoint]], [[Other]]. |

На вкладці [[Installed Games]] показано кожну гру, яка має піктограму в головному меню, незалежно від того, чи присутня сама гра на консолі: гру на карті пам'яті чи в пам'яті консолі, архівовану гру (чиє збереження зберігається), а також гру на картриджі, чия картка не вставлена. На вкладці [[Deleted Games]] відображаються лише збереження ігор, які не мають піктограми в головному меню.

Рядок під заголовком показує, чиї збереження і яких типів зараз у списку. Спочатку видно тільки звичайні збереження ігор (тип `Account`) поточного користувача.

### Плашки типів збережень

Плитки ігор показують невеликі кольорові плашки для фактичних типів збережень у тому ж стилі, що й на екрані [[Games]]:

| Плашка | Значення |
|---|---|
| `Acc` | Звичайні збереження користувача, прив'язані до профілю на консолі. |
| `Device` | Загальноконсольне збереження пристрою, спільне для всіх користувачів (наприклад, в Animal Crossing). |
| `BCAT` | Фонова доставка контенту (події розповсюдження, оновлення контенту). |
| `Cache` | Збереження в кеш-пам'яті. |
| `Temp` | Тимчасові дані збереження під час гри. |
| `Sys` / `SysBCAT` | Системні збереження консолі. |

Ігри з кількома типами збережень (наприклад, Device і BCAT) показують плашки для кожного наявного типу. Кілька слотів однакового типу (наприклад, для різних профілів користувачів) об'єднуються в одну плашку. Встановлені ігри, для яких ще немає збережень, не мають плашок типів. У режимі списку плашки розташовуються в рядку ліворуч від розміру збереження. Назви плашок однакові для всіх мов інтерфейсу: `Acc`, `Device`, `BCAT`, `Cache`.

Кнопки:

- **A** — дії для збереження під курсором (або для всіх позначених);
- **X** — позначити чи зняти позначку; **Y** — інвертувати вибір; **B** — зняти позначки, потім вийти;
- **+** — [[Save Options]].

Якщо відкрити екран із подробиць гри ([[Backup and restore]], див. [Ігри](games.md#manage-save-slots)), він показує лише цю гру, для всіх користувачів і всіх типів збережень, без вкладок.

## Вибрати користувачів і типи збережень
1. Натисніть **+**.
2. [[Accounts]]: позначте [[All Accounts]] або окремих користувачів.
3. [[Data Types]]: позначте типи збережень, які треба показати. Збереження `System` показуються окремо: якщо позначити `System`, інші типи ховаються.

## Створити резервну копію
1. На вкладці [[Installed Games]] чи [[Deleted Games]] наведіть на гру (або позначте кілька кнопкою **X**).
2. Натисніть **A** і виберіть [[Create backup]]. (Або **+** → [[Create backup]].)
3. Відкриються [[Backup Options]]:
    - [[Location]] — куди писати. Типово `sd://dumps`. [[Choose Folder...]] дає вибрати іншу папку на карті пам'яті чи на USB-накопичувачі; останні 5 вибраних папок запам'ятовуються.
    - [[Auto-sync after backup]] — одразу вивантажити нову копію на WebDAV (див. [Синхронізація з WebDAV](#sync-backups-with-webdav)).
    - [[ACCOUNTS]] — чиї збереження копіювати (видно, якщо на консолі кілька користувачів). Усі відповідні типи збережень (Account, Device, BCAT та Cache) додаються до пакета автоматично.
4. Виберіть [[Start Backup]] угорі.

<!-- shot: saves-backup-options | Backup Options sidebar: Start Backup, Location sd://dumps, Auto-sync after backup, ACCOUNTS with two users -->

Наприкінці з'явиться [[Backup successful!]].

Kefir Hub копіює лише змінені збереження. Він порівнює кожне збереження з його найновішою копією у вибраному [[Location]]. Якщо збереження не змінилося від тієї копії, Kefir Hub його пропускає, тож у папці не буде двох однакових копій. Якщо нічого не змінилося, з'явиться [[All selected saves are already up to date.]] Порожні збереження теж пропускаються; якщо нічого не записано, ви побачите [[No save data found for this title]].

Коли частина вибраних збережень була скопійована, а інша частина залишилася незмінною, у діалоговому вікні з'являються рядки "[[Backups created:]] N" та "[[Already up to date:]] M". Два користувачі з однаковим псевдонімом розрізняються скрізь у розділі збережень за останніми 4 символами їхнього ідентифікатора користувача, наприклад "nin10do (B486)" та "nin10do (9BBD)": у списку [[ACCOUNTS]] параметрів резервного копіювання чи відновлення, а також під час підтвердження відновлення. Пункт [[Restore for user]] встановлює курсор на користувача, який створив цю резервну копію. Після відновлення діалогове вікно перелічує [[Safety copies of the replaced saves:]] та вказує, як скасувати дію: [[File Browser]] → `recovery.zip` → **+** → [[Restore save data]]. Резервні копії двох користувачів однієї гри, зроблені протягом однієї секунди, більше не призводять до збою всього пакету; другий файл отримує наступну секунду у своєму імені.

<!-- draft (v0.14.640): a manual backup can be minimized
- press **R3** in the backup progress window: it shrinks to a badge in the top right corner and you keep using Kefir Hub; **R3** again opens it; the upload of [[Auto-sync after backup]] stays in the badge too
- until the backup ends, another backup, restore and delete of saves answer [[A save backup is still running. Wait until it ends.]]
- when another background task already runs, the window cannot be minimized
-->

## Де лежать резервні копії
Типова папка: `/dumps` на карті пам'яті.

| Збереження | Файл |
|---|---|
| Збереження ігор (усі типи, крім системних) | `/dumps/<Назва гри>/<РРРРММДД>/<Title ID>_<літера типу>_<РРРРММДДггххсс>_<слот>.zip` |
| Системні збереження | `/dumps/Save System/<ID збереження>/<РРРР.ММ.ДД @ гг.хх.сс>.zip` |
| Страхувальні копії, що робляться під час відновлення | `/dumps/recovery/<дата>_<час>_<ID збереження>_<номер>/recovery.zip` |

Літера типу: `A` (збереження користувача), `B` (BCAT), `D` (пристрою), `T` (тимчасове) або `C` (кеш). Збереження ігор мають той самий формат ZIP, що й у DBI, тож DBI їх відновить, а Kefir Hub відновить копії DBI.

Якщо вибрати інше [[Location]], така сама структура створиться всередині тієї папки.

## Копії з інших програм
Вкладка [[Backups]] і кожне відновлення шукають копії в цих папках на карті пам'яті:

| Програма | Папки |
|---|---|
| Kefir Hub | `/dumps` |
| DBI | `/switch/DBI/saves`, `/DBISaves` |
| JKSV | `/JKSV`, `/switch/JKSV` |
| Checkpoint | `/switch/Checkpoint/saves`, `/Checkpoint/saves` |

Копії DBI і Kefir Hub — це файли ZIP. Копії JKSV і Checkpoint — папки; відновлюються вони так само.
Копії JKSV, Checkpoint і старих версій DBI не зберігають розмір збереження, тож щоб відновити таку копію для користувача,
у якого ще немає збереження цієї гри, гру треба встановити: Kefir Hub візьме розмір із неї.

Щоб Kefir Hub шукав ще в одній папці:

1. Відкрийте [[Tools]] → [[Settings]] → [[Saves]] → [[Save Backup Search Paths]].
2. Виберіть [[Add folder]] і вкажіть папку на карті пам'яті. Додати можна лише папки з карти пам'яті.

!!! tip
    Копії на USB-накопичувачі не з'являються на вкладці [[Backups]]. Щоб відновити таку, почніть відновлення з вкладки [[Installed Games]] і виберіть цей накопичувач у [[Location]].

## Відновити збереження
!!! warning
    Перед відновленням закрийте гру. Поки працює MTP (передача файлів на ПК через USB), відновлення не запуститься — спершу вимкніть MTP.

1. На вкладці [[Installed Games]] (чи [[Deleted Games]]) наведіть на гру й натисніть **A** → [[Restore]]. (Або **+** → [[Restore]].)
<!-- draft v0.14.553: у [[Restore Options]] > [[ACCOUNTS]] два рядки замість галочок. [[From account]]: [[All Accounts]] або один користувач, який має бекап (також з іншої консолі). [[TO ACCOUNT]]: галочки. [[Same as backup]] (типово) або один чи кілька користувачів цієї консолі; кожен позначений отримає сейв. Кілька бекапів одного сейва для одного користувача: відновиться найновіший. -->
2. Відкриються [[Restore Options]]. У пункті [[Location]] виберіть папку з копіями. Типове розташування також шукає копії в налаштованій бібліотеці. Зміна розташування оновлює доступні джерела та параметри акаунтів.

    Перевірте [[Backup Source]]. Kefir Hub вибрано, якщо його копії доступні. Щоб використати копії іншої програми, виберіть її джерело. Джерело, вже вибране на вкладці [[Backups]], зберігається. Виберіть [[Start Restore]].
3. Для збереження користувача [[Restore for user]] запитає, якому користувачу його віддати. Копію одного користувача можна відновити іншому.
4. Якщо в цього користувача вже є збереження, підтвердіть ціль. Якщо в гри кілька слотів, виберіть потрібний у [[Select restore target slot]].
5. Якщо копій кілька, виберіть одну в [[Select backup]]. Копії впорядковано від найновішої, з датою й часом.
6. Підтвердіть останнє вікно кнопкою [[Yes]].

<!-- shot: saves-select-backup | Select backup list with three dated backups -->
<!-- shot: saves-restore-confirm | Final restore confirmation: game name, safety recovery note, No / Yes -->

Перед перезаписом Kefir Hub зберігає поточне збереження як страхувальну копію в `/dumps/recovery/`. Після відновлення вікно покаже, де вона лежить. Наприкінці з'явиться [[Restore successful!]].

[[Restore]] більше не питає користувача, коли користувач бекапу зрозумілий. Він вибирає того самого користувача (створеного на цій консолі), а інакше єдиного користувача консолі з тим самим імʼям, що й у бекапі (ті самі люди на іншій консолі або заново створені користувачі). Питає лише тоді, коли не підходить жоден користувач або підходять двоє з таким імʼям.

Щоб завжди вибирати користувача самому, використайте [[Restore for a specific user]] у діях бекапу (**A**).

На вкладці [[Backups]] параметри **+** починаються з [[Backup actions]]. Це те саме меню, що й за **A** ([[Restore]], [[Restore for a specific user]], [[Verify integrity]] та інші). Окремого пункту [[Restore]] там більше немає.

Підпис власника під плиткою бекапу (наприклад [[All saves (bundle)]]) має менший шрифт, коли він довгий, і прокручується на вибраній плитці. Раніше його обрізало з обох боків.

## Відновити з вкладки [[Backups]]
1. Відкрийте вкладку [[Backups]]. Кожна гра має плитку для кожного джерела копій. Плитка містить повний пакет цього джерела: збереження акаунтів, Device, BCAT і Cache.
2. Наведіть на плитку й натисніть **A**. Відкриється [[Backup Action]].
3. У [[Backup Action]] виберіть [[Restore]], щоб відновити повний пакет збережень (або виберіть [[Individual saves...]], щоб оглянути та відновити окремий слот збереження чи користувача). Продовжуйте, як у розділі [Відновити збереження](#restore-a-save), з кроку 3.

<!-- shot: saves-backup-group | Backups tab: unified game tiles representing complete save bundles -->

У [[Backup Action]] також є:

| Дія | Що робить |
|---|---|
| [[Restore]] | Відновлює всі наявні збереження з пакета цієї гри (або вибраний слот). |
| [[Verify integrity]] | Перевіряє всі ZIP цієї групи й показує пошкоджені. Копії-папки (RAW) перевірити не можна. |
| [[Delete older backups]] | Видаляє всі копії, крім найновішої в кожній групі. |
| [[Open in file browser]] | Відкриває папку з найновішою копією. |
| [[Individual saves...]] | Показує кожне збереження в пакеті окремо (за обліковим записом або типом збереження) для відновлення або видалення окремих слотів. |
| [[Select all backups for this user]] | Позначає копії цього користувача для всіх ігор (під час огляду збереження облікового запису). |
| [[Select all backups for this game]] | Позначає всі групи копій цієї гри. |
| [[Delete]] | Видаляє всі копії цієї групи з карти пам'яті. |

## Якщо в гри ще немає збереження
Якщо на консолі немає слота для цієї копії, Kefir Hub створить його й відновить у нього. Це працює для
збережень `Account` (вибраного користувача), `Device` і `BCAT`, лише основний слот. Розмір і власника слота
Kefir Hub бере:

- з самої копії, якщо це копія Kefir Hub або DBI (вони містять метадані збереження). Гру встановлювати не
  обов'язково. Коли ви встановите гру пізніше, вона використає відновлене збереження;
- з установленої гри, якщо копія — папка JKSV або Checkpoint (без метаданих).

Якщо в копії немає метаданих і гру не встановлено, відновлення зупиниться з повідомленням, яке називає гру
й просить її встановити.

Щоб відновити збереження видаленої гри, або залиште її збереження на консолі (воно лишається на вкладці [[Deleted Games]], і відновити можна там), або спершу встановіть гру знову.

## Відновити кілька збережень разом
Позначте кілька збережень (або кілька груп копій) і виберіть [[Restore]]. [[Restore for user]] один раз питає, якому користувачу віддати всі збереження; виберіть там [[Choose for each save]], щоб відповісти для кожного окремо. Якщо серед позначених є копії однієї гри від різних користувачів, питання ставиться для кожного збереження; у ньому видно гру, чия це копія і її дату. Віддайте кожну копію іншому користувачу або відновіть лише одну з них. Далі одне вікно показує всі збереження й куди вони підуть; підтвердіть його кнопкою [[Yes]]. Збереження відновлюються по одному: якщо одне не вдасться, попередні лишаться відновленими.

- Підтвердження перелічує кожну гру за назвою з користувачем, якому вона призначена. Ідентифікаторів ігор немає.
- Збереження, яке не вдається відновити, більше не зупиняє решту. Hub пропускає його і відновлює інші. У кінці показано [[Restored: ]] N / M, а під [[Not restored:]] кожну гру з помилкою та причиною (збереження використовується, бекап не збігається, сирий файл збереження або код помилки).
- Третя кнопка, [[Without a copy]], відновлює без попереднього збереження копії збереження, яке замінюється. [[Restore]] зберігає копію в `/dumps/recovery`, як і раніше.
- Нагадування закрити запущену гру показується лише тоді, коли гра справді призупинена у фоні (Kefir Hub запущено з Homebrew Menu або з Альбому). Коли Kefir Hub запущено як гру, він і є цією грою. Нагадування про MTP прибрано: Kefir Hub сам перевіряє, чи тримає ПК збереження відкритим.

- Для кількох збережень підтвердження більше не перелічує їх, бо ви їх щойно вибрали. Воно показує кількість: [[Saves to restore: ]] N.
- У вікні відновлення є друга смуга для всього відновлення, наприклад [[Done:]] 3 / 40 з відсотками, над смугою поточного збереження.
- Найбільші збереження відновлюються останніми. Коли памʼять консолі закінчується, менші вже відновлено.
- Під час масового відновлення вікно перевірки бекапів пише [[Checking backups...]] і показує, який бекап із скількох перевіряється.
<!-- draft
- з 0.14.323: для кількох збережень є лише одне питання, і воно перше: [[Saves to restore: ]] N з кнопками [[No]], [[Without a copy]], [[Restore]]; після нього вибір користувача (якщо потрібен), потім [[Checking backups...]], потім саме відновлення; після перевірки більше немає другого вікна з [[Yes]] (старе речення про одне вікно зі списком і [[Yes]] уже не відповідає дійсності)
- [[Without a copy]] і [[Restore]] тепер працюють однаково, різниця лише в копії; раніше відповідь іноді губилася під час перевірки, і Hub питав ще раз
- [[Restore for a specific user]] для кількох збережень спершу ставить те саме питання, потім питає користувача, потім перевіряє і відновлює
- з 0.14.339: коли на консолі немає жодного збереження вибраних ігор, перше питання — [[Saves to restore: ]] N лише з [[No]] і [[Restore]] (без [[Without a copy]], копіювати нічого); коли деякі є, копія робиться лише з них, нове збереження копії не отримує
- з 0.14.339: гра має бекапи з кількох програм (Kefir Hub, DBI, JKSV, Checkpoint): відновлюється лише найновіший, решта пропускається, без питань; старе повідомлення «This user already gets another backup of this game...» прибрано
- з 0.14.406, вкладка [[Backups]]: **Y** ([[Invert]]) інвертує позначки лише в групі під курсором ([[Kefir Hub]], DBI...), інші групи свої зберігають; **R2 + Y** ([[Select all / none]], у футері як ZR+Y) вибирає весь список або знімає вибір, якщо вибрано все (замість рядка 0.14.339: Y більше не вибирає все або нічого в групі)
- з 0.14.406, вкладка [[Backups]]: у **+** є [[Delete]] під [[Backup actions]]: видаляє вибрані бекапи (або той, що під курсором) після вікна підтвердження; вони йдуть у [[Trash]] (рядок таблиці «On [[Backups]] only [[Restore]] is shown» уже не відповідає дійсності)
-->

## Скасувати відновлення
Страхувальна копія з `/dumps/recovery/` — це звичайний ZIP збереження в тому стані, який був до відновлення.

Вона з'являється на вкладці [[Backups]] як ще один архів у групі [[Kefir Hub]] цієї гри.

1. Відкрийте вкладку [[Backups]]. Кожна гра має плитку для кожного джерела копій. Плитка містить повний пакет цього джерела: збереження акаунтів, Device, BCAT і Cache.
2. Знайдіть страхувальну копію в групі [[Kefir Hub]]. Її дата — це час, коли збереження востаннє записувалося
   перед відновленням, а не час самого відновлення, тож вона може бути не вгорі.
3. Відновіть її, як будь-яку іншу копію, див. [Відновити з вкладки копій](#restore-from-the-backups-tab).

<!-- TODO(verify): the recovery restore flow is being finished; recheck these steps. -->

## Видалити збереження з консолі
!!! note
    Перед видаленням Kefir Hub автоматично робить резервну копію кожного збереження (`AUTO - <користувач> - <дата>.zip`,
    вкладка [[Backups]]), тож випадково видалене збереження можна відновити. Якщо копію зробити не вдалося, збереження не видаляється.

1. На вкладці [[Installed Games]] чи [[Deleted Games]] наведіть на гру (або позначте кілька) і натисніть **A** → [[Delete]].
2. У [[Delete Options]] виберіть користувачів і типи збережень, потім [[Delete Saves]].
3. Підтвердіть кнопкою [[Delete]].

<!-- draft
- since 0.14.758 [[Delete Options]] opens with the users the list is set to (**+** → accounts), not always with [[All Accounts]]
- live saves and backups ticked together ([[All]] tab): [[Delete]] asks to select only one kind, as **A** already did; before, the live save of a game whose backup was ticked was deleted too
-->

Збереження, дані якого зникли, тепер можна видалити. Так буває, коли розділ користувача відформатовано, наприклад під час створення стиснутого emuMMC: запис лишається, а даних немає. Раніше видалення такого збереження завершувалося помилкою 2002-1002.

Коли збереження відкриваються вперше після запуску Kefir Hub, він шукає такі збереження. Якщо знаходить, повідомляє, скільки їх і чому, та пропонує [[Keep]] або [[Remove]]. [[Remove]] видаляє їх усі одразу ([[Removing saves without data]]) і показує, скільки видалено. Такі збереження не можна ні резервувати, ні відновлювати, бо зберігати нічого.

## Видалити резервні копії
- Однієї гри: вкладка [[Backups]], **A** на грі → виберіть рядок → [[Delete]].
- Лише старі: [[Delete older backups]] залишає найновішу копію в кожній групі.

Видалення копій прибирає файли ZIP з карти пам'яті, зокрема й копії DBI цієї гри.

## [[Trash]] {#trash}
<!-- draft
- (v0.14.381) new page [[Tools]] → [[Tools]] → [[Trash]]: [[Saves, save backups and profiles that the Hub deleted. Restore them or delete them for good.]]
- what goes there: a save backup deleted with [[Delete]], [[Delete older backups]] or [[Delete backups]]; a profile backup that is deleted or replaced; [[Delete user]] puts a profile backup and a copy of every save of the user there before it deletes them; [[Saves of removed users]] in [[Clean system junk]] puts a copy of each save there first
- a deleted save from the console still gets its `AUTO - ...zip` backup on the [[Backups]] tab, as before
- header: [[Kept for 30 days, or until the card is low on space]]. Items older than 30 days go at Hub start; when less than 1 GB is free, the oldest go first. The Hub then shows [[Trash: old items removed: ]] N
- each row: the name, then the kind ([[Save backup]], [[Profile backup]], [[User profile and its saves]], [[Save]]), the date and the size
- **A** on a row: [[Back]], [[Delete forever]], [[Restore]]. [[Restore]] puts the files back where they were: [[Put back where it was. Restore a save from its backup in Saves, a profile in Users.]] A file whose place is taken stays in the Trash: [[Some files stay in the Trash: a file with the same name is already in their place.]]
- [[Delete forever]] and the last row [[Empty the Trash]] need a hold on **A**
- files: `/config/kefir/trash/<date-time>/files/<original path>`; each delete and restore is written to `/config/kefir/actions.log` (date, what, name, where the copy is)
- not covered: deletes in the file browser, over MTP, FTP or the web page, NAND backups, homebrew
- [[Clean system junk]] також кладе сюди моди видалених ігор, вид [[Mods of removed games]]
- (v0.14.593) вид [[Boot quarantine]]: якщо консоль двічі поспіль не змогла завершити запуск, Kefir переносить сюди сторонні файли завантаження (KIP, патчі, прапорці системних модулів), щоб консоль запустилася; під час наступного запуску Hub один раз про це каже, кнопки [[Keep]] і [[Open the Trash]]; [[Restore]] повертає файли на місце; вони лежать тут 30 днів
-->

<!-- draft
- (v0.14.381, page since v0.14.384) [[Tools]] → [[Settings]] → [[Saves]] → [[Auto backup]] opens a page: [[Copy changed saves on each Hub start, upload them, size limit and excluded games.]]
- [[Auto backup of changed saves]], on by default: [[On each Hub start, copy the saves that changed since their last backup. The new copy replaces the older automatic one.]] A save with a fresh manual backup is not copied again
- [[Auto-sync after backup]]: [[Shared with Backup: upload every new backup, manual or automatic, to the save sync location.]] It is the same switch as in [[Remote]]
- [[Upload auto backups]], off by default: [[Upload each new automatic copy to the save sync location, also when "Auto-sync after backup" is off.]] The place is [[Save sync location]] (or the first WebDAV location); after the upload the older automatic copy is deleted on the server too (one copy there as well); with no WebDAV location or no network the copies stay on the card only
- [[Size limit]]: [[Off]], 16 MB, 64 MB, 256 MB, 1 GB. [[Saves bigger than this are left out of the auto backup.]]
- [[Excluded games]] (a section of the same page): [[Games and save types that the auto backup leaves out.]] [[Add game]] lists the games with saves on this console, then the type: [[All]], [[Account]] or [[Device]]. **A** on a row → [[Remove from the list?]] → [[Remove]]. The list is in `/config/kefir/autobackup_exclude.txt`
- the auto backup copies the saves of every user and the device saves of the games
- it runs in the background as a corner badge of a fixed size: the game name, the save number of the total (for example 3 / 12), the bar of the current save and under it the bar of all; at the end the Hub shows [[Saves backed up: ]] N (nothing when no save changed)
- the copies are normal backups on the [[Backups]] tab (`/dumps`); one automatic copy per save: the new copy replaces the older automatic one (the old file is deleted, not moved to the Trash); an empty save keeps its last copy
- the first start copies every save, later starts only the changed ones; it stops when less than 2 GB is free; a save that a suspended game holds is copied on a later start
- an install over MTP or the network stops it after the save it copies now; the install then starts (the other saves are copied at the next Hub start)
- (v0.14.397) while it runs, opening a saves list ([[Installed Games]], [[Deleted Games]], [[Backups]], [[Tools]] → [[Saves]], or [[Backup and restore]] of a game) shows a box [[Auto backup of changed saves]]: [[Auto backup of saves is running. Wait until it ends.]] The list opens by itself when the auto backup ends; **B** closes the box and the list does not open. Before, a backup or restore started then failed
- (v0.14.441) у цьому вікні дві кнопки: [[Wait until it ends]] і [[Stop auto backup]]; вікно показує справжній прогрес автоматичного копіювання
-->

<!-- draft (v0.14.500): Switch 2
- on Switch 2 [[Auto backup of changed saves]] is available too, but off by default there (not tested on Switch 2 yet); Switch 1 keeps on by default
- on Switch 2 the save actions create save and increase save size are no longer hidden
-->

## Синхронізація з WebDAV
Потрібне мережеве розташування WebDAV. Додайте його в [[Tools]] → [[Settings]] → [[Saves]] → [[Save sync location]] → [[+ Add network location]] або у файловому менеджері (див. [Файловий менеджер](file-browser.md)).

**Двостороння синхронізація:**

1. Позначте ігри, копії яких треба синхронізувати.
2. Натисніть **+** → [[Sync with remote]]. Якщо розташувань WebDAV кілька, виберіть одне в [[Select Sync Location]].
3. Копії, яких немає на сервері, вивантажуються туди; копії, яких немає на карті пам'яті, завантажуються на неї. Файли з однаковою назвою ніколи не перезаписуються.

Синхронізується лише бібліотека копій на карті пам'яті: `/dumps` і `/switch/DBI/saves`. На сервері копії лежать у папці `sphaira-saves`. Завантажені копії самі не застосовуються — потім скористайтеся [відновленням](#restore-a-save).

**Автоматичне вивантаження після кожної копії:** увімкніть [[Auto-sync after backup]] (у [[Backup Options]] або в налаштуваннях). Вивантажується лише новий ZIP — у розташування з [[Save sync location]] (або в перше розташування WebDAV, якщо його не задано).

**Копії із сервера під час відновлення:** увімкніть [[Include remote backups]] (у [[Restore Options]] або в налаштуваннях). Перед показом списку копій завантажуються ті, що є лише на сервері. Працює, коли на вкладці [[Installed Games]] чи [[Deleted Games]] вибрано одне збереження.

## Параметри
Натисніть **+**. Заголовок меню — назва вибраної гри або кількість вибраних ігор:

| Параметр | Що робить | Типово |
|---|---|---|
| [[Create backup]] / [[Restore]] / [[Delete]] | Те саме, що пункти меню **A**. На вкладці [[Backups]] пункт [[Backup actions]] відкриває меню **A**, а [[Delete]] переносить вибрані копії в кошик. | — |
| [[Sync with remote]] | Двостороння синхронізація з WebDAV, див. вище. | — |
| [[Layout]] | [[Grid]], [[HB Menu]] або [[List]]. | [[Grid]] |
| [[Sort]] / [[Order]] | Сортування за [[Updated]], [[Alphabetical]] або [[Size]] (усі збереження гри разом); [[Descending]] чи [[Ascending]]. [[Descending]] означає від А до Я і спершу найбільші. | [[Updated]], [[Descending]] |
| [[Accounts]] | Чиї збереження в списку. | Поточний користувач |
| [[Data Types]] | Які типи збережень у списку. | `Account` |
| [[Show saves]] | Які групи показувати, коли екран відкрито з подробиць гри. | — |
| [[Advanced]] → [[Compress backup]] | Стискає файли всередині ZIP. Якщо вимкнути, копії більші, але робляться швидше. | Увімк. |
| [[Advanced]] → [[Auto backup on restore]] | Ні на що не впливає: перед відновленням із ZIP страхувальна копія робиться завжди. | Увімк. |

[[Tools]] → [[Settings]] → [[Saves]]:

| Параметр | Що робить | Типово |
|---|---|---|
| [[Installed game saves]], [[Deleted game saves]], [[Backups]] | Те саме, що [[Show saves]]. | Увімк., Увімк., Вимк. |
| [[Default location]] | [[Location]], яке пропонується для копіювання й відновлення. | `sd://dumps` |
| [[Compress backup]] | Як вище. | Увімк. |
| [[Auto backup on restore]] | Як вище. | Увімк. |
| [[Save Backup Search Paths]] | Додаткові папки на карті пам'яті, де шукаються копії. | немає |
| [[Auto-sync after backup]] | Вивантажувати кожну нову копію на WebDAV. | Увімк. |
| [[Include remote backups]] | Перед відновленням завантажувати копії, що є лише на сервері. | Вимк. |
| [[Save sync location]] | Розташування WebDAV для автосинхронізації. | [[None]] |

## Проблеми
**[[Please select only live saves or only backups.]]** Ви позначили водночас збереження з консолі й резервні копії. Позначте щось одне.

**[[No backups found for selected saves.]]** Для цієї гри й користувача не знайдено копій ні в [[Location]], ні в папках інших програм. Перевірте [[Location]] у [[Restore Options]] або додайте папку в [[Save Backup Search Paths]].

**[[Selected backup archive has changed or is no longer available.]]** Файл перемістили, видалили, або він не від цього збереження. Відкрийте [[Saves]] знову й виберіть копію ще раз.

**[[Application control data not found for installed title.]]** Kefir Hub не може створити збереження для невстановленої гри. Встановіть гру або запустіть її один раз.

**[[RAW container restore is unsupported.]]** Копія — це сирий образ збереження, а не ZIP чи папка. Kefir Hub його не відновить.

**[[No WebDAV network location configured for sync. Add one in settings.]]** Додайте розташування WebDAV, див. [Синхронізація з WebDAV](#sync-backups-with-webdav).

**[[Auto-sync failed!]]** Копію створено, але вивантажити її не вдалося. Перевірте мережу й розташування WebDAV, потім запустіть [[Sync with remote]].

**Повідомлення про MTP під час відновлення.** Вимкніть MTP (передачу файлів через USB) і закрийте гру, потім спробуйте ще раз.

<!-- draft
Troubleshooting. A save can hold folders with a path longer than 768 characters.
Backup stores all of them: the deep folders go to .khub_long in the ZIP, with map.json. Restore puts them back.
Another tool restores them as the .khub_long folder.
-->
