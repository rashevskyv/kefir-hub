# Kefir Hub на Nintendo Switch 2

Що Kefir Hub робить на Switch 2, чим він відрізняється від версії для Switch 1 і чого там немає.

<!-- shot: switch-2-tools | Switch 2, Tools tab: File Browser, Games, Saves, Updater, App Store, Settings, Console Transfer -->

## Чим відрізняється
<!-- draft
- для Switch 2, на якій працює kaiHEN — кастомна прошивка для Switch 2 (Nintendo Switch 2, світч 2). Atmosphère, hekate, пейлоадів і emuMMC (емунанда) там немає
- найбільша відмінність: ігри встановити не можна (NSP, NSZ, XCI, XCZ не встановлюються з жодного джерела). Оновлення ігор встановити можна, див. «Встановити оновлення гри»
- натомість є три способи: запускати ігри з файлів через завантажувач ігор, робити дамп встановлених ігор, встановлювати оновлення ігор
- на вкладці [[Tools]] є плитки: [[File Browser]], [[Games]], [[Saves]], [[Updater]], [[App Store]], [[Settings]], [[Console Transfer]]
- у шапці замість версії Atmosphère (AMS) показано kaiHEN і дату його збірки
- таблиця папок: моди = `/kaihen/contents/<Title ID>` (на Switch 1: `/atmosphere/contents/<Title ID>`); ігри з файлів = `/Games`; дампи = `/dumps`; збережені оновлення = `/config/kefir/update_backup`; налаштування й журнал Kefir Hub = `/config/kefir` (як на Switch 1)
- решта сторінок цієї документації написана переважно для Switch 1; однаково працюють: файли, збереження, теми самого Kefir Hub ([[Settings]] → [[Appearance]] → [[Theme]]), програвач відео й музики, MTP, FTP і вебсервер для файлів
-->

## Чого немає
<!-- draft
- встановлення ігор: з карти пам'яті, з USB-диска, з ПК, з мережі, з вебсторінки, через FTP, з магазину та з картриджа; тому в [[Settings]] немає розділу [[Install]]
- мережевого магазину (Ownfoil), меню DBI і меню [[Software]], [[Cheats]] (читів), [[Emulators]] (емуляторів), тем головного меню (Themezer), системних інструментів разом із меню [[Users]], [[Kefir Settings]]
- вкладок Kefir і прошивки в [[Updater]]: оновлення Kefir і прошивки є лише для Switch 1
- форвардерів: пункту [[Install Forwarder]] немає, бо форвардер — це встановлений тайтл
- запуску пейлоадів, TegraExplorer, NXMP, OpenPak
- дій з грою, яким потрібні ключі Switch 1: редагування даних гри, [[Create repack]], [[Compress game]], [[Force language]], [[Restrictions]], [[Pack into romfs.bin]], надсилання гри на іншу консоль
- тікетів: екран [[Game Details]] замість них показує обсяг пам'яті, потрібний грі
- чити й патчі з пакета мода пропускаються; моди працюють
- 32-бітний homebrew не запускається: [[Switch 2 cannot run 32-bit homebrew.]]
-->

## Встановити Kefir Hub {#install-kefir-hub}
<!-- draft
- що потрібно: Switch 2, на якій уже працює kaiHEN. Kefir Hub не зламує консоль і не запускає kaiHEN уперше
1. відкрийте останній реліз: https://github.com/rashevskyv/kefir-hub/releases/latest
2. завантажте `hub-switch2.nro`. Не беріть `kefir-hub.nro`: цей файл для Switch 1
3. скопіюйте його на карту пам'яті як `/switch/kefir-hub/kefir-hub.nro`
4. запустіть Kefir Hub з Homebrew Menu
- далі Kefir Hub оновлюється сам у фоні, як на Switch 1 ([[Settings]] → [[General]] → [[Auto-update]]); він бере лише `hub-switch2.nro`, тому реліз без цього файлу на Switch 2 не пропонується
-->

## Оновити kaiHEN і програми {#update-kaihen}
**Де:** [[Tools]] → [[Updater]]

