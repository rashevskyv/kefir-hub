# System tools

Manage sysmodules, set the fan curve, manage saved Wi-Fi networks and user profiles.

**Where:** [[Tools]] → [[Tools]]

<!-- shot: system-tools-list | Tools submenu: one list under three captions — Diagnostics, Settings, Maintenance -->

| Group | Item | What it is |
|---|---|---|
| [[Diagnostics]] | [[System information]] | Console, Atmosphère, storage, power, battery, hardware and play activity. See [System information](#system-information). |
| [[Diagnostics]] | [[Internet speed test]] | Downloads from the internet for about 1 minute and shows the real speed. See [Internet speed test](#internet-speed-test). |
| [[Diagnostics]] | [[Check game updates]] | Find installed games that have a newer update. |
| [[Settings]] | [[Module Manager]] | Start, stop and set autostart for installed sysmodules. |
| [[Settings]] | [[Fan curve]] | Fan speed curves for handheld and docked mode. |
| [[Settings]] | [[Wi-Fi]] | Saved Wi-Fi networks. |
| [[Settings]] | [[Users]] | Console user profiles. See [Users](users.md). |
| [[Maintenance]] | [[Battery]] | Fuel gauge state against the saved copy, verdict, backup. See [Battery](#battery). |
| [[Maintenance]] | [[Clean system junk]] | Deletes leftovers. See [Clean system junk](#clean-system-junk). |
| [[Maintenance]] | [[Fill free SD space with zeros]] | Overwrites the unused space of the memory card. See [Fill free SD space with zeros](#fill-free-sd-space-with-zeros). |
| [[Maintenance]] | [[Remove parental controls]] | Deletes the console's parental-control PIN and restrictions at once and stops NS Parental Control. See [Parental controls](#parental-controls). |
| [[Maintenance]] | [[Manage parental controls]] | Play-time limits with NS Parental Control. See [Parental controls](#parental-controls). |

## [[Check game updates]]

**Where:** [[Tools]] → [[Tools]] → [[Check game updates]]

It downloads the list of the latest game updates that Kefir Updater used (switch-cheats-db, about 21 000 games, 3.6 MB) and compares it with the installed version of every game.

The page [[Game updates]] lists only the games with a newer update: name on the left, installed update and newest update on the right, for example v1 → v6 (the update number, as elsewhere in Kefir Hub); the caption on top says how many ([[Updates available: ]]).

Games the list does not know (homebrew forwarders, very new or rare games) are not checked; the caption at the bottom counts them ([[Not in the list, not checked: ]]).

With nothing to update: the notice "[[All checked games are up to date]]".

Press **B** to stop the download; it needs the internet.

## [[System information]]

**Where:** [[Tools]] → [[Tools]] → [[System information]]

<!-- shot: system-tools-system-info | System information: Console group open, parameter → value rows, other groups closed -->

Each group shows rows of parameters and values. The list includes [[Console]], [[Atmosphere]], [[Storage]], [[Power]], [[Battery]], [[Hardware]], and [[Play activity]]. The first group opens automatically at start, and a group whose service cannot be read is hidden. Press **A** on a group or tap it to open or close it, or press **A** on any row to open or close its parent group. Press **Y** to open or close all groups at once. Press **left** or **right** to page through the rows, or press **L** ([[Previous group]]) and **R** ([[Next group]]) to jump directly to the previous or next group and open it. The number on the right of a closed group indicates its row count.

- [[Console]]: firmware version, name and hash; model; hardware type and SoC; retail or development unit; burnt fuses; DRAM id; device id; kiosk; charger HiZ; serial number; console nickname; language; region; parental controls. The [[Serial number]] is the real one, while [[Serial number source]] indicates where it was read from, such as [[System settings]], [[PRODINFO partition]], or a [[Backup file]] with its path (Atmosphère `/atmosphere/automatic_backups`, hekate `/backup`). If the system returns a blank serial due to features like Atmosphère blank_prodinfo or Incognito, [[Serial number (system)]] shows that blank value. If no source contains it, the value is [[Not available]].
- [[Atmosphere]]: version, key generation, target firmware, supported firmware, git commit, RCM bug patched, emuMMC type (partition or file), blank PRODINFO, PRODINFO writes allowed, and USB 3.0 forced.
- [[Storage]]: system memory used and free; microSD used and free, speed mode, user and protected area; and microSD CID details including maker, OEM id, product, revision, serial, and month made.
- [[Power]]: charger status, charging allowed, power sufficiency, current charging state, fast charging, USB charger type, USB power role, current and voltage limits, HiZ state, controller power supply, OTG, and power delivery state on firmware 17.0.0 or newer.
- [[Battery]]: charge level, raw charge, health, temperature, voltage, design capacity, full capacity now, remaining capacity, charge cycles, age, current, average current, cell voltage, cell temperature, and time to empty.
- [[Hardware]]: Bluetooth and Wi-Fi MAC addresses, configuration ID, battery lot, and the serial number from the calibration data.
- [[Play activity]]: installed games, total play time, total launches, and most played game.

## [[Module Manager]]

Shows every sysmodule installed in `/atmosphere/contents` on the memory card, whether it runs now, and whether it starts at boot.

**Where:** [[Tools]] → [[Tools]] → [[Module Manager]]

<!-- shot: system-tools-module-manager | Module Manager list: green/grey dots, RAM per running module, "After reboot: Enabled/Disabled", Sysmodule RAM bar at the top -->

Each row shows:

- a green dot when the module runs now, grey when it does not;
- its name and program ID; "[[Applies after reboot]]" when the module can only start at boot;
- the RAM it uses, when it runs;
- "[[After reboot: Enabled]]" or "[[After reboot: Disabled]]" — whether it starts when the console boots.

The bar at the top ([[Sysmodule RAM]]) shows how much of the system memory pool is used and how much is free.

### Start or stop a module

1. Select the module.
2. Press **A** ([[Toggle]]). A running module stops; a stopped module starts.

Some modules cannot be toggled here:

- A module marked [[Applies after reboot]] cannot start while the console runs. Use autostart and reboot.
- sys-patch starts at boot and does not need to be started again.

### Start a module at boot

1. Select the module.
2. Press **Y** ([[Autostart]]). The right column changes to "[[After reboot: Enabled]]" or "[[After reboot: Disabled]]".
3. The change takes effect on the next boot.

### Module details

Press **−** ([[Info]]) to see the name, program ID, current state, RAM use, autostart state and a description (taken from the module's GitHub page when available).

### Options

Press **+** ([[Options]]).

| Option | What it does |
|---|---|
| [[Start]] / [[Stop]] | Same as **A** for the selected module. |
| [[Autostart]] | Same as **Y**. |
| [[Info]] | Same as **−**. |
| [[Filter]] | Show [[All]], [[Running]], [[Stopped]], [[Autostart]] or [[Applies after reboot]] modules. |
| [[Sort]] | Order by [[Name]], [[Running]] or [[Autostart]]. |

Press **X** ([[Refresh]]) to read the states again.

!!! warning
    Stopping a module the system or a running game depends on can make it crash. If something stops working, reboot.

## [[Fan curve]]

Sets how fast the fan spins at each temperature, separately for handheld and docked mode.
The curve is written to Atmosphère's `system_settings.ini`.

**Where:** [[Tools]] → [[Tools]] → [[Fan curve]]

<!-- shot: system-tools-fan-curve | Fan curve screen: graph with points, live temperature, points list, Handheld curve label -->

While this screen is open, Kefir Hub controls the fan itself. The fan follows the curve on the screen,
so you hear each change at once. If you leave the screen without [[Apply]], the console controls the fan again.

[[Apply]] saves both curves. When you then leave the screen, a small module of Kefir Hub runs the fan with the new curve until the next reboot. It leaves no files on the microSD card. After a reboot the console follows the saved curve itself.

The curve uses the skin temperature of the console, the same as the console itself. For safety the fan goes to full speed when the processor reaches 80 °C, whatever the curve says.

If the fan still speeds up by itself after a reboot, for example when a game loads, your curve was saved by an old version. Open [[Fan curve]], press [[Apply]] once and reboot.

### Edit the curve

1. Press **X** ([[Mode]]) to switch between the handheld and the docked curve.
2. Select a point with **D-pad** up/down, or tap it on the graph.
3. Press **A** ([[Edit]]). Use **D-pad** left/right to change the temperature and up/down to change the fan speed. Press **A** or **B** ([[Done]]) to stop editing.
4. **L** ([[Add Point]]) adds a point; **R** ([[Remove Point]]) removes the selected point. A curve needs at least two points.
5. Press **+** ([[Apply]]) to save both curves. They stay active when you leave the screen.

Points stay in order: a point cannot move past its neighbours.

**Y** switches to [[Bezier]] mode: you move three control points (Min, Mid, Max) and the curve follows them smoothly.
Press **Y** ([[Manual Mode]]) to return to editing single points.

If you press **B** with changes not applied, Kefir Hub asks to [[Discard]] them.

### Presets

- **ZL** ([[Load Preset]]) loads a preset into the current mode: [[Cold console]], [[Quiet]], [[Balanced]], [[Fan off]], [[Fan 100%]], or one of three custom presets.
- **ZR** ([[Save Preset]]) saves the current curve to one of three custom slots. Enter a name.

Custom presets are stored separately for handheld and docked mode.

!!! warning
    [[Fan off]] keeps the fan at 0% at every temperature on the curve (10–90 °C), and [[Fan 100%]] keeps it at full speed.
    Watch the temperature if you use [[Fan off]] while playing.

## [[Wi-Fi]]

Lists the Wi-Fi networks saved on the console. Connect to one, edit or delete it. New networks are added in the console's System Settings.

**Where:** [[Tools]] → [[Tools]] → [[Wi-Fi]]

<!-- shot: system-tools-wifi | Wi-Fi list with two saved networks, one tagged Connected -->

### Connect to a saved network

1. Select the network.
2. Press **A** ([[Connect]]) and confirm.
3. The title shows the result, or "Connection timed out".

### Edit or delete a network

Press **+** ([[Options]]) on a network:

| Option | What it does |
|---|---|
| [[Connect]] | Connect to this network. |
| [[Rename]] | Change the name shown for this network. |
| [[Change password]] | Set a new Wi-Fi password without opening System Settings. |
| [[Edit SSID]] | Change the network name (SSID) the console looks for. |
| [[View password & details]] | Show the SSID, security type and saved password. |
| [[Delete network]] | Remove the saved network. |
| [[Turn Wi-Fi Off]] / [[Turn Wi-Fi On]] | Switch wireless communication off or on. |
| [[Refresh]] | Reload the saved networks. |

!!! warning
    [[View password & details]] shows the password in plain text on screen.

### Delete several networks

1. Press **X** ([[Select]]) on each network, or **Y** ([[Invert]]) to invert the selection.
2. Press **+** → [[Delete selected]] and confirm.

Press **B** to clear the selection.

## [[Users]]

Create, rename, back up and link console user profiles. See [Users](users.md).

## Battery {#battery}

**Where:** [[Tools]] → [[Tools]] → [[Battery]]

The page shows whether the fuel gauge of the battery is right. The page itself changes nothing in the console; it only writes backups to the microSD card.

The system keeps a copy of the gauge values, and it writes that copy to the chip only after the chip lost power. sysMMC and emuMMC have separate copies. When you switch between them, the chip and the copy can differ. The console then shows a wrong percentage or switches off early.

<!-- shot: system-tools-battery | Battery page with the verdict and the model rows -->

| Section | What it shows |
|---|---|
| [[Verdict]] | The result: [[No sign of desync on this MMC]], or the signs that were found. The first row is [[Full capacity / design]]; it is orange when the capacity is more than 10 % below the design. |
| [[Before the calibration]] | Only after you started a calibration: the values before it and now. A changed value has the mark ≠. |
| [[Fuel gauge (chip)]] | Charge, remaining, full and design capacity, and voltages from the chip. |
| [[Saved by the system]] | The copy of the system you are in: charge cycles and whether the count can be trusted. |

[[Charge: shown / by voltage]] compares the percentage on the screen with the percentage that the voltage gives. A difference of 10 points or more on battery power means that the shown percentage is wrong. While the console charges, this is only a hint.

To compare both systems, open this page once in sysMMC and once in emuMMC. Until then, the row [[Other MMC]] shows [[Not checked: boot it and open this page once]].

- **A** on a row explains it. **A** on a section caption opens or closes the section.
- **X** ([[Back up]]) saves the gauge values to `/config/kefir/battery/` as a `.cal` file and a readable `.txt` file. The `.cal` file has the format of the Battery Desync Fix app: copy it to `/switch/batt.cal` to use it there.
- **+** ([[Calibrate]]) opens the wizard. See [Battery calibration](#battery-calibration).

After a reset of the gauge, do not let the battery run empty in the other system before both cycles are done.

### Battery type (PRODINFO)

This setting is only for a console with a larger LiHV battery built in. When the learned capacity is more than 130 % of the design capacity, the [[Verdict]] says that a larger battery is built in.

1. Open [[Battery calibration]] and choose [[Actions]] → [[Battery type (PRODINFO)]].
2. Choose [[LiHV (4.32 V): for a larger battery]]. [[Back to the original]] undoes the change.
3. Atmosphère blocks writing to PRODINFO. Kefir Hub turns the needed settings on, restarts the console, finishes the change at the next start and turns the settings off again.
4. Run the calibration wizard from the first step.

Kefir Hub saves a backup of PRODINFO to `/config/kefir/battery/` before it writes. It checks the result and puts the old values back if the check fails. If emuMMC refuses the change, do it in sysMMC.

!!! warning
    PRODINFO holds data that is unique to your console. Do not set LiHV for the original battery: it would be charged with a voltage that is too high.

### [[Storage manager]] { #storage-manager }

**Where:** [[Tools]] → [[Tools]] → [[Storage manager]]

The page shows a ring of what fills the microSD card: [[Saves and album]], [[Atmosphère and Kefir]], [[Homebrew]], [[Dumps and backups]], [[Game files (NSP, XCI)]], [[Emulators and their games]], [[Other files]] and [[Free space]]. Each part has its size and percentage. Kefir Hub counts the folders when the page opens.

- **Up** and **Down** choose a part.
- **A** opens a card about it: what it is, where it is, why it is there and whether you can delete it.
- **Y** ([[What is an emuMMC?]]) explains the emuMMC.

The row [[emuMMC]] is the sum of its parts: [[emuMMC partition]] or [[emuMMC files]], and [[Games in the emuMMC]]. A partition emuMMC is outside the file system of the card, so no folder shows it. The line under the list names both parts of the card and the used space of the console memory.

[[Game files (NSP, XCI)]] counts only `/games`. [[Emulators and their games]] counts RetroArch, Tico and the folder `/roms`.

### [[Web browser]] { #web-browser }

**Where:** [[Tools]] → [[Tools]] → [[Web browser]]

This opens a web page in the console's own browser. The browser needs the full memory: start Kefir Hub from its HOME Menu icon, or from a game with **R** held.

- [[Enter an address]]: type the address on the console, or send it from a phone or a PC. Kefir Hub adds `https://` when it is missing.
- [[Add to favourites]] keeps an address in the list.
- **A** on a favourite opens it. **X** marks it, **Y** inverts the marks. **+** offers [[Open]], [[Add to favourites]] and [[Remove]].

The favourites are in `/config/kefir/web_favorites.txt`.

On firmware 20.0.0 to 22.5.0 the console's browser asks for a system update and opens no page. Update the firmware to 23.0.1 or newer in the [Updater](updater.md).

**Leftovers of Nextendo.** The Nextendo service has shut down. If its files are still on the card, Kefir Hub asks at the start to remove them, because they turn certificate checks off and can stop the browser. [[Remove]] deletes them, puts your own hosts file back and offers [[Restart]]. After [[No]] the question comes back at the next start. Linked Nextendo accounts stay; unlink them in [Users](users.md).

## Battery calibration {#battery-calibration}

**Where:** [[Tools]] → [[Tools]] → [[Battery calibration]]

The wizard finds the real empty point of the battery and teaches the fuel gauge its real capacity. Use it when the console switches off at a high percentage, or shows 0–1 % for a long time.

It has five steps: [[1. Reset the gauge]], [[2. Cycle 1: drain, the zero, charge]], [[3. Cycle 2: drain, charge]], [[4. Report]] and [[5. Transfer to the other systems]]. Only the next step is active. You can close Kefir Hub between the steps.

For the full guide, see [Battery calibration](battery-calibration.md).

The row [[Actions]] on the page with the steps opens single tools. They write to the fuel gauge or to the saved copy, so use them only when you know what you need:

| Action | What it does |
|---|---|
| [[Back up the chip's values]] | Saves the values of the fuel gauge to `/config/kefir/battery/`. |
| [[Align the charge to the voltage]] | Sets the charge in the gauge to what the voltage says. For a console that switched off at a high percentage. |
| [[Restore from the last backup]] | Writes the values of the last backup back into the gauge. |
| [[Match the other MMC]] | Copies the calibration to the other system (emuMMC or sysMMC). |
| [[Battery type (PRODINFO)]] | Shows and changes the battery type in the console's calibration data. See [Battery](#battery). |

The wizard keeps its files in `/config/kefir/battery/`: `calib.txt` (the current step), `calib-log.csv` (the log of the drain) and `ledger.txt` (the record for the transfer).

## Clean system junk

Deletes what installs and removed games leave behind.

**Where:** [[Tools]] → [[Tools]] → [[Clean system junk]]

The list opens from the bottom. Press A on a row to tick or untick it, then choose [[Start cleanup]]. The message at the end tells how much space came free.

| Item | What it deletes |
|---|---|
| [[Old game updates]] | An update when a newer one of the same game is installed. |
| [[Lost content on the SD card]], [[Lost content in system memory]] | Game files no installed game uses. |
| [[Unfinished installs on the SD card]], [[Unfinished installs in system memory]] | Pieces of installs that stopped half way. |
| [[Unused tickets]] | Tickets of games that are no longer installed. |
| [[Error reports]] | Crash reports in `/atmosphere/erpt_reports`. |
| [[Folders of removed games]] | Folders in `/atmosphere/contents` of games that are no longer on the console. Sysmodules are kept. |
| [[Saves of removed users]] | Saves of users that are no longer on the console. A copy of each goes to the [[Trash]] first. The copies are in [[Trash]] as [[Saves of removed users]]. Off by default. |
| [[Trash]] | See [Saves](saves.md#trash). |

## Fill free SD space with zeros

Overwrites the space no file uses on the memory card with zeros. Files, games and saves stay as they are. Use it
before you sell or hand over a card, so deleted data cannot be recovered.

**Where:** [[Tools]] → [[Tools]] → [[Fill free SD space with zeros]]

1. Select the item and confirm with [[Fill]].
2. Wait. The bar shows how much is written; it can take a long time on a large card.
3. **B** cancels; the space written so far is freed again.

Kefir Hub keeps 64 MB free while it writes, so the system can still save its own data.

The fill writes one temporary file, `/kefir-hub-zero-fill.tmp`, that grows until the card is full; nothing is reserved up front.

Two steps on screen: "Step 1 of 2: writing zeros" with written / total, speed, time left and a write speed graph with the current ("Now") and the average speed of the whole fill, the time elapsed and the time left at the average speed; "Step 2 of 2: removing the temporary file, do not turn the console off".

**B** stops within a second; the temporary file is then removed.

**Minus** ([[Screen off]]) shows the screensaver with the step, written / total, current and average speed, time left, time elapsed and the graph; with [[Inactivity timeout]] set it starts by itself; any button brings the progress back.

The figures change once a second.

The console does not sleep and the screen does not dim while the fill runs.

After a crash or a power-off during a fill, Kefir Hub removes the temporary file at its next start.

The card gets real zeros (the file is not encrypted).

## Parental controls {#parental-controls}

**Where:** [[Tools]] → [[Tools]] → [[Remove parental controls]], [[Manage parental controls]]

### Remove the parental controls

[[Remove parental controls]] deletes the console's own parental controls at once, without a question: the PIN, the restrictions, the play timer and the link to the phone app of Nintendo. At the end you see [[Parental controls are removed: no PIN, no restrictions and no link to the phone app.]]

If you see [[The console still has parental controls. Restart the console and try again.]], do that.

If the NS Parental Control module runs on the console, it stops too, and does not start with the console. Its files and limits stay.

### Set your own limits

[[Manage parental controls]] works with NS Parental Control ([github.com/TristanIsrael/NSParentalControl](https://github.com/TristanIsrael/NSParentalControl)). This free module sets, for each user, the play time, the bed time, the earliest time to play and the blocked games.

1. Select [[Manage parental controls]].
2. If the module is not installed, choose [[Download]] (about 1 MB). Then restart the console.
3. If the module is off, choose [[Turn on]]. It also starts with the console from then on.
4. Open the Ultrahand overlay menu and select Parental Control. Set the limits there.

The PIN of the module is **A** **A** **A** **A** until you change it. It is not the PIN of the console.

The module is not a strong protection: on a console with custom firmware, anybody can stop or delete a module.

## Problems

**"Could not start this module."** Some modules load only at boot. Set [[Autostart]] and reboot.

**"Failed to install the fan module."** The curve is saved, but until the next reboot the fan uses the previous curve. Reboot the console.

**"No saved Wi-Fi networks".** Add a network in the console's System Settings first.

## [[Internet speed test]]

This tests the speed of your internet connection against Cloudflare. Open [[Tools]] → [[Tools]] → [[Internet speed test]].

1. Choose `[[Start]]` on the initial prompt, or choose `[[Back]]` to exit.
2. Watch the `[[Internet speed test]]` progress box as it runs three 20 s tests one after another: HTTP with 1 connection, HTTPS with 1 connection, and HTTP with 4 connections. Press **B** to stop the test.
3. Check the result dialog, which lists one line per run: average speed in MB/s and Mbit/s, `[[peak]]` (best one second), and `[[first byte]]` time in ms. A failed run shows `[[no data]]` and the curl error.

Data is thrown away, with nothing saved to the card. A fast connection uses a few hundred MB of data.

* **HTTP much faster than HTTPS:** TLS costs CPU.
* **4 connections faster than 1:** The limit is per connection.
* **The same:** The whole Wi-Fi link is the limit.
