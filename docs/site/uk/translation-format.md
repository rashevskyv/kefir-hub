# Переклади й пакети: формати файлів

Сторінка для тих, хто робить переклади й пакети NSP/NSZ. Тут перелічено файли, які Kefir Hub читає крім самої гри.

## Два види пакетів

| | Переклад усередині гри | Переклад як мод |
|---|---|---|
| Файли гри | змінені | без змін |
| Додаткові файли в пакеті | `kefir_lang.json` (лише якщо гра має стартувати певною мовою) | `kefir_pack.json` і `kefir_mod_uk.zip` |
| Kefir Hub | ставить гру й вмикає мову гри | ставить гру, потім питає про мод |
| Вимкнути або оновити переклад | встановити гру ще раз | вкладка [[Mods]] гри або новіший пакет |

Пакет лишається файлом `.nsp` або `.nsz`. Додаткові файли лежать на верхньому рівні пакета: тек у пакеті немає. XCI не підтримується.

```
Game [Bundle-Mod].nsz
├── kefir_pack.json       маніфест
├── *.cnmt.nca, *.ncz …   гра, оновлення, DLC: без змін
├── *.tik, *.cert         без змін
└── kefir_mod_uk.zip      переклад
```

Інші програми: `nsz` зберігає обидва файли (перевірено на ПК). DBI і Fire мають їх пропустити й поставити чисту гру; на консолі це ще не перевірено. Інші встановлювачі не перевірялися.

## Архів мода

Та сама будова для zip усередині пакета і для zip, який користувач встановлює з файлового менеджера.

```
atmosphere/contents/<TITLE_ID>/translation.json     опис перекладу
atmosphere/contents/<TITLE_ID>/romfs/…              файли гри, які замінює переклад
atmosphere/contents/<TITLE_ID>/exefs/…              патчі програми, якщо є
atmosphere/exefs_patches/<назва>/<BUILD_ID>.ips     патчі IPS, якщо є
```

`<TITLE_ID>` — id гри, 16 шістнадцяткових знаків. На Switch 2 Kefir Hub кладе файли туди, де їх читає kaiHEN.

## translation.json

Кладіть цей файл у кожен переклад. Без нього вкладка [[Mods]] показує лише назву теки.

| Що потрібно | Що заповнити |
|---|---|
| Назва у вкладці [[Mods]] | `translation.name`, `translation.lang` |
| Ще версія, мова гри й попередження про версію | `translation.version`, `translation.game_language`, `update.game_version` |
| Ще оновлення з Kefir Hub | `update.translation_id`, `update.index_url`, `update.content_sha256` |

```json
{
  "format": 1,
  "title_id": "01006F8002326000",
  "translation": {
    "name": "Українізація",
    "lang": "uk",
    "game_language": "en-US",
    "version": "1.0.0"
  },
  "update": {
    "type": "catalog_index",
    "index_url": "https://files.swuk.com.ua/catalog/index.json",
    "translation_id": "tr_be48928b",
    "game_version": "3.0.3",
    "content_sha256": "9b74c9897bac770ffc029102a200c5de8d6a55b0c1a2e3f4a5b6c7d8e9f00112"
  }
}
```

