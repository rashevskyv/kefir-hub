# Kefir Hub

Kefir Hub is a homebrew hub for the Nintendo Switch, based on the upstream Sphaira project.
It launches homebrew, installs games, manages saves, cheats, themes and user profiles, and shares files with a PC.
It is the app that comes with Kefir (documentation: [hub.customfw.xyz](https://hub.customfw.xyz/)), but it is **not Kefir-only**.
It also runs on plain Atmosphère with any other custom firmware pack.

The selection outline moves between items in shared lists and grids, including the file browser, and in several custom menu controls.

**Kefir Settings** in the Tools tab show up only when Kefir is installed.
Kefir Hub looks for the version file `/switch/kefir-updater/version`. Without it, the item is hidden.
The **Updater** stays and offers **Install** for the Kefir pack instead of **Update**.

[See the GBATemp thread for more details / discussion](https://gbatemp.net/threads/sphaira-hbmenu-replacement.664523/).

[We have now have a Discord server!](https://discord.gg/8vZBsrprEc) Please use the issues tab to report bugs, as it is much easier for me to track.

## Showcase

|                          |                          |
:-------------------------:|:-------------------------:
![Homebrew](docs/site/en/img/homebrew-grid.png) | ![Games](docs/site/en/img/games-list.png)
![Saves](docs/site/en/img/saves-backup-group.png) | ![Updater](docs/site/en/img/updater-main.png)
![App Store](docs/site/en/img/software-appstore-grid.png) | ![File browser](docs/site/en/img/file-browser-list.png)
![Themes](docs/site/en/img/themes-list.png) | ![Web file manager](docs/site/en/img/sharing-web-files.png)
![User profiles](docs/site/en/img/users-list.png) | ![Kefir Settings](docs/site/en/img/kefir-settings-list.png)

## Languages

Kefir Hub speaks 27 languages. The first start asks for one; change it later in **Settings -> General -> Language**.

Belarusian, Chinese (Simplified), Chinese (Traditional), Dutch, English, English (UK), Estonian, French, French (Canada),
German, Indonesian, Italian, Japanese, Kazakh, Korean, Latvian, Lithuanian, Polish, Portuguese (Brazil), Portuguese (Portugal),
Spanish, Spanish (Latin America), Swedish, Turkish, Ukrainian, Vietnamese.

The documentation is available in English and Ukrainian.

## Bug reports

For any bug reports, please use the issues tab and explain in as much detail as possible!

Please include:

- CFW type (i assume Atmosphere, but someone out there is still using Rajnx);
- CFW version;
- FW version;
- The bug itself and how to reproduce it.

## Install

Copy `kefir-hub.nro` from the
[latest release](https://github.com/rashevskyv/kefir-hub/releases/latest) to `/switch/kefir-hub/kefir-hub.nro` on the microSD card
and launch it from the Homebrew Menu. On a Switch 2 (kaiHEN) take `hub-switch2.nro` from the same release
instead: each console updates only from its own file. On a Switch 2 the **Updater** installs kaiHEN
and its forks, updates apps and keeps GitHub folders on the card in step. Later releases are installed automatically in the background
(**Settings -> About Hub -> Auto-update**, see [Automatic Silent Update](docs/wiki/System-and-Tools.md#8-automatic-silent-update--about)).

## Features

Full guides live in the [Documentation Wiki](docs/wiki/Home.md). One line per feature:

**Installing and transfers** — [Installation & USB](docs/wiki/Installation-and-USB.md), [Network & Web](docs/wiki/Network-and-Web-Services.md)
- PC Install (USB): DBI Backend with live SPHQ queue sync, Awoo/TinFoil and GoldLeaf, one screen for all of them.
- MTP: install by copying to the console, Games drive for NSP dumping, external MTP devices, storage names and visibility.
- Game installer: NSP/NSZ/XCI/XCZ from SD, gamecard, USB, MTP, FTP, Web and Ownfoil; storage priority and reserve threshold.
- File Browser shows the icon of each game file. On a Switch 2, one press starts a game file with [NX2 Flow](docs/site/en/switch-2.md#games-from-files); Kefir Hub downloads and prepares it.
- Install all from folder (packages, ports, mods, game data, saves), review queue controls, R3 minimize badge, Minus screensaver with drifting readout.
- Game translations (Ukrainian interface): install from the SWUK and EmuRadar catalogs or from a package, update, and a warning when the game version differs ([file formats](#translations-and-package-formats)).
- Web File Manager at `http://kefir.local`: SPA, transfer queue, direct install, ZIP download, screenshot gallery.
- Ownfoil client, FTP server, NX-Link, Remote Input from phone or PC, Wi-Fi connection manager.

**Saves and accounts** — [Save Management](docs/wiki/Save-Management.md), [User Profiles](docs/wiki/User-Profiles-and-Account-Link.md), [Console Transfer](docs/wiki/Console-Transfer.md)
- Save Hub: installed, deleted and backup tabs; Kefir Hub, DBI, JKSV and Checkpoint backups, ZIP or folder. A running backup can be minimised (R3).
- Restore for uninstalled games, Restore All, Game Tools save-slot manager, raw NAND save drives, WebDAV sync.
- User profiles: creation, avatars, offline Nintendo Account linking from RomFS donors, Official vs Fake status.
- Console Transfer: profiles, play hours and save packs over Wi-Fi, with automated TegraExplorer dump/restore; installed games with their updates, DLC, mods and saves over Wi-Fi or a USB-C cable; game updates to another console, also from a Switch 1 to a Switch 2.
- OpenPak online play on the emuMMC ([guide](docs/site/en/kefir-settings.md#openpak)): one switch, account sign-in, and **Check OpenPak**, which repairs the files, tests the certificate, server addresses, UDP and NAT, and explains error codes. Splatoon 3, other new games and matches between players need Kefir 946 or newer (not verified on a console yet).

**System** — [Firmware & Downgrades](docs/wiki/Firmware-and-Downgrades.md), [System Utilities](docs/wiki/System-and-Tools.md)
- Firmware install from ZIP or folder, automated post-downgrade fix, theme and translation cleanup.
- Module Manager with RAM telemetry, fan curves with live preview, system interface translations.
- [Emulators](docs/site/en/emulators.md): one folder per system with the games on the card and their covers, archive.org collections you add, BIOS files for RetroArch, Tico and other emulators.
- Forwarder Editor with SteamGridDB, themes (install and uninstall) and Theme Creator, DBI management, AppStore, auto-update, file association.

**Interface** — [Interface & Navigation](docs/wiki/Interface-and-Navigation.md)
- Tools hub, display layouts (Grid, HB Menu, List), status header, image viewer, two-pane file browser with USB, SMB, NFS, WebDAV, FTP and HTTP sources, pictures of videos and songs, and your own icons for folders.

Technical references: [Profile & Playtime Migration Deep Dive](docs/account-transfer.md).
Developers: [Developer Guide](docs/wiki/Developer-Guide.md), [CHANGELOG](docs/dev/CHANGELOG.md), [AGENTS.md](AGENTS.md).

## Translations and package formats

For people who make translations and NSP/NSZ packages: the files Kefir Hub reads besides the game.
The same page in the documentation: [English](docs/site/en/translation-format.md), [Українською](docs/site/uk/translation-format.md).

<details>
<summary><b>The whole page: packages, translation.json, kefir_pack.json, kefir_lang.json, catalog</b></summary>

<!-- translation-format:start -->

This page is for people who make translations and NSP/NSZ packages. It lists the files that Kefir Hub reads besides the game.

### Two kinds of package

| | Translation inside the game | Translation as a mod |
|---|---|---|
| Game files | changed | unchanged |
| Extra files in the package | `kefir_lang.json` (only if the game must start in a certain language) | `kefir_pack.json` and `kefir_mod_uk.zip` |
| Kefir Hub | installs the game and sets the game language | installs the game, then asks about the mod |
| Turn off or update the translation | install the game again | the game's **Mods** tab or a newer package |

The package stays an `.nsp` or `.nsz` file. The extra files lie at the top level of the package: a package has no folders. XCI is not supported.

```
Game [Bundle-Mod].nsz
├── kefir_pack.json       the manifest
├── *.cnmt.nca, *.ncz …   game, update, DLC: unchanged
├── *.tik, *.cert         unchanged
└── kefir_mod_uk.zip      the translation
```

Other programs: `nsz` keeps both files (checked on a PC). DBI and Fire are expected to skip them and install a clean game; this is not tested on a console yet. Other installers were not checked.

### The mod archive

The same layout works for the zip inside a package and for a zip that the user installs from the file browser.

```
atmosphere/contents/<TITLE_ID>/translation.json     the description of the translation
atmosphere/contents/<TITLE_ID>/romfs/…              the game files that the translation replaces
atmosphere/contents/<TITLE_ID>/exefs/…              program patches, if any
atmosphere/exefs_patches/<name>/<BUILD_ID>.ips      IPS patches, if any
```

`<TITLE_ID>` is the id of the game: 16 hexadecimal characters. On Switch 2 Kefir Hub puts the files where kaiHEN reads them.

### translation.json

Put this file into every translation. Without it the **Mods** tab shows only the folder name.

| You want | Fill in |
|---|---|
| A title in the **Mods** tab | `translation.name`, `translation.lang` |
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
| `update.index_url` | 256 bytes, `https` only | the catalog that **Check for a new version** reads |
| `update.content_sha256` | 64 characters | compared with the catalog as text; a different value there means a new version |
| `format`, `title_id`, `update.type` | | part of the format; not checked now |

Reserved for later, not read now: `extra_title_ids`, `compatible_versions`, `update.fallback`.

### kefir_pack.json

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

After the installation Kefir Hub installs the mod and turns it on without a question. It asks **The mod from this package may conflict. Turn it on?** only when `game_version` differs from the installed game or another mod of the game is on. The file browser also has **Install the mod from this package**.

Put `translation.json` into the archive too. Without it Kefir Hub keeps only `name`, `lang`, `version` and `game_language` from the manifest: no version warning later and no update check.

### kefir_lang.json

For a translation inside the game. Kefir Hub reads these three fields and no others.

```json
{"format": 1, "title_id": "0100AC300919A000", "language": "en-US"}
```

Do not add this file to a package with a mod: the game language would change even when the user skips the mod.

### Game language codes

`en-US`, `en-GB`, `ja`, `fr`, `de`, `es-419`, `es`, `it`, `nl`, `fr-CA`, `pt`, `ru`, `ko`, `zh-Hant`, `zh-Hans`, `pt-BR`

### Your own catalog

**Game translations** (only with the Ukrainian interface) reads two catalogs: EmuRadar and SWUK. **Check for a new version** also reads the `index_url` of the installed translation, so you can host your own index.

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

### Common mistakes

- **A title does not show.** The field is longer than its limit. Kefir Hub drops the whole field. 64 bytes are about 32 Cyrillic letters.
- **Cyrillic text is lost.** The file has `\u` escapes. Write plain UTF-8 (in Python: `ensure_ascii=False`). In `kefir_pack.json` a text with any backslash is dropped.
- **Nothing is read from translation.json.** The file is over 4 KiB or is not valid JSON.
- **No update check.** `translation_id` or `index_url` is missing.

### What is not supported yet

- A translation from a catalog is always treated as Ukrainian. Mods and packages work with any `lang`.
- Kefir Hub reads no data for translations of games of other consoles.

<!-- translation-format:end -->

</details>

## Building from source

You will first need to install [devkitPro](https://devkitpro.org/wiki/Getting_Started).

Next you will need to install the dependencies:
```sh
sudo pacman -S switch-dev deko3d switch-cmake switch-curl switch-glm switch-zlib switch-mbedtls switch-libarchive
```

Also you need to have on your environment the packages `git`, `make`, `zip` and `cmake`

Once devkitPro and all dependencies are installed, you can now build sphaira.

```sh
git clone https://github.com/ITotalJustice/sphaira.git
cd sphaira
cmake --preset MinSizeRel
cmake --build --preset MinSizeRel
```

The output will be found in `build/MinSizeRel/kefir-hub.nro`

## Credits

Kefir Hub is derived from Sphaira; upstream links and attribution are retained below.

- [borealis](https://github.com/natinusala/borealis)
- [stb](https://github.com/nothings/stb)
- [yyjson](https://github.com/ibireme/yyjson)
- [nx-hbmenu](https://github.com/switchbrew/nx-hbmenu)
- [nx-hbloader](https://github.com/switchbrew/nx-hbloader)
- [deko3d-nanovg](https://github.com/Adubbz/nanovg-deko3d)
- [minIni](https://github.com/compuphase/minIni)
- [GBATemp](https://gbatemp.net/threads/sphaira-hbmenu-replacement.664523/)
- [hb-appstore](https://github.com/fortheusers/hb-appstore)
- [haze](https://github.com/Atmosphere-NX/Atmosphere/tree/master/troposphere/haze)
- [ShareBridge](https://github.com/Cristonimus/ShareBridge) (MIT; the method of game updates between consoles)
- [OpenPak Switch Patcher](https://github.com/openpak/switch-patcher)
- [nxdumptool](https://github.com/DarkMatterCore/nxdumptool) (for gamecard bin dumping and rsa verify code)
- [Liam0](https://github.com/ThatNerdyPikachu/switch-010editor-templates) (for ticket / cert structs)
- [libusbhsfs](https://github.com/DarkMatterCore/libusbhsfs)
- [libnxtc](https://github.com/DarkMatterCore/libnxtc)
- [oss-nvjpg](https://github.com/averne/oss-nvjpg)
- [KaiPlayer](https://github.com/mizuiroame/kaiplayer) by Mizuiro, MIT (audio decoders of the built-in player on Switch 2)
- [FFmpeg](https://ffmpeg.org/), GPL build of devkitPro's switch-ffmpeg (video and audio on Switch 2)
- [NX2 Flow](https://github.com/Olmectron/nx2-flow) by Olmectron, GPL-2.0-or-later (starts game files on Switch 2; the module reading in `sphaira/include/nx2_compat.hpp` is ported from it)
- [nsz](https://github.com/nicoboss/nsz)
- [themezer](https://themezer.net/)
- Everyone who has contributed to this project!
