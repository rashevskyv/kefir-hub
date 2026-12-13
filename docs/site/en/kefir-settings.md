# [[Kefir Settings]]

Switches for Kefir and Atmosphère that change files on the memory card. Most of them reboot the console.

**Where:** [[Tools]] → [[Kefir Settings]]

<!-- shot: kefir-settings-list | Kefir Settings list: Overclock status, 40MB Memory, USB 3.0, 8GB DRAM status, Translate Interface, each with On/Off -->

Before launching TegraExplorer, Kefir Hub compares the memory-card payload with its bundled copy. It installs the bundled copy if the file is missing, or updates an older version. An equal or newer version on the card stays unchanged. If installation fails, Hub does not launch it.

## Change a setting

1. Select the setting and press **A**.
2. A confirmation box explains what happens. Hold **A** until the bar fills (half a second; three seconds for [[8GB DRAM status]]). Press **B** to cancel.
3. Kefir Hub changes the files and reboots the console right away (except [[USB 3.0]], which asks).

<!-- shot: kefir-settings-hold-confirm | Hold-to-confirm box for a Kefir setting, "Hold A to continue" with progress bar -->

The value on the right side of each row is read from the memory card each time you open the menu,
so it shows the real state, not what you last chose.

## Settings

| Setting | What it does | Shown as On when | Default |
|---|---|---|---|
| [[Overclock status]] | Turns the Kefir overclock files on or off. Off removes the sys-clk module, its overlay and the overclock kips, and keeps a backup of the sys-clk config in `/config/oc_bkp`. On copies them back from `/config/oc`. Reboots. | `/atmosphere/kips/kefir.kip` exists | Off |
| [[40MB Memory]] | Newer Atmosphère versions leave less memory for applets (homebrew started from the Album) and for LayeredFS game mods. This patch gives that memory back (`force_40mb_applet` in Atmosphère's `system_settings.ini`). Some games do not work properly with it on: if a game misbehaves, turn it off. Reboots. | the patch is set | Off |
| [[USB 3.0]] | Force-enables USB 3.0 in Atmosphère. Turning it on warns that it can cause crashes, instability or problems with some USB devices (hold **A** to confirm). The change takes effect only after a reboot; Kefir Hub asks [[Later]] or [[Reboot]]. | the setting is explicitly on | Off |
| [[Redirect Emunand saves to SD]] | Experimental. Stores emuMMC saves on the memory card. Shown only when emuMMC is enabled. Turning it off also deletes `/config/redirect.bin`. Reboots. | the setting is on | Off |
| [[8GB DRAM status]] | Only for consoles with physically soldered 8GB RAM. Reboots into TegraExplorer to apply or remove the 8GB configuration. If the console boots with it On, the 8GB RAM is there and works. | `/tegraexplorer/scripts/Remove_8GB-RAM_config.te` exists. A console without 8GB RAM does not boot with it on, so On shows only on a real 8GB console. | Off |
| [[Translate Interface]] | Opens the system translation tools. See below. | — | — |

<!-- draft (v0.14.586): new switch, a table row after [[40MB Memory]]
- [[Low-memory mod loading]]: experimental; Kefir builds the LayeredFS mods of a game with far less memory (it follows the number of mod files, not the size of the game); for big games with mods on firmware 20.0.0 and later that fail to start with mods
- it writes `enable_incremental_romfs_build` to `[atmosphere]` in `/atmosphere/config/system_settings.ini`; reboots; On when = the key is `u8!0x1`; default Off
- shown only when this Kefir build has the new mod loading (or when the key is already in the file)
- the mods stay where they are, nothing is converted; games only; a mod packed into `romfs.bin` is always built the old way
- if a game with mods does not start or its mods do not work with it on: switch it off
- what happened at the game's last start shows in Game Details, tab [[Mods]] (see games.md, Mods)
- (v0.14.587) with it on, and on a Kefir build that has it (patch core 0040), several LayeredFS mods of one game can be on together (see games.md, Mods); switching it off makes those mods show `[FIX]` on the tab [[Mods]] until one is chosen
-->

[[40MB Memory]] is shown only on firmware 20.0.0 to 22.x, and on firmware 23.0.0 and later with Atmosphère below 1.12.1 (or when the Atmosphère version cannot be read). Firmware up to 19.0.1 has 40 MB itself, and Atmosphère 1.12.1 gives 40 MB on firmware 23.0.0 and later, so the switch is not needed there.

!!! warning
    [[Redirect Emunand saves to SD]] changes where emuMMC saves are read from. Saves can look missing until you turn it off again.

!!! warning
    [[8GB DRAM status]] is only for consoles with 8GB RAM soldered on the board. Any other console will not boot correctly.
    To undo it if the console does not boot: in hekate open **Payloads** → **TegraExplorer** and run the script `Remove_8GB-RAM_config.te`.

## Translate the system interface

[[Translate Interface]] replaces one of the console's own system languages (Home menu, System Settings and other
system screens) with a community translation. If Kefir Hub has the same language, it switches its own interface
to it as well, without asking, and then reboots.

