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

<!-- draft v0.14.899
- Nintendo Switch 1 has no separate [[Saves]] and [[Games]] tiles now: both are [[Games and Saves]]. Where this page says [[Saves]] or [[Games]], open [[Games and Saves]]. Back up with **+** → [[Saves]] on [[Installed Games]]; restore on the [[Backups]] tab
-->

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
3. The server screen opens with the address (for example `http://192.168.1.20`) and a QR code.
   Write down the IP address: you type it on the receiving console.
4. Keep this screen open until the receiving side has finished. Press **B** to stop sharing.

If a folder that should be shared does not exist (for example, you have no save backups yet), Kefir Hub shows
"Failed to start folder server". If a server is already running, Kefir Hub switches it to the new folders and
shows a short notice with the address.

The server stops by itself when the console loses its network or its IP address changes.

<!-- shot: console-transfer-server-screen | Server screen titled Console Transfer: address, QR code, "Press B to Stop Server" -->

## Send a game update {#send-a-game-update}
Use the console's own "match version with nearby users" transfer, driven by the Hub, to send game updates between consoles or from a PC to a Switch 2. The receiving console downloads, checks, and installs the update itself, so no keys and no sigpatches are needed, and a changed or repacked update is refused. The receiving console must already have the game; only updates transfer, not the base game or DLC.

Supported transfer directions are Switch 1 to Switch 1, Switch 1 to Switch 2, and Switch 2 to Switch 2. An update for a Switch 2 game goes only to a Switch 2. Both consoles must stay awake on the same Wi-Fi network.

!!! warning
    If the game has a separate Switch 2 version and the two consoles are of different kinds, the box shows a warning that the game may not start (error 2211-0520).

1. On the sending console, open [[Tools]] → [[Console Transfer]] → [[Send game update]] and pick the game.
2. Wait while the screen shows the IP address, then shows the address of the other console. If the other console refuses, the sending console returns to waiting; press **B** to end it.
3. On the receiving console, open [[Tools]] → [[Console Transfer]] → [[Receive game update]] and enter that address.
4. Check the box showing the game, the version, and the installed version, then select [[Install]].

To send from an update file instead of picking an installed game:

1. Open [[Files]], press **+** on one `.nsp` file, and select [[Send update to another console]]. Unpack NSZ files first.
2. The title ID and version come from the `.cnmt.xml` file inside or from the file name, such as `Game [0100000000000800][v65536].nsp`.

To move a PC update to a Switch 2 via a Switch 1, install the update on the Switch 1 over MTP or with DBI Backend, then use [[Send game update]].

To send from a PC to a Switch 2 directly (experimental), copy the update NSP over MTP to the microSD card and select [[Install the game update copied over MTP?]] when the Hub asks, use [[PC Install (USB)]] with DBI Backend, or press **A** on the `.nsp` file in [[Files]] and choose [[Install as a game update]]. The console needs a network connection because it takes the file from its own address. Transfer speed can be low (some consoles limit this to 40 KiB/s); if it is too slow, use the Switch 1 method instead.

This feature uses ShareBridge by Cristonimus (MIT) and has not been verified on consoles yet.

**Transfer fails repeatedly.** Restart both consoles because the system has one transfer slot.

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

<!-- draft v0.14.925
- An archived game is not in the list of games to send, in the web page or on the MTP drive: the console has only its icon and record, not its content
-->
<!-- draft v0.14.915
- [[Send installed games]] opens a grid of games with icons and badges, not a sidebar. There is no [[Choose games]] step and no [[Send over Wi-Fi]] / [[Send by USB cable]] entries any more
- **X** marks a game: it goes complete (base, update, all DLC, its mods). **Y** inverts the marks. **B** clears them
- **A** opens the parts of one game: base, update, each DLC, each layered mod; tick any of them. A partly chosen game shows "3/6" on its tile
- **+** ([[Send]]) asks [[Wi-Fi (same network)]] or [[USB cable: without mods]]
- Mods go only over Wi-Fi, in both directions between Switch 1 and Switch 2. A disabled mod stays disabled. On Switch 2 a mod goes to every installed loader, or to the kaiHEN contents folder
-->

<!-- shot: console-transfer-send-games | Send installed games sidebar: Choose games "0 / 6", Start sharing -->
<!-- shot: console-transfer-receive-games | Receive games sidebar on the other console: Choose games with all ticked, Install -->

You can send installed games from one console to another over Wi-Fi or with a USB-C cable. Each game goes with its updates and DLC. Nothing is written to the memory card of the sending console. The saves do not go with the games.