<!-- shot: switch-2-updater | Switch 2 Updater, kaiHEN tab with the four builds, one marked On the card -->

<!-- draft
- дві вкладки: kaiHEN і [[Apps]]; перемикання — **L** / **R** або дотик
- вкладка kaiHEN, чотири збірки: ouncebrew/kaihen (офіційна); SeanHeuc/kaihen (виправлення запуску ігор Switch 1 і Switch 2 Edition з **R**, журнал на карті за бажанням); Olmectron/nx2-flow (kaiHEN від SeanHeuc з форком nx2-flow: плавні відео, швидкий запуск і великі ігри для NX2 Flow); Ben216k/kaihen (моди для системних програм і аплетів, примусове закриття **L** + **R** + **ZL** + **ZR** + **+**, перезавантаження kaiHEN без перезапуску консолі)
- біля збірки, яка є на карті, стоїть [[On the card:]] і її версія
- встановити або змінити збірку: наведіть курсор, натисніть **A**, підтвердьте. Hub завантажує найновіший реліз цієї збірки й кладе його на карту пам'яті
- після цього Hub пропонує перезавантажити kaiHEN: [[Reload]] або [[Later]]. Після перезавантаження Hub закривається в головне меню консолі; відкрийте його знову. Якщо цей kaiHEN не вміє перезавантажуватися, Hub просить перезапустити консоль
- збірка nx2-flow завжди потребує перезапуску консолі
- збірка nx2-flow встановлює лише kaiHEN з форком; сама програма NX2 Flow — окремо
- **+**: [[Reload kaiHEN]] (лише коли kaiHEN може перезавантажитися; наприклад, після копіювання kaiHEN з ПК), [[Add fork link]] (репозиторій GitHub, у релізах якого є zip з kaiHEN), [[Remove fork link]]
- під час запуску Hub пропонує нову версію тієї збірки, яка є на карті; версію можна пропустити: [[Skip this update]]
- важливо: [[If your exploit tool copies kaiHEN to the card by itself, update the tool instead.]] Інакше інструмент поверне свою стару версію kaiHEN
- вкладка [[Apps]]: оновлює програми лише з каталогів для Switch 2; **A** оновлює одну програму, **Y** — [[Update all]], **X** — [[Refresh]]; [[Add folder sync]] підтримує актуальною папку з GitHub на карті. Докладніше: сторінка updater.md
- нові програми: [[Tools]] → [[App Store]]; там homebrew для Switch 2 з brewstore, IZ2S Cheese та Emu Radar Store
-->

## Встановити оновлення гри {#install-a-game-update}
<!-- draft
- лише оновлення (патч), лише файл `.nsp`; не основна гра й не DLC. Для решти пакетів Hub пише [[Games cannot be installed on Switch 2.]]
- оновлення перевіряє та встановлює сама консоль, тому ключі не потрібні; змінене або перепаковане оновлення вона відхиляє. Файл `.nsz` спершу треба розпакувати
- що потрібно: гра вже є на консолі, і консоль підключена до мережі (вона бере файл зі своєї мережевої адреси)
- це експериментальна функція; швидкість може бути низькою: деякі консолі обмежують її до 40 KiB/s
- чотири способи:
  - з карти пам'яті: [[File Browser]], курсор на `.nsp`, **A** → [[Install]] (не з мережевої папки: спершу скопіюйте файл на карту)
  - з ПК через MTP: скопіюйте `.nsp` на диск microSD; Hub спитає [[Install the game update copied over MTP?]]
  - з ПК через USB: [[PC Install (USB)]] з DBI Backend, див. install/usb.md
  - з іншої консолі, також зі Switch 1: [[Tools]] → [[Console Transfer]] → [[Receive game update]] тут і [[Send game update]] там, див. console-transfer.md#send-a-game-update
- якщо з ПК виходить повільно або з помилкою: встановіть оновлення на Switch 1 і надішліть його звідти
- гра, яка має окрему версію для Switch 2, може не запуститися з оновленням від консолі іншого типу: помилка 2211-0520
-->

