# Install over MTP

Connect the console to a PC with a USB cable and it shows up in the PC's file manager like a phone. Copy a game file into the install drive and the console installs it while the file is being copied. The file itself is not stored on the console.

**Where:** on the PC, the drive `Install (NSP, XCI, NSZ, XCZ)`; with [[Install folders in Games]] on, the drive `Games` → [[Install to SD]] or [[Install to NAND]]

<!-- draft (v0.14.345)
- (v0.14.378) The drive `Install (NSP, XCI, NSZ, XCZ)` is back and is the default: copy a game file into it, [[Install location]] decides where it goes. Its options [[Show Install folder]] and [[Install folder name]] are back.
- [[Install folders in Games]] (off by default) moves the install folders into the `Games` drive: the `Install` drive is then hidden and the points below apply. The change restarts MTP.
- With [[Install folders in Games]] on, the `Games` drive has two folders at its root, in every [[Dump format]]: [[Install to SD]] and [[Install to NAND]]. With it off, they are not there and Readme.txt does not name them.
- Copy an NSP, NSZ, XCI or XCZ file into [[Install to SD]]: it installs to the microSD card. Into [[Install to NAND]]: to the system memory. The folder decides, [[Install location]] is not used.
- The file is not stored: the folder stays empty after the copy. Other file types are refused.
- (v0.14.556) A microSD bundle `<game> - <option>.kefir-sd.tar` (or `.kefir-sd.zip`) copied into an install folder is unpacked while it arrives: its files go to the microSD card. The Hub never writes `Nintendo/`, `emuMMC/` or `bootloader/`, and saves already on the console stay. A zip is first copied to `/_install/`, then unpacked.
- (v0.14.557) Any `.zip`, `.7z`, `.rar` or `.tar(.gz/.xz/.bz2)` is accepted the same way: with a `.kefir/` manifest by its rules, else to the root of the card. A tar unpacks while it arrives; the others are copied to `/_install/`, unpacked, then the Hub asks [[Delete the installed file?]]. A plain archive writes only into `switch/`, `atmosphere/contents`, `atmosphere/exefs_patches` and, since v0.14.768, `config/kefir/folder_sync.d` (a translation registers its own updates for Updater → Apps). Archives found in `/_install/` (after an MTP copy or at start) unpack without a question. Switch 2 has no `Install` drive: copy to `/_install/` on the card drive.
- The `Games` drive must be on ([[Show Games]], on by default).
- A game file copied to the root of the `microSD card` drive is still installed, and there [[Install location]] decides.
- Readme.txt on the `Games` drive names both folders: [[Copy an NSP, NSZ, XCI or XCZ file here to install it to the microSD card.]], [[Copy an NSP, NSZ, XCI or XCZ file here to install it to the system memory.]], [[Delete a game here to remove it from the console. Its saves stay.]]
-->



## Start MTP {#start}

MTP starts by itself when you connect the console to a PC in handheld mode (not docked) and no USB drive is mounted. After about two seconds you see [[Computer connected — MTP started]].

To start it yourself:

- [[Tools]] → press **+** ([[Install & Share]]) → [[Mount MTP]]. The item changes to [[MTP: Active]]; select it again to stop MTP.
- Or turn on [[Tools]] → [[Settings]] → [[Network]] → [[MTP]] to keep MTP running all the time.

MTP and USB storage use the same USB port. Turning MTP on turns USB storage off ([[USB storage turned off to free the USB port]]).

When the PC opens the connection you see [[MTP connected]].

<!-- shot: install-mtp-explorer | Windows Explorer showing the console with the microSD card and Games drives -->

## Install a game {#install}

1. On the PC, open the console in the file manager.
2. Open the drive `Install (NSP, XCI, NSZ, XCZ)`. With [[Install folders in Games]] on, open the drive `Games`, then the folder [[Install to SD]] or [[Install to NAND]].
3. Copy one or more NSP, NSZ, XCI or XCZ files into it.
4. The console opens the [[MTP Install]] screen and installs the file as it arrives.
5. Several files are installed one after another in the same session.
6. When a file is done you see [[MTP install success!]]. About three seconds after the last file, when nothing more is coming, the [[Session summary]] opens. Press **B** ([[Back]]) to close it.

If you copy a game file to the microSD card drive instead, it is only stored on the card. You can install it later from the File Browser (see [Install from the microSD card](sd-card.md)).

<!-- shot: install-mtp-progress | MTP Install screen during a copy: Mode MTP, Written, Average speed, log -->