After the install, Kefir Hub no longer switches its own language silently. When it has the same language, it asks [[Switch Kefir Hub to this language too?]] with the language name under it and the note [[The console restarts after this.]]. Choose [[Keep]] or [[Switch language]]; either answer restarts the console. When Kefir Hub already uses that language, or has none like it, the console restarts at once.

1. Open [[Kefir Settings]] → [[Translate Interface]].
2. Select [[Load translations]] and hold **A** to download the list for your firmware. Later the item is called [[Refresh translations]].
3. Select a translation and press **A**.
4. Choose the system language to replace ([[Replace language]], or [[Select language to replace]] when none of the choices matches your console's language and region).
5. If the translation was made for a different firmware, a warning says some text may be missing or wrong. Choose [[Continue]] or [[Cancel]].
6. Hold **A** to confirm. The translation is installed and the console reboots.
7. After the reboot, set the replaced language in the console's System Settings, if it is not already active.
   <!-- TODO(verify): does the user need to switch the system language by hand after install? (Kefir Hub's own language switches automatically.) -->

<!-- shot: kefir-settings-translate | Translate Interface list: Refresh translations, Remove installed translation, one translation entry -->

To go back to the original text, select [[Remove installed translation]] and hold **A**. The console reboots.

If no translation exists for your firmware, the first row shows your firmware and "Unsupported"; only
[[Remove installed translation]] is available.

!!! tip
    Every firmware install from the [Updater](updater.md) removes installed translations. Install the translation again afterwards.

## OpenPak {#openpak}

[OpenPak](https://openpak.org/) is a replacement online service for supported games. The online services of these games go to the OpenPak servers instead of the Nintendo servers. OpenPak is off until you switch it on. You do not need the OpenPak Switch Patcher: Kefir Hub does its work.

**Where:** [[Tools]] → [[Kefir Settings]] → [[OpenPak]]

<!-- shot: kefir-settings-openpak | OpenPak page on the emuMMC: OpenPak on emuMMC switched on, OpenPak account, System firmware, Server and Release rows -->

You need internet on the emuMMC and a free OpenPak account. Create the account on the [OpenPak site](https://openpak.org/register).

To switch OpenPak on:

1. Start Kefir on the emuMMC and open Kefir Hub.
2. Open [[Tools]] → [[Kefir Settings]] → [[OpenPak]].
3. Select [[OpenPak on emuMMC]] and hold **A**.
4. Kefir Hub gets the server list from openpak.org and writes the OpenPak files to the memory card. If a file changed, the console restarts.
5. Select [[OpenPak account]] → [[Sign in]] and choose a profile. The console shows a QR code and a six-digit code. Enter the code on openpak.org.
6. Start a supported game and open its online mode.

To switch OpenPak off, select [[OpenPak on emuMMC]] again and hold **A**. Kefir Hub removes its hosts lines and patch files. Your own hosts lines and patches stay.

| Row | What it shows |
|---|---|
| [[OpenPak on emuMMC]] | On or off. Off by default. |
| [[OpenPak on sysNAND (Semi-stock)]] | Shown only while Semi-stock is on. Off by default. |
| [[OpenPak account]] | A QR code to the sign-up page, and [[Sign in]]. |
| [[System firmware]] | The installed firmware. The description shows the ssl ID that the OpenPak patch must match. |
| [[Server]] | The OpenPak server address. |
| [[Release in this Hub]] | The OpenPak Switch Patcher release of the patch files. |
| [[Status]] | Shown only when OpenPak cannot work (see below). |

Kefir Hub writes these files: a marked block in `atmosphere/hosts/emummc.txt`, the `openpak_*` folders in `atmosphere/exefs_patches` and `atmosphere/nro_patches`, and the browser certificates in `atmosphere/contents/0100000000000803`.

!!! warning
    [[OpenPak on sysNAND (Semi-stock)]] sends the Nintendo services of the original system to OpenPak. The eShop and other official online features may stop working. Semi-stock has no PRODINFO protection. Leaving Semi-stock switches this option off.

**[[Status]]: [[No patch for this firmware]].** This Kefir Hub has no OpenPak patch for the installed firmware, so OpenPak is off. Update Kefir Hub.

**[[Status]]: [[Not in use]].** The console runs neither the emuMMC nor Semi-stock. Start Kefir on the emuMMC.

## Problems

**"Failed to apply Kefir setting".** A file could not be written. Check that the memory card is not full or write-protected, then try again.

**The console does not boot after turning on [[8GB DRAM status]].** Run `Remove_8GB-RAM_config.te` from hekate → **Payloads** → **TegraExplorer**.

**Saves are missing on emuMMC.** If you turned on [[Redirect Emunand saves to SD]], turn it off again.