!!! note
    On sysMMC the receiving console shows the ban warning first. See [Ban warning on sysMMC](install/index.md#ban-warning). These steps are for a Switch 1 receiver. For Switch 2, see [Receive games on Switch 2](#receive-games-on-switch-2).

### Over Wi-Fi

Both consoles must be in the same network.

1. On the sending console, open [[Tools]] → [[Console Transfer]] → [[Send installed games]].
2. Select [[Choose games]] and tick the games with **X**. Close the list with **B**.
3. Select [[Send over Wi-Fi]]. The screen shows the address of the console and a QR code. Leave it open.
4. On the receiving console, open [[Tools]] → [[Console Transfer]] → [[Receive games]] and choose [[Wi-Fi (same network)]].
5. Type the address of the sending console.
6. All games are ticked. Untick what you do not need in [[Choose games]], then select [[Install]].
7. When the install ends, press **B** on the sending console to stop.

### With a USB-C cable

1. Connect the two consoles with a USB-C to USB-C cable.
2. On the receiving console, open [[Tools]] → [[Console Transfer]] → [[Receive games]] and choose [[USB cable]]. The screen [[PC Install (USB)]] opens and waits for the list.
3. On the sending console, open [[Tools]] → [[Console Transfer]] → [[Send installed games]], tick the games in [[Choose games]] and select [[Send by USB cable]].
4. The list of games appears on the receiving console. Tick the games and press **A** ([[Install selected]]).

### Start from the list of games

Select the games in [[Games]], press **+** and choose [[Send to another console]]. Kefir Hub asks [[How is the other console connected?]] The receiving console works as above.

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
   Press **+** → [[Send to another console]]. The Hub packs the folders; it serves single files from where they are, without a copy. A window shows the console's address.
   To start from [[Console Transfer]] instead, choose [[Send a folder]]: press **A** on a file, or go into a folder and select [[Select current folder]].
2. On the receiving console, open [[Tools]] → [[Console Transfer]] → [[Receive files]] and enter the address. The consoles must be on the same Wi-Fi network.
3. Tick what to take in [[Choose files]]. All items are ticked at first.
4. In [[Save to]], choose [[Same place as on the other console]] to put each item back where it was, for example a homebrew app into `/switch`.
   Or choose [[Choose folder...]] to put everything into one folder.
5. In [[Folders]], choose [[Unpack]] to get the folder as it was, or [[Keep packed]] to get one `.zip` file per folder.
6. Choose [[Receive]]. The Hub asks once, then downloads. Items with the same name on the card are replaced.

The sending console keeps the packed folders in `/config/kefir/console_send` until the next send.
[[Receive files]] and [[Receive games]] find out on their own what the other console offers: files or games.

## Receive games on Switch 2 {#receive-games-on-switch-2}
Switch 2 cannot install Switch 1 games. The Hub downloads their NSP files into a launcher's folder.

1. On the Switch 1, open [[Console Transfer]] → [[Send installed games]] → [[Send over Wi-Fi]].
2. On the Switch 2, open [[Receive games]] and enter the address.
3. Choose [[Receive]]. If a game is installed on the Switch 2 (card or eShop), the Hub installs only its update.
4. In [[Save to]], choose the folder. The folder of an installed launcher comes first, usually `/Games`. Each game gets its own folder.

<!-- draft v0.14.923
- Switch 2, receiving games: after [[Receive]] the Hub asks where to save: the launcher's folder, your own game folders, [[Choose folder...]]; the [[Save to]] row is gone from the side panel
-->

<!-- draft v0.14.960
- Switch 2, [[Receive games]]: the Hub asks [[Wi-Fi (same network)]] or [[USB cable]]
- Cable: on Switch 2 [[Receive games]] → [[USB cable]] → folder; on Switch 1 [[Send installed games]] → [[USB cable: without mods]]. USB-C to USB-C cable
- The files are only saved into the game's folder, updates are not installed either. Mods do not go over the cable
- MTP on Switch 2 stops for the receive
-->

## Move screenshots, homebrew and other files
1. On the sending console, open [[Tools]] → [[Console Transfer]] and choose [[Share Screenshots & Videos]],
   [[Share switch Folder]] or [[Share Entire microSD]].
2. Open the shown address in a browser on a PC or phone and download what you need. See [Sharing](sharing.md).

On emuMMC, [[Share Screenshots & Videos]] shares the album of the emuMMC you booted.

<!-- draft
- (v0.14.784) a video opened in the browser from the console can be moved to any moment at once, also before it is loaded; the video goes with its type (video/mp4), which an iPhone needs
-->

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

<!-- draft v0.14.961
- [[Send files]] and [[Receive files]] now ask: [[Wi-Fi (same network)]] or [[USB cable]].
- Over the cable the sender is Switch 1. Start it there, choose [[USB cable]] after [[Preparing files...]].
- On the other console: [[Receive files]] → [[USB cable]] → confirm. All items arrive, folders are unpacked, each goes to the same place as on the sender. No choice of items and no other folder (Wi-Fi has both).
- Fix: a cable send (games too) no longer stays on "waiting for USB" when the other console was connected as a USB drive before.
-->
