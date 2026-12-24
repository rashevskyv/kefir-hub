# [[Themes]]

Завантажуйте системні теми для головного меню, створюйте власну тему з картинки й змінюйте вигляд самого Kefir Hub.

**Де:** [[Tools]] → [[Themes]]

<!-- shot: themes-list | Themes menu: Themezer, Mario BG Dark, Switch 2 Theme by alexwak, one starred favorite -->

У меню [[Themes]] є:

- [[Themezer]] — перегляд і завантаження наборів тем із themezer.net.
- Два готові набори: **Mario BG Dark** і **Switch 2 Theme by alexwak**.
- Ваші улюблені набори з Themezer, якщо ви позначили їх зірочкою.

## Як установлюються системні теми

Kefir Hub завантажує файли тем (`.nxtheme`). Застосовує їх до консолі застосунок NXThemes Installer.

- Якщо NXThemes Installer на карті пам'яті немає, Kefir Hub запитає «[[NXthemes_Installer.nro not found, download now?]]».
  Виберіть [[Download]]; застосунок збережеться в `/switch/Switch_themes_Installer/NXThemesInstaller.nro`.
- Після завантаження теми Kefir Hub запитає «[[Theme downloaded, install now?]]». Виберіть [[Install]], щоб відкрити
  NXThemes Installer із завантаженими файлами, і завершіть установлення там.

## Установіть готовий набір

1. Відкрийте [[Tools]] → [[Themes]].
2. Виберіть **Mario BG Dark** або **Switch 2 Theme by alexwak** і натисніть **A**.
3. Підтвердьте «[[Download theme?]]» кнопкою [[Download]].
4. Набір завантажиться й розпакується в `/themes/` на карті пам'яті.
5. Коли з'явиться запит, виберіть [[Install]] і застосуйте тему в NXThemes Installer.

## Завантажте тему з Themezer

1. Відкрийте [[Tools]] → [[Themes]] → [[Themezer]].
2. Перегляньте набори. На кожній плитці — попередній перегляд, назва й автор.
3. Натисніть **Y** ([[Screenshot]]), щоб переглянути знімки екрана вибраного набору.
4. Натисніть **A** ([[Download]]) і підтвердьте «[[Download theme?]]».
5. Усі теми набору зберігаються в `/themes/sphaira/` на карті пам'яті, у папці з назвою набору та ім'ям автора.
6. Коли з'явиться запит, виберіть [[Install]] і застосуйте тему в NXThemes Installer.

<!-- shot: themes-themezer-grid | Themezer grid with preview tiles, page counter in the subheading -->

| Кнопка | Дія |
|---|---|
| **A** | [[Download]] — завантажити вибраний набір |
| **Y** | [[Screenshot]] |
| **R** / **L** | [[Next Page]] / [[Previous Page]] |
| **ZR** / **ZL** | На 10 сторінок уперед / назад |
| **L3** | [[Star]] / [[Unstar]] — додати набір в улюблені або прибрати з них |
| **+** | [[Options]] |
| **B** | [[Back]] |

### Параметри Themezer

Натисніть **+** ([[Themezer Options]]).

| Параметр | Що робить |
|---|---|
| [[Search]] | Пошук за назвою чи ключовим словом. |
| [[Page]] | Перейти до сторінки за номером. |
| [[Tags]] | Фільтр за тегами, наприклад `anime, dark`. Розділяйте теги пробілами або комами. |
| [[Target]] | Показувати теми лише для одного екрана: [[All]], [[Home Menu]], [[Lock Screen]], [[All Apps]], [[Settings]], [[Player Select]], [[User Page]], [[News]]. |
| [[Sort]] | [[Rising]], [[Trending]], [[Created]], [[Updated]], [[Downloads]] або [[Saves]]. |
| [[Order]] | [[Descending]] або [[Ascending]]. |
| [[Launch NXthemes_Installer.nro]] | Відкрити NXThemes Installer. Видно, лише коли його встановлено. |

### Улюблені

Натисніть **L3** ([[Star]]) на наборі в Themezer. Після цього він з'явиться в меню [[Themes]], і його можна буде завантажити знову без пошуку.
Щоб прибрати його, виберіть набір у меню [[Themes]] і натисніть **L3** ([[Unstar]]).

## Створіть тему з картинки

Створіть тему головного меню з будь-якого зображення на карті пам'яті.

1. Відкрийте [Файловий менеджер](file-browser.md) і виберіть зображення.
2. Натисніть **+** і виберіть [[Advanced]] → [[Create Switch Theme]]. (У переглядачі зображень [[Create Switch Theme]] є прямо в меню **+**.)
3. Скадруйте картинку. Зображення теми має розмір 1280×720.
    - **D-pad** або стік пересуває зображення; утримуйте **ZL** і натискайте вгору/вниз, щоб змінити масштаб.
    - **A** ([[Fit Image]]) повертає початковий вигляд.
    - **ZR** ([[Full Screen]]) показує повноекранний попередній перегляд.
