# [[Software]]

Отримуйте homebrew-застосунки: магазин Homebrew App Store, збірки DBI, завантажувачі модів і завантаження за прямим посиланням.

**Де:** [[Tools]] → [[Software]]

<!-- shot: software-list | Software menu: Homebrew App Store, DBI, UAModDownloader and UAPlay (Ukrainian only), ModCD, SimpleModDownloader, Custom Link -->

| Пункт | Що це |
|---|---|
| [[Homebrew App Store]] | Перегляд, установлення, оновлення й видалення homebrew-застосунків. |
| [[DBI]] | Завантаження збірок DBI, його конфігу та фанатських перекладів. |
| [[UAModDownloader]] | Завантажує застосунок UAModDownloader (українські моди). |
| [[UAPlay]] | Завантажує застосунок UAPlay (фільми та серіали українською). |
| [[ModCD]] | Завантажує застосунок ModCD (графічні моди ECLIPS). |
| [[SimpleModDownloader]] | Завантажує застосунок SimpleModDownloader (моди для ігор із GameBanana). |
| [[Custom Link]] | Завантажити `.zip` або `.nro` за будь-яким прямим посиланням. |

<!-- draft
- the screen title is [[Software]] in the interface language
- [[UAModDownloader]] and [[UAPlay]] show only when the Kefir Hub language is Ukrainian
- [[UAPlay]] downloads UAPlay.nro (Ukrainian films and series: UAkino, UAFlix, UASerials) from github.com/Small182/UAPlay-nx to /switch/UAPlay.nro; its optional NSP forwarder needs exactly that path
- [[UAModDownloader]], [[UAPlay]], [[ModCD]] and [[SimpleModDownloader]] show the app's own icon at the left instead of the arrow
- an installed [[UAModDownloader]], [[UAPlay]], [[ModCD]] or [[SimpleModDownloader]] also updates from [[Updater]] → [[Apps]] (from the same GitHub release)
- Ownfoil is no longer in this menu (it stays in [Install over the network](install/network.md))
-->

Для всіх пунктів потрібне з'єднання з інтернетом.

## [[Homebrew App Store]]

Список застосунків береться з двох джерел: Homebrew App Store (fortheusers.org) і магазин Kefir з рекомпіляціями
ПК-ігор для Switch (категорія [[Recompiles]]). Обидва списки показуються разом. Якщо одне джерело недоступне,
його застосунки лишаються з останнього завантаженого списку.

<!-- draft
- On Switch 1 the list also has Tinfoil (category [[Tools]]), which no source lists: it is added by Kefir Hub itself
- [[Install]] downloads the Tinfoil 20.0 Self Installer from the official site tinfoil.io and unpacks it to the memory card (/switch/tinfoil/)
- run it once from the homebrew menu: it installs Tinfoil to the HOME menu
-->

**Де:** [[Tools]] → [[Software]] → [[Homebrew App Store]]

<!-- shot: software-appstore-grid | App Store grid with app tiles and status icons -->

Маленька іконка на кожній плитці показує стан застосунку: не встановлено, встановлено, є оновлення або знайдено
на карті пам'яті, але встановлено не через магазин.

### Установіть, оновіть або видаліть застосунок

1. Виберіть застосунок і натисніть **A** ([[Info]]). Відкриється сторінка застосунку з описом, версією, розміром і кількістю завантажень.
2. Доступні дії залежать від стану застосунку:
    - [[Install]] — застосунок не встановлено.
    - [[Update]] — є новіша версія, або застосунок знайдено на карті пам'яті без даних магазину.
    - [[Launch]] — запустити встановлений застосунок.
    - [[Remove]] — видалити файли застосунку («Completely remove …?»).
3. Виберіть дію кнопкою **D-pad** вгору/вниз і натисніть **A**. [[Launch]] і [[Remove]] просять підтвердження.

<!-- shot: software-appstore-entry | App page: icon, description, version/installed/updated lines, Install button -->

На сторінці застосунку:

| Кнопка | Дія |
|---|---|
| **L** | [[Changelog]] / [[Details]] — перемкнутися між списком змін і описом |
| **ZL** | [[Files]] — список файлів, які встановлює застосунок |
| **+** | [[Options]]: [[More by Author]], [[Leave Feedback]], [[Visit Website]] |
| **B** | [[Back]] |

[[Details]] та [[Changelog]] відображають відформатований текст: жирний і курсивний шрифт, заголовки, марковані та нумеровані списки, цитати, код і горизонтальні лінії. Посилання показують лише свій текст. Зображення та теги HTML не відображаються.

[[Visit Website]] видно, лише якщо в застосунку є сайт і Kefir Hub працює як повноцінний застосунок (а не з Альбому).

### Знайдіть застосунок

Натисніть **+** ([[AppStore Options]]) у списку.

| Параметр | Що робить | За замовчуванням |
|---|---|---|
| [[Filter]] | Показати одну категорію: [[All]], [[Games]], [[Emulators]], [[Tools]], [[Advanced]], [[Themes]], [[Legacy]], [[Misc]], [[Recompiles]]. | [[All]] |
| [[Sort]] | [[Updated]], [[Downloads]], [[Size]] або [[Alphabetical]]. | [[Updated]] |
| [[Order]] | [[Descending]] або [[Ascending]]. | [[Descending]] |
| [[Layout]] | [[Icon]], [[Grid]] або [[HB Menu]]. | [[Grid]] |
| [[Search]] | Пошук за назвою чи ключовим словом. Те саме робить **Y** у списку. Щоб вийти з результатів пошуку, натисніть **B**. | — |

