# [[Console Transfer]]

Move profiles, play hours, save backups, screenshots, homebrew and other files from one console to another over
your home network. The sending console shares its files; the receiving console (or a PC or phone browser)
downloads them.

**Where:** on the sending console [[Tools]] → [[Console Transfer]].
For profiles and play hours, the receiving console uses [[Tools]] → [[Tools]] → [[Users]].

<!-- shot: console-transfer-menu | Console Transfer screen: Send installed games and Receive games on top, then the seven share items -->

Before launching TegraExplorer, Kefir Hub compares the memory-card payload with its bundled copy. It installs the bundled copy if the file is missing, or updates an older version. An equal or newer version on the card stays unchanged. If installation fails, Hub does not launch it.

## What you can move
| What | Sending console | Receiving console |
|---|---|---|
| Installed games (base, updates, DLC) | [[Send installed games]] | [[Receive games]], see [Move installed games](#move-installed-games) |
| A game update, also from a Switch 1 to a Switch 2 | [[Send game update]] | [[Receive game update]], see [Send a game update](#send-a-game-update) |
| Files and folders | [[Files]] → **+** → [[Send to another console]], or [[Send a folder]] | [[Receive files]], see [Move files and folders](#move-files-and-folders) |
| All profiles and their play hours | [[Share Profiles & Play Hours]] | [[Users]] → [[Restore from another console]] or [[Receive from another console]] |
| Save backups | [[Share Save Backups]] | Download the files, then restore them in [[Saves]] |
| Screenshots and videos | [[Share Screenshots & Videos]] | Download in a browser |
| Homebrew apps (`/switch`) | [[Share switch Folder]] | Download in a browser |
| The whole memory card | [[Share Entire microSD]] | Download in a browser |

What is **not** moved:

- Game saves. Copying them with the profiles would take too long. Back them up in [[Saves]] and move the
backups with [[Share Save Backups]], see [Move save backups](#move-save-backups).
- [[Share User Backups]] shares the profile backups in `/config/kefir/account_backups/`. Restoring them on the
receiving console is not available yet.

## Before you start
- Both consoles are on the same local network (the same Wi-Fi, not a guest network).
- Both consoles run Kefir with Kefir Hub.
- To restore profiles and play hours you also need hekate and TegraExplorer. Kefir Hub copies its own
  `TegraExplorer.bin` to `/bootloader/payloads/` when needed.
- Make a SYSTEM backup in hekate on the receiving console before restoring profiles.

## Start sharing on the sending console
1. Open [[Tools]] → [[Console Transfer]].
2. Choose what to share and press **A**. If the console is offline, Kefir Hub asks you to connect first.
3. The server screen opens with the address (for example `[http://192.168.1.20](http://192.168.1.20)`) and a QR code.
   Write down the IP address: you type it on the receiving console.
4. Keep this screen open until the receiving side has finished. Press **B** to stop sharing.

If a folder that should be shared does not exist (for example, you have no save backups yet), Kefir Hub shows
"Failed to start folder server". If a server is already running, Kefir Hub switches it to the new folders and
shows a short notice with the address.

The server stops by itself when the console loses its network or its IP address changes.

<!-- shot: console-transfer-server-screen | Server screen titled Console Transfer: address, QR code, "Press B to Stop Server" -->

## Send a game update {#send-a-game-update}
<!-- draft (v0.14.754): game updates between consoles, and from a PC to a Switch 2
- what it is: the console's own "match version with nearby users" transfer, driven by the Hub. The receiving console downloads, checks and installs the update itself: no keys and no sigpatches; a changed or repacked update is refused
- the receiving console must have the game; only updates, no base game and no DLC
- sending console: [[Tools]] → [[Console Transfer]] → [[Send game update]], pick the game; the screen shows the IP address and waits; it then shows the address of the other console. A refusal returns it to waiting, **B** ends it
- receiving console: [[Tools]] → [[Console Transfer]] → [[Receive game update]], enter that address; a box shows the game, the version and the installed version; [[Install]]
- an update file: [[Files]], **+** on one `.nsp` → [[Send update to another console]]. NSZ must be unpacked first. The title ID and the version come from the .cnmt.xml inside or from the file name `Game [0100000000000800][v65536].nsp`
- directions: Switch 1 → Switch 1, Switch 1 → Switch 2, Switch 2 → Switch 2; a Switch 2 game's update goes only to a Switch 2
- warning in the box when the game has a separate Switch 2 version and the consoles are of different kinds: the game may not start (2211-0520)
- both consoles stay awake on the same Wi-Fi; after a failure that repeats, restart both consoles (the system has one transfer slot)
- PC → Switch 1 → Switch 2: install the update on the Switch 1 over MTP or with DBI Backend, then [[Send game update]]
- PC → Switch 2 directly (experimental): copy the update NSP over MTP to the microSD, the Hub asks [[Install the game update copied over MTP?]]; or [[PC Install (USB)]] with DBI Backend; or **A** on the `.nsp` in [[Files]]. The console needs a network connection, because it takes the file from its own address; the speed can be low (some consoles limit this to 40 KiB/s), then use the Switch 1 way
- method: ShareBridge by Cristonimus (MIT)
- not verified on consoles yet
-->

## Move profiles and play hours
This copies every profile on the sending console, with the same user IDs, and optionally its play hours.
Game saves are not copied: move them separately, see [Move save backups](#move-save-backups).
Because the user IDs stay the same, save backups from the old console restore to the same profiles on the new one.

!!! warning
    The receiving console loses all its own profiles: they are replaced by the ones from the sending console.
    With play hours, its play history is replaced too. Make a SYSTEM backup in hekate first.
    <!-- TODO(verify): what happens to game saves of profiles that existed only on the receiving console? If they become unreachable, tell the reader to back them up first. -->

On the sending console:

1. Open [[Users]], press **A**, choose [[Backup profiles & play hours]], confirm with [[Backup]].
   If the console restarts into TegraExplorer, let it finish; then start Kefir and open Kefir Hub again.
   See [Back up](users.md#back-up).
2. Open [[Tools]] → [[Console Transfer]] → [[Share Profiles & Play Hours]].
   You can also use [[Send to another console]] in [[Manage Backups]].

On the receiving console:

3. Open [[Users]], press **A**, choose [[Restore from another console]].
   To only download the backup and restore later, choose [[Receive from another console]] instead.
4. Type the sending console's IP address. The keyboard already holds the first part of your network address.
   You can add a port (`192.168.1.20:8080`); without one, Kefir Hub tries the usual ports itself.
5. Kefir Hub tests the connection, then lists the backups on the sending console. Choose one.
   With [[Receive from another console]] and several backups, the first line downloads all of them.
6. The backup is saved to `/config/kefir/nand_transfer/`. With [[Restore from another console]], Kefir Hub then asks
   what to restore: [[Profiles only]] or [[Profiles + play hours]].
7. Press [[Launch TegraExplorer]]. The console restarts into TegraExplorer, writes the backup, and returns to
   hekate. Do not touch the console while it works.
8. Start Kefir and open Kefir Hub. It shows whether the restore finished.

<!-- shot: console-transfer-ip-entry | Keyboard "Enter sending console IP address" with the network prefix filled in -->
<!-- shot: console-transfer-remote-list | List of backups on the sending console, first line receives all -->
<!-- shot: console-transfer-te-confirm | "Ready to restore profiles & play hours through TegraExplorer" dialog with Launch TegraExplorer -->

!!! tip
    Without a network: copy the `.kefir-nand.zip` file from `/config/kefir/nand_transfer/` on the sending console's
    memory card to the same folder on the receiving one, then use [[Restore profiles & play hours]] in [[Users]].

## Move installed games

<!-- shot: console-transfer-send-games | Send installed games sidebar: Choose games "0 / 6", Start sharing -->
<!-- shot: console-transfer-receive-games | Receive games sidebar on the other console: Choose games with all ticked, Install -->

Both consoles must be on the same Wi-Fi network. On the receiving console, on sysMMC, Kefir Hub shows the ban warning before the games install. See [Ban warning on sysMMC](install/index.md#ban-warning).


On the sending console:
1. Open [[Tools]] → [[Console Transfer]] → [[Send installed games]]. Kefir Hub reads the installed games and shows a progress box.
2. In the sidebar, select [[Choose games]] to open the tick list. Press **X** to mark or unmark a game (the cursor moves to the next one), **Y** to invert the marks, and **A** or **B** to close. The row shows ticked and total counts.
3. Select [[Start sharing]]. If nothing is ticked, the message [[No games chosen]] appears.
4. The server screen opens titled [[Send installed games]] with the address, a QR code, and a progress bar showing "Sending: <file>" while the other console downloads. Press **B** to stop.

Each offered game includes the base game, every installed update, and every installed DLC, built as NSP files from the installed content without writing to the memory card. The sending console's server also serves the memory card listing at its address, like every share.

On the receiving console:
1. Open [[Tools]] → [[Console Transfer]] → [[Receive games]].
2. Type the sending console's address, using the same keyboard and port rules as for profiles. Kefir Hub fetches the list, showing [[Fetching game list...]]. If the other console offers nothing, a message prompts you to open [[Send installed games]] there first.
3. In the sidebar, select [[Choose games]] to view the tick list with every offered game ticked, along with its size and file count. Select [[Install]].
4. The files of each game install one after another with the normal install progress. At the end, the screen shows "Installed N games". If an installation fails, it shows [[Install failed!]].

You can also send games over a USB-C to USB-C cable between the two consoles:
1. On the sending console sidebar, choose [[Send by USB cable]].
2. On the receiving console, when asked [[How is the other console connected?]], choose [[USB cable]] (or [[Wi-Fi (same network)]] for Wi-Fi).
3. The sending console acts as the USB host and sends the chosen games (one NSP per base game, update, and DLC) the way Dump → [[USB transfer (Switch 2 Switch)]] does, ignoring the [[USB transfer stream]] dump option.
4. The receiving console opens its [[PC Install (USB)]] screen, the list arrives by itself, and you select the games in the queue and press **A** ([[Install selected]]).
<!-- draft
- new in v0.14.299: the same send starts from [[Games]]: select games, press **+**, [[Send to another console]] (or from one game's [[Game actions]]); it asks [[USB cable]] or [[Wi-Fi (same network)]]
- with [[USB cable]] the sending console waits for the cable; the receiving console opens [[Console Transfer]] → [[Receive games]] → [[USB cable]]
-->

## Move save backups
1. On the sending console, back up the saves you need in [[Saves]]. See [Saves](saves.md).
2. Open [[Tools]] → [[Console Transfer]] → [[Share Save Backups]]. Kefir Hub shares your save backup folders:
   `/dumps`, the DBI save folders and any extra backup folders you added in [[Saves]].
3. Get the files onto the receiving console's memory card, either way:
    - open the address in a PC or phone browser, download the backups, then upload them to the receiving
      console (see [Sharing](sharing.md));
    - on the receiving console, open [[File Browser]] → [[Sources]] → [[Add network location]], choose HTTP and
      the sending console's address, then copy the backups to the same folder (for example `/dumps`).
      <!-- TODO(verify): confirm that an HTTP network location pointing at another Kefir Hub opens and copies correctly. -->
4. On the receiving console, restore the saves in [[Saves]]. See [Saves](saves.md#restore-a-save).

## Move files and folders
Use this to move a homebrew folder, a mod, a save backup or any file from one console to another over Wi-Fi.
A folder is packed into one `.zip` first, with the fastest compression, and the other console unpacks it where you say.

1. On the sending console, open [[Files]] and go to the files or folders. Select them, or stand on one.
   Press **+** → [[Send to another console]]. The Hub packs the folders and copies the files. A window shows the console's address.
   To send one folder from [[Console Transfer]] instead, choose [[Send a folder]], go into the folder and select [[Select current folder]].
2. On the receiving console, open [[Tools]] → [[Console Transfer]] → [[Receive files]] and enter the address. The consoles must be on the same Wi-Fi network.
3. Tick what to take in [[Choose files]]. All items are ticked at first.
4. In [[Save to]], choose [[Same place as on the other console]] to put each item back where it was, for example a homebrew app into `/switch`.
   Or choose [[Choose folder...]] to put everything into one folder.
5. In [[Folders]], choose [[Unpack]] to get the folder as it was, or [[Keep packed]] to get one `.zip` file per folder.
6. Choose [[Receive]]. The Hub asks once, then downloads. Items with the same name on the card are replaced.

The sending console keeps the packed copies in `/config/kefir/console_send` until the next send.

## Move screenshots, homebrew and other files
1. On the sending console, open [[Tools]] → [[Console Transfer]] and choose [[Share Screenshots & Videos]],
   [[Share switch Folder]] or [[Share Entire microSD]].
2. Open the shown address in a browser on a PC or phone and download what you need. See [Sharing](sharing.md).

On emuMMC, [[Share Screenshots & Videos]] shares the album of the emuMMC you booted.

## Undo a profiles restore
Before writing, Kefir Hub and TegraExplorer save a copy of the receiving console's profile and play-hours data on
the memory card. If the console does not boot after a restore:

1. Enter hekate, open **Payloads** → **TegraExplorer**.
2. Run the script `Undo_restore_if_wont_boot.te`. TegraExplorer is controlled with the power and volume buttons.
   This puts the old profiles back.
3. If the undo copy is missing or the console still does not boot, restore your SYSTEM backup in hekate.

## Problems
**"Could not connect to the remote console".** Check that both consoles are on the same network and that the
sending console still shows the server screen. Check the IP address on that screen.

**"No profiles & play hours backups found on the sending console".** The sending console shares something else,
or has no backup yet. Make a backup there and start [[Share Profiles & Play Hours]].

**"Failed to start folder server".** The folders to share do not exist yet on the sending console.

**"Could not start TegraExplorer".** Copy `TegraExplorer.bin` to `/bootloader/payloads/` and try again.

**"TegraExplorer did not finish restoring profiles & play hours".** The restore did not complete. If the console
boots, run the restore again. If not, see [Undo a profiles restore](#undo-a-profiles-restore).

**"TegraExplorer did not finish the dump".** The dump did not complete. Choose [[Retry]] to try again in TegraExplorer,
[[Cancel]] to close the reminder and keep the progress for later, or [[Don't remind again]] to abandon the operation and
clean up temporary staging and scripts.

**The server stops during the transfer.** The sending console lost its network or got a new IP address.
Reconnect, start sharing again, and use the new address.