## Повернути старішу версію гри {#remove-a-game-update}
<!-- draft
1. [[Tools]] → [[Games]], відкрийте гру кнопкою **A**, вкладка [[Content]], курсор на оновленні
2. **A** → [[Back up and delete update]]: Hub копіює оновлення в `/config/kefir/update_backup/` на карті пам'яті, видаляє його й скидає потрібну версію; гра запускається у старішій версії
- для гри, всередині якої запущено Kefir Hub, це заборонено
- збереження з новішої версії може не завантажитися у старішій: спершу зробіть резервну копію збереження
- повернути оновлення: опції гри → [[Tools]] → [[Restore update]] (по одному рядку на кожну збережену версію). Гра має бути встановлена й без оновлення. Збережена копія лишається на карті
- гра вимагає оновлення, якого немає: опції гри → [[Tools]] → [[Reset required version]]; оновлення це не видаляє
-->

## Зробити дамп гри {#dump-a-game}
<!-- draft
- [[Tools]] → [[Games]], курсор на грі, **+** → [[Dump]]; Hub питає [[Dump format]]
- [[Extracted]]: файли ExeFS і RomFS у папках `/dumps/<гра>/<частина>/exefs` і `/romfs`; для створення модів і перекладів. Файли, чиї назви карта пам'яті не приймає, пропускаються, і Hub про це каже
- [[NUP]]: уся гра (основа, оновлення, DLC) одним файлом `/dumps/<гра>.nup`; його може запустити завантажувач ігор, див. «Запускати ігри з файлів»
- дамп іде лише на карту пам'яті; спершу перевірте вільне місце
- потрібен kaiHEN: без нього Hub пише [[Dump needs kaiHEN (fsp-ldr is not available).]]
- система дає файли цифрової гри лише з ліцензією цієї гри. Якщо вона відмовляє, запустіть Kefir Hub із цієї гри (тримайте **R**, коли запускаєте гру) і повторіть дамп
- файли NUP через MTP: диск ігор на ПК показує один `.nup` на кожну підготовлену гру (гра на картриджі; гра, з якої запущено Kefir Hub; гра, яку ви вже зберегли як [[NUP]]); хід підготовки показує значок [[Preparing games for MTP (NUP)]]. Докладніше: sharing.md
-->

## Запускати ігри з файлів {#games-from-files}
**Де:** [[Tools]] → [[Games]] → **R** ([[Games from files]])

<!-- shot: switch-2-games-from-files | Switch 2, Games from files: list with NUP games and a Switch 1 dump, memory pills Fits and Too big -->

<!-- draft
- Kefir Hub показує файли ігор на карті пам'яті й запускає їх через завантажувач ігор; гру виконує завантажувач, Kefir Hub нічого не встановлює
- файли: `.nup` (гра для Switch 2, цілий файл або частинами) і `.nsp`, `.nsz`, `.xci` (гра для Switch 1, цілий файл або частинами `.001`)
- кладіть їх у `/Games`. Hub шукає також у `/dumps`, `/nx2`, `/nx2-relink`, `/nx2-flow/games`, `/nx2-brerun/games`, `/switch/nx2-brerun`, `/switch/nx2-relink`, `/iz2s/modules/nx2-brerun`
- донор — це встановлена гра, з якої запущено Kefir Hub: гра з файлу використовує її пам'ять. [[Fits]] = грі вистачає пам'яті донора, [[Too big]] = не вистачає; тоді запустіть Kefir Hub із більшої гри
- запуск: **A** на грі, далі завантажувач. У списку лише ті завантажувачі, які є на карті:
  - NX2 Flow (`/switch/nx2-flow/nx2-flow.nro`): [[NX2 Flow: start this game]] або [[Open NX2 Flow]]. Для `.nsp` / `.xci` зі Switch 1 йому потрібні ще `/switch/prod.keys` і `/nx2-flow/compat/` (цю папку NX2 Flow створює сам, коли ви відкриваєте його вперше); `.nsz` він не приймає
  - N Launcher (`/switch/n-launcher.nro` або `/switch/n-launcher/n-launcher.nro`): [[N Launcher: start this game]] або [[Open N Launcher]]; лише `.nup`
  - NX2 BreRun (`/switch/nx2-brerun/nx2-brerun.nro`): [[NX2 BreRun]] для `.nup`, [[NX2 BreRun: game library]] для файлу Switch 1 (далі виберіть гру в BreRun). Якщо його немає на карті: [[NX2 BreRun (download)]]
