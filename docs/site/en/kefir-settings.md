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

<!-- draft (v0.14.626): OpenPak
- [OpenPak](https://openpak.org/) = replacement online service for supported games; their online services go to OpenPak instead of Nintendo. Off until switched on. Switch 1 only.
- where: [[Tools]] → [[Kefir Settings]] → [[OpenPak]]
- needs: internet on the emuMMC, a free account (https://openpak.org/register)
- switch on: [[OpenPak on emuMMC]], hold A; the Hub gets the server list from openpak.org, writes the files, restarts the console if a file changed; no server list = a box says so, nothing changes
- account: [[OpenPak account]] → QR to sign up → [[Link a profile]] opens [[Users]]; [[Create user]] there if needed. While OpenPak is on, [[Users]] has a [[Create OpenPak account]] tile after the profiles (opens a box with a QR code of https://openpak.org/register and [[Open browser]] for the console browser, which needs title mode). Select an unlinked profile → A → [[Create OpenPak account]] or [[Link to OpenPak]] → the box asks [[Create account]] / [[I have an account]] → the console's own "You can now link a Nintendo Account" screen, which OpenPak answers (OWNER: check on a console)
- (v0.14.660) [[Accounts]] row (replaces [[OpenPak account]] and [[Account details]]): the OpenPak accounts saved on this console. [[Sign in]] with the e-mail and password typed on the console keyboard (the password goes only to openpak.org; Hub keeps a token, not the password; two-factor accounts cannot sign in yet), or [[Create account]] (QR code or browser). An account opens its own page: name, e-mail, friend codes, linked platforms, cloud saves, friends and the profiles of this console linked to it; [[Open on openpak.org]], [[Refresh]], [[Sign out]]. Several accounts can be saved. [[Link to OpenPak]] on a profile needs an account first and asks which account the profile is for. The row [[Restart needed]] opens the hold-A restart dialog; the release row shows no grey lamp.
- (v0.14.661) replaces the layout above: the two buttons [[Sign in]] | [[Create account]] are a bar under the account list (down from the last account, left / right between them). [[Sign in]] asks the input method: [[From Phone / PC]] (QR code; one page with e-mail and password, sent over the local Wi-Fi without encryption) or [[Manual (Keyboard)]]. An account page has sections on the left ([[Overview]], [[Friends]], [[Linked platforms]], [[Cloud saves]], [[Profiles on this console]]; L / R or the d-pad) and their rows on the right (A or right to enter); X [[Refresh]], Y [[Open on openpak.org]], + [[Sign out]]. [[Users]] options, group OPENPAK: [[Accounts]] (also for a linked profile).
- a profile the Hub signed in shows [[Linked to OpenPak]] in [[Users]]
- at Hub start, only while OpenPak is on and no profile is linked to it: one box with [[Later]] / [[Don't remind again]] / the missing step.
- v0.14.663: the accounts are on the [[Users]] page (also opened from Kefir Settings → OpenPak → [[Accounts]]): [[Console profiles]] left, [[OpenPak accounts]] right, a linked pair on one row, [[Sign in]] | [[Create account]] below. A on a row: [[Link to %s]], [[Link profile %s]], [[Account details]], [[Unlink from OpenPak]] or [[Sign out]]. No pop-up list to choose a profile.
- v0.14.664: before an unlink or a delete, a box says what happens and what the backup holds: [[Without backup]] / [[Back up all profiles]]. The backup is always of all profiles and changes nothing. Unlinking an OpenPak profile also revokes the Switch link on openpak.org, unless another profile of the console uses that account.
- games list: installed games that OpenPak serves carry a badge OpenPak Live / OpenPak Beta / OpenPak Alpha (status from openpak.org, read once a day, only while OpenPak is on)
- then start a supported game and open its online mode
- switch off: the same row, hold A; the Hub removes its hosts block and patch files, the user's own lines and patches stay
- rows: [[OpenPak on emuMMC]] (off by default); [[OpenPak on sysNAND (Semi-stock)]] (only in Semi-stock, off by default); [[OpenPak account]]; [[System firmware]] (description: ssl ID the patch must match); [[Server]]; [[Release in this Hub]] (OpenPak Switch Patcher release of the patches; says when a newer one exists); [[Status]] (only when OpenPak cannot work: [[Firmware too old]] → system firmware below 22.5.0: update the firmware (OpenPak cannot be switched on; the box says the firmware is outdated, names both versions, and [[Update firmware]] opens the Updater on its Firmware tab); [[No patch for this firmware]] → update Kefir Hub; [[Not in use]] → neither emuMMC nor Semi-stock)
- files: marked block in `atmosphere/hosts/emummc.txt`, `openpak_*` folders in `atmosphere/exefs_patches` and `atmosphere/nro_patches`, browser certificates in `atmosphere/contents/0100000000000803`
- warning for the sysNAND option: eShop and other official online features may stop working; no PRODINFO protection; leaving Semi-stock switches it off
- (v0.14.746) [[Check OpenPak]] row, also the first thing to try when a game does not connect: repairs the files, then shows a list with green / red lamps: openpak.org, [[Files on the microSD card]], Kefir version, [[OpenPak certificate]], [[Server addresses]], [[UDP connection]], NAT, [[Accounts]]. A red row says what to do. [[Restart needed]] on top: restart, run the check again.
- (v0.14.746) [[Error codes]] at the end of that list: known codes and what to do (2321-4992, 2618-0006, 2618-0201, 2123-0011, 2801-9996, 2124-3001, 2219-1028, server-side codes)
- (v0.14.746) Splatoon 3, other new games and matches between players need Kefir 946 or newer (not released yet, not checked on a console); the Hub then also writes `atmosphere/contents/0100000000000800`. After a Kefir or firmware update open the Hub once: it updates the OpenPak files and asks for a restart.
- limits (do not promise more than this): the Hub does not install the OpenPak sysmodule; no online player count
-->

<!-- shot: kefir-settings-openpak | OpenPak page on the emuMMC: OpenPak on emuMMC switched on, OpenPak account, System firmware, Server and Release rows -->

## Problems

**"Failed to apply Kefir setting".** A file could not be written. Check that the memory card is not full or write-protected, then try again.

**The console does not boot after turning on [[8GB DRAM status]].** Run `Remove_8GB-RAM_config.te` from hekate → **Payloads** → **TegraExplorer**.

**Saves are missing on emuMMC.** If you turned on [[Redirect Emunand saves to SD]], turn it off again.
