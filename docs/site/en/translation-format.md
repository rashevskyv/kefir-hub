# Translations and packages: file formats

This page is for people who make translations and NSP/NSZ packages. It lists the files that Kefir Hub reads besides the game.

## Two kinds of package

| | Translation inside the game | Translation as a mod |
|---|---|---|
| Game files | changed | unchanged |
| Extra files in the package | `kefir_lang.json` (only if the game must start in a certain language) | `kefir_pack.json` and `kefir_mod_uk.zip` |
| Kefir Hub | installs the game and sets the game language | installs the game, then asks about the mod |
| Turn off or update the translation | install the game again | the game's [[Mods]] tab or a newer package |

The package stays an `.nsp` or `.nsz` file. The extra files lie at the top level of the package: a package has no folders. XCI is not supported.

```
Game [Bundle-Mod].nsz
├── kefir_pack.json       the manifest
├── *.cnmt.nca, *.ncz …   game, update, DLC: unchanged
├── *.tik, *.cert         unchanged
└── kefir_mod_uk.zip      the translation
```

Other programs: `nsz` keeps both files (checked on a PC). DBI and Fire are expected to skip them and install a clean game; this is not tested on a console yet. Other installers were not checked.

## The mod archive

The same layout works for the zip inside a package and for a zip that the user installs from the file browser.

```
atmosphere/contents/<TITLE_ID>/translation.json     the description of the translation
atmosphere/contents/<TITLE_ID>/romfs/…              the game files that the translation replaces
atmosphere/contents/<TITLE_ID>/exefs/…              program patches, if any
atmosphere/exefs_patches/<name>/<BUILD_ID>.ips      IPS patches, if any
```

`<TITLE_ID>` is the id of the game: 16 hexadecimal characters. On Switch 2 Kefir Hub puts the files where kaiHEN reads them.

## translation.json

Put this file into every translation. Without it the [[Mods]] tab shows only the folder name.

| You want | Fill in |
|---|---|
| A title in the [[Mods]] tab | `translation.name`, `translation.lang` |
| Also the version, the game language and a version warning | `translation.version`, `translation.game_language`, `update.game_version` |
| Also updates from Kefir Hub | `update.translation_id`, `update.index_url`, `update.content_sha256` |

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

| Field | Longest | What Kefir Hub does with it |
|---|---|---|
| `translation.name` | 64 bytes | the title of the mod |
| `translation.version` | 16 bytes | shown after the title; change it with every release |
| `translation.lang` | 16 bytes | marks the mod as a translation; a game keeps one translation on |
| `translation.game_language` | 8 bytes | the [game language](#game-language-codes) that the translation replaces; Kefir Hub sets it when it installs or switches on the translation (Switch 1 only) |
| `update.game_version` | 32 bytes | compared with the installed game; another version gives a warning; `*` or empty: no check |
| `update.translation_id` | 64 bytes | says that two mods are the same translation, whatever their folders are called |
| `update.index_url` | 256 bytes, `https` only | the catalog that [[Check for a new version]] reads |
| `update.content_sha256` | 64 characters | compared with the catalog as text; a different value there means a new version |
| `format`, `title_id`, `update.type` | | part of the format; not checked now |

Reserved for later, not read now: `extra_title_ids`, `compatible_versions`, `update.fallback`.

## kefir_pack.json

The manifest of a package with a mod.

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

| Field | Required | Meaning |
|---|---|---|
| `format` | yes | `1` |
| `title_id` | yes | the id of the base game |
| `min_hub` | no | shown when the package holds data that this Kefir Hub does not know |
| `items[].type`, `items[].v` | yes | `mod` and `1` |
| `items[].file` | yes | the archive in the package: starts with `kefir_mod`, ends with `.zip`, up to 64 characters |
| `items[].name` | no | up to 64 bytes; `Mod` if empty |
| `items[].lang` | no | up to 16 bytes; marks the mod as a translation |
| `items[].version`, `items[].game_version` | no | up to 16 bytes each |
| `items[].game_language` | no | one of the [game language codes](#game-language-codes) |

The manifest is up to 64 KiB. The mod archive is up to 4 GiB. The memory card needs twice the size of the archive free. Otherwise only the game installs, and Kefir Hub says that it could not copy the mod.

After the installation Kefir Hub installs the mod and turns it on without a question. It asks [[The mod from this package may conflict. Turn it on?]] only when `game_version` differs from the installed game or another mod of the game is on. The file browser also has [[Install the mod from this package]].

Put `translation.json` into the archive too. Without it Kefir Hub keeps only `name`, `lang`, `version` and `game_language` from the manifest: no version warning later and no update check.

## kefir_lang.json

For a translation inside the game. Kefir Hub reads these three fields and no others.

```json
{"format": 1, "title_id": "0100AC300919A000", "language": "en-US"}
```

Do not add this file to a package with a mod: the game language would change even when the user skips the mod.

## Game language codes {#game-language-codes}

`en-US`, `en-GB`, `ja`, `fr`, `de`, `es-419`, `es`, `it`, `nl`, `fr-CA`, `pt`, `ru`, `ko`, `zh-Hant`, `zh-Hans`, `pt-BR`

## Your own catalog

[[Game translations]] (only with the Ukrainian interface) reads two catalogs: EmuRadar and SWUK. [[Check for a new version]] also reads the `index_url` of the installed translation, so you can host your own index.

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

- A build is used only with an `https` address, a `size` above zero and a 64-character `archive_sha256`.
- `translation_type`: `manual`, `ai` or `manual_ai`. `status`: `wip`, `beta` or `done`.
- `same_as` lists the ids of the same translation in the other catalogs.
- When Kefir Hub installs from a catalog, it writes `translation.json` itself, from the catalog record.

## Common mistakes

- **A title does not show.** The field is longer than its limit. Kefir Hub drops the whole field. 64 bytes are about 32 Cyrillic letters.
- **Cyrillic text is lost.** The file has `\u` escapes. Write plain UTF-8 (in Python: `ensure_ascii=False`). In `kefir_pack.json` a text with any backslash is dropped.
- **Nothing is read from translation.json.** The file is over 4 KiB or is not valid JSON.
- **No update check.** `translation_id` or `index_url` is missing.

## What is not supported yet

- A translation from a catalog is always treated as Ukrainian. Mods and packages work with any `lang`.
- Kefir Hub reads no data for translations of games of other consoles.