| Поле | Найбільше | Що з ним робить Kefir Hub |
|---|---|---|
| `translation.name` | 64 байти | назва мода |
| `translation.version` | 16 байтів | показує після назви; міняйте з кожним випуском |
| `translation.lang` | 16 байтів | позначає мод як переклад; у гри увімкнений один переклад |
| `translation.game_language` | 8 байтів | [мова гри](#game-language-codes), яку замінює переклад; Kefir Hub вмикає її, коли встановлює або вмикає переклад (лише Switch 1) |
| `update.game_version` | 32 байти | порівнює зі встановленою грою; інша версія дає попередження; `*` або порожньо: без перевірки |
| `update.translation_id` | 64 байти | каже, що два моди — той самий переклад, хоч як названі теки |
| `update.index_url` | 256 байтів, лише `https` | каталог, який читає [[Check for a new version]] |
| `update.content_sha256` | 64 знаки | порівнює з каталогом як текст; інше значення там означає нову версію |
| `format`, `title_id`, `update.type` | | частина формату; зараз не перевіряються |

Зарезервовано на потім, зараз не читається: `extra_title_ids`, `compatible_versions`, `update.fallback`.

## kefir_pack.json

Маніфест пакета з модом.

```json
{
  "format": 1,
  "title_id": "0100AC300919A000",
  "min_hub": "0.14.863",
  "items": [
    {
      "type": "mod",
      "v": 1,
      "file": "kefir_mod_uk.zip",
      "name": "Українізація",
      "lang": "uk",
      "version": "2026-10-07",
      "game_version": "1.2.0",
      "game_language": "en-US"
    }
  ]
}
```

| Поле | Обов'язкове | Значення |
|---|---|---|
| `format` | так | `1` |
| `title_id` | так | id основної гри |
| `min_hub` | ні | показується, коли в пакеті є дані, яких цей Kefir Hub не знає |
| `items[].type`, `items[].v` | так | `mod` і `1` |
| `items[].file` | так | архів у пакеті: починається з `kefir_mod`, закінчується на `.zip`, до 64 знаків |
| `items[].name` | ні | до 64 байтів; порожнє — `Mod` |
| `items[].lang` | ні | до 16 байтів; позначає мод як переклад |
| `items[].version`, `items[].game_version` | ні | до 16 байтів кожне |
| `items[].game_language` | ні | один із [кодів мов гри](#game-language-codes) |

Маніфест — до 64 КіБ. Архів мода — до 4 ГіБ. На карті пам'яті має бути вдвічі більше вільного місця, ніж займає архів. Інакше встановиться лише гра, а Kefir Hub скаже, що не зміг скопіювати мод.

Після встановлення Kefir Hub ставить мод і вмикає його без питань. Він питає [[The mod from this package may conflict. Turn it on?]] лише тоді, коли `game_version` відрізняється від встановленої гри або в грі вже увімкнений інший мод. У файловому менеджері є також [[Install the mod from this package]].

Кладіть `translation.json` і в архів. Без нього Kefir Hub бере з маніфесту лише `name`, `lang`, `version` і `game_language`: пізніше не буде ні попередження про версію, ні перевірки оновлень.

## kefir_lang.json

Для перекладу всередині гри. Kefir Hub читає ці три поля й жодних інших.

```json
{"format": 1, "title_id": "0100AC300919A000", "language": "en-US"}
```

Не додавайте цей файл у пакет з модом: мова гри зміниться навіть тоді, коли користувач пропустить мод.

## Коди мов гри {#game-language-codes}

`en-US`, `en-GB`, `ja`, `fr`, `de`, `es-419`, `es`, `it`, `nl`, `fr-CA`, `pt`, `ru`, `ko`, `zh-Hant`, `zh-Hans`, `pt-BR`

## Свій каталог

[[Game translations]] (лише з українським інтерфейсом) читає два каталоги: EmuRadar і SWUK. [[Check for a new version]] читає також `index_url` встановленого перекладу, тому можна тримати власний індекс.

```json
{
  "schema": 1,
  "titles": {
    "01006F8002326000": {
      "cover_url": "https://example.org/cover.jpg",
      "page_url": "https://example.org/game",
      "translations": [
        {
          "translation_id": "my-game-uk",
          "display_name": "Українізація",
          "game_language": "en-US",
          "author": "Name",
          "translation_type": "manual",
          "status": "done",
          "has_voice": false,
          "builds": [
            {
              "game_version": "3.0.3",
              "translation_version": "1.0.0",
              "url": "https://example.org/my-game-uk-1.0.0.zip",
              "archive_sha256": "2c26b46b68ffc68ff99b453c1d30413413422d706483bfa0f98a5e886266e7ae",
              "size": 1048576,
              "updated_at": 1798761600,
              "content_sha256": "9b74c9897bac770ffc029102a200c5de8d6a55b0c1a2e3f4a5b6c7d8e9f00112"
            }
          ]
        }
      ]
    }
  }
}
```

- Збірка береться лише з адресою `https`, `size` більшим за нуль і `archive_sha256` з 64 знаків.
- `translation_type`: `manual`, `ai` або `manual_ai`. `status`: `wip`, `beta` або `done`.
- `same_as` перелічує id того самого перекладу в інших каталогах.
- Коли Kefir Hub встановлює з каталогу, він сам пише `translation.json` із запису каталогу.

## Часті помилки

- **Назва не показується.** Поле довше за межу. Kefir Hub відкидає все поле. 64 байти — це близько 32 кириличних літер.
- **Кирилиця пропадає.** У файлі є послідовності `\u`. Пишіть звичайний UTF-8 (у Python: `ensure_ascii=False`). У `kefir_pack.json` текст зі зворотною скісною рискою відкидається.
- **З translation.json нічого не читається.** Файл більший за 4 КіБ або це не правильний JSON.
- **Немає перевірки оновлень.** Бракує `translation_id` або `index_url`.

## Чого ще немає

- Переклад із каталогу завжди вважається українським. Моди й пакети працюють із будь-яким `lang`.
- Kefir Hub не читає даних для перекладів ігор інших консолей.