4. Натисніть **L** ([[Target]]), щоб вибрати екран, для якого призначена тема. За замовчуванням — головне меню.
5. Натисніть **X** ([[Theme Name]]) і **Y** ([[Author]]), щоб задати назву й автора.
6. Натисніть **+** ([[Generate Theme]]). Тема збережеться в `/themes/` як `<назва>_<дата>.nxtheme`.
7. Якщо NXThemes Installer установлено, відкриється екран [[Theme Created Successfully!]]:
    - утримуйте **A** 3 секунди, щоб установити тему;
    - утримуйте **Y** 3 секунди, щоб установити її й перезавантажити консоль;
    - натисніть **B**, щоб повернутися до редактора.

<!-- shot: themes-creator | Theme creator: image framed on screen, top line with Theme / Author / Target -->

## Видаліть тему

<!-- draft
- since v0.14.545 the [[Themes]] page has its own row [[Uninstall theme]]: A asks [[Remove the installed theme?]] ([[Back]] / [[Uninstall]]), then [[The theme is removed. Restart the console to apply it.]] ([[Later]] / [[Restart]]); NXThemes Installer is no longer needed for this
- it removes the theme layouts of the HOME menu, the user page and the player select; a system interface translation stays
- with no theme installed it only says [[No theme is installed.]]
- the first sentence of this section ("Kefir Hub has no button to remove...") is out of date: rewrite the section
-->

У Kefir Hub немає кнопки для видалення встановленої системної теми. Скористайтеся для цього NXThemes Installer.
У NXThemes Installer відкрийте в лівій колонці «Uninstall theme»:

- «Remove the current theme» повертає стандартну тему;
- «Uninstall everything» видаляє все встановлене.

Будь-яке встановлення прошивки через [Оновлення](updater.md) автоматично видаляє власні теми, бо теми для
іншої прошивки можуть завадити консолі завантажитися (помилка Atmosphère 2162-0002). Після оновлення встановіть тему знову.

## Змініть вигляд Kefir Hub

Це змінює лише Kefir Hub, а не головне меню консолі.

**Де:** [[Settings]] → [[Appearance]]

| Параметр | Що робить | За замовчуванням |
|---|---|---|
| [[Theme]] | Колірна тема Kefir Hub. Вбудовані: Abyss, Black, Black alt-icons-SP, Default, OLED Black, White. | Default |
| [[Animated waves]] | Анімовані хвилі в нижній панелі. | Увімкнено |
| [[Animated background (Onyx)]] | Рухомі топографічні лінії за меню. Лише з темою «Onyx». | Увімкнено |
| [[Kefir Hub theme options]] | [[Select Theme]] (той самий список, що й [[Theme]]) і [[12 Hour Time]] для годинника (за замовчуванням [[Off]]). | — |

Власні теми Kefir Hub (файли `.ini`) у папці `/config/kefir/themes/` з'являються в тому самому списку.
Див. також [Налаштування](settings.md).

<!-- draft
- нова опція [[Switch 2 cursor]] у [[Settings]] → [[Appearance]], за замовчуванням вимкнена: малює курсор вибору як чотирикольорове кільце, що обертається, з м'яким сяйвом, як на Switch 2; кут кільця збігається із заокругленням кожної картки
- у список [[Theme]] додано вбудовані теми "Switch 2 Dark" і "Switch 2 Light"; вони завжди використовують курсор Switch 2 і палітру системи Switch 2, незалежно від [[Switch 2 cursor]]
- власна тема може вмикати той самий курсор рядком `cursor_style = switch2` у розділі `[theme]`
- з v0.14.746 у списку [[Theme]] є вбудована тема "Onyx": вигляд заміни головного меню Onyx Shell (темно-сірий колір, круглі картки й діалоги, рухоме чотириколірне кільце вибору, як на Switch 2, з v0.14.749); колір акценту береться з `/config/onyxshell/theme.ini`, якщо Onyx Shell є на картці; з v0.14.765 це тема за замовчуванням (консоль, де лишалася "Default", один раз перейде на неї)
- [[Animated background (Onyx)]], за замовчуванням увімкнено, працює лише з цією темою: повільні топографічні лінії за меню замість хвиль; в аплет-режимі й на Switch 2 вони простіші
- власна тема отримує ті самі форми й лінії рядком `cursor_style = onyx` у розділі `[theme]`
- з v0.14.747 усі теми мають анімації: кільце пружинить, натиснутий елемент просідає, списки прокручуються плавно, сторінки, діалоги й бічні панелі виїжджають
-->

## Проблеми

**«Failed to download theme».** Перевірте з'єднання з інтернетом і спробуйте знову.

**Щоразу з'являється «[[NXthemes_Installer.nro not found, download now?]]».** Kefir Hub шукає NXThemes Installer у `/switch/NXThemesInstaller.nro`, `/switch/NXThemesInstaller/NXThemesInstaller.nro` і `/switch/Switch_themes_Installer/NXThemesInstaller.nro`. Дозвольте Kefir Hub завантажити його або перемістіть файл в один із цих шляхів.

**Після оновлення прошивки консоль показує помилку 2162-0002.** Досі встановлено тему чи переклад для старої прошивки. Див. [Оновлення → Проблеми](updater.md#problems).