[[More by Author]] на сторінці застосунку показує всі застосунки того самого автора. Щоб повернутися до повного списку, натисніть **B**.

### Додати свій магазин

Kefir Hub читає додаткові магазини з файлу `/config/kefir/appstore_sources.txt` на картці памʼяті. Пишіть одну
адресу магазину в рядку. Рядок, що починається з `#`, є коментарем.

```
# мої магазини
https://example.org/switch-store
```

Магазин — це папка на вебсервері з розкладкою Homebrew App Store: `repo.json`, `packages/<name>/icon.png` і
`zips/<name>.zip`. Запис у `repo.json` може також мати власні `download` (пряме посилання на zip) та `icon`
(пряме посилання на іконку). Інструмент `tools/recompile-store` у репозиторії Kefir Hub збирає такий магазин
з релізів GitHub. Після зміни файлу перезапустіть Kefir Hub.

## [[DBI]]

DBI — окремий застосунок-інсталятор. Це меню лише завантажує DBI та його файли; як установлювати ігри через DBI, описано в розділі
[Установлення через USB](install/usb.md).

**Де:** [[Tools]] → [[Software]] → [[DBI]]

| Пункт | Що робить |
|---|---|
| [[Reset DBI config]] | Замінює ваш конфіг DBI (`/switch/DBI/dbi.config`) стандартним конфігом Kefir. Утримуйте **A**, щоб підтвердити. |
| *переклад* | Завантажує DBI з цим фанатським перекладом у `/switch/DBI/`. |

<!-- draft v0.14.512
- Список перекладів завантажується сам щоразу, коли відкривається сторінка DBI. Змінений список замінює старий; без мережі лишається збережений.
- Пунктів «Download/Update DBI translations list» і «Russian latest DBI» більше немає.
-->

!!! warning
    Кожен переклад замінює `/switch/DBI/DBI.nro`. [[Reset DBI config]] перезаписує ваші налаштування DBI.

## Завантажувачі модів

[[UAModDownloader]], [[ModCD]] і [[SimpleModDownloader]] завантажують найновішу версію відповідного застосунку з GitHub.

1. Виберіть пункт і натисніть **A**.
2. Коли завантаження завершиться, з'явиться «Done». Застосунок зберігається в `/switch/<назва>/<назва>.nro` і з'являється в списку homebrew.
3. Запустіть застосунок зі списку homebrew ([Homebrew](homebrew.md)), щоб завантажувати моди.

Якщо вибрати пункт знову, застосунок оновиться до найновішої версії.

## Завантажте за посиланням

[[Custom Link]] завантажує архів `.zip` або застосунок `.nro` за прямим посиланням.

1. Виберіть [[Custom Link]] і натисніть **A**.
2. Виберіть, як ввести посилання: [[Manual (Keyboard)]] або [[From Phone / PC]].
    - З [[From Phone / PC]] відскануйте QR-код телефоном або відкрийте показану адресу на комп'ютері в тій самій мережі й надішліть посилання звідти.
3. Введіть посилання. Воно має починатися з `http` і закінчуватися на `.zip` або `.nro`.
4. Якщо файл більший за 20 МБ, Kefir Hub попередить, що великі файли можуть спричинити проблеми. Виберіть [[Force]], щоб усе одно завантажити.
5. Що далі, залежить від файлу:
    - **`.nro`:** зберігається в `/switch/<назва>/<назва>.nro`. Kefir Hub запропонує його запустити.
    - **`.zip`:** зберігається в `/downloads/`, і відкривається вікно [[Extract Options]].

<!-- shot: software-direct-link | Direct Download input: choice between Manual (Keyboard) and From Phone / PC -->

У вікні [[Extract Options]]:

- Якщо в архіві один застосунок, виберіть [[Install the app to /switch]].
- Інакше позначте потрібні файли (**X** позначає й переходить на наступний рядок, **Y** інвертує вибір, **A** переходить до варіантів розпакування) і виберіть, куди їх покласти:
  [[Extract files to /downloads]], у нову папку з назвою архіву або [[Extract files to...]], щоб вибрати папку.
- Після розпакування Kefir Hub запитає, чи видалити завантажений `.zip`, і може запропонувати запустити застосунок або відкрити папку у [Файловому менеджері](file-browser.md).

<!-- shot: software-extract-options | Extract Options window with a file tree and the extract choices -->

## Проблеми

**«This isn't a direct link to a .zip or .nro file.»** Посилання веде на вебсторінку, а не на файл. Виберіть [[Edit URL]] і виправте його.

**«Couldn't download that file.»** Адреса неправильна або сервер не відповів. Виберіть [[Edit URL]] і спробуйте знову.

**«Failed to download application».** Не вдалося зв'язатися із сервером App Store. Перевірте з'єднання з інтернетом і спробуйте знову.

**Застосунок показано встановленим, хоча його файлів уже немає.** Для застосунків без одного файлу запуску (наприклад, системних модулів) App Store покладається на власний запис про встановлення. Виберіть [[Remove]] (це спрацює, навіть якщо файлів уже немає), а потім знову [[Install]].

Новішу версію програми, яку знайдено на карті пам'яті без даних магазину (з будь-якого джерела: стандартного магазину, ваших власних джерел, Портів), пропонується як оновлення: з іконкою оновлення, угорі списку.

У [[Options]] App Store доступний пункт [[Update all apps]]: він встановлює всі доступні оновлення з усіх джерел (стандартного магазину, ваших власних джерел, Портів) за один раз. Застосунок, який не вдалося оновити, не зупиняє решту, а в кінці показано, скільки оновлено й скільки з помилкою. Занадто довгий заголовок панелі прокручується, а не обрізається.