- [[Details]]: картка гри зі вмістом, модами та збереженнями
- **+**: сортування, вигляд, пошук, [[Open in file browser]], [[Delete]] (видаляє файл і всі частини розділеного)
- докладніше про список: games.md
-->

## Моди {#mods}
<!-- draft
- kaiHEN читає моди встановленої гри (також переклади) з `/kaihen/contents/<Title ID>`; усередині папки з ID лежать `romfs` і `exefs`
- керування модами: картка гри, вкладка [[Mods]]; кнопки ті самі, що на Switch 1, див. games.md
- вкладка показує також моди завантажувачів (NX2 Flow, N Launcher, BreRun); у правій колонці написано, хто читає мод. NX2 Flow і N Launcher беруть один набір модів за раз: увімкнення одного вимикає інші
- [[Install as mod]] на пакеті або папці мода: якщо на карті є завантажувач, Hub питає [[Where to install the mod?]]: [[kaiHEN: installed game]] або завантажувач. Завантажувач отримує лише файли RomFS
- чити й патчі з пакета пропускаються
- моди, скопійовані з ПК у папку модів гри (MTP, диск Games), потрапляють у `/kaihen/contents/<Title ID>`
- архів мода, надісланий на консоль, може писати лише в `/switch`, `/kaihen/contents` і `/kaihen/exefs_patches`. Архів для Switch 1 з `atmosphere/...` усередині не записується, а Hub каже, скільки файлів пропущено
- [[A game loader is using this game's mods folder. Open the loader so it puts the files back.]]: завантажувач поклав туди файли іншої гри; Hub нічого не змінює в цій папці, доки завантажувач їх не забере
-->

## Збереження
<!-- draft
- резервне копіювання й відновлення працюють як на Switch 1, див. saves.md; створення збереження й збільшення його розміру теж працюють
- [[Auto backup of changed saves]] на Switch 2 типово вимкнено
- гра, запущена з файлу: її збереження тримає завантажувач у власній папці; вони є в картці гри, вкладка [[Saves]]
-->

## Підключити до ПК {#connect-to-a-pc}
<!-- draft
- MTP, FTP і вебсервер працюють для файлів, див. sharing.md; ПК показує консоль як «Nintendo Switch 2»
- ігри, скопійовані через MTP, FTP або вебсторінку, не встановлюються; Hub пропонує встановити лише оновлення гри `.nsp`, скопійоване через MTP
- MTP не працює з деякими кабелями або портами: [[Settings]] → [[Network]] → [[USB 3.0]] → вимкнути й перезапустити консоль. Порт працюватиме як USB 2.0. Це власне налаштування консолі, типово ввімкнене
-->

## Проблеми {#problems}
<!-- draft
- «[[Games cannot be installed on Switch 2.]]»: це основна гра або DLC. Скористайтеся розділом «Запускати ігри з файлів» або купіть гру
- оновлення гри не встановлюється: перевірте, що гра є на консолі, консоль підключена до мережі, а файл — незмінений `.nsp`; перезапустіть консоль і спробуйте ще раз
- Kefir Hub не оновлюється або скопійовано не той файл: файл для Switch 2 — `hub-switch2.nro`
- мод не працює: перевірте папку `/kaihen/contents/<Title ID>` (не `/atmosphere/contents`) і те, що kaiHEN запущено
- після кожного запуску повертається стара версія kaiHEN: інструмент з експлойтом копіює на карту свій kaiHEN; оновіть цей інструмент
- [[kaiHEN did not reload. Restart the console to use the new version.]]: перезапустіть консоль і знову запустіть kaiHEN
- щоб повідомити про помилку, надішліть `/config/kefir/log.txt` і `/config/kefir/errors.txt`, див. troubleshooting.md
-->