<!-- draft (v0.14.401): install a whole folder
- Copy a whole folder into the drive `Install (NSP, XCI, NSZ, XCZ)`: every NSP, NSZ, XCI and XCZ file in it and in its subfolders is installed, one after another.
- Other files in the folder (for example Readme.txt) are skipped without an error. A single non-game file at the drive root is still refused.
- A folder `Mods` (or [[Mods]]) with game folders named `<name> [Title ID]` inside it, as `Games` → `Merged` → [[Mods]] gives it: its files are written to `/atmosphere/contents/<Title ID>/` on the microSD card (mods and cheats); a file that is already there is replaced. The game does not need to be installed yet. The same works for a `Separate` game folder with its [[Mods]] folder.
- So a `Merged` folder copied from the `Games` drive to the PC and back into the install drive installs the games and puts their mods and cheats back.
- A game folder in [[Mods]] without `[Title ID]` in its name is skipped.
- (v0.14.402) The same works in the [[Install to SD]] / [[Install to NAND]] folders of the `Games` drive ([[Install folders in Games]] on); there the folder decides where the games install.
-->

## What the progress shows {#progress}

The PC does not tell the console how big the file is, so the console cannot show a percentage for the whole copy. Row 1 shows [[Mode]] MTP, how many files are [[Installed]] and [[Failed]]. Row 2 shows the [[Average speed]]. Row 3 shows the game name and how much of it is [[Written]]; the size after the slash shows `--`. Use the copy window on the PC to see how far the copy is.

Copying many files over MTP shows [[Copying via MTP]] with one bar for the current file and, under it, the line [[Copied so far:]] with the number of finished [[files]], their size and the average speed of the whole copy; the count starts again when the copy ends (the PC does not tell the total, so there is no bar for the whole batch).

You can press **R3** ([[Minimize]]) to hide the screen while it installs, and **−** ([[Screen off]]) to turn the screen off, as in the [install queue](sd-card.md#minimize).

On Windows the copy window closes at about the time the install finishes.

## Cancel {#cancel}

**On the console:** press **X** ([[Cancel installation]]) and confirm [[Cancel installation?]]. The console stops receiving the file.

**On the PC:** cancel the copy in the file manager. The console shows [[Install cancelled: the source stopped sending data]] and restarts MTP ([[Restarting MTP service...]]). The console disappears from the PC for a moment and comes back.

In both cases files that finished stay installed, and the file that was being installed is removed.

When you cancel on the console, Windows shows no error: the copy window closes.

## Things that work differently over MTP {#differences}

- [[Skip if already installed]] is not used: a game that is already installed is installed again.
- [[Convert to standard crypto]] and [[Re-encrypt to master key 0]] are not applied.
- [[Install location]] decides where the game goes (see [Where games go](index.md#location)). In the `Games` folders [[Install to SD]] and [[Install to NAND]] the folder decides instead.
- A `.nro` homebrew file copied into the install drive is not installed as a game. It is saved to `/switch/<name>/<name>.nro` and appears in the Homebrew tab.

## MTP storages {#storages}

**Where:** [[Tools]] → [[Settings]] → [[Network]] → [[MTP storages]]

| Option | What it does | Default |
|---|---|---|
| [[Show microSD card]] | Shows the microSD card drive. | On |
| [[Show Install folder]] | Shows the install drive. | On |
| [[Install folders in Games]] | Puts [[Install to SD]] and [[Install to NAND]] into the `Games` drive and hides the install drive. | Off |
| [[microSD card name]] | Your own name for the microSD card drive. | `microSD card` |
| [[Install folder name]] | Your own name for the install drive. | `Install (NSP, XCI, NSZ, XCZ)` |

The other drives on this page (saves, games) are described in [Sharing](../sharing.md). If every drive is turned off, MTP does not start and you see [[No MTP storages enabled]].

<!-- draft (v0.14.504)
- a file that fails during an MTP, FTP or browser install no longer opens an error box that waits for **A**: a notification shows [[Install failed!]] and the file name, the error code goes to the install log, and the next file continues
-->

## Problems {#problems}

**The console does not appear on the PC.** MTP starts by itself only in handheld mode and only when no USB drive is mounted. Start it with [[Mount MTP]]. MTP is also off while [PC Install (USB)](usb.md) is open.

**The copy fails at once.** The console shows [[Install failed: another installation is in progress.]]: another install or file transfer is running. Wait for it to finish.

**NSZ files fail.** In Applet Mode memory is limited; when the PC connects, the console warns about it. Start Kefir Hub in Title Mode (see [Supported files](index.md#formats)).

!!! note
    MTP installs show no ban warning, also on sysMMC. See [Ban warning on sysMMC](index.md#ban-warning).
