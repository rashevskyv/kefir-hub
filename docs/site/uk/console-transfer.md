# [[Console Transfer]]

Перенесення профілів, наіграних годин, резервних копій збережень, знімків екрана, homebrew та інших файлів з однієї
консолі на іншу через домашню мережу. Консоль-відправник відкриває доступ до файлів, а консоль-отримувач (або
браузер на ПК чи телефоні) їх завантажує.

**Де:** на консолі-відправнику [[Tools]] → [[Console Transfer]].
Для профілів і годин консоль-отримувач використовує [[Tools]] → [[Tools]] → [[Users]].

<!-- shot: console-transfer-menu | Console Transfer screen: Send installed games and Receive games on top, then the seven share items -->

## Що можна перенести {#what-you-can-move}
| Що | Консоль-відправник | Консоль-отримувач |
|---|---|---|
| Встановлені ігри (основна гра, оновлення, DLC) | [[Send installed games]] | [[Receive games]], див. [Перенести встановлені ігри](#move-installed-games) |
| Оновлення гри, також зі Switch 1 на Switch 2 | [[Send game update]] | [[Receive game update]], див. [Надіслати оновлення гри](#send-a-game-update) |
| Файли й папки | [[Files]] → **+** → [[Send to another console]] або [[Send a folder]] | [[Receive files]], див. [Перенести файли й папки](#move-files-and-folders) |
| Усі профілі та їхні години | [[Share Profiles & Play Hours]] | [[Users]] → [[Restore from another console]] або [[Receive from another console]] |
| Резервні копії збережень | [[Share Save Backups]] | Завантажте файли, потім відновіть їх у [[Saves]] |
| Знімки екрана й відео | [[Share Screenshots & Videos]] | Завантажте в браузері |
| Homebrew-програми (`/switch`) | [[Share switch Folder]] | Завантажте в браузері |
| Уся карта пам'яті | [[Share Entire microSD]] | Завантажте в браузері |

<!-- draft v0.14.899
- Nintendo Switch 1 has no separate [[Saves]] and [[Games]] tiles now: both are [[Games and Saves]]. Where this page says [[Saves]] or [[Games]], open [[Games and Saves]]. Back up with **+** → [[Saves]] on [[Installed Games]]; restore on the [[Backups]] tab
-->

Що **не** переноситься:

- Ігрові збереження. Копіювати їх разом із профілями було б надто довго. Зробіть їхні копії в [[Saves]] і
  перенесіть копії через [[Share Save Backups]], див. [Перенести копії збережень](#move-save-backups).
- [[Share User Backups]] відкриває доступ до копій профілів у `/config/kefir/account_backups/`. Відновити їх на
  консолі-отримувачі поки що не можна.

## Перед початком {#before-you-start}
- Обидві консолі в одній локальній мережі (та сама Wi-Fi, не гостьова мережа).
- На обох консолях Kefir з Kefir Hub.
- Для відновлення профілів і годин також потрібні hekate і TegraExplorer. Kefir Hub сам копіює свій
  `TegraExplorer.bin` у `/bootloader/payloads/`, коли це потрібно.
- Перед відновленням профілів зробіть резервну копію SYSTEM у hekate на консолі-отримувачі.

## Відкрийте доступ на консолі-відправнику {#start-sharing-on-the-sending-console}
1. Відкрийте [[Tools]] → [[Console Transfer]].
2. Виберіть, що передати, і натисніть **A**. Якщо консоль не в мережі, Kefir Hub спершу запропонує підключитися.
3. Відкриється екран сервера з адресою (наприклад, `http://192.168.1.20`) і QR-кодом.
   Запишіть IP-адресу: її треба ввести на консолі-отримувачі.
4. Не закривайте цей екран, доки отримувач не закінчить. Натисніть **B**, щоб припинити доступ.

Якщо папки, яку треба передати, не існує (наприклад, ще немає копій збережень), Kefir Hub покаже
«Failed to start folder server». Якщо сервер уже працює, Kefir Hub перемкне його на нові папки й коротко покаже адресу.

Сервер зупиняється сам, коли консоль втрачає мережу або змінюється її IP-адреса.

<!-- shot: console-transfer-server-screen | Server screen titled Console Transfer: address, QR code, "Press B to Stop Server" -->

## Надіслати оновлення гри {#send-a-game-update}

Це системна передача «зрівняти версію з гравцями поруч», якою керує Hub. Консоль-отримувач сама завантажує, перевіряє і встановлює оновлення: без ключів і sigpatches. Змінене або перепаковане оновлення вона відхилить. На консолі-отримувачі має бути гра; передається лише оновлення, без основної гри та DLC.

Підтримуються напрямки: Switch 1 → Switch 1, Switch 1 → Switch 2, Switch 2 → Switch 2. Оновлення гри для Switch 2 іде лише на Switch 2. Якщо гра має окрему версію для Switch 2, а консолі різні, у вікні з'явиться попередження: гра може не запуститися (2211-0520). Обидві консолі мають бути не в режимі сну та в одній мережі Wi-Fi. Якщо помилка повторюється, перезапустіть обидві консолі, оскільки система має одне місце для передачі.

1. На консолі-відправнику відкрийте [[Tools]] → [[Console Transfer]] → [[Send game update]] і виберіть гру. Екран показує IP-адресу й чекає, потім показує адресу іншої консолі. Після відмови вона чекає далі, **B** завершує.
2. На консолі-отримувачі відкрийте [[Tools]] → [[Console Transfer]] → [[Receive game update]] і введіть цю адресу. Вікно показує гру, версію та встановлену версію. Натисніть [[Install]].

Щоб надіслати файл оновлення напряму, відкрийте [[Files]], натисніть **+** на одному `.nsp` та виберіть [[Send update to another console]]. Формат NSZ треба спершу розпакувати. Title ID і версію Hub бере з `.cnmt.xml` усередині або з назви файлу `Game [0100000000000800][v65536].nsp`.

Для передачі з ПК на Switch 2 через Switch 1 встановіть оновлення на Switch 1 через MTP або DBI Backend, потім скористайтеся [[Send game update]].

Експериментальний спосіб передати файл з ПК на Switch 2 напряму: скопіюйте NSP оновлення через MTP на microSD, і Hub спитає [[Install the game update copied over MTP?]]. Також можна використати [[PC Install (USB)]] з DBI Backend або натиснути **A** на `.nsp` у [[Files]] і вибрати [[Install as a game update]]. Для цього потрібна мережа, бо консоль бере файл зі своєї адреси. Швидкість може бути низькою (деякі консолі обмежують її до 40 KiB/s); у такому разі передавайте через Switch 1.

Метод передачі — ShareBridge, автор Cristonimus (MIT). На консолях ще не перевірено.

## Перенести профілі та години {#move-profiles-and-play-hours}
Копіюються всі профілі консолі-відправника з тими самими ID користувачів і, за бажанням, наіграні години.
Ігрові збереження не копіюються: перенесіть їх окремо, див. [Перенести копії збережень](#move-save-backups).
Оскільки ID лишаються ті самі, копії збережень зі старої консолі відновлюються до тих самих профілів на новій.

!!! warning
    Консоль-отримувач втрачає всі свої профілі: їх замінюють профілі з консолі-відправника.
    Якщо відновлювати години, її журнал гри теж замінюється. Спершу зробіть резервну копію SYSTEM у hekate.
    <!-- TODO(verify): what happens to game saves of profiles that existed only on the receiving console? If they become unreachable, tell the reader to back them up first. -->

На консолі-відправнику:

1. Відкрийте [[Users]], натисніть **A**, виберіть [[Backup profiles & play hours]], підтвердьте кнопкою [[Backup]].
   Якщо консоль перезапуститься в TegraExplorer, дочекайтеся завершення, потім запустіть Kefir і знову відкрийте
   Kefir Hub. Див. [Резервна копія](users.md#back-up).
2. Відкрийте [[Tools]] → [[Console Transfer]] → [[Share Profiles & Play Hours]].
   Можна також скористатися пунктом [[Send to another console]] у [[Manage Backups]].

На консолі-отримувачі:

3. Відкрийте [[Users]], натисніть **A**, виберіть [[Restore from another console]].
   Щоб лише завантажити копію й відновити пізніше, виберіть натомість [[Receive from another console]].
4. Введіть IP-адресу консолі-відправника. На клавіатурі вже буде перша частина адреси вашої мережі.
   Можна дописати порт (`192.168.1.20:8080`); без нього Kefir Hub сам перебере звичні порти.
5. Kefir Hub перевірить з'єднання й покаже список копій на консолі-відправнику. Виберіть потрібну.
   Якщо у [[Receive from another console]] копій кілька, перший рядок завантажує їх усі.
6. Копія зберігається в `/config/kefir/nand_transfer/`. Після [[Restore from another console]] Kefir Hub запитає,
   що відновити: [[Profiles only]] чи [[Profiles + play hours]].
7. Натисніть [[Launch TegraExplorer]]. Консоль перезапуститься в TegraExplorer, запише копію й повернеться в hekate.
   Не чіпайте консоль, поки триває запис.
8. Запустіть Kefir і відкрийте Kefir Hub. Він покаже, чи завершилося відновлення.

<!-- shot: console-transfer-ip-entry | Keyboard "Enter sending console IP address" with the network prefix filled in -->
<!-- shot: console-transfer-remote-list | List of backups on the sending console, first line receives all -->
<!-- shot: console-transfer-te-confirm | "Ready to restore profiles & play hours through TegraExplorer" dialog with Launch TegraExplorer -->

!!! tip
    Без мережі: скопіюйте файл `.kefir-nand.zip` з `/config/kefir/nand_transfer/` на карті пам'яті консолі-відправника
    в ту саму папку на карті отримувача, а потім скористайтеся [[Restore profiles & play hours]] в [[Users]].

## Перенести встановлені ігри

<!-- draft v0.14.925
- Заархівованої гри немає у списку ігор для надсилання, на вебсторінці та на MTP-диску: консоль має лише її значок і запис, а не вміст
-->
<!-- draft v0.14.915
- [[Send installed games]] відкриває сітку ігор з іконками й значками, а не бічну панель. Кроку [[Choose games]] і пунктів [[Send over Wi-Fi]] / [[Send by USB cable]] більше немає
- **X** позначає гру: вона йде повністю (основа, оновлення, всі DLC, її моди). **Y** інвертує позначки. **B** знімає їх
- **A** відкриває частини однієї гри: основа, оновлення, кожне DLC, кожен layered-мод; позначайте будь-які. Частково вибрана гра показує «3/6» на плитці
- **+** ([[Send]]) питає [[Wi-Fi (same network)]] або [[USB cable: without mods]]
- Моди йдуть лише через Wi-Fi, в обидва боки між Switch 1 і Switch 2. Вимкнений мод лишається вимкненим. На Switch 2 мод іде в кожен встановлений завантажувач або в папку contents kaiHEN
-->

<!-- shot: console-transfer-send-games | Send installed games sidebar: Choose games "0 / 6", Start sharing -->
<!-- shot: console-transfer-receive-games | Receive games sidebar on the other console: Choose games with all ticked, Install -->

Ви можете надсилати встановлені ігри з однієї консолі на іншу через Wi-Fi або за допомогою кабелю USB-C. Кожна гра передається разом зі своїми оновленнями та DLC. На карту пам'яті консолі-відправника нічого не записується. Збереження не переносяться разом з іграми.

!!! note
    На sysMMC консоль-отримувач спочатку показує попередження про бан. Див. [Попередження про бан на sysMMC](install/index.md#ban-warning). Ці кроки для отримувача Switch 1. Для Switch 2 див. [Отримати ігри на Switch 2](#receive-games-on-switch-2).

### Через Wi-Fi

Обидві консолі мають бути в тій самій мережі.

1. На консолі-відправнику відкрийте [[Tools]] → [[Console Transfer]] → [[Send installed games]].
2. Виберіть [[Choose games]] і позначте ігри за допомогою **X**. Закрийте список кнопкою **B**.
3. Виберіть [[Send over Wi-Fi]]. На екрані з'являться адреса консолі та QR-код. Залиште його відкритим.
4. На консолі-отримувачі відкрийте [[Tools]] → [[Console Transfer]] → [[Receive games]] і виберіть [[Wi-Fi (same network)]].
5. Введіть адресу консолі-відправника.
6. Усі ігри позначено. Зніміть позначки з того, що вам не потрібно, у меню [[Choose games]], а потім виберіть [[Install]].
7. Після завершення встановлення натисніть **B** на консолі-відправнику, щоб зупинити процес.

### За допомогою кабелю USB-C

1. З'єднайте дві консолі кабелем USB-C — USB-C.
2. На консолі-отримувачі відкрийте [[Tools]] → [[Console Transfer]] → [[Receive games]] і виберіть [[USB cable]]. Відкриється екран [[PC Install (USB)]], який очікує на список.
3. На консолі-відправнику відкрийте [[Tools]] → [[Console Transfer]] → [[Send installed games]], позначте ігри в розділі [[Choose games]] і виберіть [[Send by USB cable]].
4. Список ігор з'явиться на консолі-отримувачі. Позначте ігри та натисніть **A** ([[Install selected]]).

### Почати зі списку ігор

Виберіть ігри в розділі [[Games]], натисніть **+** і виберіть [[Send to another console]]. Kefir Hub запитає: [[How is the other console connected?]]. Консоль-отримувач працює так само, як описано вище.

## Перенести копії збережень {#move-save-backups}
1. На консолі-відправнику зробіть копії потрібних збережень у [[Saves]]. Див. [Збереження](saves.md).
2. Відкрийте [[Tools]] → [[Console Transfer]] → [[Share Save Backups]]. Kefir Hub відкриє доступ до папок із копіями
   збережень: `/dumps`, папок збережень DBI та додаткових папок копій, які ви додали в [[Saves]].
3. Перенесіть файли на карту пам'яті консолі-отримувача одним зі способів:
    - відкрийте адресу в браузері на ПК чи телефоні, завантажте копії, а потім передайте їх на консоль-отримувач
      (див. [Спільний доступ](sharing.md));
    - на консолі-отримувачі відкрийте [[File Browser]] → [[Sources]] → [[Add network location]], виберіть HTTP та
      адресу консолі-відправника, а потім скопіюйте копії в ту саму папку (наприклад, `/dumps`).
      <!-- TODO(verify): confirm that an HTTP network location pointing at another Kefir Hub opens and copies correctly. -->
4. На консолі-отримувачі відновіть збереження в [[Saves]]. Див. [Збереження](saves.md#restore-a-save).

## Перенести файли й папки {#move-files-and-folders}
Так можна перенести на іншу консоль папку з homebrew, мод, резервну копію збережень чи будь-який файл по Wi-Fi.
Папку спершу пакують в один `.zip` найшвидшим стисканням, а інша консоль розпаковує її туди, куди ви скажете.

1. На консолі-відправнику відкрийте [[Files]] і знайдіть файли чи папки. Виберіть їх або станьте на одну.
   Натисніть **+** → [[Send to another console]]. Hub запакує папки; окремі файли віддає з їхнього місця, без копії. У вікні буде адреса консолі.
   Щоб почати з [[Console Transfer]], оберіть [[Send a folder]]: натисніть **A** на файлі, або зайдіть у папку й виберіть [[Select current folder]].
2. На консолі-отримувачі відкрийте [[Tools]] → [[Console Transfer]] → [[Receive files]] і введіть адресу. Консолі мають бути в одній мережі Wi-Fi.
3. У [[Choose files]] позначте, що брати. Спершу позначено все.
4. У [[Save to]] оберіть [[Same place as on the other console]], щоб кожен елемент повернувся туди, де був, наприклад homebrew у `/switch`.
   Або оберіть [[Choose folder...]], щоб покласти все в одну папку.
5. У [[Folders]] оберіть [[Unpack]], щоб отримати папку як була, або [[Keep packed]], щоб отримати один файл `.zip` на папку.
6. Оберіть [[Receive]]. Hub запитає один раз і почне завантаження. Елементи з такою самою назвою на карті буде замінено.

Консоль-відправник зберігає запаковані папки в `/config/kefir/console_send` до наступної передачі.
[[Receive files]] і [[Receive games]] самі визначають, що пропонує інша консоль: файли чи ігри.

## Отримати ігри на Switch 2 {#receive-games-on-switch-2}
Switch 2 не встановлює ігри Switch 1. Hub завантажує їхні NSP-файли в папку лаунчера.

1. На Switch 1 відкрийте [[Console Transfer]] → [[Send installed games]] → [[Send over Wi-Fi]].
2. На Switch 2 відкрийте [[Receive games]] і введіть адресу.
3. Оберіть [[Receive]]. Якщо гра встановлена на Switch 2 (картридж чи eShop), Hub ставить лише її оновлення.
4. У вікні [[Save to]] оберіть папку. Першою стоїть папка встановленого лаунчера, зазвичай `/Games`. Кожна гра отримує свою папку.

<!-- draft v0.14.923
- Switch 2, отримання ігор: після [[Receive]] Hub питає, куди зберегти: папка лаунчера, свої папки з іграми, [[Choose folder...]]; рядка [[Save to]] у боковій панелі більше немає
-->

<!-- draft v0.14.960
- Switch 2, [[Receive games]]: Hub питає [[Wi-Fi (same network)]] або [[USB cable]]
- Кабель: на Switch 2 [[Receive games]] → [[USB cable]] → папка; на Switch 1 [[Send installed games]] → [[USB cable: without mods]]. Кабель USB-C — USB-C
- Файли лише зберігаються в папку гри, оновлення теж не встановлюються. Моди кабелем не йдуть
- MTP на Switch 2 під час прийому вимикається
-->

## Перенести знімки екрана, homebrew та інші файли {#move-screenshots-homebrew-and-other-files}
1. На консолі-відправнику відкрийте [[Tools]] → [[Console Transfer]] і виберіть [[Share Screenshots & Videos]],
   [[Share switch Folder]] або [[Share Entire microSD]].
2. Відкрийте показану адресу в браузері на ПК чи телефоні й завантажте потрібне. Див. [Спільний доступ](sharing.md).

На emuMMC пункт [[Share Screenshots & Videos]] передає альбом того emuMMC, з якого завантажено консоль.

<!-- draft
- (v0.14.784) відео, відкрите в браузері з консолі, можна одразу перемотати на будь-який момент, навіть до його завантаження; відео йде зі своїм типом (video/mp4), без якого iPhone його не грає
-->

## Скасувати відновлення профілів {#undo-a-profiles-restore}
Перед записом Kefir Hub і TegraExplorer зберігають на карті пам'яті копію профілів і годин консолі-отримувача.
Якщо після відновлення консоль не завантажується:

1. Увійдіть у hekate, відкрийте **Payloads** → **TegraExplorer**.
2. Запустіть скрипт `Undo_restore_if_wont_boot.te`. TegraExplorer керується кнопкою живлення та кнопками гучності.
   Скрипт повертає старі профілі.
3. Якщо копії для скасування немає або консоль усе одно не завантажується, відновіть резервну копію SYSTEM у hekate.

## Проблеми {#problems}
**«Could not connect to the remote console».** Перевірте, що обидві консолі в одній мережі і що на консолі-відправнику
досі відкритий екран сервера. Звірте IP-адресу з тією, що на цьому екрані.

**«No profiles & play hours backups found on the sending console».** Консоль-відправник передає щось інше або ще не має
копії. Зробіть там копію й запустіть [[Share Profiles & Play Hours]].

**«Failed to start folder server».** Папки, які треба передати, ще не існують на консолі-відправнику.

**«Could not start TegraExplorer».** Скопіюйте `TegraExplorer.bin` у `/bootloader/payloads/` і спробуйте знову.

**«TegraExplorer did not finish restoring profiles & play hours».** Відновлення не завершилося. Якщо консоль
завантажується, запустіть відновлення ще раз. Якщо ні — див. [Скасувати відновлення профілів](#undo-a-profiles-restore).

**«TegraExplorer did not finish the dump».** Дамп не завершився. Виберіть [[Retry]], щоб спробувати знову в TegraExplorer,
[[Cancel]], щоб закрити нагадування і зберегти стан на потім, або [[Don't remind again]], щоб скасувати операцію й очистити
тимчасові файли та скрипти.

**Сервер зупиняється під час передачі.** Консоль-відправник втратила мережу або отримала нову IP-адресу.
Підключіться знову, ще раз відкрийте доступ і використайте нову адресу.

<!-- draft v0.14.961
- [[Send files]] і [[Receive files]] тепер питають: [[Wi-Fi (same network)]] чи [[USB cable]].
- Кабелем надсилає Switch 1: після [[Preparing files...]] вибрати [[USB cable]].
- На іншій консолі: [[Receive files]] → [[USB cable]] → підтвердити. Приходить усе, папки розпаковуються, кожен елемент стає туди ж, де лежав у відправника. Вибору елементів чи іншої папки немає (через Wi-Fi є).
- Виправлено: надсилання кабелем (ігри теж) більше не зависає на очікуванні USB, якщо друга консоль перед тим була під'єднана як USB-пристрій.
-->
