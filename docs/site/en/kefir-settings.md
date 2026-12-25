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
| [[Low-memory mod loading]] | Experimental. Kefir builds the LayeredFS mods of a game with far less memory (it follows the number of mod files, not the size of the game). For big games with mods on firmware 20.0.0 and later that fail to start with mods. It writes `enable_incremental_romfs_build` to `[atmosphere]` in `/atmosphere/config/system_settings.ini`. Reboots. Shown only when this Kefir build has the new mod loading (or when the key is already in the file). The mods stay where they are, nothing is converted. Games only. A mod packed into `romfs.bin` is always built the old way. If a game with mods does not start or its mods do not work with it on: switch it off. What happened at the game's last start shows in Game Details, tab [[Mods]] (see [games.md](games.md)#mods). With it on, and on a Kefir build that has it (patch core 0040), several LayeredFS mods of one game can be on together (see [games.md](games.md)#mods); switching it off makes those mods show `[FIX]` on the tab [[Mods]] until one is chosen. | the key is `u8!0x1` | Off |
| [[USB 3.0]] | Force-enables USB 3.0 in Atmosphère. Turning it on warns that it can cause crashes, instability or problems with some USB devices (hold **A** to confirm). The change takes effect only after a reboot; Kefir Hub asks [[Later]] or [[Reboot]]. | the setting is explicitly on | Off |
| [[Redirect Emunand saves to SD]] | Experimental. Stores emuMMC saves on the memory card. Shown only when emuMMC is enabled. Turning it off also deletes `/config/redirect.bin`. Reboots. | the setting is on | Off |
| [[8GB DRAM status]] | Only for consoles with physically soldered 8GB RAM. Reboots into TegraExplorer to apply or remove the 8GB configuration. If the console boots with it On, the 8GB RAM is there and works. | `/tegraexplorer/scripts/Remove_8GB-RAM_config.te` exists. A console without 8GB RAM does not boot with it on, so On shows only on a real 8GB console. | Off |
| [[Translate Interface]] | Opens the system translation tools. See below. | — | — |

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

When Kefir Hub has the same language, it asks [[Switch Kefir Hub to this language too?]] with the language name under it and the note [[The console restarts after this.]]. Choose [[Keep]] or [[Switch language]]; either answer restarts the console. When Kefir Hub already uses that language, or has none like it, the console restarts at once.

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

[OpenPak](https://openpak.org/) is a replacement online service for supported games on Switch 1. With it, these games connect to OpenPak instead of Nintendo. It is off until you turn it on.

**Where:** [[Tools]] → [[Kefir Settings]] → [[OpenPak]]

<!-- shot: kefir-settings-openpak | OpenPak page: Status, the OpenPak on emuMMC switch, Accounts, System firmware, Server and Release rows -->

### Turn OpenPak on or off

You need an internet connection on the emuMMC and a free OpenPak account.

1. Highlight [[OpenPak on emuMMC]] and hold **A**.
2. Kefir Hub gets the list of servers from `openpak.org`, writes the files and restarts the console if a file changed. If there is no list, a message says so and nothing changes.
3. Link a profile to your OpenPak account, see below.
4. Start a supported game and open its online mode.

To turn OpenPak off, hold **A** on the same row. Kefir Hub removes its own files and lines. Your own lines and patches stay.

### Rows of the page

| Row | What it shows or does |
|---|---|
| [[Status]] | Only when OpenPak cannot work. [[Firmware too old]]: the firmware is older than 22.5.0; [[Update firmware]] opens the Updater. [[No patch for this firmware]]: update Kefir Hub. |
| [[OpenPak on emuMMC]] | Turns OpenPak on or off. Off by default. |
| [[OpenPak on sysNAND (Semi-stock)]] | Only in Semi-stock. Off by default. |
| [[Check OpenPak]] | Repairs the files, then tests the connection and shows a green or red lamp for each item. A red row says what to do. [[Error codes]] at the end of the list explains the known codes. |
| [[Accounts]] | Opens [[Users]] with the OpenPak accounts. |
| [[System firmware]], [[Server]], [[Release in this Hub]] | Information about the patch, the server and the version of the patches. |
| [[Restart needed]] | Restarts the console: hold **A**. |

!!! warning
    [[OpenPak on sysNAND (Semi-stock)]] can stop the eShop and other official online functions. PRODINFO is not protected there. OpenPak turns off by itself when you leave Semi-stock.

Splatoon 3, other newer games and matches between players need Kefir 946 or newer. After an update of Kefir or of the firmware, open Kefir Hub once: it updates the OpenPak files and asks for a restart.

### Create an account and link a profile

1. Open [[Accounts]]. The console profiles are on the left and the OpenPak accounts are on the right. A linked pair is on one row.
2. If you have no account, press [[Create account]] at the bottom. Scan the QR code with a phone, or choose [[Open browser]] to use the console's browser (not in Applet Mode).
3. Press [[Sign in]] and choose how to enter the e-mail and the password: [[From Phone / PC]] (scan a QR code and type them there) or [[Manual (Keyboard)]].
4. Press **A** on a profile and choose the account to link it to. The console opens its own screen for linking an account. Enter the e-mail and the password of the OpenPak account there.

The password goes only to `openpak.org`; Kefir Hub does not store it. An account with two-factor sign-in cannot sign in yet.

!!! warning
    [[From Phone / PC]] sends the password over your local Wi-Fi without encryption. Use it only in a network that you trust.

A profile that already has a Nintendo Account link must be unlinked first. See [Users](users.md).

### Manage an account

Press **A** on a row in [[Accounts]] to open [[Account details]], [[Unlink from OpenPak]] or [[Sign out]].

[[Account details]] has the sections [[Overview]], [[Friends]], [[Linked platforms]], [[Cloud saves]] and [[Profiles on this console]]. **L** and **R** switch the section, **X** is [[Refresh]], **Y** is [[Open on openpak.org]] and **+** is [[Sign out]].

[[Sign out]] removes the account from the console, but the profiles stay linked. [[Unlink from OpenPak]] removes the link of a profile. Kefir Hub offers a backup of all profiles first.

While OpenPak is on, supported games in the list of games have a badge `OpenPak Live`, `OpenPak Beta` or `OpenPak Alpha`. Kefir Hub reads the state from `openpak.org` once a day.

## Problems

**"Failed to apply Kefir setting".** A file could not be written. Check that the memory card is not full or write-protected, then try again.

**The console does not boot after turning on [[8GB DRAM status]].** Run `Remove_8GB-RAM_config.te` from hekate → **Payloads** → **TegraExplorer**.

**Saves are missing on emuMMC.** If you turned on [[Redirect Emunand saves to SD]], turn it off again.
